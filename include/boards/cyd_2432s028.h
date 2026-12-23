#pragma once

// Cheap Yellow Display — ESP32-2432S028 (board #1)
// Classic ESP32, 240x320 ILI9341 display, XPT2046 resistive touch.
// Hardware truths: 2.4 GHz WiFi/BT only, no native USB, ~4 MB flash.

#define BOARD_NAME "CYD ESP32-2432S028"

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
#define BOARD_HAS_NATIVE_USB 0
#define BOARD_HAS_PSRAM 0
#define BOARD_HAS_5GHZ_WIFI 0
#define BOARD_HAS_SD 1 // microSD slot on the back of the CYD
#define BOARD_HAS_FPV_RX 0 // RX5808-class 5.8 GHz module not fitted; FPV Watch tile hides
