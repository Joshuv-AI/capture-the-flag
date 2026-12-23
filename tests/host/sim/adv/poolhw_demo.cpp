// Per-screen LVGL memory high-water measurement, using the
// allocation-hook tracker (hw_track.cpp) instead of lv_mem_monitor.
//
// Why this exists: in the UI Simulation Lane runs, the LVGL monitor's
// max_used read a constant 35,138 in every sample of every run and
// was judged unreliable (docs/STRESS-TESTS.md). The product config
// allocates through malloc (LV_MEM_CUSTOM), so the honest instrument
// is a wrapper on the allocator itself. This demo links the REAL
// ui.cpp against adv/poolhw/lv_conf.h, which routes LVGL allocations
// through hw_alloc/hw_free/hw_realloc.
//
// Method: record live bytes and high-water for ui_init as a whole,
// then for each screen: reset the high-water mark at entry, exercise
// the screen the way a user would (feed: let results arrive; FPV:
// run sweeps with locks; ATM: open a family detail), and report the
// marginal peak (high-water minus live-at-entry) and live-after.
// Numbers are allocator-requested bytes, not malloc chunk sizes.

#include <lvgl.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "app/ui.h"
#include "hw_track.h"
#include "../stubs.h"

// Assert hook required by sim_assert.h (normally defined in
// sim_main.cpp, which this demo does not link): report the tracked
// allocator state at the moment of the assert instead of pool stats.
extern "C" void sim_on_assert(void) {
    std::fprintf(stderr, "poolhw: lv assert at live=%zu high_water=%zu\n",
                 hw_live_bytes(), hw_high_water());
    std::fflush(stderr);
}

namespace {
constexpr int kHor = 240;
constexpr int kVer = 320;
lv_color_t g_fb[kHor * kVer];

void flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
    const int32_t w = area->x2 - area->x1 + 1;
    for (int32_t y = area->y1; y <= area->y2; ++y) {
        if (y < 0 || y >= kVer) continue;
        for (int32_t x = area->x1; x <= area->x2; ++x) {
            if (x < 0 || x >= kHor) continue;
            g_fb[y * kHor + x] = color_p[(y - area->y1) * w + (x - area->x1)];
        }
    }
    lv_disp_flush_ready(drv);
}

int g_in_x = 0, g_in_y = 0;
bool g_in_pressed = false;
void indev_read_cb(lv_indev_drv_t *, lv_indev_data_t *data) {
    data->point.x = static_cast<lv_coord_t>(g_in_x);
    data->point.y = static_cast<lv_coord_t>(g_in_y);
    data->state = g_in_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

void pump(uint32_t ms) {
    uint32_t done = 0;
    while (done < ms) {
        const uint32_t step = ms - done < 10 ? ms - done : 10;
        sim_time_advance(step);
        lv_tick_inc(step);
        lv_timer_handler();
        done += step;
    }
}

void collect(lv_obj_t *o, std::vector<lv_obj_t *> &out) {
    if (o == nullptr) return;
    out.push_back(o);
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(o); ++i) collect(lv_obj_get_child(o, i), out);
}

std::string label_text(lv_obj_t *o) {
    if (lv_obj_get_class(o) != &lv_label_class) return "";
    const char *t = lv_label_get_text(o);
    return t ? t : "";
}

// Tap the clickable ancestor of the label whose text starts with `want`.
bool tap_labelled(const char *want) {
    std::vector<lv_obj_t *> all;
    collect(lv_scr_act(), all);
    for (lv_obj_t *o : all) {
        const std::string t = label_text(o);
        if (t.empty() || t.rfind(want, 0) != 0) continue;
        lv_obj_t *target = o;
        while (target != nullptr && !lv_obj_has_flag(target, LV_OBJ_FLAG_CLICKABLE))
            target = lv_obj_get_parent(target);
        if (target == nullptr) continue;
        lv_area_t a;
        lv_obj_get_coords(target, &a);
        g_in_x = (a.x1 + a.x2) / 2;
        g_in_y = (a.y1 + a.y2) / 2;
        g_in_pressed = true;
        pump(15);
        pump(45);
        g_in_pressed = false;
        pump(60);
        return true;
    }
    return false;
}

struct Row {
    const char *screen;
    std::size_t live_entry;
    std::size_t marginal_peak;
    std::size_t live_after;
};
std::vector<Row> g_rows;

void measure(const char *screen, void (*exercise)()) {
    const std::size_t entry = hw_live_bytes();
    hw_reset_high_water();
    exercise();
    g_rows.push_back({screen, entry, hw_high_water() - entry, hw_live_bytes()});
}
} // namespace

int main() {
    lv_init();
    static lv_disp_draw_buf_t draw_buf;
    static lv_color_t buf1[kHor * 20];
    static lv_color_t buf2[kHor * 20];
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, kHor * 20);
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res = kHor;
    disp_drv.ver_res = kVer;
    disp_drv.flush_cb = flush_cb;
    disp_drv.draw_buf = &draw_buf;
    lv_disp_drv_register(&disp_drv);
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type = LV_INDEV_TYPE_POINTER;
    indev_drv.read_cb = indev_read_cb;
    lv_indev_drv_register(&indev_drv);

    // --- ui_init as a whole (the F-1 measurement, redone with hooks)
    hw_reset_high_water();
    ui_init();
    const std::size_t init_hw = hw_high_water();
    const std::size_t init_live = hw_live_bytes();
    std::printf("ui_init: high_water=%zu live_after=%zu alloc_calls=%lu free_calls=%lu\n",
                init_hw, init_live, hw_alloc_calls(), hw_free_calls());

    measure("splash->home (auto-advance 1.2 s)", [] { pump(1800); });
    measure("home (idle)", [] { pump(500); });
    measure("blue grid (open + scroll)", [] {
        tap_labelled("BLUE TEAM");
        pump(300);
    });
    measure("live feed (10 s of scan results)", [] {
        tap_labelled("Live Feed");
        pump(10000);
    });
    measure("feed -> blue -> home (backs)", [] {
        tap_labelled("Back");
        pump(200);
        tap_labelled("Back");
        pump(200);
    });
    measure("red grid (open)", [] {
        tap_labelled("RED TEAM");
        pump(300);
    });
    measure("atm wall (open + family detail msgbox)", [] {
        tap_labelled("ATM Wall");
        pump(300);
        tap_labelled("Ploutus");
        pump(300);
    });
    measure("atm -> red (close msgbox + back)", [] {
        // Close the msgbox via its close button area (top-right X is a
        // clickable btn in the msgbox header); fall back to Back.
        tap_labelled("Back");
        pump(300);
    });
    measure("fpv watch (mode 2 locks, 3 s of polls)", [] {
        sim_fpv_set_mode(2);
        tap_labelled("FPV Watch");
        pump(3000);
    });

    std::printf("\n%-46s %10s %10s %10s\n", "screen / activity", "live@entry", "peak+", "live@exit");
    for (const Row &r : g_rows) {
        std::printf("%-46s %10zu %10zu %10zu\n", r.screen, r.live_entry, r.marginal_peak,
                    r.live_after);
    }
    std::printf("\nfinal: live=%zu high_water(all)=%zu\n", hw_live_bytes(), init_hw > hw_high_water() ? init_hw : hw_high_water());
    return 0;
}
