#pragma once

// Generic ESP32 DevKit (esp32dev) — Konan default addition.
// Classic ESP32, no display/touch/SD fitted. Headless sensor/adapter node:
// the cheapest, most-owned classic ESP32 board; features run through the
// serial/phone surfaces and adapter modules on the breakout pins.
// Hardware truths: 2.4 GHz WiFi/BT only, no native USB, 4 MB flash.
//
// CONFIG-ONLY: HAL not ported — src/hal/lgfx_config.h has no LovyanGFX
// config for this board yet (it is headless; it needs a no-display HAL
// path, not a panel config). Env exists so the board is on the list and
// capability-gated code can be developed against it. See docs/BOARD-ENVS.md.

#define BOARD_NAME "ESP32 DevKit (generic)"

#define BOARD_HAS_DISPLAY 0
#define BOARD_DISPLAY_WIDTH 0
#define BOARD_DISPLAY_HEIGHT 0
#define BOARD_DISPLAY_ROTATION 0

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 0
#define BOARD_HAS_KEYBOARD 0
#define BOARD_HAS_NATIVE_USB 0
#define BOARD_HAS_PSRAM 0
#define BOARD_HAS_5GHZ_WIFI 0
#define BOARD_HAS_802154 0 // no native 802.15.4 radio; UART module instead
#define BOARD_HAS_SD 0     // no slot fitted; SD via SPI adapter module
#define BOARD_HAS_FPV_RX 0 // RX5808 not fitted by default
