#pragma once

// M5Stack CoreS3 — named in the task short list (ESP32-S3 class).
// ESP32-S3, 2.0" 320x240 ILI9342C capacitive touch (FT6336, I2C),
// 16 MB flash, 8 MB PSRAM, microSD slot, native USB. The current M5Stack
// flagship: lifts the classic-ESP32 limits (native USB -> BadUSB-class
// features, PSRAM headroom) while keeping the Core form factor.
//
// CONFIG-ONLY: HAL not ported — src/hal/lgfx_config.h has no LovyanGFX
// config for this board yet. Env exists so the board is on the list and
// capability-gated code can be developed against it. See docs/BOARD-ENVS.md.

#define BOARD_NAME "M5Stack CoreS3"

#define BOARD_HAS_DISPLAY 1
#define BOARD_DISPLAY_WIDTH 320
#define BOARD_DISPLAY_HEIGHT 240
#define BOARD_DISPLAY_ROTATION 0 // landscape, panel native

// Capacitive touch is I2C (FT6336) — no BOARD_TOUCH_* SPI pins; touch
// wiring belongs to this board's future lgfx_config.h entry.

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 1
#define BOARD_HAS_KEYBOARD 0
#define BOARD_HAS_NATIVE_USB 1
#define BOARD_HAS_PSRAM 1
#define BOARD_HAS_5GHZ_WIFI 0 // ESP32-S3 radio is 2.4 GHz only
#define BOARD_HAS_802154 0    // S3 has no 802.15.4 radio; UART module instead
#define BOARD_HAS_SD 1        // microSD slot on the CoreS3 base
#define BOARD_HAS_FPV_RX 0    // RX5808 not fitted by default
