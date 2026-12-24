#pragma once

#include <cstddef>
#include <cstdint>

// M630 — Tri-band recon, 2.4 / 5 / 6 GHz (clean-room brief CR-1) and
// M631 — Dual-radio simultaneous operation (clean-room brief CR-2).
// Both stand on one companion-radio abstraction:
//   backend 0 = the main board's radio (2.4 GHz)
//   backend 1 = an ESP32-C5 companion (2.4 + 5 GHz, ESP-IDF SDK basis)
//   backend 2 = a USB Wi-Fi adapter hosted on the M626 node (adds
//             6 GHz; Linux mac80211 basis)
// This file is the device-side logic: band scheduler, unified recon
// merge, coverage accounting, and the CR-2 role manager / session
// coordinator. Radio drivers live behind the backends; nothing here
// pretends a band was covered by hardware that is not fitted — an
// unfitted band shows as hardware-gated (grayed), never as empty.
//
// CR-2 degraded mode is explicit: if the companion drops mid-session
// the device falls back to single-radio time-slicing AND says so
// (radio_degraded()); it never silently stops recon or drops the AP.

enum WifiBand : uint8_t { BAND_24 = 0, BAND_5, BAND_6, BAND_COUNT };

struct RadioCaps {
    bool fitted = false;
    bool band[BAND_COUNT] = {};
};
void radio_set_caps(uint8_t backend, const RadioCaps &caps);
bool radio_band_available(WifiBand band);       // any fitted backend covers it
bool radio_band_gated(WifiBand band);           // selected but no fitted backend

// --- CR-1: channel plan + coverage ---
bool radio_channel_is_dfs(uint8_t channel);     // 5 GHz DFS: listen-only
struct BandPlan {
    bool enabled = false;
    uint16_t dwell_ms = 250;
    bool capture = false;
};
void radio_plan_set(WifiBand band, const BandPlan &plan);
void radio_plan_set_domain(const char *domain);  // explicit, never guessed
const char *radio_plan_domain();
// Scheduler visit order: writes up to `cap` (band, channel) visits in
// merged order; DFS channels are included as listen-only visits.
struct ChannelVisit { WifiBand band; uint8_t channel; bool listen_only; };
std::size_t radio_schedule(ChannelVisit *out, std::size_t cap);
// Coverage: a visit actually made (dwell completed) is recorded; the
// report distinguishes scanned-quiet from never-scanned.
void radio_coverage_reset();
void radio_coverage_mark(WifiBand band, uint8_t channel);
bool radio_coverage_visited(WifiBand band, uint8_t channel);
void radio_coverage_summary(char *buf, std::size_t n);  // "5 GHz: 12/25 channels visited"

// --- CR-1: unified recon database (band-tagged, schema-identical) ---
struct ReconRecord {
    char bssid[18] = {};
    char ssid[33] = {};
    WifiBand band = BAND_24;
    uint8_t channel = 0;
    uint8_t width_mhz = 20;
    int8_t rssi = 0;
    uint8_t security = 0;  // 0 open, 1 WEP, 2 WPA, 3 WPA2, 4 WPA3, 5 Enterprise
    uint16_t clients = 0;
    uint32_t first_seen_s = 0;
    uint32_t last_seen_s = 0;
    uint8_t source_backend = 0;
};
void recon_reset();
bool recon_merge(const ReconRecord &rec);  // true when newly created
const ReconRecord *recon_at(std::size_t i);
std::size_t recon_count();
void recon_band_counts(std::size_t per_band[BAND_COUNT]);

// --- CR-2: role manager + session coordinator ---
enum RadioRole : uint8_t { ROLE_IDLE = 0, ROLE_RECON, ROLE_AP, ROLE_UPLINK };
void radio_roles_reset();
bool radio_assign_role(uint8_t backend, RadioRole role);
RadioRole radio_role(uint8_t backend);
bool radio_dual_active();       // recon and AP roles live at once, on 2 radios
bool radio_degraded();          // companion lost -> single-radio time-slicing, labelled
void radio_backend_lost(uint8_t backend);  // companion disconnect event
void radio_backend_back(uint8_t backend);
// Coordinator: recon dwell requests treat the AP radio's channel and
// its neighbours as costly; two locks on one channel merge.
bool radio_channel_costly(uint8_t channel);   // AP channel +/- 1 (2.4 GHz)
void radio_set_ap_channel(uint8_t channel);   // set when the AP role configures
bool radio_lock_target(uint8_t backend, uint8_t channel);  // true if merged with other lock
void radio_unlock_target(uint8_t backend);
// One merged, timestamp-ordered event timeline for both radios.
struct RadioEvent {
    uint32_t at_s = 0;
    uint8_t backend = 0;
    uint8_t kind = 0;  // 1 assoc, 2 probe, 3 deauth burst, 4 role change
    char detail[48] = {};
};
void radio_event_push(const RadioEvent &ev);
const RadioEvent *radio_event_at(std::size_t i);  // chronological
std::size_t radio_event_count();
void radio_summary(char *buf, std::size_t n);
