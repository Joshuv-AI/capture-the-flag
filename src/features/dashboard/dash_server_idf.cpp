// ESP-IDF transport for the companion dashboard: TinyUSB NCM network
// gadget + esp_http_server, both delegating to the transport-
// independent router (dash_api.cpp). Compiled only when an env defines
// CTF_DASH_IDF_TRANSPORT (a native-USB board env with the IDF tinyusb
// component linked). NOT compile-verified in the Dec 24, 2026 lane:
// no PlatformIO/IDF toolchain was available on the build VM — the
// router, wire layer, and all dashboard logic are host-tested, and
// this file is the thin glue that remains to be bench-verified on a
// native-USB board (see BUILD-LOG-2026-12-24.md, Lane 3).

#ifdef CTF_DASH_IDF_TRANSPORT

#include <cstring>
#include <string>

#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "tinyusb.h"
#include "tinyusb_net.h"

#include "features/dashboard/dash_api.h"
#include "features/dashboard/dash_server.h"

namespace ctf {
namespace dash {
namespace {

const char *kTag = "ctf-dash";
bool g_started = false;

esp_err_t handle(httpd_req_t *req) {
    HttpRequest r;
    r.method = req->method == HTTP_POST ? "POST" : "GET";
    // req->uri carries path + query string; split it here.
    std::string uri = req->uri;
    std::size_t q = uri.find('?');
    r.path = q == std::string::npos ? uri : uri.substr(0, q);
    if (q != std::string::npos) {
        std::string qs = uri.substr(q + 1);
        std::size_t pos = 0;
        while (pos <= qs.size()) {
            std::size_t amp = qs.find('&', pos);
            std::string pair = qs.substr(
                pos, amp == std::string::npos ? std::string::npos : amp - pos);
            if (!pair.empty()) {
                std::size_t eq = pair.find('=');
                if (eq == std::string::npos)
                    r.query.push_back({pair, ""});
                else
                    r.query.push_back({pair.substr(0, eq), pair.substr(eq + 1)});
            }
            if (amp == std::string::npos) break;
            pos = amp + 1;
        }
    }
    std::size_t hlen = httpd_req_get_hdr_value_len(req, "X-CTF-Hold-Ms");
    if (hlen) {
        std::string v(hlen, '\0');
        if (httpd_req_get_hdr_value_str(req, "X-CTF-Hold-Ms", v.data(),
                                        hlen + 1) == ESP_OK) {
            v.resize(std::strlen(v.c_str()));
            r.headers.push_back({"x-ctf-hold-ms", v});
        }
    }
    if (req->content_len > 0 && req->content_len <= 65536) {
        r.body.resize(req->content_len);
        int got = httpd_req_recv(req, r.body.data(), req->content_len);
        if (got < 0) return ESP_FAIL;
        r.body.resize(got);
    }

    HttpResponse resp = dash_handle_request(r);
    const char *text = resp.status == 200   ? "200 OK"
                       : resp.status == 400 ? "400 Bad Request"
                       : resp.status == 404 ? "404 Not Found"
                                            : "409 Conflict";
    httpd_resp_set_status(req, text);
    httpd_resp_set_type(req, resp.content_type.c_str());
    if (!resp.content_encoding.empty())
        httpd_resp_set_hdr(req, "Content-Encoding",
                           resp.content_encoding.c_str());
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, resp.body.data(), resp.body.size());
}

httpd_uri_t routes[] = {
    {.uri = "/", .method = HTTP_GET, .handler = handle},
    {.uri = "/api/*", .method = HTTP_GET, .handler = handle},
    {.uri = "/api/*", .method = HTTP_POST, .handler = handle},
};

} // namespace

void dash_idf_transport_start() {
    if (g_started) return;
    g_started = true;

    // USB network gadget: NCM class — inbox drivers on Windows, macOS
    // and Linux, no install anywhere (requirement 1).
    tinyusb_config_t tusb_cfg = {};
    tusb_cfg.descriptor.device = nullptr;      // IDF defaults
    tusb_cfg.descriptor.full_speed_config = nullptr;
    tinyusb_driver_install(&tusb_cfg);

    tinyusb_net_config_t net_cfg = {};
    net_cfg.on_recv_callback = nullptr;  // esp_netif glue handles frames
    tinyusb_net_init(TINYUSB_ETHERTYPE_IPV4, &net_cfg);

    esp_netif_config_t netif_cfg = ESP_NETIF_DEFAULT_ETH();
    esp_netif_t *netif = esp_netif_new(&netif_cfg);
    if (!netif) {
        ESP_LOGE(kTag, "esp_netif_new failed");
        return;
    }
    // Static 192.168.7.1/24 on the gadget link: no DHCP server
    // dependency, the dashboard address is the same on every OS.
    esp_netif_ip_info_t ip;
    IP4_ADDR(&ip.ip, 192, 168, 7, 1);
    IP4_ADDR(&ip.gw, 192, 168, 7, 1);
    IP4_ADDR(&ip.netmask, 255, 255, 255, 0);
    esp_netif_dhcps_stop(netif);
    esp_netif_set_ip_info(netif, &ip);
    esp_netif_dhcps_start(netif);  // hand the host a 192.168.7.x lease

    httpd_config_t http_cfg = HTTPD_DEFAULT_CONFIG();
    http_cfg.uri_match_fn = httpd_uri_match_wildcard;
    http_cfg.max_uri_handlers = 4;
    httpd_handle_t server = nullptr;
    if (httpd_start(&server, &http_cfg) != ESP_OK) {
        ESP_LOGE(kTag, "httpd_start failed");
        return;
    }
    for (auto &route : routes) httpd_register_uri_handler(server, &route);
    ESP_LOGI(kTag, "dashboard at http://192.168.7.1/");
}

const char *dash_idf_transport_state() {
    return g_started ? "usb-ncm" : "unavailable:transport-not-started";
}

} // namespace dash
} // namespace ctf

#endif  // CTF_DASH_IDF_TRANSPORT
