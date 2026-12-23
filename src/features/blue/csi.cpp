#include "csi.h"

#include <cstdio>
#include <cstring>

namespace {
char g_room[24] = "";
float g_floor = 0.0f;
float g_span = 1.0f;
bool g_calibrated = false;
float g_cal_sum = 0.0f;
uint32_t g_cal_count = 0;
uint32_t g_cal_start_ms = 0;

// Rolling 1 s window: keep the max-index sample set simple — a small
// ring of (time, index) averaged at read time.
constexpr std::size_t kWinCap = 16;
struct Sample { uint32_t t_ms; uint8_t index; };
Sample g_win[kWinCap];
std::size_t g_win_head = 0;

uint8_t g_band = CSI_STILL;
uint8_t g_pending_band = CSI_STILL;
uint32_t g_pending_since_ms = 0;
uint32_t g_presence_since_ms = 0;
uint8_t g_index = 0;
}  // namespace

uint8_t csi_band_for_index(uint8_t index) {
    if (index < kCsiStillMax) return CSI_STILL;
    if (index <= kCsiWalkingMax) return CSI_WALKING;
    return CSI_ACTIVE;
}

uint8_t csi_index(float variance, float noise_floor, float span) {
    if (span <= 0.0f) return 0;
    float v = (variance - noise_floor) * 100.0f / span;
    if (v < 0.0f) v = 0.0f;
    if (v > 100.0f) v = 100.0f;
    return static_cast<uint8_t>(v);
}

void csi_reset() {
    g_room[0] = '\0';
    g_calibrated = false;
    g_cal_sum = 0;
    g_cal_count = 0;
    g_band = g_pending_band = CSI_STILL;
    g_presence_since_ms = 0;
    g_win_head = 0;
}

void csi_bind_room(const char *room, const char *ap_bssid) {
    (void)ap_bssid;
    if (std::strcmp(g_room, room) != 0) {
        std::snprintf(g_room, sizeof(g_room), "%s", room);
        g_calibrated = false;  // a new room calibrates on first enable
        g_cal_sum = 0;
        g_cal_count = 0;
        g_cal_start_ms = 0;
    }
}

void csi_calibration_feed(float variance, uint32_t now_ms) {
    if (g_calibrated) return;
    if (g_cal_count == 0) g_cal_start_ms = now_ms;
    g_cal_sum += variance;
    ++g_cal_count;
    if (now_ms - g_cal_start_ms >= kCsiCalibrationMs && g_cal_count > 0) {
        g_floor = g_cal_sum / static_cast<float>(g_cal_count);
        // Span: full-scale disturbance defaults to 4x the floor's
        // distance from zero variance energy; bench calibration owed.
        g_span = g_floor > 0.0f ? g_floor * 4.0f : 1.0f;
        g_calibrated = true;
    }
}

bool csi_calibrated() { return g_calibrated; }
float csi_noise_floor() { return g_floor; }

void csi_feed(float variance, uint32_t now_ms) {
    if (!g_calibrated) return;
    const uint8_t idx = csi_index(variance, g_floor, g_span);
    g_win[g_win_head] = Sample{now_ms, idx};
    g_win_head = (g_win_head + 1) % kWinCap;
    uint32_t sum = 0, cnt = 0;
    for (const auto &s : g_win) {
        if (s.t_ms != 0 && now_ms - s.t_ms <= 1000) {
            sum += s.index;
            ++cnt;
        }
    }
    g_index = cnt ? static_cast<uint8_t>(sum / cnt) : idx;
    const uint8_t band = csi_band_for_index(g_index);
    if (band == g_band) {
        g_pending_band = band;
        return;
    }
    if (band != g_pending_band) {
        g_pending_band = band;
        g_pending_since_ms = now_ms;
        return;
    }
    if (now_ms - g_pending_since_ms >= kCsiHysteresisMs) {
        g_band = band;
        if (g_band == CSI_STILL) g_presence_since_ms = 0;
        else if (g_presence_since_ms == 0) g_presence_since_ms = g_pending_since_ms;
    }
}

uint8_t csi_current_band() { return g_band; }
uint8_t csi_current_index() { return g_index; }
uint32_t csi_presence_since_ms() { return g_presence_since_ms; }

const char *csi_band_name(uint8_t band) {
    switch (band) {
        case CSI_WALKING: return "WALKING";
        case CSI_ACTIVE: return "ACTIVE";
        default: return "STILL";
    }
}

void csi_summary(char *buf, std::size_t n) {
    if (!g_calibrated) {
        std::snprintf(buf, n, "Room: %s\nCalibrating (30 s empty\nroom) - no reading yet.",
                      g_room[0] ? g_room : "(unbound)");
        return;
    }
    std::snprintf(buf, n, "Room: %s\nMotion: %s\nDisturbance index: %u",
                  g_room, csi_band_name(g_band), g_index);
}
