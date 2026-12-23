#pragma once

// Minimal LVGL 8.3 configuration for the scaffold. Options not defined here
// take LVGL's built-in defaults (lv_conf_internal.h).

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 1

#define LV_MEM_CUSTOM 0
#define LV_MEM_SIZE (256U * 1024U)  // SIM DIAGNOSTIC ONLY — built-in-pool config used to measure ui_init pool demand; product config (include/lv_conf.h) is heap-backed since the F-1 fix.

#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 1
#define LV_USE_ASSERT_MALLOC 1
