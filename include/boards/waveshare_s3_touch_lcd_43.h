#pragma once

// Waveshare ESP32-S3-Touch-LCD-4.3 — Konan default addition.
// ESP32-S3, 4.3" 800x480 RGB LCD, GT911 capacitive touch (I2C), 16 MB
// flash, 8 MB PSRAM, microSD slot, native USB. The large-display S3 on
// the list: the dashboard / spectrum / census surfaces get real room
// here, and it is the natural wall/desk unit for Grid-Down surfaces.
//
// CONFIG-ONLY: HAL not ported — src/hal/lgfx_config.h has no LovyanGFX
// config for this board yet (RGB-panel timing + GT911 wiring are owed).
// Env exists so the board is on the list and capability-gated code can
// be developed against it. See docs/BOARD-ENVS.md.

#define BOARD_NAME "Waveshare ESP32-S3 Touch LCD 4.3"

#define BOARD_HAS_DISPLAY 1
#define BOARD_DISPLAY_WIDTH 800
#define BOARD_DISPLAY_HEIGHT 480
#define BOARD_DISPLAY_ROTATION 0 // landscape, panel native

// Capacitive touch is I2C (GT911) — no BOARD_TOUCH_* SPI pins; touch
// wiring belongs to this board's future lgfx_config.h entry.

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 1
#define BOARD_HAS_KEYBOARD 0
#define BOARD_HAS_NATIVE_USB 1
#define BOARD_HAS_PSRAM 1
#define BOARD_HAS_5GHZ_WIFI 0 // ESP32-S3 radio is 2.4 GHz only
#define BOARD_HAS_802154 0    // S3 has no 802.15.4 radio; UART module instead
#define BOARD_HAS_SD 1        // microSD slot on the board
#define BOARD_HAS_FPV_RX 0    // RX5808 not fitted by default
