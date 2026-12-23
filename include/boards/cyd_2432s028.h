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
// RX5808 wiring — CN1 is the standard primary adapter port, P3 the
// companion port (Joshua, Dec 23, 2026):
//   DATA -> GPIO27, CLK -> GPIO22 (CN1: the two bidirectional lines)
//   RSSI -> GPIO35 (P3 companion line, input-only — correct direction
//           for the module's analog RSSI out)
//   LE   -> NO GPIO. GPIO17 is RESERVED for the RGB LED and is never
//           an adapter line; GPIO35 is input-only and cannot drive LE;
//           a fixed-level LE does not work (RTC6715: LE must be LOW
//           while bits shift, then pulse to latch — tied LOW never
//           latches, tied HIGH violates the transfer condition). LE is
//           derived ON THE ADAPTER from CLK by an idle-detect circuit
//           (LOW while clocks arrive, pulse after CLK goes idle);
//           src/features/fpv_watch.cpp guarantees the inter-frame idle
//           gap that circuit needs. See docs/FPV-WATCH.md.
#define BOARD_FPV_RX_DATA 27
#define BOARD_FPV_RX_CLK 22
#define BOARD_FPV_RX_LE (-1) // no GPIO — derived on the adapter, never pinMode/write this
#define BOARD_FPV_RX_RSSI 35

// RGB LED pin->colour mapping — BENCH-VERIFY CONFIG, not a hard-coded
// assumption (datasheet audit open item 19, docs/DATASHEET-AUDIT.md).
// GPIO17 is RESERVED for this LED (Joshua, Dec 23, 2026) and is never
// an adapter line. Defaults follow DS-AJ001 §5.1 (R=GPIO4, G=GPIO16,
// B=GPIO17, active-low), but the sources DISAGREE on which colour
// GPIO17 drives: DS-AJ001 attributes blue to GPIO17 while project
// ground truth called GPIO17 green, and DS-AJ001 itself notes the
// colour names come from community board files, not the schematic.
// The bench settles it with the LED Test screen (registry screen
// "led_test", src/features/led/): light each channel, record which
// colour each pin actually drives, and correct THIS table — feature
// code never names a pin. Until the bench records it, treat
// BOARD_LED_GPIO17_COLOUR as provisional.
#define BOARD_LED_COLOUR_RED 1
#define BOARD_LED_COLOUR_GREEN 2
#define BOARD_LED_COLOUR_BLUE 3
#define BOARD_LED_PIN_R 4
#define BOARD_LED_PIN_G 16
#define BOARD_LED_PIN_B 17
#define BOARD_LED_GPIO17_COLOUR BOARD_LED_COLOUR_BLUE // per DS-AJ001; bench-verify (audit #19)
#define BOARD_LED_ACTIVE_LOW 1
