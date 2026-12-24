// Lighting module (M675 Census + M677 Control) — registry adapter.
// The ONLY LVGL file in this area; all logic lives in the LVGL-free
// engines beside this file (lighting_census / lighting_control).
//
// NAV (lane/nav-home-category @ 120624b): Blue -> Home -> Lights is
// M675's home (detection up top on the screen); Red -> Home -> Lights
// is M677's tile (own-light control section on the same screen).
// INTEGRATION STEP: DONE by the FINAL CONSOLIDATION lane (Dec 24,
// 2026) — the Home grids are the canonical homes; see kTiles note.

#include <lvgl.h>

#include <cstdio>
#include <cstring>

#include "app/feature_registry.h"
#include "features/lighting/lighting_census.h"
#include "features/lighting/lighting_control.h"

namespace {

lv_obj_t *g_lights_scr = nullptr;
lv_obj_t *g_lights_body = nullptr;

// Platform-fed state (scan-core / adapter seams bind these on
// device; defaults are the honest empty states).
LightingCensus g_census{};
bool g_adapter_present = false;

void refresh_lights() {
    if (g_lights_body == nullptr) return;
    char buf[512];
    LightingGate gate = lighting_gate(g_adapter_present);
    std::snprintf(
        buf, sizeof(buf),
        "Lighting Census (M675)\n%u found\nZigbee/Thread channel: %s%s\n\n%s",
        static_cast<unsigned>(g_census.count),
        gate.zigbee_channel_enabled ? "on" : "off",
        gate.zigbee_channel_grayed ? " (needs an 802.15.4 sensor)" : "",
        lighting_limit_text());
    lv_label_set_text(g_lights_body, buf);
}

void build_lights() {
    g_lights_scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(g_lights_scr, lv_color_hex(0x10141B), 0);
    lv_obj_t *title = lv_label_create(g_lights_scr);
    lv_label_set_text(title, "Lights");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE8ECF1), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    g_lights_body = lv_label_create(g_lights_scr);
    lv_label_set_long_mode(g_lights_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(g_lights_body, 300);
    lv_obj_set_style_text_color(g_lights_body, lv_color_hex(0xC8D2E0), 0);
    lv_obj_align(g_lights_body, LV_ALIGN_TOP_LEFT, 10, 40);
    // M677 control section lives below the census on this screen
    // (Red -> Home -> Lights flow): scope/read-back rules are the
    // engine's (lighting_control.h), the buttons bind on device.
    lv_obj_t *ctl = lv_label_create(g_lights_scr);
    lv_label_set_text(ctl, "Control (M677): own lights only, "
                           "verified by read-back");
    lv_obj_set_style_text_color(ctl, lv_color_hex(0xC8D2E0), 0);
    lv_obj_align(ctl, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    refresh_lights();
}

void go_lights_cb(lv_event_t *) {
    lv_obj_t *target = feature_screen("lights");
    if (target == nullptr) return;
    refresh_lights();
    lv_scr_load(target);
}

// FINAL CONSOLIDATION (Dec 24, 2026): NO family-grid tiles — M675's
// canonical home is Blue -> Home -> Lights and M677's is Red -> Home
// -> Lights (NAVIGATION-ASSIGNMENTS); the Home thing screens link
// this screen. go_lights_cb is kept for the module's own callers.
const FeatureTile kTiles[] = {};

const ScreenDef kScreens[] = {
    {"lights", &g_lights_scr, build_lights},
};

const FeatureModule kLightingModule = {
    "lighting", kTiles, CTF_ARRAY_LEN(kTiles),
    kScreens, CTF_ARRAY_LEN(kScreens),
    nullptr, 0, nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kLightingModule);

}  // namespace
