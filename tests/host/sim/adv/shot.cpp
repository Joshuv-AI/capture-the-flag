// Framebuffer screenshot tool for visual regression.
//
// Links the REAL ui.cpp + polite stubs (same recipe as ../build_sim.sh),
// walks to each screen the way a user would, and writes the headless
// framebuffer out as a PNG per screen (240x320, the CYD portrait
// geometry the sim runs). Output dir: argv[1] or /tmp/ctf-sim-adv/shots.
//
// PNGs are written with libpng from the RGB565 framebuffer, using
// LVGL's own color-channel macros so LV_COLOR_16_SWAP is honored.

#include <lvgl.h>
#include <png.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "app/ui.h"
#include "../stubs.h"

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

bool write_png(const std::string &path) {
    FILE *fp = std::fopen(path.c_str(), "wb");
    if (fp == nullptr) return false;
    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
    png_infop info = png_create_info_struct(png);
    if (png == nullptr || info == nullptr) {
        std::fclose(fp);
        return false;
    }
    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        std::fclose(fp);
        return false;
    }
    png_init_io(png, fp);
    png_set_IHDR(png, info, kHor, kVer, 8, PNG_COLOR_TYPE_RGB, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    png_write_info(png, info);
    std::vector<unsigned char> row(kHor * 3);
    for (int y = 0; y < kVer; ++y) {
        for (int x = 0; x < kHor; ++x) {
            const lv_color_t c = g_fb[y * kHor + x];
            row[x * 3 + 0] = static_cast<unsigned char>(LV_COLOR_GET_R(c) << 3);
            row[x * 3 + 1] = static_cast<unsigned char>(LV_COLOR_GET_G(c) << 2);
            row[x * 3 + 2] = static_cast<unsigned char>(LV_COLOR_GET_B(c) << 3);
        }
        png_write_row(png, row.data());
    }
    png_write_end(png, nullptr);
    png_destroy_write_struct(&png, &info);
    std::fclose(fp);
    return true;
}

void shot(const std::string &dir, const char *name) {
    pump(120);  // let the screen fully render
    const std::string path = dir + "/" + name + ".png";
    std::printf("shot %-8s -> %s %s\n", name, path.c_str(), write_png(path) ? "ok" : "WRITE FAILED");
}
} // namespace

extern "C" void sim_on_assert(void) {
    std::fprintf(stderr, "shot: lv assert fired\n");
    std::fflush(stderr);
}

int main(int argc, char **argv) {
    const std::string dir = argc > 1 ? argv[1] : "/tmp/ctf-sim-adv/shots";
    const std::string cmd = "mkdir -p " + dir;
    if (std::system(cmd.c_str()) != 0) return 2;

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

    ui_init();
    shot(dir, "splash");
    pump(1800);  // splash auto-advances to home
    shot(dir, "home");
    tap_labelled("BLUE TEAM");
    shot(dir, "blue");
    tap_labelled("Live Feed");
    pump(9000);  // let scan results arrive and rows render
    shot(dir, "feed");
    tap_labelled("Back");
    tap_labelled("Back");
    tap_labelled("RED TEAM");
    shot(dir, "red");
    tap_labelled("ATM Wall");
    shot(dir, "atm");
    tap_labelled("Back");
    sim_fpv_set_mode(2);
    tap_labelled("FPV Watch");
    pump(1500);
    shot(dir, "fpv");
    return 0;
}
