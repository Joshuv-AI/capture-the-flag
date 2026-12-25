#pragma once

// LilyGO T-Display-S3 — Konan default addition.
// ESP32-S3, 1.9" 320x170 ST7789 display (8-bit parallel), 16 MB flash,
// 8 MB PSRAM, native USB, two buttons, no touch, no SD slot. The most
// popular cheap S3 display board in the ecosystem — the low-cost way
// onto the S3 capability tier.
//
// CONFIG-ONLY: HAL not ported — src/hal/lgfx_config.h has no LovyanGFX
// config for this board yet, and the UI shell is touch-first (a
// button-driven navigation path is also owed). Env exists so the board
// is on the list and capability-gated code can be developed against it.
// See docs/BOARD-ENVS.md.

#define BOARD_NAME "LilyGO T-Display-S3"

#define BOARD_HAS_DISPLAY 1
#define BOARD_DISPLAY_WIDTH 320
#define BOARD_DISPLAY_HEIGHT 170
#define BOARD_DISPLAY_ROTATION 0 // landscape, panel native

// No touch controller on this board.

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 1 // CST816S capacitive on I2C (factory demo ships CapacitiveTouch; was wrongly 0)
#define BOARD_HAS_KEYBOARD 0
#define BOARD_HAS_NATIVE_USB 1
#define BOARD_HAS_PSRAM 1
#define BOARD_HAS_5GHZ_WIFI 0 // ESP32-S3 radio is 2.4 GHz only
#define BOARD_HAS_802154 0    // S3 has no 802.15.4 radio; UART module instead
#define BOARD_HAS_SD 0        // no slot fitted; SD via SPI adapter module
#define BOARD_HAS_FPV_RX 0    // RX5808 not fitted by default
