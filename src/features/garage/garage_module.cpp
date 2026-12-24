// Garage module (M682 Control + the M54 home-context view) —
// registry adapter. The ONLY LVGL file in this area; all logic lives
// in the LVGL-free engine beside this file (garage_control).
//
// NAV (lane/nav-home-category @ 120624b + the thermostat/garage prep
// nav addendum): Red -> Home -> Garage is M682's tile (own-opener
// control). Blue -> Home -> Garage is a home-context VIEW over the
// existing M54 Door Census — no new census line is registered here;
// the Blue tile opens this screen's census-view section, whose data
// is the M54 door screen's (the platform binds the M54 summary).
// INTEGRATION STEP (noted, not done here): the Home category grids
// are being built by the sibling nav lane and are NOT on this base
// (lane/merge-staging @ 967ff5e) yet, so both tiles register in the
// family locations that exist on this base — the Blue tile on the
// Blue grid beside Door Census, the control tile on the Red grid —
// and rewire to Red -> Home / Blue -> Home when the nav lane lands.
// Orders leave gaps for that move.

#include <lvgl.h>

#include <cstdio>
#include <cstring>

#include "app/feature_registry.h"
#include "features/garage/garage_control.h"

namespace {

lv_obj_t *g_garage_scr = nullptr;
lv_obj_t *g_garage_body = nullptr;

// Platform-fed state (adapter seam binds these on device; defaults
// are the honest empty states).
GarageOwnSet g_own{};
bool g_adapter_present = false;

void refresh_garage() {
    if (g_garage_body == nullptr) return;
    char buf[640];
    GarageGate gate = garage_gate(g_adapter_present);
    std::snprintf(
        buf, sizeof(buf),
        "Garage (M682 control / M54 view)\n"
        "%u own opener(s) paired\n"
        "Wired opener channels: %s%s\n"
        "OpenGarage LAN channel: %s\n\n%s",
        static_cast<unsigned>(g_own.count),
        gate.ratgdo_enabled ? "on" : "off",
        gate.ratgdo_grayed ? " (needs a wired opener adapter)" : "",
        gate.opengarage_enabled ? "on" : "off",
        garage_limit_text());
    lv_label_set_text(g_garage_body, buf);
}

void build_garage() {
    g_garage_scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(g_garage_scr, lv_color_hex(0x10141B), 0);
    lv_obj_t *title = lv_label_create(g_garage_scr);
    lv_label_set_text(title, "Garage");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE8ECF1), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    g_garage_body = lv_label_create(g_garage_scr);
    lv_label_set_long_mode(g_garage_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(g_garage_body, 300);
    lv_obj_set_style_text_color(g_garage_body, lv_color_hex(0xC8D2E0), 0);
    lv_obj_align(g_garage_body, LV_ALIGN_TOP_LEFT, 10, 40);
    // Control section (Red -> Home -> Garage flow): scope and
    // read-back rules are the engine's (garage_control.h); the
    // buttons bind on device.
    lv_obj_t *ctl = lv_label_create(g_garage_scr);
    lv_label_set_text(ctl, "Control (M682): own openers only, "
                           "verified by read-back");
    lv_obj_set_style_text_color(ctl, lv_color_hex(0xC8D2E0), 0);
    lv_obj_align(ctl, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    refresh_garage();
}

void go_garage_cb(lv_event_t *) {
    lv_obj_t *target = feature_screen("garage");
    if (target == nullptr) return;
    refresh_garage();
    lv_scr_load(target);
}

const FeatureTile kTiles[] = {
    // Blue family location: the M54 home-context VIEW tile (no new
    // census line). Order beside Door Census until Home lands.
    {"Garage", "working", go_garage_cb, false, FEATURE_GRID_BLUE, 120},
    // M682 control tile: Red family location until Red -> Home lands.
    {"Garage", "working", go_garage_cb, false, FEATURE_GRID_RED, 120},
};

const ScreenDef kScreens[] = {
    {"garage", &g_garage_scr, build_garage},
};

const FeatureModule kGarageModule = {
    "garage", kTiles, CTF_ARRAY_LEN(kTiles),
    kScreens, CTF_ARRAY_LEN(kScreens),
    nullptr, 0, nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kGarageModule);

}  // namespace
