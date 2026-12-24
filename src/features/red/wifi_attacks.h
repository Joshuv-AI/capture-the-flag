#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Red Wi-Fi Attacks + Capture — pure logic core (Lane 8, Dec 24, 2026).
// LVGL-free and radio-free: frame builders, parsers, planners, stores
// and exporters, host-tested in tests/host/wifi_attacks_logic.cpp.
// Radio work lives behind redwifi_adapter.h; screens in
// redwifi_module.cpp. Frame TX primitives for M104/M125 come from
// wifi_frames.h (Lane 7 / lane/redwifi 6f4e6bc).
//
// PROVENANCE (FEATURE-MODULE-INTERFACE §0, PARITY-MATRIX, PROVENANCE.md):
// upstream winner sources are NOT vendored in this repo and are not in
// the sources/ pool, so — exactly as the BLE wave recorded — these are
// behavior reimplementations from the winners' published feature sets
// and the public IEEE 802.11 / WPA / PCAP format specifications, never
// copies of upstream code. Verbatim ports remain owed (PROVENANCE.md).
// Winners per anchor:
//   M81  Karma / Evil Twin     Evil-M5Project (MIT) + GhostESP M278
//   M84  WEP/WPA3 attack set   Evil-M5Project (MIT); M207 DPWO (MIT),
//        M273 GTK test, M452 WPS Auditor (Evil-M5Project, MIT)
//   M101 Evil Portal           bigbrodude6119 Evil Portal / Marauder
//   M104 Deauth                Marauder (MIT) via wifi_frames.h
//   M125 Beacon Spam           ESP32Marauder (MIT) via wifi_frames.h
//   M132 Channel Switch set    ESP32Marauder (MIT) — cluster winner
//   M436 SkyJack               Evil-M5Project (MIT)
//   M90  PCAP monitor          ESP32-DIV (MIT); M294 BLE cap (GhostESP),
//        M279 per-frame metadata (GhostESP)
//   M91  PMKID/handshake       risinek ESP32 WiFi Penetration Tool
//        (MIT); M106 auto mode (M5Gotchi ref), M581 hashcat export
//   M99  Wireshark-over-serial Minino (AGPL-3.0); M295 BLE stream
// Blue pairs (CR-7) named on every screen: M20/M23 detection family.

namespace redwifi {

// ---------- shared types ----------
struct ApInfo {
    std::string ssid;
    uint8_t bssid[6] = {};
    uint8_t channel = 1;
    int8_t rssi = -90;
    bool open = false;
};
struct ProbeObs {           // one observed probe request (M81/M278 input)
    uint8_t station[6] = {};
    std::string ssid;       // empty = wildcard probe
};
bool mac_eq(const uint8_t a[6], const uint8_t b[6]);
std::string mac_str(const uint8_t m[6]);
bool parse_mac(const std::string &s, uint8_t out[6]);

// ---------- M81 Karma + M408 Evil Twin + M278 auto-spawn ----------
// Karma decision: answer a probe with a beacon/probe-response for the
// probed SSID. Wildcard probes are answered only in aggressive mode.
bool karma_responds(const ProbeObs &p, bool aggressive);
// Evil Twin plan (M408): clone target AP params; deauth-first is a
// plan flag only (execution goes through the M104 hold flow).
struct TwinPlan { ApInfo clone; bool deauth_first; uint8_t twin_channel; };
TwinPlan evil_twin_plan(const ApInfo &target, bool deauth_first);
// M278: auto-spawn a twin when >= threshold distinct stations probe
// for the same non-open SSID.
bool twin_auto_spawn(const std::vector<ProbeObs> &probes,
                     const std::string &ssid, std::size_t threshold);

// ---------- M84 attack set (+ M207, M273, M452) ----------
// WPS PIN (M452): 8th digit is a checksum over the first 7.
bool wps_pin_valid(const std::string &pin);
std::string wps_pin_complete(const std::string &first7);  // "" if invalid
// M207 default-credential candidates by vendor keyword (small built-in
// table from DPWO's published data shape; own devices only).
std::vector<std::string> default_creds_for(const std::string &vendor);
// M84 verdicts from an AP's advertised security (parsed RSN/WPA info).
struct SecInfo { bool wep=false, wpa=false, wpa2=false, wpa3=false,
                 transition=false, wps=false, pmf=false; };
std::vector<std::string> attack_surface(const SecInfo &s);  // row-tagged findings
// M273 GTK rekey test plan: frames/timing as data.
struct TimedStep { const char *what; uint32_t delay_ms; };
std::vector<TimedStep> gtk_test_plan();

// ---------- M101 Evil Portal (+ M191, M393–M399 requirements) ----------
struct PortalConfig { std::string ssid; std::string password;  // M393/M394
                      std::string templ; };                    // M166 select
bool portal_config_valid(const PortalConfig &c, std::string &why);
const std::vector<std::string> &portal_templates();
struct CredStore {  // captured portal submissions (own test rig only)
    std::vector<std::pair<std::string,std::string>> entries;
    static constexpr std::size_t kCap = 32;
    bool add(const std::string &user, const std::string &pass);
    std::string dump() const;         // M398 check credentials
    void clear() { entries.clear(); } // M399 delete all
};

// ---------- M104 flow steps (frames via wifi_frames.h) ----------
// M274 EAPOL logoff frame (802.1X logoff, ethertype 0x888E body).
std::vector<uint8_t> build_eapol_logoff(const uint8_t ap[6],
                                        const uint8_t client[6]);
// M583 DoS plan: named variants with rates as data (no side effects).
struct DosVariant { const char *row; const char *name; uint32_t frames_per_sec; };
const std::vector<DosVariant> &dos_variants();
// M163/M164 target selection: indices of APs/stations matching a filter.
std::vector<std::size_t> select_targets(std::size_t count,
                                        const std::vector<bool> &checked);

// ---------- M125 flow steps (M128, M129, M158, M159, M161, M445) ----------
struct SsidList {  // SSID list store with save/load serialization
    std::vector<std::string> ssids;
    static constexpr std::size_t kCap = 64;
    bool add(const std::string &s);                    // M158
    void generate(std::size_t n, uint32_t &rng);       // M159
    std::string save() const;                          // M161
    bool load(const std::string &text);                // M161
};
// M129 AP-clone spam: beacon SSIDs cloned from scanned APs (+ suffix).
std::vector<std::string> clone_spam_ssids(const std::vector<ApInfo> &aps);
// M128 probe flood: probe-request frame for an SSID (mgmt subtype 4).
std::vector<uint8_t> build_probe_request(const uint8_t station[6],
                                         const std::string &ssid);

// ---------- M132 More Attacks (M130, M131, M133) ----------
// CSA action frame (category 0, action 4) / CSA IE for beacons.
std::vector<uint8_t> build_csa_action(const uint8_t ap[6],
                                      const uint8_t dest[6],
                                      uint8_t new_channel, uint8_t count);
std::vector<uint8_t> build_beacon_csa(const ApInfo &ap, uint8_t new_channel,
                                      uint8_t count);
// M130 Bad Message: EAPOL-Key frame with a named corruption applied.
enum class BadMsg { kBadMic, kBadReplay, kBadKeyInfo, kTruncated };
std::vector<uint8_t> build_bad_eapol(BadMsg kind, const uint8_t ap[6],
                                     const uint8_t client[6]);
const char *bad_msg_name(BadMsg k);
// M131 Association Sleep: TIM/PS-Poll manipulation plan as data.
std::vector<TimedStep> assoc_sleep_plan();
// M133 Quiet: 802.11h Quiet IE bytes (element 40) for a beacon.
std::vector<uint8_t> quiet_ie(uint8_t count, uint8_t period,
                              uint16_t duration, uint16_t offset);

// ---------- M436 SkyJack ----------
// Identify a Wi-Fi drone from its AP/probe signature (Parrot/DJI OUI +
// SSID patterns from the published SkyJack description).
struct DroneHit { bool drone; const char *vendor; };
DroneHit identify_drone(const ApInfo &ap);
// Takeover plan as data: deauth the controller link, then connect.
std::vector<TimedStep> skyjack_plan(const ApInfo &drone);

// ---------- Capture: M90 PCAP (+ M279 metadata, M294 BLE) ----------
struct FrameMeta {  // M279 per-frame capture metadata
    int8_t rssi = 0; uint8_t channel = 0; uint32_t rate_mbps_x2 = 0;
    bool has_vlan = false; uint16_t vlan = 0;
    bool rts = false, cts = false, ack = false;
};
FrameMeta meta_from_frame(const uint8_t *frame, std::size_t len,
                          int8_t rssi, uint8_t channel);
std::vector<uint8_t> pcap_global_header();  // LINKTYPE_IEEE802_11 (105)
void pcap_append_record(std::vector<uint8_t> &out, uint32_t ts_sec,
                        uint32_t ts_usec, const uint8_t *frame,
                        std::size_t len);
constexpr uint32_t kPcapBleLinktype = 256;  // LINKTYPE_BLUETOOTH_LE_LL_WITH_PHDR

// ---------- Capture: M91 PMKID / handshake (+ M106, M581) ----------
// Extract a PMKID from an RSN PMKID-list blob (16 bytes) if present.
bool extract_pmkid(const uint8_t *rsn_ie_body, std::size_t len,
                   uint8_t pmkid_out[16]);
// 4-way handshake tracker: feed EAPOL-Key msg numbers (1..4).
struct HandshakeTracker {
    bool seen[5] = {};
    void feed(int msg_no) { if (msg_no >= 1 && msg_no <= 4) seen[msg_no] = true; }
    bool complete() const { return seen[1] && seen[2] && seen[3] && seen[4]; }
    bool crackable() const { return (seen[1] && seen[2]) || (seen[2] && seen[3]); }
    void reset() { for (auto &b : seen) b = false; }
};
// M106 auto mode: capture decision from scan state (data only).
bool auto_capture_worth_it(const ApInfo &ap, bool has_clients);
// M581 hashcat mode-22000 line: WPA*02*pmkid*mac_ap*mac_sta*essid_hex**
std::string hashcat_22000_pmkid(const uint8_t pmkid[16], const uint8_t ap[6],
                                const uint8_t sta[6], const std::string &essid);
std::string hex_bytes(const uint8_t *p, std::size_t n);

// ---------- Capture: M99 serial stream (+ M295) ----------
// Chunk a pcap stream for the serial/Wireshark pipe; chunk 0 carries
// the global header. BLE variant (M295) swaps linktype to 256.
std::vector<std::vector<uint8_t>> serial_chunks(const std::vector<uint8_t> &pcap,
                                                std::size_t chunk_size);
std::vector<uint8_t> pcap_global_header_linktype(uint32_t linktype);

}  // namespace redwifi
