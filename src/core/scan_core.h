#pragma once

#include <Arduino.h>

// Which radio produced a ScanResult. Zero is Wi-Fi so a zero-initialised
// ScanResult (the historical shape) is a Wi-Fi result.
enum ScanRadio : uint8_t {
    SCAN_RADIO_WIFI = 0,
    SCAN_RADIO_BLE = 1,
    SCAN_RADIO_SUBGHZ = 2,
};

// Live Feed badge, per the Lane-6 decision closing FUNCTIONAL-TEST-CASES
// gap #5: KNOWN = in the current place's baseline or seen before today,
// NEW = first sighting ever, ALERT = watchlist hit or alert-class
// classification.
enum FeedBadge : uint8_t {
    FEED_BADGE_KNOWN = 0,
    FEED_BADGE_NEW = 1,
    FEED_BADGE_ALERT = 2,
};

// One scan observation, produced by a radio producer task (core 0) and
// consumed by the UI (core 1) through a queue. Fixed-size fields only, so
// items can be copied through queues without ownership juggling.
//
// The first five fields are the original Wi-Fi shape. The Lane 1
// extension (Dec 23, 2026) carries everything the Lane-6 governing feed
// row needs — display name (ssid), last-seen (last_seen_ms, device
// millis at production; the formatter renders wall-clock when the caller
// supplies seconds-of-day), radio detail (detail, e.g. "ch 6 - WPA2",
// "BLE - AirTag", "433.92 MHz - TPMS"), badge, confidence and RSSI —
// so BLE and sub-GHz producers plug into the same feed drain as Wi-Fi.
struct ScanResult {
    char ssid[33];   // display name (SSID, BLE name, classified name)
    char bssid[18];  // identity string (MAC, or sub-GHz id)
    int8_t rssi;
    uint8_t channel;     // Wi-Fi channel; 0 for BLE / sub-GHz
    bool open_network;   // Wi-Fi only
    // --- Lane 1 extension ---
    uint8_t radio;       // ScanRadio
    uint8_t badge;       // FeedBadge
    uint8_t confidence;  // fingerprint confidence 0..100, 0 = unclassified
    uint32_t freq_khz;   // sub-GHz carrier; 0 otherwise
    uint32_t last_seen_ms;  // producer millis() at sighting
    char detail[48];     // radio detail for feed line 2 (see above)
};

// Starts the Wi-Fi scan task pinned to core 0. The Arduino loop (and
// therefore LVGL) runs on core 1 — scanning never blocks the UI.
void scan_core_start();

// Non-blocking pop of the next Wi-Fi scan result. Returns false when empty.
bool scan_core_poll(ScanResult &out);
