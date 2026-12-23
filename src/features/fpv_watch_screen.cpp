// FPV Watch screen — extracted from src/app/ui.cpp by Lane 5
// (Dec 23, 2026) per docs/FEATURE-MODULE-INTERFACE.md transition rule:
// the screen builder AND its module record moved together into the
// feature's own directory area. Behavior unchanged from the ui.cpp
// version (sweep status, RSSI bar, lock list with trend pills, poll).
#include <lvgl.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "app/feature_registry.h"
#include "app/ui_style.h"
#include "features/fpv_watch.h"

using namespace ui_style;

namespace {

lv_obj_t *scr_fpv;
lv_obj_t *fpv_status;
lv_obj_t *fpv_bar;
lv_obj_t *fpv_list;

void go_fpv_cb(lv_event_t *) {
    lv_scr_load(scr_fpv);
    fpv_watch_start();
}
void go_red_stop_fpv_cb(lv_event_t *) {
    fpv_watch_stop();
    lv_obj_t *red = feature_screen("red");
    if (red != nullptr) lv_scr_load(red);
}

// Refresh the FPV screen from sweep snapshots (UI core, via LVGL timer).
// The list is rebuilt only when the snapshot actually changed — cleaning
// and rebuilding it every 500 ms regardless made it flicker, reset its
// scroll, and could swallow a tap mid-press.
void fpv_poll_cb(lv_timer_t *) {
    if (lv_scr_act() != scr_fpv) return;
    FpvLock locks[8];
    std::size_t n = fpv_watch_snapshot(locks, 8);
    if (!fpv_watch_sweep_done()) {
        lv_label_set_text(fpv_status, "sweeping 5.8 GHz grid...");
        return;
    }
    static uint32_t prev_sig = 0xFFFFFFFFu;
    uint32_t sig = static_cast<uint32_t>(n);
    for (std::size_t i = 0; i < n; ++i) {
        sig = sig * 131u + locks[i].channel.freq_mhz;
        sig = sig * 131u + locks[i].rssi_pct;
        sig = sig * 131u + static_cast<uint8_t>(locks[i].trend);
    }
    if (sig == prev_sig) return;
    prev_sig = sig;
    lv_obj_clean(fpv_list);
    if (n == 0) {
        lv_label_set_text(fpv_status, "no FPV video found - still sweeping");
        lv_bar_set_value(fpv_bar, 0, LV_ANIM_OFF);
        return;
    }
    char buf[96];
    std::snprintf(buf, sizeof(buf), "LOCK %c%u %u MHz - %s", locks[0].channel.band,
                  locks[0].channel.index, locks[0].channel.freq_mhz,
                  locks[0].trend > 3 ? "approaching" : locks[0].trend < -3 ? "leaving" : "steady");
    lv_label_set_text(fpv_status, buf);
    lv_bar_set_value(fpv_bar, locks[0].rssi_pct, LV_ANIM_OFF);
    for (std::size_t i = 0; i < n; ++i) {
        char line[64];
        std::snprintf(line, sizeof(line), "%c%u  %u MHz\n%u%%", locks[i].channel.band,
                      locks[i].channel.index, locks[i].channel.freq_mhz, locks[i].rssi_pct);
        lv_obj_t *btn = lv_list_add_btn(fpv_list, nullptr, line);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        style_list_btn(btn);
        lv_obj_t *chip = lv_label_create(btn);
        lv_label_set_text(chip, locks[i].trend > 3 ? "approaching"
                                : locks[i].trend < -3 ? "leaving" : "steady");
        lv_obj_set_style_text_font(chip, &lv_font_montserrat_14, 0);
        lv_obj_set_style_bg_color(chip, C(0x12283F), 0);
        lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(chip, C(kColBlue), 0);
        lv_obj_set_style_border_color(chip, C(0x1D4E79), 0);
        lv_obj_set_style_border_width(chip, 1, 0);
        lv_obj_set_style_radius(chip, 6, 0);
        lv_obj_set_style_pad_left(chip, 6, 0);
        lv_obj_set_style_pad_right(chip, 6, 0);
        lv_obj_set_style_pad_top(chip, 2, 0);
        lv_obj_set_style_pad_bottom(chip, 2, 0);
        lv_obj_add_flag(chip, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_align(chip, LV_ALIGN_RIGHT_MID, -8, 0);
    }
}

void build_fpv() {
    scr_fpv = lv_obj_create(nullptr);
    style_screen(scr_fpv);
    make_header(scr_fpv, "FPV Watch", kColAmber, go_red_stop_fpv_cb);

    fpv_status = lv_label_create(scr_fpv);
    lv_label_set_text(fpv_status, "starting sweep...");
    lv_obj_set_style_text_font(fpv_status, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(fpv_status, C(kColAmber), 0);
    lv_obj_set_pos(fpv_status, 10, 50);
    lv_obj_set_width(fpv_status, 220);
    lv_label_set_long_mode(fpv_status, LV_LABEL_LONG_WRAP);

    fpv_bar = lv_bar_create(scr_fpv);
    lv_obj_set_size(fpv_bar, 220, 22);
    lv_obj_set_pos(fpv_bar, 10, 108);
    lv_bar_set_range(fpv_bar, 0, 100);
    lv_obj_set_style_bg_color(fpv_bar, C(kColBorder), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(fpv_bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(fpv_bar, 7, LV_PART_MAIN);
    lv_obj_set_style_bg_color(fpv_bar, C(kColAmber), LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_color(fpv_bar, C(kColOrange), LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_dir(fpv_bar, LV_GRAD_DIR_HOR, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(fpv_bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(fpv_bar, 7, LV_PART_INDICATOR);

    fpv_list = lv_list_create(scr_fpv);
    lv_obj_set_size(fpv_list, lv_pct(100), 182);
    lv_obj_set_y(fpv_list, 132);
    style_list(fpv_list);
}

const FeatureTile kFpvTiles[] = {
    {"FPV Watch", "working", go_fpv_cb, true, FEATURE_GRID_RED, 30},
};
const ScreenDef kFpvScreens[] = {
    {"fpv", &scr_fpv, build_fpv},
};
const PollDef kFpvPolls[] = {
    {"fpv", fpv_poll_cb, 500},
};
const FeatureModule kFpvModule = {
    "fpv_watch", kFpvTiles, CTF_ARRAY_LEN(kFpvTiles),
    kFpvScreens, CTF_ARRAY_LEN(kFpvScreens),
    kFpvPolls, CTF_ARRAY_LEN(kFpvPolls),
    nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kFpvModule);

}  // namespace
