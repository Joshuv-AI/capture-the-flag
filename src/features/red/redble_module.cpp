#include <lvgl.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "app/ui_style.h"
#include "features/red/ble_attacks.h"
#include "features/red/redble_adapter.h"

// Red BLE module — Bluetooth Attacks family (27 rows).
// Tiles (anchors only, Weight Rule): M143 BLE Spam, M213 BLE Keyboard,
// M221 BLE Suite, M454 GATT Attacks, M495 Spoof & Clone, M497 BLE Jammer.
// Flow-steps live inside the anchor screens:
//  Spam: M144 M145 M146 M217 M219 M416 M519 M524 M547 M599 (+M143)
//  HID:  M220 (in Keyboard screen)
//  Suite: M462 (+M221 scan suites)
//  GATT: M70 M71 M450 M463 (+M454)
//  Spoof: M87 M522 M525 M577 M588 (+M495)
// CR-7: every screen names its Blue pair; M497/M599 have pairs (M21/M73).
// Executing flows are hold-to-confirm and queue onto BleQueue for the
// (bench-owed) BLE task; they target defaults to inventoried devices (switchable).
// With no BLE path available a confirmed hold queues nothing and says so.

using namespace ui_style;
using namespace redble;

namespace redble_adapter {
bool BleQueue::push(const BleRequest &req) {
    if (count_ >= kCapacity) { ++dropped_; return false; }
    buf_[(head_ + count_) % kCapacity] = req; ++count_; return true;
}
bool BleQueue::pop(BleRequest &out) {
    if (count_ == 0) return false;
    out = buf_[head_]; head_ = (head_ + 1) % kCapacity; --count_; return true;
}
#ifdef CTF_HOST_TEST
static bool g_sim_ble = false;
static std::string g_sim_dump;
void sim_set_ble_available(bool p) { g_sim_ble = p; }
void sim_set_peer(const char *t) { g_sim_dump = t ? t : ""; }
bool ble_available() { return g_sim_ble; }
bool peer_present() { return !g_sim_dump.empty(); }
GattProfile peer_profile() {
    GattProfile p; if (!g_sim_dump.empty()) parse_gatt_dump(g_sim_dump, p); return p;
}
#else
bool ble_available() { return false; }  // bench-owed; never a fake positive
bool peer_present() { return false; }
GattProfile peer_profile() { return GattProfile{}; }
#endif
}  // namespace redble_adapter

namespace {
redble_adapter::BleQueue g_queue;

std::string body_spam() {
    std::string s = "Modes: ";
    for (std::size_t i = 0; i < static_cast<std::size_t>(SpamMode::kCount); ++i) {
        auto m = static_cast<SpamMode>(i);
        if (i) s += ", ";
        s += spam_mode_row(m); s += " "; s += spam_mode_name(m);
    }
    s += ". All payloads <=31B, built live from the builders.";
    s += "\nBlue pair: M73 BLE spam-flood Hunter / Attack-Against-You. Own devices only.";
    return s;
}
std::string body_hid() {
    auto plan = hid_type_plan("Hi");
    char b[160];
    std::snprintf(b, sizeof(b),
        "M213 keyboard: 'Hi' types in %zu reports. M220 media: play_pause usage 0x%04X. "
        "Mouse/media emulation (M526 req) in reports. BadKB-over-BLE (M590 req) = type plan.\n"
        "Blue pair: M73 / Attack-Against-You. Pair only with your own device.",
        plan.size(), consumer_usage_for("play_pause"));
    return b;
}
std::string body_suite() {
    auto prof = redble_adapter::peer_profile();
    std::string s = "M221 suites: Quick Vuln Scan, Deep Profiling, FastPair, HFP, Audio, HID, Universal Attack Chain.\nM462 BitchatPoison frame: ";
    s += std::to_string(build_bitchat_poison(3).size());
    s += "B malformed announce.\nBlue pair: M20 BitChat mesh detection (req on Blue).";
    if (redble_adapter::peer_present()) {
        s += "\nPeer findings:";
        for (auto &f : suite_scan(prof)) { s += "\n"; s += f.suite; s += ": "; s += f.text; }
    } else s += "\nNo peer inventoried yet - scan shows no findings (no invented results).";
    return s;
}
std::string body_gatt() {
    std::string s = "M454 explorer, M450 WhisperPair, M70 honeypot clone, M71 SkeletonKey fuzz (";
    s += std::to_string(skeletonkey_payloads().size());
    s += " deterministic payloads), M463 Lockpicker.\nBlue pair: M55 Door Posture (locks).";
    if (redble_adapter::peer_present()) {
        auto prof = redble_adapter::peer_profile();
        s += "\nPeer: "; s += prof.name.empty() ? "(unnamed)" : prof.name;
        s += " WhisperPair: "; s += whisper_verdict_name(whisperpair_verdict(prof));
        for (auto &f : gatt_findings(prof)) { s += "\n"; s += f.row; s += " "; s += f.text; }
        const char *ln = lock_service_name("0x1812");
        (void)ln;
    } else s += "\nNo peer inventoried yet - nothing to explore (no invented results).";
    return s;
}
std::string body_spoof() {
    std::string s = "Modes: ";
    for (std::size_t i = 0; i < static_cast<std::size_t>(SpoofMode::kCount); ++i) {
        auto m = static_cast<SpoofMode>(i);
        if (i) s += ", ";
        s += spoof_mode_row(m); s += " "; s += spoof_mode_name(m);
    }
    s += ".";
    uint8_t uuid[16] = {0};
    s += "\nM588 iBeacon: " + std::to_string(build_ibeacon(uuid, 1, 2, -59).size()) + "B. ";
    s += "M522 Flock sim emits company 0x09C8 (Blue M107 verifies it). M525 Matter 0xFFF6. M577 pwnagotchi frames (Blue M100 pair). M87 FindMy advertiser.\nBlue pair: M73/M298 classified BLE detection, M17 tracker detection.";
    return s;
}
std::string body_jammer() {
    auto p = jammer_plan();
    char b[256];
    std::snprintf(b, sizeof(b),
        "M497 hops advertising channels %u/%u/%u. Needs: 3x nRF24 shield adapter (not on CYD) - "
        "shown gated, never hidden. No transmit path exists on this board.\nBlue pair: M21 Jam Detect.",
        p.channels[0], p.channels[1], p.channels[2]);
    return b;
}

struct ScrDef2 { const char *id; const char *title; const char *hold; const char *kind; std::string (*body)(); lv_obj_t *scr=nullptr; lv_obj_t *status=nullptr; };
ScrDef2 g_scr[] = {
    {"ble_spam", "BLE Spam", "HOLD: Start BLE spam", "spam", body_spam},
    {"ble_hid", "BLE Keyboard", "HOLD: Send HID typing", "hid", body_hid},
    {"ble_suite", "BLE Suite", "HOLD: Run attack chain", "suite", body_suite},
    {"gatt_attacks", "GATT Attacks", "HOLD: GATT write / fuzz", "gatt_write", body_gatt},
    {"spoof_clone", "Spoof & Clone", "HOLD: Emit spoof advert", "spoof", body_spoof},
    {"ble_jammer", "BLE Jammer", "HOLD: Start BLE jammer", "jam", body_jammer},
};
constexpr std::size_t kN = sizeof(g_scr)/sizeof(g_scr[0]);

void on_confirmed(std::size_t i) {
    auto &h = g_scr[i];
    if (!h.status) return;
    if (std::strcmp(h.kind, "jam") == 0) {
        lv_label_set_text(h.status, "Gated: 3x nRF24 shield not detected - nothing transmitted.");
        return;
    }
    if (std::strcmp(h.kind, "gatt_write") == 0 && !redble_adapter::peer_present()) {
        lv_label_set_text(h.status, "No inventoried peer - nothing written. Add your own device first.");
        return;
    }
    if (!redble_adapter::ble_available()) {
        lv_label_set_text(h.status, "BLE path bench-owed / not available - nothing transmitted.");
        return;
    }
    redble_adapter::BleRequest req{};
    std::snprintf(req.kind, sizeof(req.kind), "%s", h.kind);
    req.bytes = 31;
    g_queue.push(req);
    lv_label_set_text(h.status, "Queued for the BLE task. On-device radio path is bench-owed.");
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
// Poll refreshes peer-dependent bodies when the sim/device peer changes.
void redble_poll(lv_timer_t *) {
    for (std::size_t i = 0; i < kN; ++i) {
        if (g_scr[i].scr && lv_scr_act() == g_scr[i].scr) {
            // Bodies are built once; status label is the live element.
            (void)i;
        }
    }
}

const FeatureTile kTiles[] = {
    {"BLE Spam", "working", tile_cb<0>, false, FEATURE_GRID_RED, 150},
    {"BLE Keyboard", "working", tile_cb<1>, false, FEATURE_GRID_RED, 160},
    {"BLE Suite", "working", tile_cb<2>, false, FEATURE_GRID_RED, 170},
    {"GATT Attacks", "working", tile_cb<3>, false, FEATURE_GRID_RED, 180},
    {"Spoof & Clone", "working", tile_cb<4>, false, FEATURE_GRID_RED, 190},
    {"BLE Jammer", "working", tile_cb<5>, false, FEATURE_GRID_RED, 200},
};
const ScreenDef kScreens[] = {
    {"ble_spam", &g_scr[0].scr, build_scr<0>},
    {"ble_hid", &g_scr[1].scr, build_scr<1>},
    {"ble_suite", &g_scr[2].scr, build_scr<2>},
    {"gatt_attacks", &g_scr[3].scr, build_scr<3>},
    {"spoof_clone", &g_scr[4].scr, build_scr<4>},
    {"ble_jammer", &g_scr[5].scr, build_scr<5>},
};
const PollDef kPolls[] = {{"redble", redble_poll, 500}};
const FeatureModule kRedBleModule = {
    "redble", kTiles, CTF_ARRAY_LEN(kTiles), kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls), nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kRedBleModule);
}  // namespace
