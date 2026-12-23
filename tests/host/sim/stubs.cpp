// Deterministic host stubs for the two producer modules ui.cpp consumes:
// scan_core (WiFi results queue) and fpv_watch (RX5808 sweep snapshots).
// The real modules are task+hardware code (FreeRTOS queues, SPI, ADC) and
// cannot run on the host; their *interfaces* are what the UI is tested
// against here. Data is scripted, including edge cases the UI must
// survive formatting: empty SSID, 32-char SSID, extreme RSSI/channel.

#include "stubs.h"

#include <algorithm>
#include <cstring>

#include "core/scan_core.h"
#include "features/fpv_watch.h"

// ---------------------------------------------------------------- scan core
namespace {

struct FakeAp {
    const char *ssid;
    int8_t rssi;
    uint8_t channel;
    bool open;
};

// Mirrors the spread a real sweep returns, plus formatting edge cases.
const FakeAp kAps[] = {
    {"HomeNet-5G", -55, 6, false},
    {"", -70, 1, true},  // hidden network: empty SSID
    {"xfinitywifi", -88, 11, true},
    {"CoffeeShop_Guest", -81, 3, true},
    {"0123456789ABCDEFGHIJ0123456789AB", -42, 9, false},  // 32-char SSID (max)
    {"WeakSignalFarAway", -120, 13, false},
    {"EdgeChannelZero", -60, 0, false},
    {"EdgeChannelMax", -60, 255, false},
    {"NETGEAR-Neighbors", -77, 4, false},
    {"PrinterSetupLAN", -66, 2, true},
};
constexpr unsigned kApCount = sizeof(kAps) / sizeof(kAps[0]);

long g_available = 16;  // pre-filled, as the real queue would be by first use
long g_budget = -1;     // -1 = unlimited
long g_emitted = 0;
long g_sim_ms = 0;
long g_last_refill = 0;
bool g_flood = false;
unsigned g_idx = 0;

} // namespace

void sim_time_advance(unsigned ms) {
    g_sim_ms += static_cast<long>(ms);
    const long interval = g_flood ? 250 : 8000;
    if (g_sim_ms - g_last_refill >= interval) {
        g_last_refill = g_sim_ms;
        g_available = std::min(32L, g_available + 16);  // queue depth 32, as real
    }
}

void sim_feed_set_budget(long total) { g_budget = total; }
void sim_feed_set_flood(bool on) { g_flood = on; }
long sim_feed_emitted() { return g_emitted; }

bool scan_core_poll(ScanResult &out) {
    if (g_available <= 0) return false;
    if (g_budget == 0) return false;
    const FakeAp &ap = kAps[g_idx++ % kApCount];
    std::memset(&out, 0, sizeof(out));
    std::strncpy(out.ssid, ap.ssid, sizeof(out.ssid) - 1);
    std::snprintf(out.bssid, sizeof(out.bssid), "AA:BB:CC:DD:EE:%02X",
                  static_cast<unsigned>(g_idx & 0xFF));
    out.rssi = ap.rssi;
    out.channel = ap.channel;
    out.open_network = ap.open;
    --g_available;
    ++g_emitted;
    if (g_budget > 0) --g_budget;
    return true;
}

// ---------------------------------------------------------------- fpv watch
const FpvChannel kFpvChannels[] = {
    {5658, 'R', 1}, {5695, 'R', 2}, {5732, 'R', 3}, {5769, 'R', 4},
    {5806, 'R', 5}, {5843, 'R', 6}, {5880, 'R', 7}, {5917, 'R', 8},
};
const std::size_t kFpvChannelCount = sizeof(kFpvChannels) / sizeof(kFpvChannels[0]);

namespace {
int g_fpv_mode = 0;
int g_start_calls = 0;
int g_stop_calls = 0;
unsigned g_snap_calls = 0;
} // namespace

void sim_fpv_set_mode(int mode) {
    g_fpv_mode = mode;
    g_snap_calls = 0;
}
int sim_fpv_start_calls() { return g_start_calls; }
int sim_fpv_stop_calls() { return g_stop_calls; }

void fpv_watch_start() { ++g_start_calls; }
void fpv_watch_stop() { ++g_stop_calls; }
bool fpv_watch_sweep_done() { return g_fpv_mode != 0; }

std::size_t fpv_watch_snapshot(FpvLock *out, std::size_t max_out) {
    ++g_snap_calls;
    if (g_fpv_mode == 0 || g_fpv_mode == 1 || max_out == 0) return 0;
    if (g_fpv_mode == 2) {
        const FpvLock locks[] = {
            {{5769, 'R', 4}, 82, 12, true},
            {{5658, 'R', 1}, 55, 0, true},
            {{5917, 'R', 8}, 41, -9, true},
        };
        const std::size_t n = std::min<std::size_t>(3, max_out);
        std::memcpy(out, locks, n * sizeof(FpvLock));
        return n;
    }
    // Mode 3: mutate per call — count and values rotate through extremes
    // (0 locks, full 8, rssi 0 and 100, trend at int8 edges) so the UI's
    // change-signature and rebuild path get exercised hard.
    const unsigned phase = g_snap_calls % 5;
    if (phase == 0) return 0;
    std::size_t n = (phase == 4) ? std::min<std::size_t>(8, max_out) : phase;
    for (std::size_t i = 0; i < n; ++i) {
        out[i].channel = kFpvChannels[i % kFpvChannelCount];
        out[i].rssi_pct = static_cast<uint8_t>((g_snap_calls * 37 + i * 61) % 101);
        out[i].trend = static_cast<int8_t>((static_cast<int>(g_snap_calls * 13 + i * 29) % 255) - 127);
        out[i].confirmed = true;
    }
    if (phase == 4 && n > 0) {
        out[0].rssi_pct = 100;
        out[0].trend = 127;
    }
    return n;
}

// ---------------------------------------------------------------- camera census
#include "features/red/camera_net.h"

namespace {
int g_cam_mode = 1;
int g_cam_census_starts = 0;
int g_cam_posture_starts = 0;
int g_cam_creds_starts = 0;
CameraNetState g_cam_state = CameraNetState::kIdle;
std::vector<CensusCamera> g_cam_cameras;
PostureInput g_cam_posture;
OnvifDeviceInfo g_cam_info;
CheckOutcome g_cam_creds = CheckOutcome::kNotChecked;

CensusCamera fake_cam(const char *name, const char *ip, const char *uuid) {
    CensusCamera c;
    c.device.xaddr = std::string("http://") + ip + "/onvif/device_service";
    c.device.name = name;
    c.device.hardware = "IPC-9";
    c.device.endpoint_uuid = uuid;
    c.ips.push_back(ip);
    c.announcements = 2;
    return c;
}
} // namespace

void sim_camera_set_mode(int mode) { g_cam_mode = mode; }
int sim_camera_census_starts() { return g_cam_census_starts; }
int sim_camera_posture_starts() { return g_cam_posture_starts; }
int sim_camera_creds_starts() { return g_cam_creds_starts; }

void camera_net_start_census() {
    ++g_cam_census_starts;
    g_cam_cameras.clear();
    if (g_cam_mode == 1) {
        g_cam_cameras.push_back(fake_cam("Porch Cam", "192.168.1.64", "urn:uuid:cam-1"));
        g_cam_cameras.push_back(fake_cam("Door Cam", "192.168.1.70", "urn:uuid:cam-2"));
    }
    g_cam_state = CameraNetState::kDone;
}

CameraNetState camera_net_state() { return g_cam_state; }

std::vector<CensusCamera> camera_net_cameras() { return g_cam_cameras; }

bool camera_net_start_posture(std::size_t idx) {
    if (idx >= g_cam_cameras.size()) return false;
    ++g_cam_posture_starts;
    g_cam_posture = PostureInput{};
    auto set = [&](PostureCheck c, CheckOutcome o) {
        g_cam_posture.outcome[static_cast<std::size_t>(c)] = o;
    };
    set(PostureCheck::kUnauthRtsp, CheckOutcome::kFail);       // Critical
    set(PostureCheck::kOnvifAnon, CheckOutcome::kPass);
    set(PostureCheck::kUpnpExposure, CheckOutcome::kPass);
    set(PostureCheck::kUnauthDeviceInfo, CheckOutcome::kPass);
    set(PostureCheck::kClockSkew, CheckOutcome::kPass);
    // kDefaultCreds / kStaleFirmware / kCloudRelay stay NOT CHECKED.
    g_cam_info = OnvifDeviceInfo{};
    g_cam_state = CameraNetState::kDone;
    return true;
}

PostureInput camera_net_posture_input() { return g_cam_posture; }
OnvifDeviceInfo camera_net_posture_info() { return g_cam_info; }

bool camera_net_start_creds(std::size_t idx) {
    if (idx >= g_cam_cameras.size()) return false;
    ++g_cam_creds_starts;
    g_cam_creds = CheckOutcome::kPass;  // scripted: all defaults refused
    g_cam_state = CameraNetState::kDone;
    return true;
}

CheckOutcome camera_net_creds_outcome() { return g_cam_creds; }
