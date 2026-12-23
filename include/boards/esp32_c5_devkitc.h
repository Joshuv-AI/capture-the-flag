#pragma once

// ESP32-C5-DevKitC-1 — named in the task short list (dual-band).
// ESP32-C5: the first dual-band ESP32 — WiFi 6 on 2.4 AND 5 GHz, plus a
// native 802.15.4 radio and BLE 5. SPEC-LOCKED names the C5 a board
// candidate and parks 5 GHz detection + Thread/Zigbee first-class
// detections on the board list; this env is what un-parks them.
// Single core, no display/touch/SD fitted, native USB (USB-Serial/JTAG).
//
// CONFIG-ONLY: HAL not ported — src/hal/lgfx_config.h has no LovyanGFX
// config for this board yet (it is headless; it needs a no-display HAL
// path, not a panel config). Env exists so the board is on the list and
// capability-gated code can be developed against it. See docs/BOARD-ENVS.md.

#define BOARD_NAME "ESP32-C5 DevKitC-1"

#define BOARD_HAS_DISPLAY 0
#define BOARD_DISPLAY_WIDTH 0
#define BOARD_DISPLAY_HEIGHT 0
#define BOARD_DISPLAY_ROTATION 0

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 0
#define BOARD_HAS_KEYBOARD 0
#define BOARD_HAS_NATIVE_USB 1
// PSRAM depends on the fitted module (WROOM-1 N8R4 variants have it).
// Default 0 = the safe assumption; set to 1 in a local variant header
// once the module on the bench is known.
#define BOARD_HAS_PSRAM 0
#define BOARD_HAS_5GHZ_WIFI 1 // dual-band 2.4 + 5 GHz WiFi 6
#define BOARD_HAS_802154 1    // native 802.15.4 (Zigbee/Thread) radio
#define BOARD_HAS_SD 0        // no slot fitted; SD via SPI adapter module
#define BOARD_HAS_FPV_RX 0    // RX5808 not fitted by default
