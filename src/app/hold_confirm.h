#pragma once

#include <lvgl.h>

// Hold-to-confirm widget stub (UI craft rule: Red Team / destructive actions
// arm only on a press-and-hold that fills, and drain back if released early).
//
// Creates a button containing a progress bar. While pressed, the bar fills
// over the hold duration; on release it drains back. When the fill completes,
// on_confirmed fires exactly once. Nothing executes before full confirmation.

typedef void (*hold_confirm_cb_t)(void);

lv_obj_t *hold_confirm_create(lv_obj_t *parent, const char *label,
                              uint32_t hold_ms, hold_confirm_cb_t on_confirmed);
