// Lane 2 (Blue) registry adapter — the ONLY LVGL file in this area.
// All Blue logic lives in the LVGL-free engines beside this file
// (baseline/outage/sentry/locate/spectrum/attack/csi/sweeps/
// echo_guard/door_census/grid_down); this file wires them to their
// navigation homes per docs/NAVIGATION-ASSIGNMENTS.md via the
// feature registry (docs/FEATURE-MODULE-INTERFACE.md §4). It does not
// edit ui.cpp: tiles/screens/polls register from here, and each
// screen's Back target is the grid it was entered from, captured in
// the tile callback (the registry's documented pattern).
//
// Provenance: every feature wired here is a genuine original
// (docs/CURATED-FEATURES.md) or a Konan improvement — no upstream
// code is ported in this area; see docs/PROVENANCE.md (Lane 2 entry).
// The one adopted member, the BLE spam-flood Hunter (M73), is an
// original build inside attack.cpp (features only, never NEMO code).
//
// Dependency: engines consume observations through their observe()
// APIs. The scan-core fan-out that feeds them on device is Lane 1's
// surface (src/core); until it lands, screens render engine state
// (empty/learning states are shown honestly, never faked).

#include <lvgl.h>

#include <cstdio>
#include <cstring>

#include "app/feature_registry.h"
#include "features/blue/alert_io.h"
#include "features/blue/attack.h"
#include "features/blue/baseline.h"
#include "features/blue/csi.h"
#include "features/blue/door_census.h"
#include "features/blue/pos_census.h"
#include "features/blue/echo_guard.h"
#include "features/blue/grid_down.h"
#include "features/blue/locate.h"
#include "features/blue/outage.h"
#include "features/blue/sentry.h"
#include "features/blue/detect.h"
#include "features/blue/observe.h"
#include "features/blue/spectrum.h"
#include "features/blue/sweeps.h"
#include "features/blue/wardrive.h"
#include "features/scan/ble_scan.h"

namespace {

constexpr uint32_t kColBg = 0x10141B;
constexpr uint32_t kColTopbar = 0x0D1117;
constexpr uint32_t kColCard = 0x151B25;
constexpr uint32_t kColGhostBrd = 0x2C3646;
constexpr uint32_t kColText = 0xE8ECF1;
constexpr uint32_t kColSub = 0xC8D2E0;
constexpr uint32_t kColBlue = 0x3D9BFF;

// Return stack: tile -> hub screen -> flow-step screen must unwind
// one level per Back, so returns are pushed/popped, not overwritten.
lv_obj_t *g_return_stack[4] = {};
std::size_t g_return_depth = 0;
void push_return(lv_obj_t *scr) {
    if (g_return_depth < 4) g_return_stack[g_return_depth++] = scr;
}
lv_obj_t *pop_return() {
    return g_return_depth ? g_return_stack[--g_return_depth] : nullptr;
}

uint32_t now_s() { return lv_tick_get() / 1000; }

// ---- per-screen body formatters (engine summaries) ----
void fmt_baseline(char *b, std::size_t n) { baseline_summary("home", b, n); }
void fmt_csi(char *b, std::size_t n) { csi_summary(b, n); }
void fmt_sentry(char *b, std::size_t n) { sentry_summary(b, n); }
void fmt_watchlist(char *b, std::size_t n) { watchlist_summary(b, n); }
void fmt_locate(char *b, std::size_t n) { locate_summary(b, n, now_s()); }
void fmt_attack(char *b, std::size_t n) { attack_summary(b, n); }
void fmt_sweeps(char *b, std::size_t n) { sweeps_summary(b, n); }
void fmt_spectrum(char *b, std::size_t n) { spectrum_summary(b, n, now_s()); }
void fmt_echo(char *b, std::size_t n) { echo_summary(b, n); }
PosCensusCollector g_pos_collector;
void fmt_pos(char *b, std::size_t n) { pos_summary(b, n, g_pos_collector.records()); }
void fmt_door(char *b, std::size_t n) {
    // M374 motion/snapshot row rides the Door hub screen.
    char head[160];
    door_summary(head, sizeof(head));
    char motion[128];
    door_motion_summary(motion, sizeof(motion));
    std::snprintf(b, n, "%s\n%s", head, motion);
}
void fmt_observe(char *b, std::size_t n) {
    char main[320];
    observe_summary(main, sizeof(main));
    char viz[64];
    observe_visualizer(viz, sizeof(viz));
    char td[64];
    ObserveStats os{};
    observe_stats(os);
    tdongle_state_line(td, sizeof(td), os.packets,
                       os.packets ? 0 : kIdleAfterMs);
    std::snprintf(b, n, "%s\n%s\n%s", main, viz, td);
}
void fmt_ble_observe(char *b, std::size_t n) {
    BleObserveStats s{};
    ble_observe_stats(s);
    ble_observe_summary(b, n, s, lv_tick_get());
}
void fmt_hunt(char *b, std::size_t n) { hunt_summary(b, n); }
void fmt_pentest(char *b, std::size_t n) { pentest_summary(b, n); }
void fmt_drone(char *b, std::size_t n) { drone_summary(b, n); }
void fmt_airtag(char *b, std::size_t n) { tracker_summary(b, n); }
void fmt_wardrive(char *b, std::size_t n) { wardrive_summary(b, n); }
void fmt_recon(char *b, std::size_t n) { recon_summary(b, n); }
void fmt_apinfo(char *b, std::size_t n) { apinfo_summary(b, n); }
void fmt_grid(char *b, std::size_t n) { grid_down_summary(b, n); }
void fmt_outage(char *b, std::size_t n) { outage_summary(b, n); }
void fmt_replay(char *b, std::size_t n) {
    std::snprintf(b, n, "Replay Watch\nEnrolled: %s\nDup window: %us\nGeometry: +/-%d dB\nVerdicts carry the\nplain-language fix.",
                  echo_enrolled() ? "yes" : "no", kReplayWindowS,
                  static_cast<int>(kReplayGeometryDb));
}

struct BlueScreen {
    lv_obj_t *scr;
    lv_obj_t *body;
    void (*fmt)(char *, std::size_t);
    const char *child_id;    // flow-step screen reachable from here
    const char *child_label;
};

BlueScreen g_baseline{nullptr, nullptr, fmt_baseline, nullptr, nullptr};
BlueScreen g_csi{nullptr, nullptr, fmt_csi, nullptr, nullptr};
BlueScreen g_sentry{nullptr, nullptr, fmt_sentry, nullptr, nullptr};
BlueScreen g_watchlist{nullptr, nullptr, fmt_watchlist, nullptr, nullptr};
BlueScreen g_locate{nullptr, nullptr, fmt_locate, nullptr, nullptr};
BlueScreen g_attack{nullptr, nullptr, fmt_attack, nullptr, nullptr};
BlueScreen g_sweeps{nullptr, nullptr, fmt_sweeps, nullptr, nullptr};
BlueScreen g_spectrum{nullptr, nullptr, fmt_spectrum, nullptr, nullptr};
BlueScreen g_echo{nullptr, nullptr, fmt_echo, "replay_watch", "Replay Watch"};
BlueScreen g_door{nullptr, nullptr, fmt_door, nullptr, nullptr};
BlueScreen g_pos{nullptr, nullptr, fmt_pos, nullptr, nullptr};
BlueScreen g_grid{nullptr, nullptr, fmt_grid, "outage", "Outage Sentinel"};
BlueScreen g_outage{nullptr, nullptr, fmt_outage, nullptr, nullptr};
BlueScreen g_replay{nullptr, nullptr, fmt_replay, nullptr, nullptr};
BlueScreen g_observe{nullptr, nullptr, fmt_observe, "ap_info", "AP Info"};
BlueScreen g_ble_observe{nullptr, nullptr, fmt_ble_observe, nullptr, nullptr};
BlueScreen g_hunt{nullptr, nullptr, fmt_hunt, nullptr, nullptr};
BlueScreen g_pentest{nullptr, nullptr, fmt_pentest, nullptr, nullptr};
BlueScreen g_drone{nullptr, nullptr, fmt_drone, nullptr, nullptr};
BlueScreen g_airtag{nullptr, nullptr, fmt_airtag, nullptr, nullptr};
BlueScreen g_wardrive{nullptr, nullptr, fmt_wardrive, nullptr, nullptr};
BlueScreen g_recon{nullptr, nullptr, fmt_recon, nullptr, nullptr};
BlueScreen g_apinfo{nullptr, nullptr, fmt_apinfo, nullptr, nullptr};

BlueScreen *all_screens[] = {&g_baseline, &g_csi, &g_sentry, &g_watchlist,
                             &g_locate,   &g_attack, &g_sweeps, &g_spectrum,
                             &g_echo,     &g_door,  &g_pos,    &g_grid,   &g_outage, &g_replay,
                             &g_observe,  &g_ble_observe, &g_hunt, &g_pentest,
                             &g_drone,    &g_airtag, &g_wardrive, &g_recon, &g_apinfo};

void refresh(BlueScreen &s) {
    if (s.body == nullptr || s.fmt == nullptr) return;
    char buf[512];
    s.fmt(buf, sizeof(buf));
    lv_label_set_text(s.body, buf);
}

void back_cb(lv_event_t *) {
    lv_obj_t *target = pop_return();
    if (target != nullptr) lv_scr_load(target);
}

void child_cb(lv_event_t *e) {
    const char *id = static_cast<const char *>(lv_event_get_user_data(e));
    lv_obj_t *target = feature_screen(id);
    if (target != nullptr) {
        push_return(lv_scr_act());
        lv_scr_load(target);
        // Refresh on entry, same as go(): child screens (e.g. AP
        // Info) render live engine state, not build-time state.
        for (BlueScreen *s : all_screens) {
            if (s->scr == target) refresh(*s);
        }
    }
}

void build_screen(BlueScreen &s, const char *title) {
    lv_obj_t *scr = lv_obj_create(nullptr);
    s.scr = scr;
    lv_obj_set_style_bg_color(scr, lv_color_hex(kColBg), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(scr, lv_color_hex(kColText), 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);

    lv_obj_t *hdr = lv_obj_create(scr);
    lv_obj_set_size(hdr, lv_pct(100), 38);
    lv_obj_set_style_bg_color(hdr, lv_color_hex(kColTopbar), 0);
    lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(hdr, 0, 0);
    lv_obj_set_style_pad_all(hdr, 0, 0);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *dot = lv_obj_create(hdr);
    lv_obj_set_size(dot, 9, 9);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(kColBlue), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(dot, 0, 0);
    lv_obj_align(dot, LV_ALIGN_LEFT_MID, 12, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *t = lv_label_create(hdr);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_14, 0);
    lv_obj_align(t, LV_ALIGN_LEFT_MID, 30, 0);

    lv_obj_t *back = lv_btn_create(hdr);
    lv_obj_set_size(back, 62, 26);
    lv_obj_align(back, LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_set_style_bg_color(back, lv_color_hex(kColCard), 0);
    lv_obj_set_style_border_color(back, lv_color_hex(kColGhostBrd), 0);
    lv_obj_set_style_border_width(back, 1, 0);
    lv_obj_set_style_radius(back, 8, 0);
    lv_obj_set_style_shadow_width(back, 0, 0);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *bl = lv_label_create(back);
    lv_label_set_text(bl, "Back");
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(bl, lv_color_hex(kColSub), 0);
    lv_obj_center(bl);

    lv_obj_t *body = lv_label_create(scr);
    s.body = body;
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(body, 216);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(body, lv_color_hex(kColSub), 0);
    lv_obj_align(body, LV_ALIGN_TOP_LEFT, 12, 52);
    refresh(s);

    if (s.child_id != nullptr) {
        lv_obj_t *btn = lv_btn_create(scr);
        lv_obj_set_size(btn, 180, 34);
        lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -14);
        lv_obj_set_style_bg_color(btn, lv_color_hex(kColCard), 0);
        lv_obj_set_style_border_color(btn, lv_color_hex(kColGhostBrd), 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_radius(btn, 8, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_add_event_cb(btn, child_cb, LV_EVENT_CLICKED,
                            const_cast<char *>(s.child_id));
        lv_obj_t *cl = lv_label_create(btn);
        lv_label_set_text(cl, s.child_label);
        lv_obj_set_style_text_font(cl, &lv_font_montserrat_14, 0);
        lv_obj_center(cl);
    }
}

// M19 RING IT: a real button on the Locate screen, present ONLY
// when the current target's ecosystem supports the play-sound
// command (locate.h: FindMy / Tile). Absent — not greyed — for every
// other target, per the DECIDED scope. Visibility is re-evaluated by
// blue_poll_cb. The click emits the locate tone as confirmation; the
// play-sound transmission itself is the BLE stack's (bench-owed).
lv_obj_t *g_ring_btn = nullptr;
void ring_cb(lv_event_t *) { blue_alert_play(TONE_LOCATE_BEEP); }

void build_baseline() { build_screen(g_baseline, "Baseline"); }
void build_csi() { build_screen(g_csi, "CSI Room Sense"); }
void build_sentry() { build_screen(g_sentry, "Sentry Status"); }
void build_watchlist() { build_screen(g_watchlist, "Watchlist"); }
void build_locate() {
    build_screen(g_locate, "Locate");
    lv_obj_t *btn = lv_btn_create(g_locate.scr);
    g_ring_btn = btn;
    lv_obj_set_size(btn, 180, 34);
    lv_obj_align(btn, LV_ALIGN_BOTTOM_MID, 0, -14);
    lv_obj_set_style_bg_color(btn, lv_color_hex(kColCard), 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(kColGhostBrd), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_add_event_cb(btn, ring_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *rl = lv_label_create(btn);
    lv_label_set_text(rl, "RING IT");
    lv_obj_set_style_text_font(rl, &lv_font_montserrat_14, 0);
    lv_obj_center(rl);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_HIDDEN);  // until an eligible target
}
void build_attack() { build_screen(g_attack, "Attack-Against-You"); }
void build_sweeps() { build_screen(g_sweeps, "Guided Sweeps"); }
void build_spectrum() { build_screen(g_spectrum, "Spectrum"); }
void build_echo() { build_screen(g_echo, "Echo Guard"); }
void build_door() { build_screen(g_door, "Door Census"); }
void build_pos() { build_screen(g_pos, "Register / POS Census"); }
void build_grid() { build_screen(g_grid, "Grid-Down"); }
void build_outage() { build_screen(g_outage, "Outage Sentinel"); }
void build_replay() { build_screen(g_replay, "Replay Watch"); }
void build_observe() { build_screen(g_observe, "Observe"); }
void build_ble_observe() { build_screen(g_ble_observe, "BLE Observe"); }
void build_hunt() { build_screen(g_hunt, "Camera & Mic Hunt"); }
void build_pentest() { build_screen(g_pentest, "Pentest Hardware"); }
void build_drone() { build_screen(g_drone, "Drone Watch"); }
void build_airtag() { build_screen(g_airtag, "AirTag Sniff"); }
void build_wardrive() { build_screen(g_wardrive, "Wardriving"); }
void build_recon() { build_screen(g_recon, "Recon Missions"); }
void build_apinfo() { build_screen(g_apinfo, "AP Info"); }

void go(const char *id, lv_event_t *) {
    lv_obj_t *target = feature_screen(id);
    if (target == nullptr) return;
    push_return(lv_scr_act());
    lv_scr_load(target);
    // Refresh the destination body on entry.
    for (BlueScreen *s : all_screens) {
        if (s->scr == target) refresh(*s);
    }
}

void go_baseline_cb(lv_event_t *e) { go("baseline", e); }
void go_csi_cb(lv_event_t *e) { go("csi", e); }
void go_sentry_cb(lv_event_t *e) { go("sentry", e); }
void go_watchlist_cb(lv_event_t *e) { go("watchlist", e); }
void go_locate_cb(lv_event_t *e) { go("locate", e); }
void go_attack_cb(lv_event_t *e) { go("attack", e); }
void go_sweeps_cb(lv_event_t *e) { go("sweeps", e); }
void go_spectrum_cb(lv_event_t *e) { go("spectrum", e); }
void go_echo_cb(lv_event_t *e) { go("echo_guard", e); }
void go_door_cb(lv_event_t *e) { go("door_census", e); }
void go_pos_cb(lv_event_t *e) { go("pos_census", e); }
void go_grid_cb(lv_event_t *e) { go("grid_down", e); }
void go_observe_cb(lv_event_t *e) { go("observe", e); }
void go_ble_observe_cb(lv_event_t *e) { go("ble_observe", e); }
void go_hunt_cb(lv_event_t *e) { go("cam_hunt", e); }
void go_pentest_cb(lv_event_t *e) { go("pentest_hw", e); }
void go_drone_cb(lv_event_t *e) { go("drone_watch", e); }
void go_airtag_cb(lv_event_t *e) { go("airtag_sniff", e); }
void go_wardrive_cb(lv_event_t *e) { go("wardriving", e); }
void go_recon_cb(lv_event_t *e) { go("recon", e); }

void blue_poll_cb(lv_timer_t *) {
    lv_obj_t *act = lv_scr_act();
    for (BlueScreen *s : all_screens) {
        if (s->scr == act) refresh(*s);
    }
    // Alert outputs (CYD onboard RGB LED + speaker + light sensor,
    // bound by the platform HAL via blue_alert_bind; no-op until
    // bound): confirmed outage outranks attack alerts, which outrank
    // an active Locate. Lux is -1 until the HAL feeds real readings,
    // which leaves backlight dimming untouched.
    const uint8_t level = outage_event_active()    ? ALERT_CRITICAL
                          : attack_alert_total() > 0 ? ALERT_URGENT
                          : !locate_signal_lost(now_s()) && lv_scr_act() == g_locate.scr
                              ? ALERT_INFO
                              : ALERT_NONE;
    if (level != blue_alert_level()) blue_alert_set_level(level);
    blue_alert_tick(lv_tick_get(), -1.0f);
    // M19: RING IT exists only for ring-eligible targets.
    if (g_ring_btn != nullptr && act == g_locate.scr) {
        if (locate_ring_eligible_for_target())
            lv_obj_clear_flag(g_ring_btn, LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(g_ring_btn, LV_OBJ_FLAG_HIDDEN);
    }
}

// Tile order = NAVIGATION-ASSIGNMENTS index x 10 (the core planned
// tiles these replace carried the same orders, so grid slots hold).
const FeatureTile kTiles[] = {
    {"Baseline", "working", go_baseline_cb, false, FEATURE_GRID_BLUE, 20},
    {"CSI Room Sense", "working", go_csi_cb, false, FEATURE_GRID_BLUE, 30},
    // DECIDED (Closeout DC-1, Dec 24, 2026): this tile is the Sentry
    // STATUS surface (posture/coverage + sighting log summary), not a
    // Sentry mode entry — Sentry itself is an always-on platform layer
    // with no on/off entry point. Screen id "sentry" is unchanged.
    {"Sentry Status", "working", go_sentry_cb, false, FEATURE_GRID_BLUE, 40},
    {"Locate", "working", go_locate_cb, false, FEATURE_GRID_BLUE, 50},
    {"Spectrum", "working", go_spectrum_cb, false, FEATURE_GRID_BLUE, 60},
    {"Watchlist", "working", go_watchlist_cb, false, FEATURE_GRID_BLUE, 70},
    {"Attack-Against-You", "working", go_attack_cb, false, FEATURE_GRID_BLUE, 80},
    {"Guided Sweeps", "working", go_sweeps_cb, false, FEATURE_GRID_BLUE, 90},
    {"Echo Guard", "working", go_echo_cb, false, FEATURE_GRID_BLUE, 100},
    {"Door Census", "working", go_door_cb, false, FEATURE_GRID_BLUE, 110},
    // M674 has NO Blue-grid tile: its canonical home is Blue -> Home
    // -> Registers (NAVIGATION-ASSIGNMENTS), which renders this
    // engine's summary inline. The pos_census screen stays registered
    // and is reached from the census-family flow.
    {"Grid-Down", "working", go_grid_cb, false, FEATURE_GRID_BLUE, 120},
    // Lane 2 residual tiles (Dec 23, 2026): Observe anchor (M118),
    // BLE Observe anchor (M135), Threat Watch detectors (M25/M26/
    // M137/M109), Guard rig + missions (M86/M169).
    {"Observe", "working", go_observe_cb, false, FEATURE_GRID_BLUE, 130},
    {"BLE Observe", "working", go_ble_observe_cb, false, FEATURE_GRID_BLUE, 140},
    {"Camera & Mic Hunt", "working", go_hunt_cb, false, FEATURE_GRID_BLUE, 150},
    {"Pentest Hardware", "working", go_pentest_cb, false, FEATURE_GRID_BLUE, 160},
    {"AirTag Sniff", "working", go_airtag_cb, false, FEATURE_GRID_BLUE, 170},
    {"Drone Watch", "working", go_drone_cb, false, FEATURE_GRID_BLUE, 180},
    {"Wardriving", "working", go_wardrive_cb, false, FEATURE_GRID_BLUE, 190},
    {"Recon Missions", "working", go_recon_cb, false, FEATURE_GRID_BLUE, 200},
    // M60 Mesh sensing is PARKED Phase 2 by spec (SPEC-LOCKED +
    // FEATURE-COMPLETENESS): the tile exists only to carry that
    // honest label — planned, null callback, no screen, no sensing.
    {"Mesh Sensing", "planned", nullptr, false, FEATURE_GRID_BLUE, 210},
};

const ScreenDef kScreens[] = {
    {"baseline", &g_baseline.scr, build_baseline},
    {"csi", &g_csi.scr, build_csi},
    {"sentry", &g_sentry.scr, build_sentry},
    {"watchlist", &g_watchlist.scr, build_watchlist},
    {"locate", &g_locate.scr, build_locate},
    {"attack", &g_attack.scr, build_attack},
    {"sweeps", &g_sweeps.scr, build_sweeps},
    {"spectrum", &g_spectrum.scr, build_spectrum},
    {"echo_guard", &g_echo.scr, build_echo},
    {"door_census", &g_door.scr, build_door},
    {"pos_census", &g_pos.scr, build_pos},
    {"grid_down", &g_grid.scr, build_grid},
    {"outage", &g_outage.scr, build_outage},
    {"replay_watch", &g_replay.scr, build_replay},
    {"observe", &g_observe.scr, build_observe},
    {"ble_observe", &g_ble_observe.scr, build_ble_observe},
    {"cam_hunt", &g_hunt.scr, build_hunt},
    {"pentest_hw", &g_pentest.scr, build_pentest},
    {"drone_watch", &g_drone.scr, build_drone},
    {"airtag_sniff", &g_airtag.scr, build_airtag},
    {"wardriving", &g_wardrive.scr, build_wardrive},
    {"recon", &g_recon.scr, build_recon},
    {"ap_info", &g_apinfo.scr, build_apinfo},
};

const PollDef kPolls[] = {
    {"blue_refresh", blue_poll_cb, 1000},
};

const FeatureModule kBlueModule = {
    "blue", kTiles, CTF_ARRAY_LEN(kTiles),
    kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls),
    nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kBlueModule);

}  // namespace

// FINAL CONSOLIDATION export: the Home Registers thing screen renders
// the live POS census summary inline (see pos_census.h).
void pos_census_home_summary(char *buf, std::size_t n) {
    pos_summary(buf, n, g_pos_collector.records());
}
