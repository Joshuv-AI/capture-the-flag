#pragma once

// Minimal LVGL 8.3 configuration for the scaffold. Options not defined here
// take LVGL's built-in defaults (lv_conf_internal.h).

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 1

// Heap-backed LVGL memory (Fix F-1, docs/STRESS-TESTS.md). ui_init
// alone needs 58,528 B, but the built-in static pool cannot grow to
// fit: at the original 48 KB the device link had only 1,352 B of
// dram0_0_seg slack (link overflows measured: 47,800 B at a 96 KB
// static pool, 15,032 B at 64 KB), so the static-pool ceiling is
// ~49 KB — below demand at any setting. LVGL therefore allocates
// from the runtime heap (malloc/free/realloc), which has ~255 KB
// free at boot against the 58.5 KB measured startup demand.
// LV_MEM_SIZE is unused with LV_MEM_CUSTOM 1; it is kept at the
// 96 KB budget the heap must satisfy, as documentation.
#define LV_MEM_CUSTOM 1
#define LV_MEM_CUSTOM_INCLUDE <stdlib.h>
#define LV_MEM_CUSTOM_ALLOC malloc
#define LV_MEM_CUSTOM_FREE free
#define LV_MEM_CUSTOM_REALLOC realloc
#define LV_MEM_SIZE (96U * 1024U)

#define LV_FONT_MONTSERRAT_12 1
#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 1
#define LV_USE_ASSERT_MALLOC 1
