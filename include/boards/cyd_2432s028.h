#pragma once

// Cheap Yellow Display — ESP32-2432S028 (board #1)
// Classic ESP32, 240x320 ILI9341 display, XPT2046 resistive touch.
// Hardware truths: 2.4 GHz WiFi/BT only, no native USB, ~4 MB flash.

#define BOARD_NAME "CYD ESP32-2432S028"

#define BOARD_HAS_DISPLAY 1
#define BOARD_DISPLAY_WIDTH 240
#define BOARD_DISPLAY_HEIGHT 320
#define BOARD_DISPLAY_ROTATION 0 // portrait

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
