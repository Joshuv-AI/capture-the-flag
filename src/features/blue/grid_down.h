#pragma once

#include <cstddef>
#include <cstdint>

// Grid-Down suite (M38 hub) software members beyond Outage Sentinel
// (M39, outage.h). Per docs/GRID-DOWN.md: members 2-6 are
// adapter-gated hardware paths; this engine holds the pure software
// logic each one runs on, fed by its adapter when fitted. Nothing
// here pretends an absent adapter produced data.
//   M40 Emergency Radio — NOAA preset table + tuner state (Si4732
//       adapter; the I2C driver is the adapter lane's surface).
//   M41 Radiation Monitor — CPM counting + uSv/h estimate (conversion
//       factor per tube, stated on screen as an estimate).
//   M42 Air Watch — trend alarms, not single-reading panics.
//   M43 Beacon & Check-In — missed-check-in dead-man pattern between
//       paired units (LoRa transport is the adapter's; the schedule
//       logic is here). SOS strobe pattern timing is here too.
//   M44 GPS Jam/Spoof Watch — GPS adapter sibling of Jam Detect.
//   M45 Offline Reference — SD-card section index (content on SD).

// M40: the seven NOAA weather frequencies, MHz x 1000.
constexpr uint32_t kNoaaFreqsKhz[7] = {162400, 162425, 162450, 162475, 162500, 162525, 162550};
uint32_t radio_noaa_preset(std::size_t i);  // 0 when out of range

// M41: pulses counted in a rolling 60 s window -> CPM; uSv/h =
// CPM * factor (factor per tube; CAJOE-class default 0.00332).
void rad_reset();
void rad_pulse(uint32_t now_s);
uint16_t rad_cpm(uint32_t now_s);
float rad_usv_h(uint32_t now_s, float factor_per_cpm);
constexpr float kRadDefaultFactor = 0.00332f;
bool rad_alarm(uint32_t now_s, float threshold_usv_h);

// M42: trend alarm = 3 consecutive readings above threshold AND
// rising across the window (a single spike never alarms).
void air_reset();
bool air_feed_pm(float pm25, uint32_t now_s);   // returns alarm state
bool air_feed_co(float co_ppm, uint32_t now_s);
constexpr float kAirPmThreshold = 35.0f;   // ug/m3
constexpr float kAirCoThreshold = 35.0f;   // ppm

// M43: dead-man check-ins.
void beacon_reset(uint32_t interval_s);
void beacon_checkin(uint32_t now_s);
bool beacon_missed(uint32_t now_s);  // interval elapsed with no check-in
uint32_t beacon_sos_period_ms();     // SOS strobe pattern period

// M44: GPS jam/spoof watch.
enum GpsWatchFlag : uint8_t {
    GPS_OK = 0,
    GPS_LOCK_LOST = 1 << 0,    // lock lost after satellites were strong
    GPS_SAT_COLLAPSE = 1 << 1,
    GPS_TELEPORT = 1 << 2,
    GPS_CLOCK_DISAGREE = 1 << 3,  // GPS clock vs RTC beyond drift bounds
};
uint8_t gps_watch_check(bool have_lock, uint8_t sats_now, uint8_t sats_prev,
                        uint32_t implied_speed_mps, int64_t gps_minus_rtc_s);

// M45: offline reference sections (index only; text lives on SD).
std::size_t offline_ref_count();
const char *offline_ref_title(std::size_t i);

void grid_down_summary(char *buf, std::size_t n);
