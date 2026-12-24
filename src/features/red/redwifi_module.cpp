#include <lvgl.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "app/ui_style.h"
#include "features/red/wifi_attacks.h"
#include "features/red/wifi_frames.h"
#include "features/red/redwifi_adapter.h"

// Red Wi-Fi module — Wi-Fi Attacks (21 rows) + Capture (13 rows) = 34.
// Anchor tiles only (Weight Rule): M81 Karma/Evil Twin, M84 Attack Set,
// M101 Evil Portal, M104 Deauth, M125 Beacon Spam, M132 More Attacks,
// M436 SkyJack, M90 PCAP Monitor, M91 Handshake/PMKID, M99 Serial
// Capture. Flow-steps live inside the anchor screens (see header).
// Every executing flow is hold-to-confirm and queues onto WifiQueue
// for the (bench-owed) radio task; with no Wi-Fi path available a
// confirmed hold queues nothing and says so. Blue pair (CR-7): M20/M23
// Wi-Fi detection family, named on every screen.

using namespace ui_style;
using namespace redwifi;

namespace redwifi_adapter {
bool WifiQueue::push(const WifiRequest &req) {
    if (count_ >= kCapacity) { ++dropped_; return false; }
    buf_[(head_ + count_) % kCapacity] = req; ++count_; return true;
}
bool WifiQueue::pop(WifiRequest &out) {
    if (count_ == 0) return false;
    out = buf_[head_]; head_ = (head_ + 1) % kCapacity; --count_; return true;
}
#ifdef CTF_HOST_TEST
static bool g_sim_wifi = false;
static bool g_sim_cap = false;
void sim_set_wifi_available(bool p) { g_sim_wifi = p; }
void sim_set_capture_running(bool p) { g_sim_cap = p; }
bool wifi_available() { return g_sim_wifi; }
bool capture_running() { return g_sim_cap; }
#else
bool wifi_available() { return false; }  // bench-owed; never a fake positive
bool capture_running() { return false; }
#endif
}  // namespace redwifi_adapter

namespace {
redwifi_adapter::WifiQueue g_queue;

std::string body_karma() {
    ProbeObs wild{{1, 2, 3, 4, 5, 6}, ""};
    ProbeObs named{{1, 2, 3, 4, 5, 6}, "HomeNet"};
    char b[320];
    std::snprintf(b, sizeof(b),
        "M81 Karma answers probes (named: %s, wildcard aggressive-only: %s). "
        "M408 Evil Twin clones a scanned AP; M278 auto-spawns a twin at 3+ stations probing one SSID.\n"
        "Blue pair: M20 rogue-AP / Karma detection. Own lab APs only.",
        karma_responds(named, false) ? "yes" : "no",
        karma_responds(wild, false) ? "yes" : "no");
    return b;
}
std::string body_attack_set() {
    SecInfo s; s.wpa2 = true; s.wps = true;
    std::string out = "M84 attack set, live findings for WPA2+WPS:";
    for (auto &f : attack_surface(s)) { out += "\n"; out += f; }
    out += "\nM207 default creds (netgear): ";
    auto creds = default_creds_for("NETGEAR R7000");
    out += creds.empty() ? "none" : creds[0];
    out += "\nM452 WPS PIN checksum enforced (1234567 -> ";
    out += wps_pin_complete("1234567");
    out += "). M273 GTK plan: ";
    out += std::to_string(gtk_test_plan().size());
    out += " timed steps.\nBlue pair: M20 handshake/GTK anomaly detection.";
    return out;
}
std::string body_portal() {
    std::string out = "M101 Evil Portal on device AP (M191 WiFi AP mode). Templates:";
    for (const auto &t : portal_templates()) { out += " "; out += t; }
    PortalConfig c{"TestLab", "", "generic-login"};
    std::string why;
    out += portal_config_valid(c, why) ? "\nSample config valid." : "\nSample config invalid.";
    out += " Captured submissions (M398 check / M399 delete) live in the portal store, capped at 32.";
    out += "\nBlue pair: M23 captive-portal / evil-portal detection. Own test rig only.";
    return out;
}
std::string body_deauth() {
    const uint8_t ap[6] = {0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33};
    auto d = build_deauth_frame(ap, kBroadcastMac);
    std::string out = "M104 deauth frame: ";
    out += std::to_string(d.size());
    out += "B broadcast, reason 7. M163/M164 target pickers select APs/stations in-flow. "
           "M274 EAPOL logoff frame: ";
    const uint8_t sta[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
    out += std::to_string(build_eapol_logoff(ap, sta).size());
    out += "B. M583 DoS variants: ";
    out += std::to_string(dos_variants().size());
    out += " named plans.\nBlue pair: M20 deauth-flood detection. Own devices only.";
    return out;
}
std::string body_beacon() {
    SsidList list;
    list.add("TestNet");
    uint32_t rng = 4242;
    list.generate(2, rng);
    std::string out = "M125 beacon spam from the SSID list (";
    out += std::to_string(list.ssids.size());
    out += " entries; rickroll pack ";
    out += std::to_string(rickroll_ssid_pack().size());
    out += "). M158 add / M159 generate / M161 save-load list tooling in-flow. "
           "M129 AP-clone spam suffixes scanned SSIDs; M128 probe flood frame: ";
    const uint8_t sta[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
    out += std::to_string(build_probe_request(sta, "TestNet").size());
    out += "B. M445 list import rides M161 load.\nBlue pair: M20 beacon-flood detection.";
    return out;
}
std::string body_more() {
    const uint8_t ap[6] = {0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33};
    std::string out = "M132 channel-switch action frame: ";
    out += std::to_string(build_csa_action(ap, kBroadcastMac, 11, 3).size());
    out += "B. M130 Bad Message variants: ";
    for (int i = 0; i < 4; ++i) {
        if (i) out += ", ";
        out += bad_msg_name(static_cast<BadMsg>(i));
    }
    out += ". M131 association-sleep plan: ";
    out += std::to_string(assoc_sleep_plan().size());
    out += " steps. M133 Quiet IE: ";
    out += std::to_string(quiet_ie(1, 2, 200, 0).size());
    out += "B.\nBlue pair: M20 CSA/quiet anomaly detection.";
    return out;
}
std::string body_skyjack() {
    ApInfo drone; drone.ssid = "AR.Drone2-1234";
    const uint8_t oui[6] = {0x00, 0x12, 0x1C, 1, 2, 3};
    std::memcpy(drone.bssid, oui, 6);
    auto hit = identify_drone(drone);
    std::string out = "M436 SkyJack: sample AP identified as drone: ";
    out += hit.drone ? hit.vendor : "no";
    out += ". Takeover plan: ";
    out += std::to_string(skyjack_plan(drone).size());
    out += " steps (deauth controller link via M104 flow, then connect). Landing is a bench step, never auto.\n"
           "Blue pair: M20 drone-link detection.";
    return out;
}
std::string body_pcap() {
    auto h = pcap_global_header();
    std::string out = "M90 PCAP monitor: global header ";
    out += std::to_string(h.size());
    out += "B, LINKTYPE_IEEE802_11 (105). M279 per-frame metadata (RSSI/channel/rate, VLAN, RTS/CTS/ACK) "
           "rides every record. M294 BLE capture uses linktype ";
    out += std::to_string(kPcapBleLinktype);
    out += " (Bluetooth LE LL with PHDR).\nBlue pair: M23 capture/monitor detection notes.";
    return out;
}
std::string body_handshake() {
    HandshakeTracker t;
    t.feed(1); t.feed(2);
    std::string out = "M91 PMKID/handshake capture: msgs 1+2 seen = crackable: ";
    out += t.crackable() ? "yes" : "no";
    out += ", complete: ";
    out += t.complete() ? "yes" : "no";
    out += ". M106 auto mode captures only secured APs with clients. M581 hashcat 22000 export: ";
    const uint8_t pmkid[16] = {0xAA};
    const uint8_t ap[6] = {0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33};
    const uint8_t sta[6] = {0x10, 0x20, 0x30, 0x40, 0x50, 0x60};
    out += hashcat_22000_pmkid(pmkid, ap, sta, "TestNet").substr(0, 24);
    out += "...\nBlue pair: M20 handshake-capture detection (PMKID request watch).";
    return out;
}
std::string body_serial() {
    auto pcap = pcap_global_header();
    pcap_append_record(pcap, 1, 0, reinterpret_cast<const uint8_t *>("x"), 1);
    auto chunks = serial_chunks(pcap, 16);
    std::string out = "M99 Wireshark-over-serial: sample capture chunks into ";
    out += std::to_string(chunks.size());
    out += " pipe chunks (chunk 0 = global header). M295 BLE stream swaps the linktype to 256.\n"
           "Blue pair: M23 capture detection notes.";
    return out;
}

struct ScrDef { const char *id; const char *title; const char *hold; const char *kind; std::string (*body)(); lv_obj_t *scr = nullptr; lv_obj_t *status = nullptr; };
ScrDef g_scr[] = {
    {"karma_twin", "Karma / Evil Twin", "HOLD: Start Karma/Twin", "karma", body_karma},
    {"wifi_attack_set", "WEP/WPA3 Attack Set", "HOLD: Run attack set", "attack_set", body_attack_set},
    {"evil_portal", "Evil Portal", "HOLD: Start Evil Portal", "portal", body_portal},
    {"deauth", "Deauth", "HOLD: Send deauth", "deauth", body_deauth},
    {"beacon_spam", "Beacon Spam", "HOLD: Start beacon spam", "beacon", body_beacon},
    {"more_attacks", "More Attacks", "HOLD: Run channel switch", "csa", body_more},
    {"skyjack", "SkyJack", "HOLD: Run SkyJack plan", "skyjack", body_skyjack},
    {"pcap_monitor", "PCAP Monitor", "HOLD: Start capture", "capture", body_pcap},
    {"handshake_cap", "Handshake / PMKID", "HOLD: Start handshake capture", "capture", body_handshake},
    {"serial_capture", "Serial Capture", "HOLD: Start serial stream", "capture", body_serial},
};
constexpr std::size_t kN = sizeof(g_scr) / sizeof(g_scr[0]);

void on_confirmed(std::size_t i) {
    auto &h = g_scr[i];
    if (!h.status) return;
    if (!redwifi_adapter::wifi_available()) {
        lv_label_set_text(h.status, "Wi-Fi path bench-owed / not available - nothing transmitted.");
        return;
    }
    redwifi_adapter::WifiRequest req{};
    std::snprintf(req.kind, sizeof(req.kind), "%s", h.kind);
    req.frames = 10;
    g_queue.push(req);
    lv_label_set_text(h.status, "Queued for the Wi-Fi task. On-device radio path is bench-owed.");
}
template <std::size_t N> void hold_cb() { on_confirmed(N); }
void back_cb(lv_event_t *) { lv_obj_t *r = feature_screen("red"); if (r) lv_scr_load(r); }
template <std::size_t N> void tile_cb(lv_event_t *) { if (g_scr[N].scr) lv_scr_load(g_scr[N].scr); }

template <std::size_t N> void build_scr() {
    auto &h = g_scr[N];
    h.scr = lv_obj_create(nullptr);
    style_screen(h.scr);
    make_header(h.scr, h.title, kColRed, back_cb);
    lv_obj_t *body = lv_label_create(h.scr);
    lv_label_set_text(body, h.body().c_str());
    lv_obj_set_style_text_font(body, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(body, C(kColText), 0);
    lv_obj_set_pos(body, 10, 48); lv_obj_set_width(body, 220);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    h.status = lv_label_create(h.scr);
    lv_label_set_text(h.status, "hold to confirm - a tap does nothing");
    lv_obj_set_style_text_font(h.status, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(h.status, C(kColMuted), 0);
    lv_obj_set_width(h.status, 220); lv_label_set_long_mode(h.status, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(h.status, 10, 218);
    lv_obj_t *hold = hold_confirm_create(h.scr, h.hold, 1200, hold_cb<N>);
    lv_obj_set_size(hold, 220, 44); lv_obj_set_pos(hold, 10, 262);
}
void redwifi_poll(lv_timer_t *) {}

const FeatureTile kTiles[] = {
    {"Karma / Evil Twin", "working", tile_cb<0>, false, FEATURE_GRID_RED, 210},
    {"Attack Set", "working", tile_cb<1>, false, FEATURE_GRID_RED, 220},
    {"Evil Portal", "working", tile_cb<2>, false, FEATURE_GRID_RED, 230},
    {"Deauth", "working", tile_cb<3>, false, FEATURE_GRID_RED, 240},
    {"Beacon Spam", "working", tile_cb<4>, false, FEATURE_GRID_RED, 250},
    {"More Attacks", "working", tile_cb<5>, false, FEATURE_GRID_RED, 260},
    {"SkyJack", "working", tile_cb<6>, false, FEATURE_GRID_RED, 270},
    {"PCAP Monitor", "working", tile_cb<7>, false, FEATURE_GRID_RED, 280},
    {"Handshake / PMKID", "working", tile_cb<8>, false, FEATURE_GRID_RED, 290},
    {"Serial Capture", "working", tile_cb<9>, false, FEATURE_GRID_RED, 300},
};
const ScreenDef kScreens[] = {
    {"karma_twin", &g_scr[0].scr, build_scr<0>},
    {"wifi_attack_set", &g_scr[1].scr, build_scr<1>},
    {"evil_portal", &g_scr[2].scr, build_scr<2>},
    {"deauth", &g_scr[3].scr, build_scr<3>},
    {"beacon_spam", &g_scr[4].scr, build_scr<4>},
    {"more_attacks", &g_scr[5].scr, build_scr<5>},
    {"skyjack", &g_scr[6].scr, build_scr<6>},
    {"pcap_monitor", &g_scr[7].scr, build_scr<7>},
    {"handshake_cap", &g_scr[8].scr, build_scr<8>},
    {"serial_capture", &g_scr[9].scr, build_scr<9>},
};
const PollDef kPolls[] = {{"redwifi", redwifi_poll, 500}};
const FeatureModule kRedWifiModule = {
    "redwifi", kTiles, CTF_ARRAY_LEN(kTiles), kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls), nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kRedWifiModule);
}  // namespace
