#pragma once

// Board selection: exactly one BOARD_* macro is defined per PlatformIO env.
// Every board header exposes the same contract (display geometry, touch pins,
// capability flags) so HAL and app code never hard-code a specific board.
// Features gate on the BOARD_HAS_* capability flags, never on board names.
// Board list + per-env compile status: docs/BOARD-ENVS.md.

#if defined(BOARD_CYD_2432S028)
#include "boards/cyd_2432s028.h"
#elif defined(BOARD_ESP32_DEVKIT)
#include "boards/esp32_devkit.h"
#elif defined(BOARD_M5STACK_CORE2)
#include "boards/m5stack_core2.h"
#elif defined(BOARD_M5STACK_CORES3)
#include "boards/m5stack_cores3.h"
#elif defined(BOARD_M5STACK_CARDPUTER)
#include "boards/m5stack_cardputer.h"
#elif defined(BOARD_LILYGO_T_DISPLAY_S3)
#include "boards/lilygo_t_display_s3.h"
#elif defined(BOARD_WAVESHARE_S3_TOUCH_LCD_43)
#include "boards/waveshare_s3_touch_lcd_43.h"
#elif defined(BOARD_ESP32_S3_DEVKITC)
#include "boards/esp32_s3_devkitc.h"
#elif defined(BOARD_ESP32_C6_DEVKITC)
#include "boards/esp32_c6_devkitc.h"
#elif defined(BOARD_ESP32_C5_DEVKITC)
#include "boards/esp32_c5_devkitc.h"
#else
#error "No board selected: define a BOARD_* macro in the PlatformIO env."
#endif
