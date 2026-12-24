#pragma once

#include <cstddef>
#include <cstdint>

#include "core/scan_core.h"  // ScanResult

// Observe flows — Lane 2 residual build (Dec 23, 2026).
//
// M118 Scan APs is the anchor tile of the Observe flow; its
// flow-steps render as rows on the Observe screen: M119 Scan
// Stations, M121 Probe Request Sniff, M122 Beacon Sniff, M123 Deauth
// Sniff, M124 Packet Count, M208 Channel Analyzer, M290 Packet
// Visualizer, M493 Hidden SSID Revealer, M74 ESP32-C5 5 GHz +
// Thread/Zigbee, M527 Zigbee Mesh Topology, M530 SDR RX I/Q Burst
// Capture, M576 Passive TPMS, M623 Temperature logging (DS18B20),
// M624 Channel-14 WiFi. Adapter-gated steps (M74/M527/M530/M624 and
// the CC1101-fed M576) report their gate honestly on screen — never
// faked data. M576/M623 counts arrive from Lane 1's sub-GHz producer
// family when the adapter is present.
//
// M135 BLE Observe (Bluetooth Sniffer) is the anchor tile of the BLE
// Observe flow: M134 Bluetooth Analyzer, M139 iBeacon Sniff and
// Info, M298 BLE device detect scan (bledetect). Its live counters
// come from Lane 1's ble_observe_stats() (features/scan/ble_scan.h).
//
// M193 AP Info is the own-link detail view (the AP joined via the
// platform's connect flow), reached as the Observe screen's child.
// M557 T-Dongle S3 idle/detect screen is a display variant of the
// Live Feed: the idle/detect state logic lives here (pure, tested);
// its row renders on the Observe screen. Rendering the variant on
// the feed screen itself is UI-core surface (ui.cpp is closed to
// this lane) — that half stays honestly labeled in the lane report.
//
// Provenance (docs/PROVENANCE.md, same commit): M118/M135/M137-class
// winners are ESP32Marauder (MIT, MERGE); upstream sources are not
// vendored in this repo, so behavior is reimplemented against this
// tree's scan producers (Lane 1), following the Lane 4 precedent.
// Pure logic: no LVGL, no Arduino. Real-radio halves bench-owed.

// Wi-Fi frame-class counters for the Observe flow. The device
// fan-out (promiscuous-mode tallies from Lane 1's scan core) feeds
// observe_wifi_frame(); the host sim feeds the same API.
enum ObserveFrame : uint8_t {
    OBS_BEACON = 0,
    OBS_PROBE_REQ,
    OBS_PROBE_RESP,
    OBS_DEAUTH,
    OBS_DATA,
    OBS_FRAME_COUNT,
};

void observe_reset();
void observe_wifi_frame(uint8_t frame_class, const char *bssid,
                        const char *ssid, uint8_t channel, int8_t rssi);
void observe_station(const char *mac);  // M119: one station sighting

struct ObserveStats {
    uint32_t aps;          // distinct BSSIDs beaconing (M118)
    uint32_t stations;     // distinct station MACs (M119)
    uint32_t probes;       // M121 probe requests
    uint32_t beacons;      // M122 beacon frames
    uint32_t deauths;      // M123 deauth frames
    uint32_t packets;      // M124 all frames counted
    uint32_t hidden;       // M493 hidden SSIDs revealed by probe-resp
    uint8_t busiest_ch;    // M208 channel analyzer winner
    uint32_t busiest_n;    // frames on the busiest channel
    uint32_t tpms;         // M576 sub-GHz TPMS decodes (adapter-fed)
    uint32_t temp_logs;    // M623 DS18B20 samples logged (adapter-fed)
};
void observe_stats(ObserveStats &out);
void observe_summary(char *buf, std::size_t n);

// M290 Packet Visualizer: per-bucket packet counts rendered as a
// text sparkline row (16 buckets across the observation window).
void observe_visualizer(char *buf, std::size_t n);

// M576/M623 adapter feeds (called by the sub-GHz producer fan-out
// when the CC1101 adapter is present; no-ops in effect otherwise —
// the counts simply stay 0 and the screen says "adapter not fitted").
void observe_subghz_tpms();
void observe_temp_sample();

// M135 BLE Observe summary: renders Lane 1's BleObserveStats (the
// caller fetches it via ble_observe_stats() — features/scan/
// ble_scan.h — so this engine stays free of producer linkage) plus
// the M134 analyzer rates computed here from advert arrivals.
struct BleObserveStats;
void observe_ble_arrival(uint32_t now_ms);  // one BLE advert arrival
// M134 Bluetooth Analyzer rate: adverts/minute over the trailing
// 10 s arrival window, evaluated at now_ms.
uint32_t ble_advert_rate_per_min(uint32_t now_ms);
void ble_observe_summary(char *buf, std::size_t n,
                         const BleObserveStats &stats, uint32_t now_ms);

// ---- M193 AP Info (own-link detail) ----
void apinfo_set(const ScanResult &ap, const char *security,
                const char *ip, const char *gateway);
bool apinfo_present();
void apinfo_summary(char *buf, std::size_t n);

// ---- M557 T-Dongle idle/detect state ----
// IDLE when nothing has been detected for kIdleAfterMs; DETECT with
// the running total otherwise. Pure state logic for the variant
// screen that replaces the feed on the T-Dongle S3 build.
constexpr uint32_t kIdleAfterMs = 10000;
bool tdongle_idle(uint32_t ms_since_last_detection);
void tdongle_state_line(char *buf, std::size_t n, uint32_t detections,
                        uint32_t ms_since_last_detection);
// M557 on-feed rendering half (Lane 7, Dec 24, 2026): the same state
// rendered as a Live Feed row in the governing FT-15 shape
// ("<name>\n<time12> - <detail> - <BADGE>"), so the T-Dongle status
// rides the feed instead of only its own variant screen. DETECT maps
// to the ALERT badge, IDLE to KNOWN. Returns snprintf-style length.
int tdongle_feed_row(char *buf, std::size_t n, uint32_t detections,
                     uint32_t ms_since_last_detection,
                     uint32_t seconds_of_day);

// ---- M59 GPS-tagged logs ----
// Appends the GPS tag every Blue log line carries: real coordinates
// when a fix is held, an explicit "gps=no-fix" otherwise — a log
// line never silently omits its location state. Coordinates are
// degrees * 1e7 (the tools_gps fix shape). Returns chars written.
int gps_tag_format(char *buf, std::size_t n, bool has_fix,
                   int32_t lat_e7, int32_t lon_e7);
