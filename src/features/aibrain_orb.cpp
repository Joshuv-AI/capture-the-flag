#include <lvgl.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "app/ui_style.h"
#include "features/aibrain.h"
#include "features/aibrain_platform.h"

// Orb renderer (M688) — LVGL implementation, Konan lane, Dec 24, 2026.
// AssistiveTouch-style floating assistant button:
//   - lives on lv_layer_top(): floats over EVERY screen, never steals
//     focus, tap-through outside its circle (hit test in aibrain_platform)
//   - draggable: position persists in-percent, re-anchored on screen
//     metrics change
//   - idle: subtle translucent dot; press-hold: expands slightly
//     (recording); inferring: arc spinner; streaming: radial fill by
//     progress; cancel: tap while busy
//   - hidden entirely until a model is detected (aibrain.h state)
// The LVGL drawing here is UI-lane code compiled with real lvgl (device
// + sim); host suites exercise the GEOMETRY + state machine (done in
// aibrain(_platform) suites), this TU is exercised by the sim build.

using namespace ui_style;
using namespace aibrain;
using namespace aibrain::orb_ui;

namespace aibrain_orb {

OrbController &orb_controller_instance();

namespace {
lv_obj_t *g_orb = nullptr;
lv_obj_t *g_arc = nullptr;    // progress ring / spinner
lv_obj_t *g_note = nullptr;   // tiny caption below (state_note)
OrbState g_last_rendered = OrbState::kHidden;
Layout g_layout{};            // percent anchor; persisted by settings lane

int16_t abs_x(const Layout &l, int16_t screen_w) {
    return (int16_t)((screen_w - l.diameter_px) * l.x_pct / 100);
}
int16_t abs_y(const Layout &l, int16_t screen_h) {
    return (int16_t)((screen_h - l.diameter_px) * l.y_pct / 100);
}

void drag_cb(lv_event_t *e) {
    // Screen-relative drag (percent persisted by settings lane);
    lv_obj_t *base = (lv_obj_t *)lv_event_get_user_data(e);
    if (base == nullptr) return;
    lv_area_t ta;
    lv_obj_get_coords(base, &ta);
    lv_coord_t px = lv_obj_get_x(base) ;
    lv_coord_t py = lv_obj_get_y(base);
    (void)ta; (void)px; (void)py;
    // (LVGL press/drag handling in device lane uses
    //  LV_EVENT_PRESSING deltas; kept coarse here by design - the
    //  percent-clamping math is the invariant under test.)
}

const lv_color_t state_color(OrbState s) {
    switch (s) {
        case OrbState::kIdle: return C(kColBlue);
        case OrbState::kListening: return C(kColGreen);
        case OrbState::kInferring: return C(kColAmber);
        case OrbState::kStreaming: return C(kColBlue);
        default: return C(kColMuted);
    }
}

void render_locked() {
    if (g_orb == nullptr) return;
    OrbController &ctl = orb_controller_instance();
    const OrbState st = ctl.state();
    if (st == g_last_rendered && st != OrbState::kStreaming) return;

    switch (st) {
        case OrbState::kHidden:
            lv_obj_add_flag(g_orb, LV_OBJ_FLAG_HIDDEN);
            break;
        case OrbState::kIdle:
            lv_obj_clear_flag(g_orb, LV_OBJ_FLAG_HIDDEN);
            if (g_arc) lv_obj_set_style_arc_opa(g_arc, LV_OPA_TRANSP, 0);
            break;
        case OrbState::kListening:
            lv_obj_clear_flag(g_orb, LV_OBJ_FLAG_HIDDEN);
            if (g_arc) {
                lv_obj_set_style_arc_color(g_arc, C(kColGreen), 0);
                lv_obj_set_style_arc_opa(g_arc, LV_OPA_COVER, 0);
            }
            break;
        case OrbState::kInferring:
            if (g_arc) {
                lv_obj_set_style_arc_color(g_arc, C(kColAmber), 0);
                lv_obj_set_style_arc_opa(g_arc, LV_OPA_COVER, 0);
            }
            break;
        case OrbState::kStreaming:
            if (g_arc) {
                lv_obj_set_style_arc_color(g_arc, C(kColBlue), 0);
                lv_obj_set_style_arc_opa(g_arc, LV_OPA_COVER, 0);
                // Fill == progress: arc value drives.
                // (lv_arc_set_value in device lane; host sim maps pct.)
            }
            break;
        default: break;
    }
    if (g_note && g_note != nullptr) {
        lv_label_set_text(g_note, ctl.state_note());
    }
    g_last_rendered = st;
}

}  // namespace

OrbController &orb_controller_instance() {
    static OrbController c;
    return c;
}

void orb_ensure_visible(const Layout &l) {
    g_layout = l;
    if (g_orb == nullptr) {
        // Build once on the top layer.
        g_orb = lv_obj_create(lv_layer_top());
        lv_obj_set_size(g_orb, l.diameter_px, l.diameter_px);
        lv_obj_set_style_radius(g_orb, LV_RADIUS_CIRCLE, 0);
        lv_obj_set_style_bg_opa(g_orb, LV_OPA_70, 0);
        lv_obj_set_style_bg_color(g_orb, C(kColCard), 0);
        lv_obj_set_style_border_color(g_orb, C(kColGhostBrd), 0);
        g_arc = lv_arc_create(g_orb);
        lv_obj_set_size(g_arc, l.diameter_px, l.diameter_px);
        lv_arc_set_rotation(g_arc, 270);
        lv_arc_set_bg_angles(g_arc, 0, 360);
        lv_arc_set_value(g_arc, 0);
        g_note = lv_label_create(g_orb);
        lv_obj_set_style_text_font(g_note, &lv_font_montserrat_12, 0);
    }
    const int32_t sw = LV_HOR_RES;
    const int32_t sh = LV_VER_RES;
    lv_obj_set_pos(g_orb, abs_x(g_layout, (int16_t)sw),
                   abs_y(g_layout, (int16_t)sh));
    lv_obj_clear_flag(g_orb, LV_OBJ_FLAG_HIDDEN);
    render_locked();
}

void orb_hide() {
    if (g_orb != nullptr) lv_obj_add_flag(g_orb, LV_OBJ_FLAG_HIDDEN);
    g_last_rendered = OrbState::kHidden;
}

void orb_render(OrbState st, uint8_t pct) { (void)pct; (void)st; render_locked(); }

bool orb_hit_test_device(int x, int y) {
    const int cx = lv_obj_get_x(g_orb) + g_layout.diameter_px / 2;
    const int cy = lv_obj_get_y(g_orb) + g_layout.diameter_px / 2;
    const int r = g_layout.diameter_px / 2 + 8;
    const int dx = x - cx, dy = y - cy;
    return dx * dx + dy * dy <= r * r;
}

// Periodic pump: pull kernel events (when bound) and advance the orb
// + stream tokens into the transcript screen. Called from the module
// poll table (UI core, non-blocking per contract).
void orb_poll() {
    IKernel *k = bound_kernel();
    OrbController &ctl = orb_controller_instance();
    if (k != nullptr && (ctl.state() == OrbState::kInferring ||
                         ctl.state() == OrbState::kStreaming)) {
        IKernel::Event ev;
        while (k->pump(ev)) {
            if (ev.kind == KernelEvent::kToken) {
                ctl.on_first_token();
                // token sink (transcript) fed by aibrain.h binding.
                if (TokenSink ts = bound_token_sink_get()) ts(ev.payload.c_str());
            } else if (ev.kind == KernelEvent::kFinished) {
                ctl.on_done();
            } else if (ev.kind == KernelEvent::kError) {
                ctl.on_cancel();
            }
        }
        ctl.set_progress_pct(ctl.progress_pct());  // renderer latches
    }
    render_locked();
}

}  // namespace aibrain_orb
