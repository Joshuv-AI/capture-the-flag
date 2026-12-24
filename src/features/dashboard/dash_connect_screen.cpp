// Connect screen implementation — see dash_connect_screen.h.
// Presentation follows the shell's design tokens via ui_style, the
// same theme the dashboard web UI mirrors.

#include "features/dashboard/dash_connect_screen.h"

#include <cstdio>
#include <string>

#include "app/feature_registry.h"
#include "app/ui_style.h"
#include "features/dashboard/dash_qr.h"
#include "features/dashboard/dash_transport.h"

namespace ctf {
namespace dash {

lv_obj_t *scr_dash_connect = nullptr;

namespace {

lv_obj_t *g_qr_panel = nullptr;
lv_obj_t *g_url_label = nullptr;
lv_obj_t *g_hint_label = nullptr;
std::string g_rendered_url;
bool g_rendered_waiting = false;

void back_cb(lv_event_t *) {
    lv_obj_t *home = feature_screen("home");
    if (home != nullptr) lv_scr_load(home);
}

// Renders the QR for `url` into the panel: white panel (the quiet
// zone), one black cell object per dark module. Cell size adapts to
// the matrix so versions 1-6 all fit the 240-wide CYD screen.
void render_qr(const std::string &url) {
    lv_obj_clean(g_qr_panel);
    QrCode qr;
    if (!qr_encode_text(url.c_str(), qr)) {
        lv_obj_t *l = ui_style::make_label(g_qr_panel, "QR unavailable",
                                           ui_style::kColMuted, nullptr);
        lv_obj_center(l);
        return;
    }
    const int quiet = 4;
    const int cells = qr.size + quiet * 2;
    int cell = 198 / cells;
    if (cell < 3) cell = 3;
    const int px = cells * cell;
    lv_obj_set_size(g_qr_panel, px, px);
    lv_obj_align(g_qr_panel, LV_ALIGN_TOP_MID, 0, 48);
    for (int y = 0; y < qr.size; ++y) {
        // Merge horizontal runs of dark modules into one object each:
        // far fewer LVGL objects than one per module.
        int x = 0;
        while (x < qr.size) {
            if (!qr.module(x, y)) { ++x; continue; }
            int x0 = x;
            while (x < qr.size && qr.module(x, y)) ++x;
            lv_obj_t *run = lv_obj_create(g_qr_panel);
            lv_obj_remove_style_all(run);
            lv_obj_set_pos(run, (x0 + quiet) * cell, (y + quiet) * cell);
            lv_obj_set_size(run, (x - x0) * cell, cell);
            lv_obj_set_style_bg_color(run, ui_style::C(0x000000), 0);
            lv_obj_set_style_bg_opa(run, LV_OPA_COVER, 0);
        }
    }
}

void refresh() {
    if (scr_dash_connect == nullptr) return;
    const std::string &url = dash_dashboard_url();
    if (url.empty()) {
        if (!g_rendered_waiting) {
            g_rendered_waiting = true;
            g_rendered_url.clear();
            lv_obj_clean(g_qr_panel);
            lv_label_set_text(g_url_label, "Dashboard starting...");
            lv_label_set_text(
                g_hint_label,
                dash_active_transport() == DashTransport::kWifi
                    ? "Joining the local network.\nThe address appears here."
                    : "Starting the USB network link.\nThe address appears here.");
        }
        return;
    }
    if (url == g_rendered_url && !g_rendered_waiting) return;
    g_rendered_waiting = false;
    g_rendered_url = url;
    render_qr(url);
    lv_label_set_text(g_url_label, url.c_str());
    lv_label_set_text(g_hint_label,
                      "Scan the code, or type the\naddress into any browser\n"
                      "on the same network.");
}

}  // namespace

void dash_connect_build() {
    using namespace ui_style;
    lv_obj_t *scr = lv_obj_create(nullptr);
    scr_dash_connect = scr;
    style_screen(scr);
    make_header(scr, "Dashboard", kColBlue, back_cb);

    g_qr_panel = lv_obj_create(scr);
    lv_obj_remove_style_all(g_qr_panel);
    lv_obj_set_style_bg_color(g_qr_panel, C(0xFFFFFF), 0);
    lv_obj_set_style_bg_opa(g_qr_panel, LV_OPA_COVER, 0);
    lv_obj_set_size(g_qr_panel, 120, 120);
    lv_obj_align(g_qr_panel, LV_ALIGN_TOP_MID, 0, 48);

    g_url_label = make_label(scr, "", kColText, &lv_font_montserrat_14);
    lv_obj_set_width(g_url_label, 232);
    lv_label_set_long_mode(g_url_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(g_url_label, LV_ALIGN_TOP_MID, 0, 256);

    g_hint_label = make_label(scr, "", kColMuted, &lv_font_montserrat_12);
    lv_obj_set_width(g_hint_label, 232);
    lv_label_set_long_mode(g_hint_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(g_hint_label, LV_ALIGN_TOP_MID, 0, 276);

    g_rendered_url.clear();
    g_rendered_waiting = false;
    refresh();
}

void dash_connect_poll(lv_timer_t *) { refresh(); }

}  // namespace dash
}  // namespace ctf
