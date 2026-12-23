#include "features/red/camera_net.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <lwip/etharp.h>
#include <lwip/ip4_addr.h>
#include <lwip/netif.h>

#include <cstring>
#include <ctime>

// Device-side Camera Census runner. See camera_net.h for the contract.
// All message construction/parsing/grading is the pure core in
// camera_census.*; this file is sockets, timing, and the attempt ledger.

namespace {

SemaphoreHandle_t g_mutex = nullptr;
CameraNetState g_state = CameraNetState::kIdle;
std::vector<CensusCamera> g_cameras;
PostureInput g_posture;
OnvifDeviceInfo g_info;
bool g_busy = false;

void lock() { xSemaphoreTake(g_mutex, portMAX_DELAY); }
void unlock() { xSemaphoreGive(g_mutex); }

std::string mac_for_ip(const IPAddress &ip) {
    // Best-effort ARP lookup; "" (UUID dedupe) when unknown.
    ip4_addr_t ip4;
    ip4.addr = static_cast<uint32_t>(ip);
    struct eth_addr *eth = nullptr;
    const ip4_addr_t *found = nullptr;
    if (netif_default == nullptr) return "";
    if (etharp_find_addr(netif_default, &ip4, &eth, &found) < 0 || eth == nullptr)
        return "";
    char buf[18];
    std::snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", eth->addr[0],
                  eth->addr[1], eth->addr[2], eth->addr[3], eth->addr[4],
                  eth->addr[5]);
    return buf;
}

// Minimal HTTP POST over a raw client: returns the response body (and
// status via out param), capped, with a hard overall timeout.
std::string http_post(const std::string &host, uint16_t port,
                      const std::string &path, const std::string &body,
                      const std::string &extra_headers, int &status_out) {
    status_out = 0;
    WiFiClient client;
    client.setTimeout(3);
    if (!client.connect(host.c_str(), port, 3000)) return "";
    std::string req = "POST " + path + " HTTP/1.1\r\nHost: " + host +
                      "\r\nContent-Type: application/soap+xml; charset=utf-8\r\n" +
                      extra_headers + "Content-Length: " +
                      std::to_string(body.size()) + "\r\nConnection: close\r\n\r\n" +
                      body;
    client.print(req.c_str());
    std::string resp;
    const uint32_t deadline = millis() + 4000;
    while (millis() < deadline && resp.size() < 16384) {
        while (client.available()) {
            char c = static_cast<char>(client.read());
            resp += c;
            if (resp.size() >= 16384) break;
        }
        if (!client.connected() && !client.available()) break;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    client.stop();
    if (resp.rfind("HTTP/", 0) == 0) {
        auto sp = resp.find(' ');
        if (sp != std::string::npos) status_out = std::atoi(resp.c_str() + sp + 1);
    }
    auto split = resp.find("\r\n\r\n");
    return split == std::string::npos ? "" : resp.substr(split + 4);
}

void host_port_path(const std::string &url, std::string &host, uint16_t &port,
                    std::string &path) {
    port = 80;
    path = "/";
    auto scheme = url.find("://");
    std::size_t begin = scheme == std::string::npos ? 0 : scheme + 3;
    auto slash = url.find('/', begin);
    std::string authority = url.substr(
        begin, slash == std::string::npos ? std::string::npos : slash - begin);
    auto colon = authority.find(':');
    if (colon == std::string::npos) {
        host = authority;
    } else {
        host = authority.substr(0, colon);
        port = static_cast<uint16_t>(std::atoi(authority.c_str() + colon + 1));
    }
    if (slash != std::string::npos) path = url.substr(slash);
}

std::string b64(const std::string &in) {
    static const char *t =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (std::size_t i = 0; i < in.size(); i += 3) {
        uint32_t v = static_cast<uint8_t>(in[i]) << 16;
        if (i + 1 < in.size()) v |= static_cast<uint8_t>(in[i + 1]) << 8;
        if (i + 2 < in.size()) v |= static_cast<uint8_t>(in[i + 2]);
        out += t[(v >> 18) & 63];
        out += t[(v >> 12) & 63];
        out += (i + 1 < in.size()) ? t[(v >> 6) & 63] : '=';
        out += (i + 2 < in.size()) ? t[v & 63] : '=';
    }
    return out;
}

// ------------------------------------------------------------ census task

void census_task(void *) {
    WiFiUDP udp;
    CensusCollector collector;
    collector.begin(millis());
    if (!udp.beginMulticast(IPAddress(239, 255, 255, 250), 3702)) {
        lock(); g_state = CameraNetState::kNoWifi; g_busy = false; unlock();
        vTaskDelete(nullptr);
        return;
    }
    char mid[64];
    std::snprintf(mid, sizeof(mid), "urn:uuid:ctf-%08llx-%lu",
                  ESP.getEfuseMac(), static_cast<unsigned long>(millis()));
    const std::string probe = build_onvif_probe(mid);
    while (!collector.done(millis())) {
        if (collector.probe_due(millis())) {
            udp.beginPacket(IPAddress(239, 255, 255, 250), 3702);
            udp.write(reinterpret_cast<const uint8_t *>(probe.data()), probe.size());
            udp.endPacket();
            collector.probe_sent();
        }
        int size = udp.parsePacket();
        if (size > 0) {
            std::string xml;
            xml.resize(static_cast<std::size_t>(size > 8192 ? 8192 : size));
            int got = udp.read(reinterpret_cast<uint8_t *>(&xml[0]), xml.size());
            if (got > 0) {
                xml.resize(static_cast<std::size_t>(got));
                OnvifDevice dev;
                if (parse_onvif_response(xml, dev)) {
                    IPAddress rip = udp.remoteIP();
                    collector.add(dev, mac_for_ip(rip), millis());
                }
            }
        }
        vTaskDelay(pdMS_TO_TICKS(15));
    }
    udp.stop();
    lock();
    g_cameras = collector.cameras();
    g_state = CameraNetState::kDone;
    g_busy = false;
    unlock();
    vTaskDelete(nullptr);
}

// ------------------------------------------------------------ posture task

struct PostureJob {
    std::size_t idx;
};

void posture_task(void *param) {
    auto *job = static_cast<PostureJob *>(param);
    lock();
    CensusCamera cam = g_cameras[job->idx];
    unlock();
    delete job;

    PostureInput in;  // everything NOT CHECKED until a probe answers
    OnvifDeviceInfo info;
    std::string host, path;
    uint16_t port;
    host_port_path(cam.device.xaddr, host, port, path);
    const std::string ip = cam.ips.empty() ? url_host(cam.device.xaddr)
                                           : cam.ips.front();

    // ONVIF unauthenticated probes (no credentials attached, on purpose).
    int status = 0;
    std::string resp = http_post(host, port, path,
                                 build_onvif_get_device_information(), "", status);
    if (status == 200 && parse_onvif_device_information(resp, info)) {
        in.outcome[static_cast<std::size_t>(PostureCheck::kUnauthDeviceInfo)] =
            CheckOutcome::kFail;  // answered with no credentials at all
    } else if (status == 401 || status == 403) {
        in.outcome[static_cast<std::size_t>(PostureCheck::kUnauthDeviceInfo)] =
            CheckOutcome::kPass;
    }
    resp = http_post(host, port, path, build_onvif_get_profiles(), "", status);
    if (status == 200 && resp.find("GetProfilesResponse") != std::string::npos) {
        in.outcome[static_cast<std::size_t>(PostureCheck::kOnvifAnon)] =
            CheckOutcome::kFail;  // anonymous ONVIF access
        // Stream URIs exactly as the device reports them (first profile).
        auto tok_begin = resp.find("token=\"");
        std::string token;
        if (tok_begin != std::string::npos) {
            tok_begin += 7;
            auto tok_end = resp.find('"', tok_begin);
            if (tok_end != std::string::npos)
                token = resp.substr(tok_begin, tok_end - tok_begin);
        }
        if (!token.empty()) {
            int s2 = 0;
            std::string uri_resp = http_post(host, port, path,
                                             build_onvif_get_stream_uri(token),
                                             "", s2);
            if (s2 == 200) cam.stream_uris = parse_onvif_stream_uris(uri_resp);
        }
    } else if (status == 401 || status == 403) {
        in.outcome[static_cast<std::size_t>(PostureCheck::kOnvifAnon)] =
            CheckOutcome::kPass;
    }

    // Clock skew (only when our own clock is trustworthy).
    resp = http_post(host, port, path, build_onvif_get_system_datetime(), "",
                     status);
    int64_t cam_epoch = 0;
    const int64_t our_epoch = static_cast<int64_t>(std::time(nullptr));
    if (status == 200 && parse_onvif_system_datetime(resp, cam_epoch) &&
        our_epoch > 1700000000) {
        int64_t skew = cam_epoch - our_epoch;
        if (skew < 0) skew = -skew;
        in.outcome[static_cast<std::size_t>(PostureCheck::kClockSkew)] =
            skew > 60 ? CheckOutcome::kFail : CheckOutcome::kPass;
    }

    // RTSP DESCRIBE without credentials, on the device-reported URI
    // when we have one, else the conventional root (a probe target,
    // never a displayed path).
    if (!ip.empty()) {
        std::string uri = cam.stream_uris.empty()
                              ? ("rtsp://" + ip + ":554/")
                              : cam.stream_uris.front();
        WiFiClient client;
        client.setTimeout(3);
        if (client.connect(ip.c_str(), 554, 3000)) {
            client.print(build_rtsp_describe(uri, 1).c_str());
            std::string raw;
            const uint32_t deadline = millis() + 3000;
            while (millis() < deadline && raw.size() < 4096) {
                while (client.available()) {
                    raw += static_cast<char>(client.read());
                    if (raw.size() >= 4096) break;
                }
                if (raw.find("\r\n\r\n") != std::string::npos) break;
                vTaskDelay(pdMS_TO_TICKS(10));
            }
            client.stop();
            RtspResponse rr;
            if (parse_rtsp_response(raw, rr)) {
                cam.rtsp_probed = true;
                cam.rtsp_auth_required = rr.auth_required;
                in.outcome[static_cast<std::size_t>(PostureCheck::kUnauthRtsp)] =
                    rr.status == 200 ? CheckOutcome::kFail
                    : rr.auth_required ? CheckOutcome::kPass
                                       : CheckOutcome::kNotChecked;
            }
        }
    }

    // UPnP exposure: SSDP M-SEARCH; the camera answering for itself is
    // the exposure.
    if (!ip.empty()) {
        WiFiUDP udp;
        if (udp.begin(0)) {
            const char *search =
                "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\n"
                "MAN: \"ssdp:discover\"\r\nMX: 1\r\nST: ssdp:all\r\n\r\n";
            udp.beginPacket(IPAddress(239, 255, 255, 250), 1900);
            udp.write(reinterpret_cast<const uint8_t *>(search),
                      std::strlen(search));
            udp.endPacket();
            bool answered = false;
            const uint32_t deadline = millis() + 2000;
            while (millis() < deadline && !answered) {
                if (udp.parsePacket() > 0) {
                    char sink[256];
                    udp.read(sink, sizeof(sink));
                    if (udp.remoteIP().toString() == ip.c_str()) answered = true;
                }
                vTaskDelay(pdMS_TO_TICKS(15));
            }
            udp.stop();
            in.outcome[static_cast<std::size_t>(PostureCheck::kUpnpExposure)] =
                answered ? CheckOutcome::kFail : CheckOutcome::kPass;
        }
    }

    // kDefaultCreds and kCloudRelay stay NOT CHECKED here: creds run
    // only via camera_net_try_default_creds (its own hold-confirmed
    // step), and no unauthenticated probe establishes P2P state.
    lock();
    if (g_cameras.size() > 0) {
        // Refresh the census record with what posture learned.
        for (auto &c : g_cameras) {
            if (c.device.xaddr == cam.device.xaddr) {
                c.stream_uris = cam.stream_uris;
                c.rtsp_probed = cam.rtsp_probed;
                c.rtsp_auth_required = cam.rtsp_auth_required;
            }
        }
    }
    g_posture = in;
    g_info = info;
    g_state = CameraNetState::kDone;
    g_busy = false;
    unlock();
    vTaskDelete(nullptr);
}

// ------------------------------------------------- default-cred attempts
// Credentials-tried-once ledger: one bit per (device xaddr, credential)
// for the whole boot, plus a remembered acceptance per device.

const char *kDefaultCreds[][2] = {
    {"admin", "admin"}, {"admin", "12345"}, {"admin", ""},
    {"root", "root"},   {"admin", "123456"},
};
constexpr std::size_t kCredCount = sizeof(kDefaultCreds) / sizeof(kDefaultCreds[0]);
bool g_cred_tried[16][kCredCount] = {};
bool g_cred_accepted[16] = {};

} // namespace

void camera_net_start_census() {
    if (g_mutex == nullptr) g_mutex = xSemaphoreCreateMutex();
    lock();
    if (g_busy) { unlock(); return; }
    if (WiFi.status() != WL_CONNECTED) {
        g_state = CameraNetState::kNoWifi;
        unlock();
        return;
    }
    g_busy = true;
    g_state = CameraNetState::kRunning;
    unlock();
    xTaskCreatePinnedToCore(census_task, "cam_census", 8192, nullptr, 1, nullptr, 0);
}

CameraNetState camera_net_state() {
    if (g_mutex == nullptr) return CameraNetState::kIdle;
    lock();
    CameraNetState s = g_state;
    unlock();
    return s;
}

std::vector<CensusCamera> camera_net_cameras() {
    if (g_mutex == nullptr) return {};
    lock();
    auto out = g_cameras;
    unlock();
    return out;
}

bool camera_net_start_posture(std::size_t idx) {
    if (g_mutex == nullptr) g_mutex = xSemaphoreCreateMutex();
    lock();
    if (g_busy || idx >= g_cameras.size() ||
        WiFi.status() != WL_CONNECTED) {
        unlock();
        return false;
    }
    g_busy = true;
    g_state = CameraNetState::kRunning;
    unlock();
    auto *job = new PostureJob{idx};
    xTaskCreatePinnedToCore(posture_task, "cam_posture", 8192, job, 1, nullptr, 0);
    return true;
}

PostureInput camera_net_posture_input() {
    lock();
    auto out = g_posture;
    unlock();
    return out;
}

OnvifDeviceInfo camera_net_posture_info() {
    lock();
    auto out = g_info;
    unlock();
    return out;
}

CheckOutcome creds_worker(std::size_t idx) {
    if (g_mutex == nullptr) g_mutex = xSemaphoreCreateMutex();
    lock();
    if (idx >= g_cameras.size() || idx >= 16) { unlock(); return CheckOutcome::kNotChecked; }
    CensusCamera cam = g_cameras[idx];
    const bool remembered = g_cred_accepted[idx];
    unlock();
    if (remembered) return CheckOutcome::kFail;
    if (WiFi.status() != WL_CONNECTED) return CheckOutcome::kNotChecked;

    std::string host, path;
    uint16_t port;
    host_port_path(cam.device.xaddr, host, port, path);
    bool asked_any = false;
    for (std::size_t c = 0; c < kCredCount; ++c) {
        lock();
        const bool tried = g_cred_tried[idx][c];
        if (!tried) g_cred_tried[idx][c] = true;  // mark BEFORE the attempt:
        unlock();                                  // exactly once, even on error
        if (tried) continue;
        asked_any = true;
        std::string hdr = "Authorization: Basic " +
                          b64(std::string(kDefaultCreds[c][0]) + ":" +
                              kDefaultCreds[c][1]) +
                          "\r\n";
        int status = 0;
        std::string resp = http_post(host, port, path,
                                     build_onvif_get_device_information(), hdr,
                                     status);
        OnvifDeviceInfo info;
        if (status == 200 && parse_onvif_device_information(resp, info)) {
            lock(); g_cred_accepted[idx] = true; unlock();
            return CheckOutcome::kFail;  // a default credential was accepted
        }
        if (status != 401 && status != 403) {
            // Unreachable or an auth scheme we do not speak: this one
            // attempt proves nothing either way.
            return CheckOutcome::kNotChecked;
        }
    }
    // Every credential was refused — this run, or an earlier one (the
    // ledger makes the union complete, and an earlier acceptance would
    // have been remembered above).
    (void)asked_any;
    return CheckOutcome::kPass;
}

CheckOutcome g_creds_outcome = CheckOutcome::kNotChecked;

struct CredsJob {
    std::size_t idx;
};

void creds_task(void *param) {
    auto *job = static_cast<CredsJob *>(param);
    const CheckOutcome out = creds_worker(job->idx);
    delete job;
    lock();
    g_creds_outcome = out;
    g_state = CameraNetState::kDone;
    g_busy = false;
    unlock();
    vTaskDelete(nullptr);
}

bool camera_net_start_creds(std::size_t idx) {
    if (g_mutex == nullptr) g_mutex = xSemaphoreCreateMutex();
    lock();
    if (g_busy || idx >= g_cameras.size()) { unlock(); return false; }
    g_busy = true;
    g_state = CameraNetState::kRunning;
    g_creds_outcome = CheckOutcome::kNotChecked;
    unlock();
    auto *job = new CredsJob{idx};
    xTaskCreatePinnedToCore(creds_task, "cam_creds", 8192, job, 1, nullptr, 0);
    return true;
}

CheckOutcome camera_net_creds_outcome() {
    if (g_mutex == nullptr) return CheckOutcome::kNotChecked;
    lock();
    CheckOutcome out = g_creds_outcome;
    unlock();
    return out;
}
