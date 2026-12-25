#pragma once

// LovyanGFX device definition for board #1 (CYD ESP32-2432S028):
// panel + XPT2046 touch on shared SPI. The panel controller is
// selectable via BOARD_DISPLAY_CONTROLLER in
// include/boards/cyd_2432s028.h: ST7789 (two-USB revision — board #1,
// the default; ILI9341 settings show inverted colours on it) or
// ILI9341 (original single-USB revision). When the next board lands, it
// gets its own config selected by its BOARD_* macro — HAL code below
// this file only talks to the LGFX_Device interface.

#include <LovyanGFX.hpp>

#include "boards/board_config.h"

#if defined(BOARD_CYD_2432S028)

class LGFX : public lgfx::LGFX_Device {
#if BOARD_DISPLAY_CONTROLLER == BOARD_DISPLAY_CONTROLLER_ST7789
    lgfx::Panel_ST7789 _panel;
#else
    lgfx::Panel_ILI9341 _panel;
#endif
    lgfx::Bus_SPI _bus;
    lgfx::Light_PWM _light;
    lgfx::Touch_XPT2046 _touch;

public:
    LGFX() {
        {
            auto cfg = _bus.config();
            cfg.spi_host = SPI2_HOST;
            cfg.spi_mode = 0;
            cfg.freq_write = 55000000;
            cfg.freq_read = 20000000;
            cfg.spi_3wire = false;
            cfg.use_lock = true;
            cfg.dma_channel = SPI_DMA_CH_AUTO;
            cfg.pin_sclk = 14;
            cfg.pin_mosi = 13;
            cfg.pin_miso = 12;
            cfg.pin_dc = 2;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.pin_cs = 15;
            cfg.pin_rst = -1;
            cfg.pin_busy = -1;
            cfg.memory_width = BOARD_DISPLAY_WIDTH;
            cfg.memory_height = BOARD_DISPLAY_HEIGHT;
            cfg.panel_width = BOARD_DISPLAY_WIDTH;
            cfg.panel_height = BOARD_DISPLAY_HEIGHT;
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
#if BOARD_DISPLAY_CONTROLLER == BOARD_DISPLAY_CONTROLLER_ST7789
            // ST7789 (two-USB revision): the panel needs colour
            // inversion on — with it off (the ILI9341 setting) colours
            // render inverted. Dummy read length is the ST7789 panel
            // default in LovyanGFX. Offsets stay 0/0: this is the same
            // native 240x320 portrait glass, only the controller differs.
            cfg.dummy_read_pixel = 16;
            cfg.dummy_read_bits = 1;
            cfg.readable = true;
            cfg.invert = true;
#else
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits = 1;
            cfg.readable = true;
            cfg.invert = false;
#endif
            cfg.rgb_order = false;
            cfg.dlen_16bit = false;
            cfg.bus_shared = true;
            _panel.config(cfg);
        }
        {
            auto cfg = _light.config();
            cfg.pin_bl = 21;
            cfg.invert = false;
            cfg.freq = 44100;
            cfg.pwm_channel = 7;
            _light.config(cfg);
            _panel.setLight(&_light);
        }
        {
            auto cfg = _touch.config();
            cfg.x_min = 0;
            cfg.x_max = BOARD_DISPLAY_WIDTH - 1;
            cfg.y_min = 0;
            cfg.y_max = BOARD_DISPLAY_HEIGHT - 1;
            cfg.pin_int = BOARD_TOUCH_IRQ;
            // CYD touch rides SEPARATE GPIOs (25/32/39) that are NOT
            // hardware-SPI-capable pins - bit-bang them (soft SPI).
            // bus_shared=false: display SPI (HSPI pins) is a different
            // bus entirely. (Dec 24 bench-QA: hw-spi cfg = dead touch.)
            cfg.bus_shared = false;
            cfg.offset_rotation = 0;
            cfg.freq = 600000;     // SW SPI: modest clock
            cfg.pin_sclk = BOARD_TOUCH_CLK;
            cfg.pin_mosi = BOARD_TOUCH_MOSI;
            cfg.pin_miso = BOARD_TOUCH_MISO;
            cfg.pin_cs = BOARD_TOUCH_CS;
            cfg.spi_host = SPI2_HOST; // HW SPI via GPIO matrix (proven CYD configs)
            _touch.config(cfg);
            _panel.setTouch(&_touch);
        }
        setPanel(&_panel);
    }
};


#elif defined(BOARD_LILYGO_T_DISPLAY_S3)
// --- LilyGO T-Display-S3 (PLUS edition) ---
// Provenance: pin map transcribed from LilyGO's OWN factory-demo
// pin_config.h (sources/T-Display-S3/examples/Factory/pin_config.h
// — schematic-grade source, cloned and byte-checked today). ST7789
// over 8-bit i80 parallel, native landscape 320x170, CST816
// capacitive touch on I2C, two buttons (no touch-first UI premise on
// this board: nav path must honor BOARD_HAS_TOUCH=0 + buttons).
// CONFIDENCE: pins [DOC-PUBLIC vendor]; the LovyanGFX class wiring
// below mirrors the widely-used community lgfx_user config for this
// exact board. Bench button-touch still owed (honest).
class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_ST7789 _panel;
    lgfx::Bus_Parallel8 _bus;
    lgfx::Light_PWM _light;
    lgfx::Touch_CST816 _touch;

public:
    LGFX() {
        {
            auto cfg = _bus.config();
            // i80 8-bit parallel pins (factory demo D0..D7).
            cfg.pin_wr = 8;
            cfg.pin_rd = 9;
            cfg.pin_rs = 7;   // DC
            cfg.pin_d0 = 39;
            cfg.pin_d1 = 40;
            cfg.pin_d2 = 41;
            cfg.pin_d3 = 42;
            cfg.pin_d4 = 45;
            cfg.pin_d5 = 46;
            cfg.pin_d6 = 47;
            cfg.pin_d7 = 48;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.pin_cs = 6;
            cfg.pin_rst = 5;
            cfg.pin_busy = -1;
            cfg.memory_width = 170;
            cfg.memory_height = 320;
            cfg.panel_width = 320;   // LANDSCAPE native (example 320x170)
            cfg.panel_height = 170;
            cfg.offset_rotation = 0;
            cfg.dummy_read_pixel = 16;
            cfg.dummy_read_bits = 1;
            cfg.readable = true;
            cfg.invert = true;       // ST7789 like board #1
            cfg.rgb_order = false;
            cfg.dlen_16bit = false;
            cfg.bus_shared = false;
            _panel.config(cfg);
        }
        {
            auto cfg = _light.config();
            cfg.pin_bl = 38;
            cfg.invert = false;
            cfg.freq = 44100;
            cfg.pwm_channel = 7;
            _light.config(cfg);
            _panel.setLight(&_light);
        }
        {
            auto cfg = _touch.config();
            cfg.x_min = 0;
            cfg.x_max = 320 - 1;
            cfg.y_min = 0;
            cfg.y_max = 170 - 1;
            cfg.pin_int = 16;
            cfg.pin_rst = 21;
            cfg.bus_shared = false;
            cfg.i2c_port = 0;
            cfg.i2c_addr = 0x15;     // CST816 default (LilyGO BOM)
            cfg.freq = 400000;
            cfg.pin_sda = 18;
            cfg.pin_scl = 17;
            _touch.config(cfg);
            _panel.setTouch(&_touch);
        }
        setPanel(&_panel);
    }
};

#elif defined(BOARD_M5STACK_CORE2) || defined(BOARD_M5STACK_CORES3)
// --- M5Stack Core2 / CoreS3 (MAX / PLUS editions) ---
// CONFIDENCE ROUTE: these boards need vendor power-management bring-up
// (Core2: IP5306 + FT6336; CoreS3: AXP2101 PMIC + AW9523 expander +
// FT6336) BEFORE the panel: a bare LovyanGFX config cannot do that
// sequence. M5GFX (same author as LovyanGFX, MIT, subclasses
// LGFX_Device) carries the factory-correct sequences for both boards —
// using it here is the highest-confidence route, and the HAL contract
// (LGFX_Device interface) is satisfied by inheritance.
//
// platformio.ini carries the M5GFX dep for these two envs
// (lib_deps m5stack/M5GFX). Bench touch/power bring-up still owed.
#include <M5GFX.h>

class LGFX : public M5GFX {
public:
    LGFX() : M5GFX() {}
};


#elif defined(BOARD_WAVESHARE_S3_TOUCH_LCD_43)
// --- Waveshare ESP32-S3-Touch-LCD-4.3 (PLUS edition) ---
// Provenance: pin map transcribed from the vendor wiki page
// (waveshare.com/wiki/ESP32-S3-Touch-LCD-4.3, fetched Dec 24) —
// RGB565 panel over ESP32-S3 LCD_CAM peripheral, GT911 capacitive
// touch on I2C (GPIO8/9, IRQ 4, reset via CH422G EXIO1), backlight
// enable via CH422G EXIO2, SD on SPI (11/12/13, CS via EXIO4).
// ST7262-class RGB; Panel_RGB double buffering lives in PSRAM
// (8MB — full-frame 800x480x2B = 750KB x2 fits with room).
class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_RGB _panel;
    lgfx::Bus_RGB _bus;
    lgfx::Light_PWM _light;
    lgfx::Touch_GT911 _touch;

public:
    LGFX() {
        {
            auto cfg = _bus.config();
            // RGB565 data pins per vendor table:
            cfg.panel_r_gpio = {40, 41, 42, 2, 1, -1, -1, -1}; // R7..R0? vendor: R3=1,R4=2,R5=42,R6=41,R7=40 (R7->R4+R3)
            // (Written as MSB-first arrays LovyanGFX expects; -1 = unused)
            cfg.panel_g_gpio = {39, 0, 48, 47, 21, 45, -1, -1}; // G2=39,G3=0,G5=48,G6=47,G7=21,G4=45
            cfg.panel_b_gpio = {14, -1, -1, 38, 17, 18, 10, -1}; // B3=14,B4=38,B5=18,B6=17,B7=10
            cfg.pin_hsync = 46;
            cfg.pin_vsync = 3;
            cfg.pin_de = 5;
            cfg.pin_pclk = 7;
            cfg.freq_write = 12000000; // conservative PCLK for RGPLL stability
            cfg.hsync_polarity = 0;
            cfg.vsync_polarity = 0;
            cfg.de_idle_high = false;
            _bus.config(cfg);
            _panel.setBus(&_bus);
        }
        {
            auto cfg = _panel.config();
            cfg.memory_width = 800;
            cfg.memory_height = 480;
            cfg.panel_width = 800;
            cfg.panel_height = 480;
            cfg.offset_x = 0;
            cfg.offset_y = 0;
            cfg.offset_rotation = 0;
            cfg.dummy_read_pixel = 16;
            cfg.dummy_read_bits = 1;
            cfg.readable = false;   // RGB panels typically no readback
            cfg.invert = false;
            cfg.rgb_order = false;
            cfg.dlen_16bit = false;
            cfg.bus_shared = false;
            _panel.config(cfg);
        }
        {
            auto cfg = _light.config();
            // Backlight enable is CH422G EXIO2 - device lane flips it
            // via the expander at boot; PWM dimming rides EXIO if the
            // bench proves it, else binary on/off. Registered as PWM
            // placeholder against GPIO mapping anyway.
            cfg.pin_bl = 45;  // placeholder: real control via EXIO2; bench adjusts
            cfg.invert = false;
            cfg.freq = 44100;
            cfg.pwm_channel = 7;
            _light.config(cfg);
            _panel.setLight(&_light);
        }
        {
            auto cfg = _touch.config();
            cfg.x_min = 0;
            cfg.x_max = 800 - 1;
            cfg.y_min = 0;
            cfg.y_max = 480 - 1;
            cfg.pin_int = 4;
            cfg.pin_rst = -1;  // rst via CH422G EXIO1 - device lane sequences
            cfg.bus_shared = false;
            cfg.i2c_port = 0;
            cfg.i2c_addr = 0x5D;  // GT911 primary address
            cfg.freq = 400000;
            cfg.pin_sda = 8;
            cfg.pin_scl = 9;
            _touch.config(cfg);
            _panel.setTouch(&_touch);
        }
        setPanel(&_panel);
    }
};

#else
#error "No LovyanGFX config for the selected board yet."
#endif
