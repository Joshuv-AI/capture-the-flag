// Lane 6 registry adapter — the only LVGL file in this area.
// Registers one status screen ("upg_status") that renders the Dec 24
// upgrade blocks' adapter state in the platform's gray-out language
// (general sensor-type words only), plus SettingDef bench toggles for
// adapter presence. Real auto-detect drivers replace these state
// variables at bench time; the logic they feed lives in upgrades.cpp.
#include <lvgl.h>
#include <cstdio>
#include "app/feature_registry.h"
#include "app/ui_style.h"
#include "features/upgrades/upgrades.h"

namespace {
using namespace ui_style;
lv_obj_t* scr_status = nullptr;
lv_obj_t* body = nullptr;
bool g_ld2450 = false, g_cc1101 = false, g_nrf = false, g_blaster = false;

void back_cb(lv_event_t*) {
  lv_obj_t* home = feature_screen("home");
  if (home) lv_scr_load(home);
}
void refresh() {
  if (!body) return;
  char buf[640];
  auto line = [&](const char* name, const char* label) { return label ? label : "live"; };
  upgrades::NrfSniffer s{}; s.dongle_present = g_nrf;
  std::snprintf(buf, sizeof buf,
      "Dec 24 upgrades\n\n"
      "Room Sense radar: %s\n"
      "KARR sub-GHz: %s\n"
      "BLE sniffer node: %s\n"
      "IR blaster module: %s\n\n"
      "Sub-GHz protocols: %u\n"
      "Cell scan: receive-only\n"
      "Flock DB mode: offline-ready",
      line("ld", upgrades::adapter_label(g_ld2450, "needs a motion radar sensor")),
      line("karr", upgrades::karr_subghz_label(g_cc1101)),
      line("nrf", upgrades::nrf_label(s)),
      line("ir", upgrades::adapter_label(g_blaster, "needs a high-power IR module")),
      (unsigned)upgrades::subghz_protocol_count());
  lv_label_set_text(body, buf);
}
void build_status() {
  scr_status = lv_obj_create(nullptr);
  style_screen(scr_status);
  make_header(scr_status, "Upgrade Status", kColBlue, back_cb);
  body = make_label(scr_status, "", kColSub, &lv_font_montserrat_12);
  lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
  lv_obj_set_width(body, 216);
  lv_obj_align(body, LV_ALIGN_TOP_LEFT, 12, 52);
  refresh();
}
void poll_cb(lv_timer_t*) { refresh(); }

int32_t get_ld() { return g_ld2450; } void set_ld(int32_t v) { g_ld2450 = v != 0; }
int32_t get_cc() { return g_cc1101; } void set_cc(int32_t v) { g_cc1101 = v != 0; }
int32_t get_nrf() { return g_nrf; } void set_nrf(int32_t v) { g_nrf = v != 0; }
int32_t get_ir() { return g_blaster; } void set_ir(int32_t v) { g_blaster = v != 0; }

const ScreenDef kScreens[] = {{"upg_status", &scr_status, build_status}};
const PollDef kPolls[] = {{"upg_status_poll", poll_cb, 2000}};
const SettingDef kSettings[] = {
    {"upg.ld2450_present", "Room Sense radar attached", get_ld, set_ld},
    {"upg.cc1101_present", "Sub-GHz sensor attached", get_cc, set_cc},
    {"upg.nrf_present", "BLE sniffer adapter attached", get_nrf, set_nrf},
    {"upg.ir_blaster_present", "High-power IR module attached", get_ir, set_ir},
};
const FeatureModule kUpgradesModule = {
    "upgrades", nullptr, 0,
    kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls),
    nullptr, 0,
    kSettings, CTF_ARRAY_LEN(kSettings),
};
CTF_REGISTER_MODULE(kUpgradesModule);
}  // namespace
