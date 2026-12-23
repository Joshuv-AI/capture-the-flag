// ATM Malware Wall screen — extracted from src/app/ui.cpp by Lane 5
// (Dec 23, 2026) per docs/FEATURE-MODULE-INTERFACE.md transition rule:
// the screen builder AND its module record moved together into the
// feature's own directory area. Behavior unchanged from the ui.cpp
// version (family list, tag pills, profile msgbox).
#include <lvgl.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "app/feature_registry.h"
#include "app/ui_style.h"
#include "features/atm_wall.h"

using namespace ui_style;

namespace {

lv_obj_t *scr_atm;

void load_screen_red() {
    lv_obj_t *red = feature_screen("red");
    if (red != nullptr) lv_scr_load(red);
}
void go_red_cb(lv_event_t *) { load_screen_red(); }
void go_atm_cb(lv_event_t *) { lv_scr_load(scr_atm); }

void atm_family_cb(lv_event_t *e) {
    const auto idx = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    if (idx >= kAtmFamilyCount) return;
    const AtmFamily &f = kAtmFamilies[idx];
    char body[384];
    std::snprintf(body, sizeof(body), "First seen %s - %s\n\n%s", f.first_seen, f.tag, f.summary);
    lv_obj_t *box = lv_msgbox_create(nullptr, f.name, body, nullptr, true);
    style_msgbox(box);
    lv_obj_center(box);
}

void build_atm() {
    scr_atm = lv_obj_create(nullptr);
    style_screen(scr_atm);
    make_header(scr_atm, "ATM Malware Wall", kColRed, go_red_cb);

    lv_obj_t *sub = lv_label_create(scr_atm);
    char buf[80];
    std::snprintf(buf, sizeof(buf), "%d sample indicators - %u families - intel only",
                  kAtmWallSampleRecords, static_cast<unsigned>(kAtmFamilyCount));
    lv_label_set_text(sub, buf);
    lv_obj_set_style_text_color(sub, C(kColMuted), 0);
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(sub, 10, 48);
    lv_obj_set_width(sub, 220);
    lv_label_set_long_mode(sub, LV_LABEL_LONG_WRAP);

    lv_obj_t *list = lv_list_create(scr_atm);
    lv_obj_set_size(list, lv_pct(100), 238);
    lv_obj_set_y(list, 78);
    style_list(list);
    for (std::size_t i = 0; i < kAtmFamilyCount; ++i) {
        const AtmFamily &f = kAtmFamilies[i];
        char line[96];
        std::snprintf(line, sizeof(line), "%s\nFirst seen %.4s", f.name, f.first_seen);
        lv_obj_t *btn = lv_list_add_btn(list, nullptr, line);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        style_list_btn(btn);

        lv_obj_t *chip = lv_label_create(btn);
        lv_label_set_text(chip, f.tag);
        lv_obj_set_style_text_font(chip, &lv_font_montserrat_14, 0);
        uint32_t chip_bg = 0x12283F, chip_fg = kColBlue, chip_brd = 0x1D4E79;
        if (std::strcmp(f.tag, "JACKPOT") == 0) {
            chip_bg = 0x4A1220; chip_fg = kColRed; chip_brd = 0x7A2436;
        } else if (std::strcmp(f.tag, "CARD DATA") == 0) {
            chip_bg = 0x3A2B07; chip_fg = kColAmber; chip_brd = 0x92600A;
        }
        lv_obj_set_style_bg_color(chip, C(chip_bg), 0);
        lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(chip, C(chip_fg), 0);
        lv_obj_set_style_border_color(chip, C(chip_brd), 0);
        lv_obj_set_style_border_width(chip, 1, 0);
        lv_obj_set_style_radius(chip, 6, 0);
        lv_obj_set_style_pad_left(chip, 6, 0);
        lv_obj_set_style_pad_right(chip, 6, 0);
        lv_obj_set_style_pad_top(chip, 2, 0);
        lv_obj_set_style_pad_bottom(chip, 2, 0);
        lv_obj_add_flag(chip, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_align(chip, LV_ALIGN_RIGHT_MID, -8, -11);

        lv_obj_add_event_cb(btn, atm_family_cb, LV_EVENT_CLICKED,
                            reinterpret_cast<void *>(static_cast<std::uintptr_t>(i)));
    }
}

const FeatureTile kAtmTiles[] = {
    {"ATM Wall", "working", go_atm_cb, false, FEATURE_GRID_RED, 10},
};
const ScreenDef kAtmScreens[] = {
    {"atm", &scr_atm, build_atm},
};
const FeatureModule kAtmModule = {
    "atm_wall", kAtmTiles, CTF_ARRAY_LEN(kAtmTiles),
    kAtmScreens, CTF_ARRAY_LEN(kAtmScreens),
    nullptr, 0, nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kAtmModule);

}  // namespace
