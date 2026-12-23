#pragma once

#include <cstdint>

// Smart scan schedules (parity M9) — DEFINED numbers, Lane 1, Dec 23 2026.
//
// BUILDOUT-TEST-PLAN L1-7 was blocked-oracle-gap until dwell/duty
// numbers existed. These are those numbers. Producers read them from
// here; nothing hard-codes its own timing elsewhere.
//
// NORMAL mode (device in hand, screen on):
//   Wi-Fi : full 13-channel sweep every 8 s, 120 ms dwell per channel
//           (sweep ~= 1.56 s on-air, ~20% duty). Matches the shipped
//           scan_core sweep interval.
//   BLE   : 4 s scan window in every 8 s cycle (50% duty), passive,
//           interleaved with Wi-Fi by the producer tasks on core 0 —
//           the shared 2.4 GHz radio time-slices, it never scans both
//           at once.
//   Sub-GHz (CC1101 fitted): continuous carrier listen, stepping the
//           four census bands (315 / 433.92 / 868 / 915 MHz) with a
//           250 ms dwell per step — a full band cycle every 1 s. The
//           CC1101 is a second radio, so this does not contend with
//           the 2.4 GHz schedule.
// SENTRY mode (Lane-6 decision, FUNCTIONAL-TEST-CASES gap #8, from
// design screen 9): wake every 2 minutes, scan 10 s (full Wi-Fi sweep
// + BLE scan), screen off and radio asleep between wakes. WAKE NOW on
// the Sentry screen forces an immediate scan cycle.

enum ScanMode : uint8_t {
    SCAN_MODE_NORMAL = 0,
    SCAN_MODE_SENTRY = 1,
};

struct ScanSchedule {
    uint32_t wifi_sweep_interval_ms;    // time between sweep starts
    uint32_t wifi_dwell_per_channel_ms; // per-channel dwell in a sweep
    uint8_t wifi_channel_count;         // channels in a full sweep
    uint32_t ble_window_ms;             // BLE scan window per cycle
    uint32_t ble_cycle_ms;              // BLE cycle length (window+idle)
    uint32_t subghz_dwell_ms;           // per-band-step dwell (CC1101)
    uint8_t subghz_band_count;          // band steps per cycle
    uint32_t radio_sleep_ms;            // radio-asleep gap (Sentry)
};

inline constexpr ScanSchedule kScanScheduleNormal = {
    8000,  // wifi_sweep_interval_ms
    120,   // wifi_dwell_per_channel_ms
    13,    // wifi_channel_count (2.4 GHz channels 1-13; ch 14 is M624)
    4000,  // ble_window_ms
    8000,  // ble_cycle_ms
    250,   // subghz_dwell_ms
    4,     // subghz_band_count
    0,     // radio_sleep_ms (no sleep in normal mode)
};

inline constexpr ScanSchedule kScanScheduleSentry = {
    10000,  // wifi_sweep_interval_ms: one sweep inside the 10 s wake
    120,    // wifi_dwell_per_channel_ms
    13,     // wifi_channel_count
    10000,  // ble_window_ms: BLE runs the whole 10 s wake
    10000,  // ble_cycle_ms
    250,    // subghz_dwell_ms
    4,      // subghz_band_count
    110000, // radio_sleep_ms: 120 s period - 10 s scan = 110 s asleep
};

// Sentry headline numbers, named so tests and the Sentry screen cite
// the same constants the Lane-6 decision recorded.
inline constexpr uint32_t kSentryWakePeriodMs = 120000;  // every 2 min
inline constexpr uint32_t kSentryScanMs = 10000;         // 10 s scan

inline const ScanSchedule &scan_schedule_for(ScanMode mode) {
    return mode == SCAN_MODE_SENTRY ? kScanScheduleSentry : kScanScheduleNormal;
}
