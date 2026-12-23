#pragma once

#include <lvgl.h>

#include <cstdint>

// Shared presentation helpers for the UI shell and feature screens.
// Extracted from ui.cpp (Wave: Lane 5, Dec 23, 2026) per
// docs/FEATURE-MODULE-INTERFACE.md §3: feature screen builders that
// live in src/features/<area>/ consume these instead of copy-pasting
// the design-token styling. Presentation only — no behavior.

namespace ui_style {

// Design tokens (UI polish pass): dark theme — near-black blue-grey
// screens, darker top bar with a colored status dot, card rows with
// hairline borders, navy tiles on Blue, dark-red tiles on Red.
constexpr uint32_t kColBg = 0x10141B;
constexpr uint32_t kColTopbar = 0x0D1117;
constexpr uint32_t kColBorder = 0x232A36;
constexpr uint32_t kColCard = 0x151B25;
constexpr uint32_t kColCardPress = 0x1B2330;
constexpr uint32_t kColGhostBrd = 0x2C3646;
constexpr uint32_t kColText = 0xE8ECF1;
constexpr uint32_t kColSub = 0xC8D2E0;
constexpr uint32_t kColMuted = 0x8B94A3;
constexpr uint32_t kColBlue = 0x3D9BFF;
constexpr uint32_t kColTileBlueBg = 0x12283F;
constexpr uint32_t kColTileBlueBrd = 0x1D4E79;
constexpr uint32_t kColTileRedBg = 0x1A1216;
constexpr uint32_t kColTileRedBrd = 0x3A1F28;
constexpr uint32_t kColAmber = 0xFBBF24;
constexpr uint32_t kColOrange = 0xFB923C;
constexpr uint32_t kColRed = 0xEF4444;
constexpr uint32_t kColGreen = 0x4ADE80;

lv_color_t C(uint32_t hex);

void style_screen(lv_obj_t *scr);
void style_list_btn(lv_obj_t *btn);
void style_list(lv_obj_t *list);
void style_msgbox(lv_obj_t *box);

// Design top bar: darker band, hairline bottom border, colored status
// dot + title on the left, ghost Back button on the right.
lv_obj_t *make_header(lv_obj_t *scr, const char *title, uint32_t dot_hex,
                      lv_event_cb_t back_cb);

// A grid tile. Planned features are shown but clearly marked: a tile
// that does nothing says so (null cb = no action).
lv_obj_t *make_tile(lv_obj_t *parent, const char *name, const char *state,
                    lv_event_cb_t cb, bool red);

// A simple full-width action button row (label centered), card styled.
lv_obj_t *make_button(lv_obj_t *parent, const char *label, lv_event_cb_t cb,
                      void *user_data = nullptr);

// A plain label with the shell's standard text styling.
lv_obj_t *make_label(lv_obj_t *parent, const char *text, uint32_t color,
                     const lv_font_t *font = nullptr);

}  // namespace ui_style
