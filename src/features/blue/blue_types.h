#pragma once

#include <cstdint>

// Lane 2 (Blue) shared observation types. Pure logic: no LVGL, no
// Arduino — every Blue engine consumes these and is host-testable.
// Observations arrive from Lane 1's scan core / fingerprint tables via
// each engine's observe() API; the fan-out wiring in the scan core is
// Lane 1's surface, the engines are defined against this shape.

enum BlueKind : uint8_t {
    BK_AP = 0,      // Wi-Fi access point (infrastructure)
    BK_BEACON,      // persistent BLE beacon (infrastructure)
    BK_BLE,         // generic BLE device
    BK_CLIENT,      // phone / laptop / station
    BK_TRACKER,     // AirTag-class tracker
    BK_DOOR,        // smart lock / doorbell / door-class device
    BK_UNKNOWN,
};

// Infrastructure for the Outage Sentinel (FT-61 DECIDED, gap #4):
// access points and persistent beacons only — never the user's own or
// trusted devices, never clients.
inline bool blue_is_infrastructure(uint8_t kind) {
    return kind == BK_AP || kind == BK_BEACON;
}

struct BlueObs {
    char id[18];  // BSSID / BLE address, NUL-terminated
    uint8_t kind;
    int8_t rssi;
    uint8_t channel;
};
