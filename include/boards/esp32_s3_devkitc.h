#pragma once

// ESP32-S3-DevKitC-1 (generic) — Konan default addition.
// ESP32-S3, no display/touch/SD fitted, native USB. The generic S3
// development board: adapter/module development (CC1101, PN532, LoRa,
// RX5808) on the modern radio tier without a panel in the way.
//
// CONFIG-ONLY: HAL not ported — src/hal/lgfx_config.h has no LovyanGFX
// config for this board yet (it is headless; it needs a no-display HAL
// path, not a panel config). Env exists so the board is on the list and
// capability-gated code can be developed against it. See docs/BOARD-ENVS.md.

#define BOARD_NAME "ESP32-S3 DevKitC-1"

#define BOARD_HAS_DISPLAY 0
#define BOARD_DISPLAY_WIDTH 0
#define BOARD_DISPLAY_HEIGHT 0
#define BOARD_DISPLAY_ROTATION 0

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 0
#define BOARD_HAS_KEYBOARD 0
#define BOARD_HAS_NATIVE_USB 1
// PSRAM depends on the fitted module (WROOM-1 N8R2/N8R8 have it, N8 does
// not). Default 0 = the safe assumption; set to 1 in a local variant
// header once the module on the bench is known.
#define BOARD_HAS_PSRAM 0
#define BOARD_HAS_5GHZ_WIFI 0 // ESP32-S3 radio is 2.4 GHz only
#define BOARD_HAS_802154 0    // S3 has no 802.15.4 radio; UART module instead
#define BOARD_HAS_SD 0        // no slot fitted; SD via SPI adapter module
#define BOARD_HAS_FPV_RX 0    // RX5808 not fitted by default
