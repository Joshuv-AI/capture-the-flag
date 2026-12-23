#pragma once

// SIM-ONLY diagnostic configuration for allocation tracking.
// Identical to the product include/lv_conf.h EXCEPT the LVGL custom
// allocator points at the instrumented wrappers in ../hw_track.cpp
// instead of plain malloc/free/realloc. This exists because the
// LVGL monitor's max_used proved unreliable in the sim build (it
// read a constant 35,138 across an entire session — see
// docs/STRESS-TESTS.md, UI Simulation Lane); wrapping the allocator
// LVGL actually calls gives exact live-byte and high-water numbers.
// Never ship this config: it is a measurement instrument.

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 1

#define LV_MEM_CUSTOM 1
#define LV_MEM_CUSTOM_INCLUDE "hw_track.h"
#define LV_MEM_CUSTOM_ALLOC hw_alloc
#define LV_MEM_CUSTOM_FREE hw_free
#define LV_MEM_CUSTOM_REALLOC hw_realloc
#define LV_MEM_SIZE (96U * 1024U)

#define LV_FONT_MONTSERRAT_14 1
#define LV_FONT_MONTSERRAT_20 1
#define LV_FONT_MONTSERRAT_28 1
#define LV_FONT_DEFAULT &lv_font_montserrat_14

#define LV_USE_LOG 0
#define LV_USE_ASSERT_NULL 1
#define LV_USE_ASSERT_MALLOC 1
