#include "grid_down.h"

#include <cstdio>

uint32_t radio_noaa_preset(std::size_t i) { return i < 7 ? kNoaaFreqsKhz[i] : 0; }

// --- Radiation ---
namespace {
uint32_t g_pulses[60];
uint8_t g_pulse_slot = 0;
uint32_t g_pulse_epoch = 0;
bool g_pulse_init = false;

float g_pm_hist[3] = {};
uint8_t g_pm_count = 0;
float g_co_hist[3] = {};
uint8_t g_co_count = 0;

uint32_t g_beacon_interval = 0;
uint32_t g_beacon_last = 0;
bool g_beacon_armed = false;

bool trend_alarm(float hist[3], uint8_t &count, float value, float threshold) {
    if (count < 3) hist[count++] = value;
    else {
        hist[0] = hist[1];
        hist[1] = hist[2];
        hist[2] = value;
    }
    if (count < 3) return false;
    return hist[0] > threshold && hist[1] > threshold && hist[2] > threshold &&
           hist[2] >= hist[1] && hist[1] >= hist[0];
}
}  // namespace

void rad_reset() {
    for (auto &p : g_pulses) p = 0;
    g_pulse_init = false;
}

void rad_pulse(uint32_t now_s) {
    if (!g_pulse_init) {
        g_pulse_epoch = now_s;
        g_pulse_init = true;
    }
    const uint32_t elapsed = now_s - g_pulse_epoch;
    const uint8_t slot = static_cast<uint8_t>(elapsed % 60);
    if (slot != g_pulse_slot) {
        // Zero the slots we rotated past (bounded work per pulse).
        uint8_t s = g_pulse_slot;
        while (s != slot) {
            s = static_cast<uint8_t>((s + 1) % 60);
            g_pulses[s] = 0;
        }
        g_pulse_slot = slot;
    }
    ++g_pulses[g_pulse_slot];
}

uint16_t rad_cpm(uint32_t now_s) {
    (void)now_s;
    uint32_t total = 0;
    for (auto p : g_pulses) total += p;
    return static_cast<uint16_t>(total);
}

float rad_usv_h(uint32_t now_s, float factor_per_cpm) {
    return rad_cpm(now_s) * factor_per_cpm;
}

bool rad_alarm(uint32_t now_s, float threshold_usv_h) {
    return rad_usv_h(now_s, kRadDefaultFactor) > threshold_usv_h;
}

// --- Air Watch ---
void air_reset() { g_pm_count = g_co_count = 0; }
bool air_feed_pm(float pm25, uint32_t now_s) {
    (void)now_s;
    return trend_alarm(g_pm_hist, g_pm_count, pm25, kAirPmThreshold);
}
bool air_feed_co(float co_ppm, uint32_t now_s) {
    (void)now_s;
    return trend_alarm(g_co_hist, g_co_count, co_ppm, kAirCoThreshold);
}

// --- Beacon & Check-In ---
void beacon_reset(uint32_t interval_s) {
    g_beacon_interval = interval_s;
    g_beacon_armed = false;
}
void beacon_checkin(uint32_t now_s) {
    g_beacon_last = now_s;
    g_beacon_armed = true;
}
bool beacon_missed(uint32_t now_s) {
    return g_beacon_armed && (now_s - g_beacon_last) > g_beacon_interval;
}
uint32_t beacon_sos_period_ms() { return 3000; }  // ... --- ... pattern cycle

// --- GPS Jam/Spoof Watch ---
uint8_t gps_watch_check(bool have_lock, uint8_t sats_now, uint8_t sats_prev,
                        uint32_t implied_speed_mps, int64_t gps_minus_rtc_s) {
    uint8_t flags = GPS_OK;
    if (!have_lock && sats_prev >= 8) flags |= GPS_LOCK_LOST;
    if (sats_prev >= 8 && sats_now <= 2) flags |= GPS_SAT_COLLAPSE;
    if (implied_speed_mps > 300) flags |= GPS_TELEPORT;
    const int64_t d = gps_minus_rtc_s < 0 ? -gps_minus_rtc_s : gps_minus_rtc_s;
    if (d > 2) flags |= GPS_CLOCK_DISAGREE;
    return flags;
}

// --- Offline Reference ---
namespace {
const char *const kRefTitles[] = {
    "First aid", "Water purification and storage", "Shelter",
    "Radio procedure", "Emergency checklists",
};
}
std::size_t offline_ref_count() { return sizeof(kRefTitles) / sizeof(kRefTitles[0]); }
const char *offline_ref_title(std::size_t i) {
    return i < offline_ref_count() ? kRefTitles[i] : "";
}

void grid_down_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n, "Grid-Down suite\nOutage Sentinel: see hub row\nRadio / Radiation / Air /\nBeacon / GPS Watch:\nadapter-gated, logic ready\nOffline Reference: %u sections",
                  static_cast<unsigned>(offline_ref_count()));
}
