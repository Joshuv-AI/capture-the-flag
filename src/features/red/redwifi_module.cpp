#include <lvgl.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "app/ui_style.h"
#include "features/red/redwifi_adapter.h"
#include "features/red/wifi_attacks.h"
#include "features/red/wifi_frames.h"
#include "features/red/beacon_response.h"
#include "features/red/companion_radio.h"

// Red Wi-Fi ATTACKS module — Konan lane, Dec 24, 2026 (restored;
// build_sim.sh lists this exact filename). Anchor tiles, Weight Rule:
//   M104 Wi-Fi Deauth   (+M163/M164 targeting as data, M583 plans)
//   M125 Beacon Spam    (+M126 random, M127 pack, M128/129, M158/159/161)
//   M81  Karma          (+M278; response POLICY from beacon_response M632)
//   M132 More Attacks   (+M130, M131, M133)
// Builders: parallel wave's wifi_frames (M104/M125) + this lane's
// wifi_attacks (probe/karma, more-attacks, SSID tooling). Radio seam:
// redwifi_adapter contract (implemented in redwifi_capture_module.cpp
// — one definition TU for the queue + availability + sim hooks).
//
// Companion-radio honesty (companion_radio.h, M630/631): each body
// states which bands the FITTED backends actually cover; unfitted
// bands show as hardware-gated, never as empty.
//
// Beacon-response policy (beacon_response.h, M632): Karma operates in
// the M632 per-station policy — stealth answers only allow-listed
// stations, denies always outrank allows, silence is logged.
//
// CR-7 Blue pairs: M20/M23 detection; named per screen. Own /
// authorized targets only; no radio path = holds queue nothing and
// say so; never a fake positive.

using namespace ui_style;
using namespace redwifi;
using redwifi_adapter::WifiQueue;
using redwifi_adapter::WifiRequest;

namespace redwifi_adapter {
WifiQueue &shared_tx_queue();  // defined in redwifi_capture_module.cpp
}

namespace {

std::string band_status_line() {
    // Live honesty from the companion-radio abstraction: what IS
    // fitted versus what stays grayed.
    std::string s = "Bands: ";
    const char *names[BAND_COUNT] = {"2.4", "5", "6"};
    for (int b = 0; b < BAND_COUNT; ++b) {
        auto band = static_cast<WifiBand>(b);
        if (b) s += ", ";
        s += names[b];
        s += radio_band_available(band) ? " ok"
             : radio_band_gated(band)   ? " (needs backend)"
                                        : " (unused)";
    }
    if (radio_degraded()) s += " | DEGRADED: single-radio time-slicing";
    return s;
}

std::string body_deauth() {
    std::string s = "M104 deauth + M583 plans: broadcast/directed halves, reason 2. Targets from the inventoried-AP list; Blue scan populates it.";
    s += "\nBlue pair: M20/M23 deauth detection (Attack-Against-You). Own-target workflow by default.";
    s += "\n" + band_status_line();
    return s;
}
std::string body_beacons() {
    std::string s = "M125 beacon spam: custom list (M158/M161 manager), Rick Roll pack (M127), seeded generator (M126/M159). Stable hash-derived BSSIDs per SSID; M128 probe flood rides the same engine.";
    s += "\nBlue pair: M23 beacon-flood hunter. Joins nothing; ambient disruption only.";
    s += "\n" + band_status_line();
    return s;
}
std::string body_karma() {
    std::string s = "M81 Karma via the M632 beacon-response policy: per-station PNL, directed answers, deny > allow, stealth mode answers allow-list only, every silence logged. Rate-limited per station.";
    s += "\nBlue pair: M20 rogue-AP detection. Any environment only.";
    const std::size_t logged = br_log_count();
    s += "\nPolicy log: " + std::to_string(logged) + " decision(s) this session.";
    return s;
}
std::string body_more() {
    std::string s = "M132 channel-switch announcements, M130 malformed-EAPOL probe, M131 assoc-sleep (max listen interval), M133 Quiet-IE shaping. All management-plane, your AP only.";
    s += "\nBlue pair: M20 anomaly detection observes every one.";
    return s;
}

struct ScrDef2 {
    const char *id; const char *title; const char *hold; const char *kind;
    std::string (*body)();
    lv_obj_t *scr = nullptr; lv_obj_t *status = nullptr;
};
ScrDef2 g_scr[] = {
    {"wifi_deauth", "Wi-Fi Deauth", "HOLD: Send deauth round", "deauth", body_deauth},
    {"wifi_beacons", "Beacon Spam", "HOLD: Start beacon pass", "beacons", body_beacons},
    {"wifi_karma", "Karma", "HOLD: Enable Karma answers", "karma", body_karma},
    {"wifi_more", "More Attacks", "HOLD: Fire M132 set", "more", body_more},
};
constexpr std::size_t kN = sizeof(g_scr) / sizeof(g_scr[0]);

void on_confirmed(std::size_t i) {
    auto &h = g_scr[i];
    if (!h.status) return;
    if (!redwifi_adapter::wifi_available()) {
        lv_label_set_text(h.status,
            "Wi-Fi raw-TX path bench-owed / not available - nothing transmitted.");
        return;
    }
    WifiRequest req{};
    std::snprintf(req.kind, sizeof(req.kind), "%s", h.kind);
    req.frames = 10;
    if (!redwifi_adapter::shared_tx_queue().push(req)) {
        lv_label_set_text(h.status, "TX queue full - try again shortly.");
        return;
    }
    lv_label_set_text(h.status,
        "Queued for the Wi-Fi task. On-device radio path is bench-owed.");
}
template <std::size_t N> void hold_cb() { on_confirmed(N); }
void back_cb(lv_event_t *) {
    lv_obj_t *r = feature_screen("red");
    if (r) lv_scr_load(r);
}
template <std::size_t N> void tile_cb(lv_event_t *) {
    if (g_scr[N].scr) lv_scr_load(g_scr[N].scr);
}

template <std::size_t N> void build_scr() {
    auto &h = g_scr[N];
    h.scr = lv_obj_create(nullptr);
    style_screen(h.scr);
    make_header(h.scr, h.title, kColRed, back_cb);
    lv_obj_t *body = lv_label_create(h.scr);
    lv_label_set_text(body, h.body().c_str());
    lv_obj_set_style_text_font(body, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(body, C(kColText), 0);
    lv_obj_set_pos(body, 10, 48);
    lv_obj_set_width(body, 220);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    h.status = lv_label_create(h.scr);
    lv_label_set_text(h.status, "hold to confirm - a tap does nothing");
    lv_obj_set_style_text_font(h.status, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(h.status, C(kColMuted), 0);
    lv_obj_set_width(h.status, 220);
    lv_label_set_long_mode(h.status, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(h.status, 10, 218);
    lv_obj_t *hold = hold_confirm_create(h.scr, h.hold, 1200, hold_cb<N>);
    lv_obj_set_size(hold, 220, 44);
    lv_obj_set_pos(hold, 10, 262);
}

const FeatureTile kTiles[] = {
    {"Wi-Fi Deauth", "working", tile_cb<0>, false, FEATURE_GRID_RED, 210},
    {"Beacon Spam", "working", tile_cb<1>, false, FEATURE_GRID_RED, 220},
    {"Karma", "working", tile_cb<2>, false, FEATURE_GRID_RED, 230},
    {"More Attacks", "working", tile_cb<3>, false, FEATURE_GRID_RED, 240},
};
const ScreenDef kScreens[] = {
    {"wifi_deauth", &g_scr[0].scr, build_scr<0>},
    {"wifi_beacons", &g_scr[1].scr, build_scr<1>},
    {"wifi_karma", &g_scr[2].scr, build_scr<2>},
    {"wifi_more", &g_scr[3].scr, build_scr<3>},
};
const PollDef kPolls[] = {{"redwifi", [](lv_timer_t *) {}, 500}};
const FeatureModule kRedWifiAttacksModule = {
    "redwifi", kTiles, CTF_ARRAY_LEN(kTiles), kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls), nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kRedWifiAttacksModule);
}  // namespace
