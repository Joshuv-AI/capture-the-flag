#include "spectrum.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr std::size_t kUniqCap = 64;

// DRAM budget (integration link fix, Dec 24 2026): a Uniq entry is used
// only for identity matching + last-seen recency (the id string is never
// read back), so it stores a 64-bit FNV-1a hash of the id instead of the
// 18-char string: 24 B -> 16 B per entry, 64 entries x 2 sets.
struct Uniq {
    uint64_t id_hash;
    uint32_t last_seen_s;
};
uint64_t uniq_hash(const char *id) {
    uint64_t h = 1469598103934665603ULL;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(id);
         *p != 0; ++p) {
        h ^= *p;
        h *= 1099511628211ULL;
    }
    return h;
}
Uniq g_wifi[kUniqCap];
std::size_t g_wifi_count = 0;
Uniq g_ble[kUniqCap];
std::size_t g_ble_count = 0;

int16_t g_chan_rssi[14];
bool g_chan_own[14];
uint32_t g_last_sweep_s = 0;
uint32_t g_last_redraw_s = 0;
bool g_sweep_pending = false;

void uniq_touch(Uniq *set, std::size_t &count, const char *id, uint32_t now_s) {
    const uint64_t h = uniq_hash(id);
    std::size_t oldest = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (set[i].id_hash == h) {
            set[i].last_seen_s = now_s;
            return;
        }
        if (set[i].last_seen_s < set[oldest].last_seen_s) oldest = i;
    }
    const std::size_t slot = count < kUniqCap ? count++ : oldest;
    set[slot].id_hash = h;
    set[slot].last_seen_s = now_s;
}

uint16_t uniq_recent(const Uniq *set, std::size_t count, uint32_t now_s) {
    uint16_t n = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (now_s - set[i].last_seen_s <= kSpectrumCountWindowS) ++n;
    }
    return n;
}

}  // namespace

uint8_t spectrum_band(int8_t rssi) {
    if (rssi >= -50) return SPEC_BRIGHT;
    if (rssi >= -70) return SPEC_MID;
    if (rssi >= -85) return SPEC_DIM;
    return SPEC_FLOOR;
}

void spectrum_reset() {
    g_wifi_count = g_ble_count = 0;
    for (int i = 0; i < 14; ++i) {
        g_chan_rssi[i] = -128;
        g_chan_own[i] = false;
    }
    g_sweep_pending = false;
}

void spectrum_observe_wifi(const char *bssid, uint8_t channel, int8_t rssi,
                             uint32_t now_s, bool own_network) {
    uniq_touch(g_wifi, g_wifi_count, bssid, now_s);
    if (channel >= 1 && channel <= 13) {
        if (rssi > g_chan_rssi[channel]) g_chan_rssi[channel] = rssi;
        if (own_network) g_chan_own[channel] = true;
    }
}

void spectrum_observe_ble(const char *addr, uint32_t now_s) {
    uniq_touch(g_ble, g_ble_count, addr, now_s);
}

int16_t spectrum_channel_rssi(uint8_t channel) {
    return (channel >= 1 && channel <= 13) ? g_chan_rssi[channel] : -128;
}

bool spectrum_channel_is_own(uint8_t channel) {
    return channel >= 1 && channel <= 13 && g_chan_own[channel];
}

uint16_t spectrum_network_count(uint32_t now_s) { return uniq_recent(g_wifi, g_wifi_count, now_s); }
uint16_t spectrum_ble_count(uint32_t now_s) { return uniq_recent(g_ble, g_ble_count, now_s); }

void spectrum_sweep_completed(uint32_t now_s) {
    (void)now_s;
    g_sweep_pending = true;
}

bool spectrum_redraw_due(uint32_t now_s) {
    if (!g_sweep_pending) return false;
    if (now_s - g_last_redraw_s < kSpectrumRedrawMinS && g_last_redraw_s != 0) return false;
    g_sweep_pending = false;
    g_last_redraw_s = now_s;
    g_last_sweep_s = now_s;
    return true;
}

void spectrum_summary(char *buf, std::size_t n, uint32_t now_s) {
    int w = std::snprintf(buf, n, "%u networks - %u BLE devices\n(last %us)\n",
                          spectrum_network_count(now_s), spectrum_ble_count(now_s),
                          kSpectrumCountWindowS);
    for (uint8_t ch = 1; ch <= 13 && w > 0 && static_cast<std::size_t>(w) < n; ++ch) {
        const int16_t r = spectrum_channel_rssi(ch);
        if (r == -128) continue;
        w += std::snprintf(buf + w, n - w, "CH %u: %d dBm%s\n", ch, r,
                           spectrum_channel_is_own(ch) ? " - YOUR WI-FI" : "");
    }
}
