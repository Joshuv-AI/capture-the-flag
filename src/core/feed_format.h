#pragma once

#include <cstddef>
#include <cstdint>

#include "core/scan_core.h"

// Canonical Live Feed row formatter — Lane 1 (scan core), Dec 23 2026.
//
// Implements the Lane-6 governing row format (FUNCTIONAL-TEST-CASES
// FT-15, gap #5 CLOSED):
//   line 1 = display name (SSID, BLE name, or classified device name)
//   line 2 = last-seen time (12-hour) - radio detail
//            (Wi-Fi: "ch <n> - <security label>"; BLE: "BLE - <signature
//            match | randomized MAC | service summary>"; sub-GHz: band
//            + classification note)
//   badge  = KNOWN / NEW / ALERT
//   right  = RSSI in dBm
// Rows sort newest-first by last-seen (the feed's job); the count label
// counts distinct devices across all radios (also the feed's job).
//
// The formatter is pure logic (no LVGL, no Arduino) so it is host-unit
// tested; src/app/ui.cpp renders rows through it as Lane 5 wires the
// governing format into the feed screen. Until then ui.cpp's interim
// SSID/RSSI line remains the on-screen build state, per FT-15.

// "3:42 PM" from seconds-of-day (0..86399). out must hold 9 bytes.
void feed_format_time12(uint32_t seconds_of_day, char out[9]);

// The badge word for a FeedBadge value: "KNOWN" / "NEW" / "ALERT".
const char *feed_badge_word(uint8_t badge);

// Full row text: "<name>\n<time12> - <detail> - <BADGE>  <rssi> dBm".
// seconds_of_day is the sighting's wall-clock time where the caller has
// one (RTC/GPS/NTP); producers without a clock pass the uptime-derived
// value and the shape stays identical. Returns the would-be length,
// snprintf-style; output is always NUL-terminated when cap > 0.
int feed_format_row(const ScanResult &r, uint32_t seconds_of_day,
                    char *out, std::size_t cap);
