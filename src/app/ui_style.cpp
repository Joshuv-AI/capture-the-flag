#include "ui_style.h"

#include <cstring>

namespace ui_style {

lv_color_t C(uint32_t hex) { return lv_color_hex(hex); }

void style_screen(lv_obj_t *scr) {
    lv_obj_set_style_bg_color(scr, C(kColBg), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(scr, C(kColText), 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
}

void style_list_btn(lv_obj_t *btn) {
    lv_obj_set_style_bg_color(btn, C(kColCard), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn, C(kColCardPress), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, C(kColBorder), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 9, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_text_color(btn, C(kColText), 0);
    lv_obj_set_style_pad_all(btn, 8, 0);
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(btn); ++i) {
        lv_obj_t *ch = lv_obj_get_child(btn, i);
        if (lv_obj_get_class(ch) == &lv_label_class)
            lv_obj_set_style_text_color(ch, C(kColText), 0);
    }
}

void style_list(lv_obj_t *list) {
    lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(list, 0, 0);
    lv_obj_set_style_pad_all(list, 8, 0);
    lv_obj_set_style_pad_row(list, 6, 0);
    lv_obj_set_style_bg_color(list, C(kColBorder), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_SCROLLBAR);
}

void style_msgbox(lv_obj_t *box) {
    lv_obj_set_style_bg_color(box, C(kColCard), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(box, C(kColBorder), 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_radius(box, 12, 0);
    lv_obj_t *stack[16];
    int sp = 0;
    stack[sp++] = box;
    while (sp > 0) {
        lv_obj_t *o = stack[--sp];
        for (uint32_t i = 0; i < lv_obj_get_child_cnt(o) && sp < 16; ++i) {
            lv_obj_t *ch = lv_obj_get_child(o, i);
            if (lv_obj_get_class(ch) == &lv_label_class) {
                lv_obj_set_style_text_color(ch, C(kColText), 0);
            } else if (lv_obj_get_class(ch) == &lv_btn_class) {
                lv_obj_set_style_bg_color(ch, C(kColBorder), 0);
                lv_obj_set_style_bg_opa(ch, LV_OPA_COVER, 0);
                lv_obj_set_style_border_color(ch, C(kColGhostBrd), 0);
                lv_obj_set_style_border_width(ch, 1, 0);
                lv_obj_set_style_radius(ch, 8, 0);
                lv_obj_set_style_shadow_width(ch, 0, 0);
            }
            stack[sp++] = ch;
        }
    }
}

lv_obj_t *make_header(lv_obj_t *scr, const char *title, uint32_t dot_hex, lv_event_cb_t back_cb) {
    lv_obj_t *hdr = lv_obj_create(scr);
    lv_obj_set_size(hdr, lv_pct(100), 38);
    lv_obj_set_style_bg_color(hdr, C(kColTopbar), 0);
    lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(hdr, C(kColBorder), 0);
    lv_obj_set_style_border_width(hdr, 1, 0);
    lv_obj_set_style_border_side(hdr, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_radius(hdr, 0, 0);
    lv_obj_set_style_pad_all(hdr, 0, 0);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *dot = lv_obj_create(hdr);
    lv_obj_set_size(dot, 9, 9);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, C(dot_hex), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(dot, 0, 0);
    lv_obj_set_style_pad_all(dot, 0, 0);
    lv_obj_align(dot, LV_ALIGN_LEFT_MID, 12, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *t = lv_label_create(hdr);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(t, C(kColText), 0);
    lv_obj_align(t, LV_ALIGN_LEFT_MID, 30, 0);

    lv_obj_t *back = lv_btn_create(hdr);
    lv_obj_set_size(back, 62, 26);
    lv_obj_align(back, LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_set_style_bg_color(back, C(kColCard), 0);
    lv_obj_set_style_bg_opa(back, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(back, C(kColGhostBrd), 0);
    lv_obj_set_style_border_width(back, 1, 0);
    lv_obj_set_style_radius(back, 8, 0);
    lv_obj_set_style_shadow_width(back, 0, 0);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *bl = lv_label_create(back);
    lv_label_set_text(bl, "Back");
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(bl, C(kColSub), 0);
    lv_obj_center(bl);
    return hdr;
}

lv_obj_t *make_tile(lv_obj_t *parent, const char *name, const char *state,
                    lv_event_cb_t cb, bool red) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 104, 74);
    lv_obj_set_style_bg_color(btn, C(red ? kColTileRedBg : kColTileBlueBg), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn, C(kColCardPress), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, C(red ? kColTileRedBrd : kColTileBlueBrd), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    if (cb != nullptr) lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *n = lv_label_create(btn);
    lv_label_set_text(n, name);
    lv_label_set_long_mode(n, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(n, 96);
    lv_obj_set_style_text_align(n, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(n, C(kColText), 0);
    lv_obj_align(n, LV_ALIGN_TOP_MID, 0, 4);

    lv_obj_t *s = lv_label_create(btn);
    lv_label_set_text(s, state);
    lv_obj_set_style_text_font(s, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s, C(std::strcmp(state, "working") == 0 ? kColGreen : kColMuted), 0);
    lv_obj_align(s, LV_ALIGN_BOTTOM_MID, 0, -4);
    return btn;
}

lv_obj_t *make_button(lv_obj_t *parent, const char *label, lv_event_cb_t cb, void *user_data) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 220, 36);
    lv_obj_set_style_bg_color(btn, C(kColCard), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn, C(kColCardPress), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, C(kColBorder), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 9, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    if (cb != nullptr) lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, user_data);
    lv_obj_t *l = lv_label_create(btn);
    lv_label_set_text(l, label);
    lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(l, C(kColText), 0);
    lv_obj_set_width(l, 204);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    lv_obj_center(l);
    return btn;
}

lv_obj_t *make_label(lv_obj_t *parent, const char *text, uint32_t color, const lv_font_t *font) {
    lv_obj_t *l = lv_label_create(parent);
    lv_label_set_text(l, text);
    lv_obj_set_style_text_color(l, C(color), 0);
    if (font != nullptr) lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_width(l, 220);
    lv_label_set_long_mode(l, LV_LABEL_LONG_WRAP);
    return l;
}

}  // namespace ui_style
