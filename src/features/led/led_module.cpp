// LED lane registry adapter — the ONLY LVGL file in this area.
// Registers the two Settings surfaces for the semantic LED language
// (docs/FEATURE-MODULE-INTERFACE.md §4):
//   "led_legend" — Settings legend: mirrors the LIVE LED state in
//                  plain words (state name + meaning + colour /
//                  pattern / brightness), refreshed by a PollDef.
//   "led_test"   — LED test / calibration: steps through every
//                  colour and pattern so the bench can verify the
//                  board header's pin->colour config table.
// Plus the SettingDef entries the Settings shell enumerates
// (led.enabled, led.night_dim). No tiles: these are Settings
// surfaces, not grid features. All LED logic lives in the LVGL-free
// led_service.cpp beside this file; this file only renders it.

#include <lvgl.h>

#include <cstdio>

#include "app/feature_registry.h"
#include "app/ui_style.h"
#include "features/led/led_service.h"

namespace {

using namespace ui_style;

lv_obj_t *scr_legend = nullptr;
lv_obj_t *scr_test = nullptr;
lv_obj_t *legend_body = nullptr;
lv_obj_t *test_body = nullptr;

void back_cb(lv_event_t *) {
    lv_obj_t *home = feature_screen("home");
    if (home != nullptr) lv_scr_load(home);
}

lv_obj_t *build_shell(const char *title, uint32_t dot_hex) {
    lv_obj_t *scr = lv_obj_create(nullptr);
    style_screen(scr);
    make_header(scr, title, dot_hex, back_cb);
    return scr;
}

void refresh_legend() {
    if (legend_body == nullptr) return;
    const LedState s = led_current_state();
    const LedRender r = led_render_for(s, led_current_proximity());
    char buf[512];
    std::snprintf(buf, sizeof(buf),
                  "Now: %s\n%s\nColour: %s - Pattern: %s - Brightness: %u%%\n\n"
                  "Colour = category:\nblue = Blue Team, red = danger,\n"
                  "green = all-clear, amber = caution,\n"
                  "purple = mesh, white = system.\n\n"
                  "Pattern = urgency:\nsteady = state, slow breathe = no action,\n"
                  "slow pulse = worth a look,\nfast pulse = act now,\n"
                  "strobe = active attack only.",
                  led_state_name(s), led_state_meaning(s), led_colour_name(r.colour),
                  led_pattern_name(r.pattern),
                  static_cast<unsigned>(r.brightness_pct));
    lv_label_set_text(legend_body, buf);
}

void refresh_test() {
    if (test_body == nullptr) return;
    char buf[320];
    if (led_cal_active()) {
        const LedCalStep &step = led_cal_step(led_cal_index());
        std::snprintf(buf, sizeof(buf),
                      "Step %u of %u\n%s\n\n"
                      "Check the board LED shows exactly this.\n"
                      "If a colour is wrong, the pin->colour\n"
                      "config in the board header is wrong\n"
                      "(audit item 19) - fix the config,\nnever the feature code.",
                      static_cast<unsigned>(led_cal_index() + 1),
                      static_cast<unsigned>(led_cal_step_count()), step.label);
    } else {
        std::snprintf(buf, sizeof(buf),
                      "LED test is not running.\n\n"
                      "Tap Start Test, then Next Step to walk\n"
                      "every colour and pattern, one at a time.\n"
                      "The bench checks each step against the\n"
                      "board's real LED colours.");
    }
    lv_label_set_text(test_body, buf);
}

void build_legend() {
    scr_legend = build_shell("LED Legend", kColGreen);
    legend_body = make_label(scr_legend, "", kColSub, &lv_font_montserrat_12);
    lv_label_set_long_mode(legend_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(legend_body, 216);
    lv_obj_align(legend_body, LV_ALIGN_TOP_LEFT, 12, 52);
    refresh_legend();
}

void start_cb(lv_event_t *) {
    led_cal_begin();
    refresh_test();
}
void next_cb(lv_event_t *) {
    led_cal_next();
    refresh_test();
}
void stop_cb(lv_event_t *) {
    led_cal_stop();
    refresh_test();
}

void build_test() {
    scr_test = build_shell("LED Test", kColAmber);
    test_body = make_label(scr_test, "", kColSub, &lv_font_montserrat_12);
    lv_label_set_long_mode(test_body, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(test_body, 216);
    lv_obj_align(test_body, LV_ALIGN_TOP_LEFT, 12, 52);
    lv_obj_t *start = make_button(scr_test, "Start Test", start_cb);
    lv_obj_align(start, LV_ALIGN_BOTTOM_MID, 0, -92);
    lv_obj_set_width(start, 180);
    lv_obj_t *next = make_button(scr_test, "Next Step", next_cb);
    lv_obj_align(next, LV_ALIGN_BOTTOM_MID, 0, -52);
    lv_obj_set_width(next, 180);
    lv_obj_t *stop = make_button(scr_test, "Stop Test", stop_cb);
    lv_obj_align(stop, LV_ALIGN_BOTTOM_MID, 0, -12);
    lv_obj_set_width(stop, 180);
    refresh_test();
}

void led_poll_cb(lv_timer_t *) {
    // Live legend: the label always mirrors the service's effective
    // state. (The pattern engine itself is driven by blue_alert_tick
    // via alert_io's delegation, on the Blue poll's cadence.)
    if (lv_scr_act() == scr_legend) refresh_legend();
    if (lv_scr_act() == scr_test) refresh_test();
}

int32_t get_enabled() { return led_enabled() ? 1 : 0; }
void set_enabled(int32_t v) { led_set_enabled(v != 0); }
int32_t get_night_dim() { return led_night_dim() ? 1 : 0; }
void set_night_dim(int32_t v) { led_set_night_dim(v != 0); }

const ScreenDef kScreens[] = {
    {"led_legend", &scr_legend, build_legend},
    {"led_test", &scr_test, build_test},
};

const PollDef kPolls[] = {
    {"led_legend_refresh", led_poll_cb, 500},
};

const SettingDef kSettings[] = {
    {"led.enabled", "Status Light (LED)", get_enabled, set_enabled},
    {"led.night_dim", "LED night auto-dim", get_night_dim, set_night_dim},
};

const FeatureModule kLedModule = {
    "led", nullptr, 0,
    kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls),
    nullptr, 0,
    kSettings, CTF_ARRAY_LEN(kSettings),
};
CTF_REGISTER_MODULE(kLedModule);

}  // namespace
