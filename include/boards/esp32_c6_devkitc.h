#pragma once

// ESP32-C6-DevKitC-1 — named in the task short list (802.15.4).
// ESP32-C6: WiFi 6 (2.4 GHz), BLE 5, and a NATIVE 802.15.4 radio —
// Zigbee/Thread smart-home census + network mapping and the runnable
// home for Minino-class features without a UART module (docs/ADAPTERS.md
// calls a C6 variant the strongest single board-path argument). Single
// core, no display/touch/SD fitted, native USB (USB-Serial/JTAG).
//
// CONFIG-ONLY: HAL not ported — src/hal/lgfx_config.h has no LovyanGFX
// config for this board yet (it is headless; it needs a no-display HAL
// path, not a panel config). Env exists so the board is on the list and
// capability-gated code can be developed against it. See docs/BOARD-ENVS.md.

#define BOARD_NAME "ESP32-C6 DevKitC-1"

#define BOARD_HAS_DISPLAY 0
#define BOARD_DISPLAY_WIDTH 0
#define BOARD_DISPLAY_HEIGHT 0
#define BOARD_DISPLAY_ROTATION 0

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 0
#define BOARD_HAS_KEYBOARD 0
#define BOARD_HAS_NATIVE_USB 1
#define BOARD_HAS_PSRAM 0
#define BOARD_HAS_5GHZ_WIFI 0 // C6 WiFi is 2.4 GHz only
#define BOARD_HAS_802154 1    // native 802.15.4 (Zigbee/Thread) radio
#define BOARD_HAS_SD 0        // no slot fitted; SD via SPI adapter module
#define BOARD_HAS_FPV_RX 0    // RX5808 not fitted by default
