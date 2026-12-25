// Minimal LVGL v8 stub for HOST SYNTAX-ONLY compilation of feature
// modules (smoke gate, Konan lane). Declarations only — never linked,
// never shipped; device/sim builds use the real LVGL. Surface covers
// the API modules actually use (as of Dec 24, 2026: style setters,
// align, ticks, events with user data, flex basics, fonts 10-20).
#pragma once
#include <cstddef>
#include <cstdint>

typedef struct _lv_obj_t lv_obj_t;
typedef struct _lv_timer_t lv_timer_t;
typedef int16_t lv_coord_t;
typedef struct { uint32_t full; } lv_color_t;
typedef struct { int dummy; } lv_font_t;
typedef struct { int dummy; } lv_event_t;
typedef void (*lv_event_cb_t)(lv_event_t *);
typedef void (*lv_timer_cb_t)(lv_timer_t *);

enum { LV_LABEL_LONG_WRAP = 4, LV_OPA_COVER = 255, LV_OPA_TRANSP = 0 };
enum {
    LV_ALIGN_DEFAULT = 0, LV_ALIGN_TOP_LEFT, LV_ALIGN_TOP_MID, LV_ALIGN_TOP_RIGHT,
    LV_ALIGN_LEFT_MID, LV_ALIGN_CENTER, LV_ALIGN_RIGHT_MID,
    LV_ALIGN_BOTTOM_LEFT, LV_ALIGN_BOTTOM_MID, LV_ALIGN_BOTTOM_RIGHT
};
enum { LV_EVENT_ALL = 0, LV_EVENT_CLICKED, LV_EVENT_PRESSING, LV_EVENT_RELEASED };
constexpr int LV_RADIUS_CIRCLE = 0x7FFF;
enum { LV_DIR_VER = 1, LV_SCROLLBAR_MODE_AUTO = 2 };
enum { LV_OBJ_FLAG_SCROLLABLE = 1, LV_OBJ_FLAG_HIDDEN = 2 };

extern const lv_font_t lv_font_montserrat_10;
extern const lv_font_t lv_font_montserrat_12;
extern const lv_font_t lv_font_montserrat_14;
extern const lv_font_t lv_font_montserrat_16;
extern const lv_font_t lv_font_montserrat_20;

lv_obj_t *lv_obj_create(lv_obj_t *parent);
lv_obj_t *lv_label_create(lv_obj_t *parent);
lv_obj_t *lv_btn_create(lv_obj_t *parent);
lv_obj_t *lv_list_create(lv_obj_t *parent);
lv_obj_t *lv_obj_get_child(lv_obj_t *obj, int32_t id);
uint32_t lv_obj_get_child_cnt(lv_obj_t *obj);
#include <cstdio>
lv_obj_t *lv_list_add_btn(lv_obj_t *list, const char *icon, const char *txt);
void lv_obj_set_x(lv_obj_t *obj, int x);
void lv_obj_set_y(lv_obj_t *obj, int y);
lv_obj_t *lv_bar_create(lv_obj_t *parent);
lv_obj_t *lv_msgbox_create(lv_obj_t *parent, const char *title,
                           const char *text, const char **btns, bool add_close);
void lv_label_set_text(lv_obj_t *obj, const char *text);
void lv_label_set_long_mode(lv_obj_t *obj, int mode);
void lv_obj_del(lv_obj_t *obj);
void lv_obj_clean(lv_obj_t *obj);
void lv_obj_set_pos(lv_obj_t *obj, int x, int y);
void lv_obj_set_size(lv_obj_t *obj, int w, int h);
void lv_obj_set_width(lv_obj_t *obj, int w);
void lv_obj_set_height(lv_obj_t *obj, int h);
void lv_obj_align(lv_obj_t *obj, int align, int x_ofs, int y_ofs);
void lv_obj_center(lv_obj_t *obj);
void lv_obj_add_flag(lv_obj_t *obj, int flag);
void lv_obj_clear_flag(lv_obj_t *obj, int flag);
void lv_obj_set_style_text_font(lv_obj_t *obj, const lv_font_t *font, int sel);
void lv_obj_set_style_text_color(lv_obj_t *obj, lv_color_t color, int sel);
void lv_obj_set_style_text_opa(lv_obj_t *obj, int opa, int sel);
void lv_obj_set_style_bg_color(lv_obj_t *obj, lv_color_t color, int sel);
void lv_obj_set_style_bg_opa(lv_obj_t *obj, int opa, int sel);
void lv_obj_set_style_border_width(lv_obj_t *obj, int w, int sel);
void lv_obj_set_style_border_color(lv_obj_t *obj, lv_color_t color, int sel);
void lv_obj_set_style_pad_all(lv_obj_t *obj, int pad, int sel);
void lv_obj_set_style_pad_row(lv_obj_t *obj, int pad, int sel);
void lv_obj_set_style_pad_column(lv_obj_t *obj, int pad, int sel);
void lv_obj_set_style_radius(lv_obj_t *obj, int radius, int sel);
lv_obj_t *lv_scr_act(void);
void lv_scr_load(lv_obj_t *scr);
uint32_t lv_tick_get(void);
void *lv_event_get_user_data(lv_event_t *e);
lv_obj_t *lv_event_get_target(lv_event_t *e);
lv_color_t lv_color_hex(uint32_t hex);
int lv_pct(int pct);
void lv_obj_set_scroll_dir(lv_obj_t *obj, int dir);
void lv_obj_set_style_shadow_width(lv_obj_t *obj, int w, int sel);
void lv_obj_set_style_shadow_opa(lv_obj_t *obj, int opa, int sel);
void lv_obj_add_event_cb(lv_obj_t *obj, lv_event_cb_t cb, int filter,
                         void *user_data);
void lv_obj_set_style_arc_color(lv_obj_t *obj, lv_color_t color, int sel);
void lv_obj_set_style_arc_width(lv_obj_t *obj, int w, int sel);
void lv_obj_set_style_line_width(lv_obj_t *obj, int w, int sel);
void lv_obj_set_style_line_color(lv_obj_t *obj, lv_color_t color, int sel);
lv_obj_t *lv_timer_create(lv_timer_cb_t cb, uint32_t period, void *user_data);
lv_obj_t *lv_arc_create(lv_obj_t *parent);
void lv_arc_set_rotation(lv_obj_t *arc, uint16_t rot);
void lv_arc_set_bg_angles(lv_obj_t *arc, uint16_t start, uint16_t end);
void lv_arc_set_value(lv_obj_t *arc, int32_t v);
void lv_obj_set_style_arc_opa(lv_obj_t *obj, int opa, int sel);
lv_obj_t *lv_layer_top(void);
typedef struct { int32_t x1, y1, x2, y2; } lv_area_t;
void lv_obj_get_coords(lv_obj_t *obj, lv_area_t *area);
lv_coord_t lv_obj_get_x(lv_obj_t *obj);
lv_coord_t lv_obj_get_y(lv_obj_t *obj);
#define LV_OPA_70 178
#define LV_HOR_RES 240
#define LV_VER_RES 320
uint16_t lv_arc_get_value(const lv_obj_t *arc);