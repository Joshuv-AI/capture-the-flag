#include "locate.h"

#include <cstdio>
#include <cstring>

namespace {
char g_target[18] = "";
uint8_t g_ecosystem = ECO_GENERIC_BLE;
int8_t g_last_rssi = 0;
uint32_t g_last_seen_s = 0;
bool g_have_sighting = false;
}  // namespace

uint32_t locate_beep_interval_ms(int8_t rssi) {
    if (rssi >= -50) return 125;   // 8 /s
    if (rssi >= -55) return 167;   // 6 /s
    if (rssi >= -60) return 250;   // 4 /s
    if (rssi >= -65) return 333;   // 3 /s
    if (rssi >= -70) return 500;   // 2 /s
    if (rssi >= -75) return 667;   // 1.5 /s
    if (rssi >= -80) return 1000;  // 1 /s
    if (rssi >= -85) return 1500;  // 1 per 1.5 s
    if (rssi >= -90) return 2000;  // 1 per 2 s
    return 3000;                   // floor: 1 per 3 s
}

bool locate_ring_eligible(uint8_t ecosystem) {
    return ecosystem == ECO_APPLE_FINDMY || ecosystem == ECO_TILE;
}

void locate_reset() {
    g_target[0] = '\0';
    g_have_sighting = false;
    g_last_rssi = 0;
    g_last_seen_s = 0;
}

void locate_set_target(const char *id, uint8_t ecosystem) {
    std::snprintf(g_target, sizeof(g_target), "%s", id);
    g_ecosystem = ecosystem;
    g_have_sighting = false;
}

void locate_sighting(int8_t rssi, uint32_t now_s) {
    g_last_rssi = rssi;
    g_last_seen_s = now_s;
    g_have_sighting = true;
}

bool locate_signal_lost(uint32_t now_s) {
    return !g_have_sighting || (now_s - g_last_seen_s) > kLocateSilenceS;
}

int8_t locate_last_rssi() { return g_last_rssi; }
uint32_t locate_last_seen_s() { return g_last_seen_s; }
bool locate_ring_eligible_for_target() { return locate_ring_eligible(g_ecosystem); }

void locate_summary(char *buf, std::size_t n, uint32_t now_s) {
    if (g_target[0] == '\0') {
        std::snprintf(buf, n, "No target selected.\nPick a device from the\nLive Feed or Watchlist.");
        return;
    }
    if (locate_signal_lost(now_s)) {
        std::snprintf(buf, n, "Target: %s\nSignal lost - last seen\n%us, last RSSI %d dBm",
                      g_target, static_cast<unsigned>(g_last_seen_s),
                      static_cast<int>(g_last_rssi));
        return;
    }
    std::snprintf(buf, n, "Target: %s\nRSSI: %d dBm\nBeep every %u ms\n%s",
                  g_target, static_cast<int>(g_last_rssi),
                  static_cast<unsigned>(locate_beep_interval_ms(g_last_rssi)),
                  locate_ring_eligible_for_target() ? "RING IT available" : "");
}
