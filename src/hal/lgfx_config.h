#pragma once

// LovyanGFX device definition for board #1 (CYD ESP32-2432S028):
// ILI9341 panel + XPT2046 touch on shared SPI. When the next board lands,
// it gets its own config selected by its BOARD_* macro — HAL code below
// this file only talks to the LGFX_Device interface.

#include <LovyanGFX.hpp>

#include "boards/board_config.h"

#if defined(BOARD_CYD_2432S028)

class LGFX : public lgfx::LGFX_Device {
    lgfx::Panel_ILI9341 _panel;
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
            cfg.dummy_read_pixel = 8;
            cfg.dummy_read_bits = 1;
            cfg.readable = true;
            cfg.invert = false;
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
            cfg.bus_shared = true;
            cfg.offset_rotation = 0;
            cfg.spi_host = SPI2_HOST;
            cfg.freq = 2500000;
            cfg.pin_sclk = BOARD_TOUCH_CLK;
            cfg.pin_mosi = BOARD_TOUCH_MOSI;
            cfg.pin_miso = BOARD_TOUCH_MISO;
            cfg.pin_cs = BOARD_TOUCH_CS;
            _touch.config(cfg);
            _panel.setTouch(&_touch);
        }
        setPanel(&_panel);
    }
};

#else
#error "No LovyanGFX config for the selected board yet."
#endif
