// Observe flows — see observe.h for provenance and scope.

#include "features/blue/observe.h"

#include <cstdio>
#include <cstring>

#include "core/feed_format.h"
#include "features/scan/ble_scan.h"

namespace {

// Bounded distinct-id sets (DRAM-tight build): 24 ids per set.
constexpr std::size_t kMaxIds = 24;

// DRAM budget (integration link fix, Dec 24 2026): these sets and the
// hidden-id list below are only added to, membership-tested, and
// counted -- the id strings are never read back -- so each entry stores
// a 64-bit FNV-1a hash of the id instead of the 18-char string.
uint64_t id_hash(const char *id) {
    uint64_t h = 1469598103934665603ULL;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(id);
         *p != 0; ++p) {
        h ^= *p;
        h *= 1099511628211ULL;
    }
    return h;
}
struct IdSet {
    uint64_t ids[kMaxIds];
    std::size_t count = 0;
    void add(const char *id) {
        if (id == nullptr || id[0] == '\0') return;
        const uint64_t h = id_hash(id);
        for (std::size_t i = 0; i < count; ++i)
            if (ids[i] == h) return;
        if (count < kMaxIds) {
            ids[count] = h;
            ++count;
        }
    }
};

IdSet g_aps, g_stations;
uint32_t g_frames[OBS_FRAME_COUNT] = {};
uint32_t g_packets = 0;
uint32_t g_hidden = 0;
uint32_t g_ch_frames[15] = {};  // channels 1..14 (M624: ch14 counted)
uint32_t g_buckets[16] = {};    // M290 visualizer buckets
uint32_t g_bucket_idx = 0;
uint32_t g_tpms = 0, g_temp = 0;

// Hidden-SSID reveal (M493): a BSSID first seen beaconing an empty
// SSID and later named by a probe response is "revealed".
uint64_t g_hidden_ids[kMaxIds];
std::size_t g_hidden_count = 0;
bool id_in(const uint64_t *set, std::size_t n, const char *id) {
    const uint64_t h = id_hash(id);
    for (std::size_t i = 0; i < n; ++i)
        if (set[i] == h) return true;
    return false;
}

// M134 analyzer: advert arrivals in a sliding 10 s window.
uint32_t g_ble_arrivals[32] = {};
std::size_t g_ble_arr_head = 0;

// M193 own-link AP.
ScanResult g_ap{};
char g_ap_sec[16] = "";
char g_ap_ip[16] = "";
char g_ap_gw[16] = "";
bool g_ap_set = false;

}  // namespace

void observe_reset() {
    g_aps = IdSet{};
    g_stations = IdSet{};
    std::memset(g_frames, 0, sizeof(g_frames));
    g_packets = 0;
    g_hidden = 0;
    std::memset(g_ch_frames, 0, sizeof(g_ch_frames));
    std::memset(g_buckets, 0, sizeof(g_buckets));
    g_bucket_idx = 0;
    g_tpms = 0;
    g_temp = 0;
    g_hidden_count = 0;
    std::memset(g_ble_arrivals, 0, sizeof(g_ble_arrivals));
    g_ble_arr_head = 0;
    g_ap_set = false;
}

void observe_wifi_frame(uint8_t frame_class, const char *bssid,
                        const char *ssid, uint8_t channel, int8_t rssi) {
    (void)rssi;
    if (frame_class < OBS_FRAME_COUNT) ++g_frames[frame_class];
    ++g_packets;
    if (channel >= 1 && channel <= 14) ++g_ch_frames[channel];
    ++g_buckets[g_bucket_idx % 16];
    if (frame_class == OBS_BEACON && bssid != nullptr) {
        const bool was_hidden = !id_in(g_aps.ids, g_aps.count, bssid) &&
                                (ssid == nullptr || ssid[0] == '\0');
        g_aps.add(bssid);
        if (was_hidden && g_hidden_count < kMaxIds) {
            g_hidden_ids[g_hidden_count] = id_hash(bssid);
            ++g_hidden_count;
        }
    }
    if (frame_class == OBS_PROBE_RESP && bssid != nullptr &&
        ssid != nullptr && ssid[0] != '\0' &&
        id_in(g_hidden_ids, g_hidden_count, bssid)) {
        ++g_hidden;  // M493: this hidden SSID is now revealed
    }
}

void observe_station(const char *mac) { g_stations.add(mac); }

void observe_subghz_tpms() { ++g_tpms; }
void observe_temp_sample() { ++g_temp; }

void observe_stats(ObserveStats &out) {
    out.aps = static_cast<uint32_t>(g_aps.count);
    out.stations = static_cast<uint32_t>(g_stations.count);
    out.probes = g_frames[OBS_PROBE_REQ];
    out.beacons = g_frames[OBS_BEACON];
    out.deauths = g_frames[OBS_DEAUTH];
    out.packets = g_packets;
    out.hidden = g_hidden;
    out.busiest_ch = 0;
    out.busiest_n = 0;
    for (uint8_t ch = 1; ch <= 14; ++ch)
        if (g_ch_frames[ch] > out.busiest_n) {
            out.busiest_n = g_ch_frames[ch];
            out.busiest_ch = ch;
        }
    out.tpms = g_tpms;
    out.temp_logs = g_temp;
}

void observe_summary(char *buf, std::size_t n) {
    ObserveStats s;
    observe_stats(s);
    std::snprintf(buf, n,
                  "Observe\nAPs: %u  Stations: %u\n"
                  "Beacons: %u  Probes: %u\nDeauths: %u  Packets: %u\n"
                  "Busiest channel: %u (%u)\nHidden SSIDs revealed: %u\n"
                  "TPMS: %u  Temp logs: %u\n"
                  "5 GHz/Zigbee/SDR: adapter\nnot fitted on this board",
                  static_cast<unsigned>(s.aps),
                  static_cast<unsigned>(s.stations),
                  static_cast<unsigned>(s.beacons),
                  static_cast<unsigned>(s.probes),
                  static_cast<unsigned>(s.deauths),
                  static_cast<unsigned>(s.packets),
                  static_cast<unsigned>(s.busiest_ch),
                  static_cast<unsigned>(s.busiest_n),
                  static_cast<unsigned>(s.hidden),
                  static_cast<unsigned>(s.tpms),
                  static_cast<unsigned>(s.temp_logs));
}

void observe_visualizer(char *buf, std::size_t n) {
    // One sparkline char per bucket, scaled to the fullest bucket.
    uint32_t peak = 1;
    for (uint32_t b : g_buckets)
        if (b > peak) peak = b;
    static const char kBars[] = " .:-=+*#@";
    char line[17];
    for (int i = 0; i < 16; ++i) {
        const uint32_t v = g_buckets[(g_bucket_idx + i) % 16];
        line[i] = kBars[v * 7 / peak];
    }
    line[16] = '\0';
    std::snprintf(buf, n, "Packets |%s|", line);
}

void observe_ble_arrival(uint32_t now_ms) {
    g_ble_arrivals[g_ble_arr_head++ % 32] = now_ms;
}

uint32_t ble_advert_rate_per_min(uint32_t now_ms) {
    uint32_t in_window = 0;
    for (uint32_t t : g_ble_arrivals)
        if (t != 0 && now_ms - t < 10000) ++in_window;
    return in_window * 6;  // 10 s window scaled to a minute
}

void ble_observe_summary(char *buf, std::size_t n,
                         const BleObserveStats &s, uint32_t now_ms) {
    std::snprintf(buf, n,
                  "BLE Observe\nAdverts: %u  Devices: %u\n"
                  "Classified: %u (bledetect)\n"
                  "iBeacon: %u seen\nLast: major %u minor %u\n"
                  "Analyzer: %u adv/min",
                  static_cast<unsigned>(s.adverts_seen),
                  static_cast<unsigned>(s.distinct_devices),
                  static_cast<unsigned>(s.classified),
                  static_cast<unsigned>(s.ibeacon_seen),
                  static_cast<unsigned>(s.last_ibeacon_major),
                  static_cast<unsigned>(s.last_ibeacon_minor),
                  static_cast<unsigned>(ble_advert_rate_per_min(now_ms)));
}

void apinfo_set(const ScanResult &ap, const char *security,
                const char *ip, const char *gateway) {
    g_ap = ap;
    std::snprintf(g_ap_sec, sizeof(g_ap_sec), "%s", security ? security : "");
    std::snprintf(g_ap_ip, sizeof(g_ap_ip), "%s", ip ? ip : "");
    std::snprintf(g_ap_gw, sizeof(g_ap_gw), "%s", gateway ? gateway : "");
    g_ap_set = true;
}

bool apinfo_present() { return g_ap_set; }

void apinfo_summary(char *buf, std::size_t n) {
    if (!g_ap_set) {
        std::snprintf(buf, n,
                      "AP Info\nNot joined to an AP.\nJoin one and this view\n"
                      "shows the link you own.");
        return;
    }
    std::snprintf(buf, n,
                  "AP Info (own link)\nSSID: %s\nBSSID: %s\n"
                  "Channel: %u  RSSI: %d dBm\nSecurity: %s\n"
                  "IP: %s\nGateway: %s",
                  g_ap.ssid, g_ap.bssid,
                  static_cast<unsigned>(g_ap.channel),
                  static_cast<int>(g_ap.rssi), g_ap_sec, g_ap_ip, g_ap_gw);
}

bool tdongle_idle(uint32_t ms_since_last_detection) {
    return ms_since_last_detection >= kIdleAfterMs;
}

void tdongle_state_line(char *buf, std::size_t n, uint32_t detections,
                        uint32_t ms_since_last_detection) {
    if (tdongle_idle(ms_since_last_detection))
        std::snprintf(buf, n, "T-Dongle: IDLE - scanning, %u seen",
                      static_cast<unsigned>(detections));
    else
        std::snprintf(buf, n, "T-Dongle: DETECT - %u seen",
                      static_cast<unsigned>(detections));
}

int tdongle_feed_row(char *buf, std::size_t n, uint32_t detections,
                     uint32_t ms_since_last_detection,
                     uint32_t seconds_of_day) {
    char t[9];
    feed_format_time12(seconds_of_day % 86400, t);
    const bool idle = tdongle_idle(ms_since_last_detection);
    return std::snprintf(buf, n, "T-Dongle S3\n%s - %s - %s", t,
                         idle ? "IDLE - scanning" : "DETECT",
                         idle ? "KNOWN" : "ALERT");
}

int gps_tag_format(char *buf, std::size_t n, bool has_fix,
                   int32_t lat_e7, int32_t lon_e7) {
    if (!has_fix) return std::snprintf(buf, n, " gps=no-fix");
    const auto deg = [](int32_t e7, char *o, std::size_t cap) {
        const bool neg = e7 < 0;
        const uint32_t a = neg ? static_cast<uint32_t>(-e7)
                               : static_cast<uint32_t>(e7);
        std::snprintf(o, cap, "%s%u.%07u", neg ? "-" : "", a / 10000000u,
                      a % 10000000u);
    };
    char la[20], lo[20];
    deg(lat_e7, la, sizeof(la));
    deg(lon_e7, lo, sizeof(lo));
    return std::snprintf(buf, n, " gps=%s,%s", la, lo);
}
