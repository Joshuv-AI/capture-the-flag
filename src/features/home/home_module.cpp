// Home category module — LVGL adapter for home_nav (pure logic in
// home_nav.cpp). Registers ONE category tile per team grid ("Home",
// order 220) and 18 screens: home_blue / home_red category grids plus
// the 16 thing screens (8 things x 2 sides). Thing screens are views
// over the SHARED engines: where a row's engine screen already exists
// on this base the thing screen carries a button to it (Blue Locks &
// Doors -> "door_census" M54 engine; Blue Cameras -> "cam_hunt" view;
// Red Cameras -> "camera_census" shared engine view); where a sibling
// lane's row has not landed, the body states pending (home_nav
// summaries) — no per-tile scanner, no fake content.
// REWIRE POINTS for sibling lanes (they set HomeRow::engine_screen in
// home_nav.cpp and add the engine button case in engine_for() below):
//   M675 -> lighting detection lane screen, M677 -> lighting control,
//   M676/M678/M679 -> fridge lanes, M674 -> POS lane. Do not edit
//   their modules from here.
// DONE (FINAL CONSOLIDATION, Dec 24, 2026): all rewire points landed —
// M674 engine_screen="pos_census" (inline render above), M675/M677 ->
// "lights", M676/M678 -> "fridge", M679 -> "fridge_census", plus the
// thermostat/garage rows M680/M681 -> "thermostat", M682 -> "garage";
// the sibling modules' family-grid tiles were removed in the same
// pass so each row's canonical home is its Home thing screen.
#include <lvgl.h>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include "app/feature_registry.h"
#include "features/blue/door_census.h"
#include "features/blue/pos_census.h"
#include "features/home/home_nav.h"
namespace {
constexpr uint32_t kBg = 0x10141B, kTop = 0x0D1117, kCard = 0x151B25,
                   kBrd = 0x2C3646, kTxt = 0xE8ECF1, kSub = 0xC8D2E0,
                   kBlue = 0x3D9BFF, kRed = 0xFF4D5E;
struct Scr { lv_obj_t *scr = nullptr; lv_obj_t *body = nullptr; };
Scr g_cat[2];
Scr g_thing[16];
lv_obj_t *back_target(const Scr &s) {
    if (&s == &g_cat[0]) return feature_screen("blue");
    if (&s == &g_cat[1]) return feature_screen("red");
    for (int i = 0; i < 16; ++i) if (&s == &g_thing[i]) return g_cat[i / 8].scr;
    return feature_screen("home");
}
void back_cb(lv_event_t *e) {
    auto *s = static_cast<Scr *>(lv_event_get_user_data(e));
    lv_obj_t *t = back_target(*s); if (t) lv_scr_load(t);
}
void go_cb(lv_event_t *e) {
    const char *id = static_cast<const char *>(lv_event_get_user_data(e));
    lv_obj_t *t = feature_screen(id); if (t) lv_scr_load(t);
}
lv_obj_t *header(Scr &s, const char *title, uint32_t accent) {
    lv_obj_t *scr = lv_obj_create(nullptr); s.scr = scr;
    lv_obj_set_style_bg_color(scr, lv_color_hex(kBg), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(scr, lv_color_hex(kTxt), 0);
    lv_obj_set_style_border_width(scr, 0, 0); lv_obj_set_style_pad_all(scr, 0, 0);
    lv_obj_t *hdr = lv_obj_create(scr);
    lv_obj_set_size(hdr, lv_pct(100), 38);
    lv_obj_set_style_bg_color(hdr, lv_color_hex(kTop), 0);
    lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(hdr, 0, 0); lv_obj_set_style_pad_all(hdr, 0, 0);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *dot = lv_obj_create(hdr); lv_obj_set_size(dot, 9, 9);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, lv_color_hex(accent), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0); lv_obj_set_style_border_width(dot, 0, 0);
    lv_obj_align(dot, LV_ALIGN_LEFT_MID, 12, 0); lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *t = lv_label_create(hdr); lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_14, 0); lv_obj_align(t, LV_ALIGN_LEFT_MID, 30, 0);
    lv_obj_t *back = lv_btn_create(hdr); lv_obj_set_size(back, 62, 26);
    lv_obj_align(back, LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_set_style_bg_color(back, lv_color_hex(kCard), 0);
    lv_obj_set_style_border_color(back, lv_color_hex(kBrd), 0);
    lv_obj_set_style_border_width(back, 1, 0); lv_obj_set_style_radius(back, 8, 0);
    lv_obj_set_style_shadow_width(back, 0, 0);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, &s);
    lv_obj_t *bl = lv_label_create(back); lv_label_set_text(bl, "Back");
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(bl, lv_color_hex(kSub), 0); lv_obj_center(bl);
    return scr;
}
lv_obj_t *button(lv_obj_t *scr, const char *label, const char *target_id, int y) {
    lv_obj_t *btn = lv_btn_create(scr); lv_obj_set_size(btn, 200, 30);
    lv_obj_align(btn, LV_ALIGN_TOP_MID, 0, y);
    lv_obj_set_style_bg_color(btn, lv_color_hex(kCard), 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(kBrd), 0);
    lv_obj_set_style_border_width(btn, 1, 0); lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_add_event_cb(btn, go_cb, LV_EVENT_CLICKED, const_cast<char *>(target_id));
    lv_obj_t *l = lv_label_create(btn); lv_label_set_text(l, label);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0); lv_obj_center(l);
    return btn;
}
const char *engine_for(HomeSide side, const char *thing, const char **label) {
    // Only screens whose Back target is fixed (not the Blue return
    // stack) are linked by button: Blue screens' Back pops a stack
    // only their own tiles push, so Blue thing screens render their
    // engine's summary inline instead (see build_thing, Locks & Doors
    // -> door_summary()) rather than stranding the user on a screen
    // whose Back has nothing to pop.
    if (side == HOME_RED && std::strcmp(thing, "cameras") == 0) { *label = "Camera Census"; return "camera_census"; }
    // FINAL CONSOLIDATION rewire (Dec 24, 2026): the sibling engine
    // screens below are direct-load screens (no Blue return-stack
    // Back), so Home thing screens button-link them. Blue Registers
    // (pos_census) is a Blue stack screen and renders inline instead,
    // like Locks & Doors (see build_thing).
    if (std::strcmp(thing, "lights") == 0) { *label = side == HOME_BLUE ? "Lighting Census" : "Lighting Control"; return "lights"; }
    if (std::strcmp(thing, "thermostat") == 0) { *label = side == HOME_BLUE ? "Thermostat Census" : "Thermostat Control"; return "thermostat"; }
    if (side == HOME_BLUE && std::strcmp(thing, "fridge") == 0) { *label = "Fridge Census"; return "fridge_census"; }
    if (side == HOME_RED && std::strcmp(thing, "fridge") == 0) { *label = "Fridge Control"; return "fridge"; }
    if (side == HOME_RED && std::strcmp(thing, "garage") == 0) { *label = "Garage Control"; return "garage"; }
    return nullptr;
}
void build_cat(HomeSide side) {
    Scr &s = g_cat[side];
    header(s, "Home", side == HOME_BLUE ? kBlue : kRed);
    for (std::size_t i = 0; i < home_thing_count(side); ++i) {
        const HomeThing *t = home_thing_at(side, i);
        button(s.scr, t->name, t->screen_id, 48 + static_cast<int>(i) * 34);
    }
}
void build_thing(HomeSide side, std::size_t idx) {
    const HomeThing *t = home_thing_at(side, idx); if (!t) return;
    Scr &s = g_thing[(side == HOME_RED ? 8 : 0) + idx];
    header(s, t->name, side == HOME_BLUE ? kBlue : kRed);
    lv_obj_t *body = lv_label_create(s.scr); s.body = body;
    char buf[640]; home_thing_summary(side, t->id, buf, sizeof(buf));
    if (side == HOME_BLUE && std::strcmp(t->id, "registers") == 0) {
        // M674 engine renders inline (Blue stack screen, same pattern
        // as Locks & Doors): live POS census summary on this screen.
        char pos[256]; pos_census_home_summary(pos, sizeof(pos));
        char full[896]; std::snprintf(full, sizeof(full), "%s\n--- POS engine ---\n%s", buf, pos);
        lv_label_set_text(body, full);
    } else if (side == HOME_BLUE && std::strcmp(t->id, "locks_doors") == 0) {
        // Wire to the existing M54 engine directly: its live summary
        // renders on this thing screen (detection up top).
        char door[256]; door_summary(door, sizeof(door));
        char full[896]; std::snprintf(full, sizeof(full), "%s\n--- Door engine ---\n%s", buf, door);
        lv_label_set_text(body, full);
    } else {
        lv_label_set_text(body, buf);
    }
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP); lv_obj_set_width(body, 216);
    lv_obj_set_style_text_font(body, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(body, lv_color_hex(kSub), 0);
    lv_obj_align(body, LV_ALIGN_TOP_LEFT, 12, 52);
    const char *label = nullptr; const char *eng = engine_for(side, t->id, &label);
    if (eng) button(s.scr, label, eng, 272);
}
void build_home_blue() { build_cat(HOME_BLUE); }
void build_home_red() { build_cat(HOME_RED); }
#define THING_BUILD(fn, side, idx) void fn() { build_thing(side, idx); }
THING_BUILD(b_b_fridge, HOME_BLUE, 0) THING_BUILD(b_b_therm, HOME_BLUE, 1)
THING_BUILD(b_b_lights, HOME_BLUE, 2) THING_BUILD(b_b_garage, HOME_BLUE, 3)
THING_BUILD(b_b_locks, HOME_BLUE, 4) THING_BUILD(b_b_cams, HOME_BLUE, 5)
THING_BUILD(b_b_remotes, HOME_BLUE, 6) THING_BUILD(b_b_regs, HOME_BLUE, 7)
THING_BUILD(b_r_fridge, HOME_RED, 0) THING_BUILD(b_r_therm, HOME_RED, 1)
THING_BUILD(b_r_lights, HOME_RED, 2) THING_BUILD(b_r_garage, HOME_RED, 3)
THING_BUILD(b_r_locks, HOME_RED, 4) THING_BUILD(b_r_cams, HOME_RED, 5)
THING_BUILD(b_r_remotes, HOME_RED, 6) THING_BUILD(b_r_regs, HOME_RED, 7)
void go_home_blue_cb(lv_event_t *) { lv_obj_t *t = feature_screen("home_blue"); if (t) lv_scr_load(t); }
void go_home_red_cb(lv_event_t *) { lv_obj_t *t = feature_screen("home_red"); if (t) lv_scr_load(t); }
const FeatureTile kTiles[] = {
    {"Home", "working", go_home_blue_cb, false, FEATURE_GRID_BLUE, 220},
    {"Home", "working", go_home_red_cb, false, FEATURE_GRID_RED, 220},
};
const ScreenDef kScreens[] = {
    {"home_blue", &g_cat[0].scr, build_home_blue},
    {"home_red", &g_cat[1].scr, build_home_red},
    {"home_blue_fridge", &g_thing[0].scr, b_b_fridge},
    {"home_blue_thermostat", &g_thing[1].scr, b_b_therm},
    {"home_blue_lights", &g_thing[2].scr, b_b_lights},
    {"home_blue_garage", &g_thing[3].scr, b_b_garage},
    {"home_blue_locks_doors", &g_thing[4].scr, b_b_locks},
    {"home_blue_cameras", &g_thing[5].scr, b_b_cams},
    {"home_blue_remotes", &g_thing[6].scr, b_b_remotes},
    {"home_blue_registers", &g_thing[7].scr, b_b_regs},
    {"home_red_fridge", &g_thing[8].scr, b_r_fridge},
    {"home_red_thermostat", &g_thing[9].scr, b_r_therm},
    {"home_red_lights", &g_thing[10].scr, b_r_lights},
    {"home_red_garage", &g_thing[11].scr, b_r_garage},
    {"home_red_locks_doors", &g_thing[12].scr, b_r_locks},
    {"home_red_cameras", &g_thing[13].scr, b_r_cams},
    {"home_red_remotes", &g_thing[14].scr, b_r_remotes},
    {"home_red_registers", &g_thing[15].scr, b_r_regs},
};
const FeatureModule kHomeModule = {
    "home", kTiles, CTF_ARRAY_LEN(kTiles), kScreens, CTF_ARRAY_LEN(kScreens),
    nullptr, 0, nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kHomeModule);
}  // namespace
