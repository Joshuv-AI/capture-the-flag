#include "hold_confirm.h"

namespace {

struct HoldState {
    lv_obj_t *bar;
    lv_timer_t *timer;
    hold_confirm_cb_t cb;
    int32_t hold_ms;
    int32_t elapsed_ms;
    bool pressing;
    bool fired;
};

constexpr int32_t kStepMs = 30;

void tick_cb(lv_timer_t *timer) {
    auto *st = static_cast<HoldState *>(timer->user_data);
    if (st->pressing) {
        if (st->elapsed_ms < st->hold_ms) st->elapsed_ms += kStepMs;
    } else {
        if (st->elapsed_ms > 0) st->elapsed_ms -= kStepMs * 2; // drains faster than it fills
    }
    if (st->elapsed_ms < 0) st->elapsed_ms = 0;
    if (st->elapsed_ms > st->hold_ms) st->elapsed_ms = st->hold_ms;
    lv_bar_set_value(st->bar, (st->elapsed_ms * 100) / st->hold_ms, LV_ANIM_OFF);

    if (st->pressing && !st->fired && st->elapsed_ms >= st->hold_ms) {
        st->fired = true;
        if (st->cb != nullptr) st->cb();
    }
    if (!st->pressing && st->elapsed_ms == 0) st->fired = false;
}

void event_cb(lv_event_t *e) {
    auto *st = static_cast<HoldState *>(lv_event_get_user_data(e));
    const lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_PRESSED) {
        st->pressing = true;
    } else if (code == LV_EVENT_RELEASED || code == LV_EVENT_PRESS_LOST) {
        st->pressing = false;
    }
}

} // namespace

lv_obj_t *hold_confirm_create(lv_obj_t *parent, const char *label,
                              uint32_t hold_ms, hold_confirm_cb_t on_confirmed) {
    auto *st = new HoldState();
    st->cb = on_confirmed;
    st->hold_ms = static_cast<int32_t>(hold_ms);
    st->elapsed_ms = 0;
    st->pressing = false;
    st->fired = false;

    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_width(btn, lv_pct(90));
    lv_obj_add_event_cb(btn, event_cb, LV_EVENT_ALL, st);

    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, label);
    lv_obj_align(lbl, LV_ALIGN_TOP_MID, 0, 2);

    st->bar = lv_bar_create(btn);
    lv_obj_set_size(st->bar, lv_pct(90), 10);
    lv_obj_align(st->bar, LV_ALIGN_BOTTOM_MID, 0, -2);
    lv_bar_set_range(st->bar, 0, 100);
    lv_bar_set_value(st->bar, 0, LV_ANIM_OFF);

    st->timer = lv_timer_create(tick_cb, kStepMs, st);
    return btn;
}
