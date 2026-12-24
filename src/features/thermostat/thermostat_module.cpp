// Thermostat module (M680 Census + M681 Control) — registry adapter.
// The ONLY LVGL file in this area; all logic lives in the LVGL-free
// engines beside this file (thermostat_census / thermostat_control).
//
// NAV (lane/nav-home-category @ 120624b): Blue -> Home -> Thermostat
// is M680's home; Red -> Home -> Thermostat is M681's tile. Both are
// sections of the ONE Thermostat screen: Home section, then the
// commercial/building section, then control (own thermostats only).
// INTEGRATION STEP (noted, not done here): the Home category grids
// are being built by the sibling nav lane and are NOT on this base
// (lane/merge-staging @ 967ff5e) yet, so both tiles register in the
// family locations that exist on this base — the Thermostat tile on
// the Blue grid beside the other censuses, the control tile on the
// Red grid — and rewire to the Home grids when the nav lane lands.

#include <lvgl.h>

#include <cstdio>
#include <cstring>

#include "app/feature_registry.h"
#include "features/thermostat/thermostat_census.h"
#include "features/thermostat/thermostat_control.h"

namespace {

lv_obj_t *g_thermostat_scr = nullptr;
lv_obj_t *g_thermostat_body = nullptr;

// Platform-fed state (scan-core / adapter seams bind these on
// device; defaults are the honest empty states).
ThermostatCensus g_census{};
bool g_zigbee_adapter_present = false;
bool g_mstp_adapter_present = false;

void refresh_thermostat() {
    if (g_thermostat_body == nullptr) return;
    std::size_t home = 0, building = 0;
    for (std::size_t i = 0; i < g_census.count; ++i) {
        if (g_census.records[i].section == TSECTION_BUILDING)
            ++building;
        else
            ++home;
    }
    ThermostatGate gate =
        thermostat_gate(g_zigbee_adapter_present, g_mstp_adapter_present);
    char buf[640];
    std::snprintf(
        buf, sizeof(buf),
        "Thermostat Census (M680)\nHome: %u  Building: %u\n"
        "Zigbee channel: %s%s\nBACnet MS/TP: %s%s\n\n%s\n\n%s",
        static_cast<unsigned>(home), static_cast<unsigned>(building),
        gate.zigbee_enabled ? "on" : "off",
        gate.zigbee_grayed ? " (needs an 802.15.4 sensor)" : "",
        gate.bacnet_mstp_enabled ? "on" : "off",
        gate.bacnet_mstp_grayed ? " (needs a serial building-bus sensor)" : "",
        thermostat_limit_text(), thermostat_hap_limits_text());
    lv_label_set_text(g_thermostat_body, buf);
}

void build_thermostat() {
    g_thermostat_scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(g_thermostat_scr, lv_color_hex(0x10141B), 0);
    lv_obj_t *title = lv_label_create(g_thermostat_scr);
    lv_label_set_text(title, "Thermostat");
    lv_obj_set_style_text_color(title, lv_color_hex(0xE8ECF1), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 8);
    g_thermostat_body = lv_label_create(g_thermostat_scr);
    lv_label_set_long_mode(g_thermostat_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(g_thermostat_body, 300);
    lv_obj_set_style_text_color(g_thermostat_body, lv_color_hex(0xC8D2E0), 0);
    lv_obj_align(g_thermostat_body, LV_ALIGN_TOP_LEFT, 10, 40);
    // M681 control section lives below the census on this screen
    // (Red -> Home -> Thermostat flow): scope/read-back rules are the
    // engine's (thermostat_control.h), the buttons bind on device.
    lv_obj_t *ctl = lv_label_create(g_thermostat_scr);
    lv_label_set_text(ctl, "Control (M681): own thermostats only, "
                           "verified by read-back");
    lv_obj_set_style_text_color(ctl, lv_color_hex(0xC8D2E0), 0);
    lv_obj_align(ctl, LV_ALIGN_BOTTOM_LEFT, 10, -10);
    refresh_thermostat();
}

void go_thermostat_cb(lv_event_t *) {
    lv_obj_t *target = feature_screen("thermostat");
    if (target == nullptr) return;
    refresh_thermostat();
    lv_scr_load(target);
}

const FeatureTile kTiles[] = {
    // Blue family location until the Home grid lands; see header note.
    {"Thermostat", "working", go_thermostat_cb, false, FEATURE_GRID_BLUE, 120},
    // M681 control tile: Red family location until Red -> Home lands.
    {"Thermostat", "working", go_thermostat_cb, false, FEATURE_GRID_RED, 120},
};

const ScreenDef kScreens[] = {
    {"thermostat", &g_thermostat_scr, build_thermostat},
};

const FeatureModule kThermostatModule = {
    "thermostat", kTiles, CTF_ARRAY_LEN(kTiles),
    kScreens, CTF_ARRAY_LEN(kScreens),
    nullptr, 0, nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kThermostatModule);

}  // namespace
