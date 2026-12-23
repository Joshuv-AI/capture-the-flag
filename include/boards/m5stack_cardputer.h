#pragma once

// M5Stack Cardputer — named in the task short list (Cardputer-class).
// ESP32-S3, 1.14" 240x135 ST7789 display, full QWERTY keyboard, microSD
// slot, native USB, IR emitter. Bruce's flagship board and the ecosystem's
// keyboard-input class: text entry (search, watchlist names, beacon
// compose) gates on BOARD_HAS_KEYBOARD, not on this board's name.
// No touchscreen — navigation is key-driven on this board.
//
// CONFIG-ONLY: HAL not ported — src/hal/lgfx_config.h has no LovyanGFX
// config for this board yet, and the UI shell is touch-first (a key-driven
// navigation path is also owed). Env exists so the board is on the list
// and capability-gated code can be developed against it.
// See docs/BOARD-ENVS.md.

#define BOARD_NAME "M5Stack Cardputer"

#define BOARD_HAS_DISPLAY 1
#define BOARD_DISPLAY_WIDTH 240
#define BOARD_DISPLAY_HEIGHT 135
#define BOARD_DISPLAY_ROTATION 0 // landscape, panel native

// No touch controller on this board.

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 0
#define BOARD_HAS_KEYBOARD 1
#define BOARD_HAS_NATIVE_USB 1
#define BOARD_HAS_PSRAM 0 // ESP32-S3FN8: 8 MB flash, no PSRAM
#define BOARD_HAS_5GHZ_WIFI 0 // ESP32-S3 radio is 2.4 GHz only
#define BOARD_HAS_802154 0    // S3 has no 802.15.4 radio; UART module instead
#define BOARD_HAS_SD 1        // microSD slot on the side
#define BOARD_HAS_FPV_RX 0    // RX5808 not fitted by default
