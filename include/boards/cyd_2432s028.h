#pragma once

// Cheap Yellow Display — ESP32-2432S028 (board #1)
// Classic ESP32, 240x320 display, XPT2046 resistive touch.
// Board #1 is Joshua's two-USB revision: ST7789 panel (box label
// "7789", ShillehTek DS-AJ001) — see the controller selection below.
// The original single-USB revision carries an ILI9341.
// Hardware truths: 2.4 GHz WiFi/BT only, no native USB, ~4 MB flash.

#define BOARD_NAME "CYD ESP32-2432S028"

#define BOARD_HAS_DISPLAY 1
#define BOARD_DISPLAY_WIDTH 240
#define BOARD_DISPLAY_HEIGHT 320
#define BOARD_DISPLAY_ROTATION 0 // portrait

// Display controller selection — the ONE flag a builder flips between
// the two revisions of this board. The two-USB revision (USB-C +
// micro-USB on the edge) ships with an ST7789 panel where the original
// single-USB board has an ILI9341; the two are NOT interchangeable in
// software — ILI9341 settings on the ST7789 panel show INVERTED
// COLOURS. There is no reliable software probe for which controller a
// given unit carries, so this is a build-time choice, confirmed on the
// bench at first flash (see bench/BENCH-CHECKLIST.md, first-flash step).
// src/hal/lgfx_config.h branches on this flag; nothing else does.
// Default is ST7789: board #1 IS Joshua's two-USB unit (box label
// "7789"; ShillehTek datasheet DS-AJ001), so his first flash is correct
// out of the box. For an original-revision (single-USB) unit, set
// BOARD_DISPLAY_CONTROLLER to BOARD_DISPLAY_CONTROLLER_ILI9341,
// rebuild, and re-flash. (Datasheet audit, Dec 23, 2026.)
#define BOARD_DISPLAY_CONTROLLER_ILI9341 1
#define BOARD_DISPLAY_CONTROLLER_ST7789 2
#define BOARD_DISPLAY_CONTROLLER BOARD_DISPLAY_CONTROLLER_ST7789

// XPT2046 touch SPI pins (display SPI pins are in src/hal/lgfx_config.h;
// touch data/clock are separate lines on this board).
#define BOARD_TOUCH_CLK 25
#define BOARD_TOUCH_MOSI 32
#define BOARD_TOUCH_MISO 39
#define BOARD_TOUCH_CS 33
#define BOARD_TOUCH_IRQ 36

// Capability flags — features gate on these, never on the board name.
#define BOARD_HAS_TOUCH 1
#define BOARD_HAS_KEYBOARD 0
#define BOARD_HAS_NATIVE_USB 0
#define BOARD_HAS_PSRAM 0
#define BOARD_HAS_5GHZ_WIFI 0
#define BOARD_HAS_802154 0 // no native 802.15.4 radio; UART module instead
#define BOARD_HAS_SD 1 // microSD slot on the back of the CYD
#define BOARD_HAS_FPV_RX 1 // RX5808 5.8 GHz module fitted (Joshua, Dec 23, 2026)
// RX5808 wiring on the CYD's free lines (CN1 + one LED line):
//   DATA -> GPIO27, CLK -> GPIO22 (both on the P3/CN1 expansion header)
//   LE   -> GPIO17 (shares the RGB LED green line while the module is used)
//   RSSI -> GPIO35 (input-only pin, ideal for the module's analog RSSI out)
#define BOARD_FPV_RX_DATA 27
#define BOARD_FPV_RX_CLK 22
#define BOARD_FPV_RX_LE 17
#define BOARD_FPV_RX_RSSI 35
