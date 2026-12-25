#include "display.h"

#include <Arduino.h>
#include <lvgl.h>

#include "boards/board_config.h"
#include "lgfx_config.h"

static LGFX tft;

// Partial draw buffers: two strips of 20 lines, swapped by LVGL.
// DRAM budget history: at 20 lines the two buffers cost
// 2 x 240 x 20 x 2 B = 19,200 B of BSS (the map's buf1/buf2 lines).
// The integration link fix (Dec 24 2026) cut this to 8 lines
// (7,680 B, saving 11,520 B) because dram0 headroom was 556 B.
// The optimization lane (Dec 24 2026) freed 19,752 B of static DRAM
// by lazy-allocating the baseline place table, the Evil Enterprise
// loot store and the shell log rings, leaving 20,308 B of headroom —
// Strips: back to 10 lines (Dec 24 late QA): the Dec-24 waves consumed the 8.8 KB margin, and the dram0_0_seg overflowed by 4,296 B at link; 10 lines frees 9.6 KB of DRAM, restoring >5 KB headroom. Fewer strips = more flush calls (24 vs 12 per redraw) on the SPI panel — same trade the optimizer weighed, now paid back for the bigger feature set.
// freeing: post-restore headroom is 8,788 B, still far above the
// 556 B pre-optimization margin. Trade-off, stated plainly: fewer
// flush calls per full-screen redraw (12 strips instead of 30) on
// the SPI panel; double buffering and the DMA flush path are
// unchanged. This is the standard LVGL strip-height knob, not a
// feature change.
static constexpr uint32_t kBufLines = 10;
static lv_color_t buf1[BOARD_DISPLAY_WIDTH * kBufLines];
static lv_color_t buf2[BOARD_DISPLAY_WIDTH * kBufLines];
static lv_disp_draw_buf_t draw_buf;

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
    const uint32_t w = area->x2 - area->x1 + 1;
    const uint32_t h = area->y2 - area->y1 + 1;
    if (tft.getStartCount() == 0) tft.startWrite();
    tft.pushImageDMA(area->x1, area->y1, w, h,
                     reinterpret_cast<lgfx::swap565_t *>(color_p));
    lv_disp_flush_ready(drv);
}

// Touch feel (Dec 24, 2026): the CYD's resistive panel is jittery —
// raw XPT2046 points tremble by several pixels between reads, which
// reads as sloppy, imprecise touch. A median-of-3 over the last
// three pressed points kills the tremble: a one-frame spike can
// never reach LVGL. The first two frames of a touch pass the newest
// point straight through, so taps gain no lag; the median only
// steadies holds and drags. History clears on release.
static uint16_t touch_hist_x[3];
static uint16_t touch_hist_y[3];
static uint8_t touch_hist_n = 0;

static uint16_t median3(uint16_t a, uint16_t b, uint16_t c) {
    if (a > b) { const uint16_t t = a; a = b; b = t; }
    if (b > c) { const uint16_t t = b; b = c; c = t; }
    if (a > b) { const uint16_t t = a; a = b; b = t; }
    return b;
}

static void touch_read_cb(lv_indev_drv_t *drv, lv_indev_data_t *data) {
    uint16_t x = 0, y = 0;
    const bool pressed = tft.getTouch(&x, &y);
    data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    if (pressed) {
        if (touch_hist_n < 3) {
            touch_hist_x[touch_hist_n] = x;
            touch_hist_y[touch_hist_n] = y;
            ++touch_hist_n;
        } else {
            touch_hist_x[0] = touch_hist_x[1];
            touch_hist_x[1] = touch_hist_x[2];
            touch_hist_x[2] = x;
            touch_hist_y[0] = touch_hist_y[1];
            touch_hist_y[1] = touch_hist_y[2];
            touch_hist_y[2] = y;
            x = median3(touch_hist_x[0], touch_hist_x[1], touch_hist_x[2]);
            y = median3(touch_hist_y[0], touch_hist_y[1], touch_hist_y[2]);
        }
        data->point.x = x;
        data->point.y = y;
    } else {
        touch_hist_n = 0;
    }
    (void)drv;
}

void hal_display_init() {
    tft.begin();
    tft.setRotation(BOARD_DISPLAY_ROTATION);
    tft.setBrightness(255);

    // Raw touch calibration corners for the CYD's XPT2046 (widely used
    // values for this panel). Per-unit calibration is a known TODO — the
    // scaffold only needs working taps.
    uint16_t cal[8] = {189, 359, 189, 3439, 3416, 359, 3416, 3439};
    tft.setTouchCalibrate(cal);

    lv_init();
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, BOARD_DISPLAY_WIDTH * kBufLines);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = BOARD_DISPLAY_WIDTH;
    disp_drv.ver_res = BOARD_DISPLAY_HEIGHT;
    disp_drv.flush_cb = flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);

    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = touch_read_cb;
    lv_indev_drv_register(&indev_drv);
    // Poll touch every 15 ms instead of LVGL's 30 ms default — halves
    // the input latency between a tap and the UI seeing it (Dec 24,
    // 2026 touch-feel pass). The XPT2046 read is a few hundred
    // microseconds of bit-banged SPI, so the extra polls are cheap.
    // (In this LVGL version the read timer lives on the driver.)
    if (indev_drv.read_timer != nullptr) {
        lv_timer_set_period(indev_drv.read_timer, 15);
    }
}
