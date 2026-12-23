#pragma once

#include <Arduino.h>

// One WiFi scan observation, produced by the scan task (core 0) and consumed
// by the UI (core 1) through a FreeRTOS queue. Fixed-size fields only, so
// items can be copied through the queue without ownership juggling.
struct ScanResult {
    char ssid[33];
    char bssid[18];
    int8_t rssi;
    uint8_t channel;
    bool open_network;
};

// Starts the scan task pinned to core 0. The Arduino loop (and therefore
// LVGL) runs on core 1 — scanning never blocks the UI.
void scan_core_start();

// Non-blocking pop of the next scan result. Returns false when empty.
bool scan_core_poll(ScanResult &out);
