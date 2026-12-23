// LVGL host simulation for Capture The Flag's REAL UI code.
//
// Links the unmodified src/app/ui.cpp + src/app/hold_confirm.cpp +
// src/features/atm_wall.cpp against the vendored LVGL the device build
// resolved (8.4.0 in .pio/libdeps), a headless in-memory framebuffer at
// the CYD's real geometry (240x320), and the deterministic stubs in
// stubs.cpp. Input is injected through a real LVGL pointer indev, so
// taps/drags/holds travel the same event path as the XPT2046 touch.
//
// Modes:
//   walk  — Phase A: scripted exhaustive walkthrough with assertions
//           (every screen, tile, detail view, back path, hold-to-confirm
//           partial/full). Phase B: seeded random walk (taps, drags,
//           stray presses) with LVGL-pool high-water tracking.
//   flood — Phase C: accelerated fake-scan feed left running at the
//           Live Feed screen; finds where the unbounded feed list dies
//           against the device-sized 48 KB LVGL pool, if it does.
//
// Exit code 0 = all checks passed. A crash/abort IS a finding; the
// runner preserves the log either way.

#include <lvgl.h>

#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "app/ui.h"
#include "features/atm_wall.h"
#include "stubs.h"

namespace {

// ------------------------------------------------------------ display/indev
constexpr int kHor = 240;  // BOARD_DISPLAY_WIDTH  (CYD, portrait)
constexpr int kVer = 320;  // BOARD_DISPLAY_HEIGHT

lv_color_t g_fb[kHor * kVer];
uint32_t g_flush_count = 0;

void flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p) {
    const int32_t w = area->x2 - area->x1 + 1;
    for (int32_t y = area->y1; y <= area->y2; ++y) {
        if (y < 0 || y >= kVer) continue;
        for (int32_t x = area->x1; x <= area->x2; ++x) {
            if (x < 0 || x >= kHor) continue;
            g_fb[y * kHor + x] = color_p[(y - area->y1) * w + (x - area->x1)];
        }
    }
    ++g_flush_count;
    lv_disp_flush_ready(drv);
}

int g_in_x = 0, g_in_y = 0;
bool g_in_pressed = false;

void indev_read_cb(lv_indev_drv_t *, lv_indev_data_t *data) {
    data->point.x = static_cast<lv_coord_t>(g_in_x);
    data->point.y = static_cast<lv_coord_t>(g_in_y);
    data->state = g_in_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

// ------------------------------------------------------------ time/input core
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

void press_at(int x, int y) {
    g_in_x = x;
    g_in_y = y;
    g_in_pressed = true;
    pump(15);
}
void move_to(int x, int y) {
    g_in_x = x;
    g_in_y = y;
    pump(15);
}
void release() {
    g_in_pressed = false;
    pump(15);
}
void tap_at(int x, int y) {
    press_at(x, y);
    pump(45);
    release();
    pump(45);
}
// Drag from (x1,y1) to (x2,y2) in steps, holding for hold_ms total.
void drag(int x1, int y1, int x2, int y2, uint32_t hold_ms = 240) {
    press_at(x1, y1);
    const int steps = 6;
    for (int i = 1; i <= steps; ++i) {
        move_to(x1 + (x2 - x1) * i / steps, y1 + (y2 - y1) * i / steps);
        pump(hold_ms / steps);
    }
    release();
    pump(60);
}

// ------------------------------------------------------------ tree inspection
void collect(lv_obj_t *o, std::vector<lv_obj_t *> &out) {
    if (o == nullptr) return;
    out.push_back(o);
    const uint32_t n = lv_obj_get_child_cnt(o);
    for (uint32_t i = 0; i < n; ++i) collect(lv_obj_get_child(o, i), out);
}

std::vector<lv_obj_t *> tree(lv_obj_t *root) {
    std::vector<lv_obj_t *> v;
    collect(root, v);
    return v;
}

bool is_label(lv_obj_t *o) { return lv_obj_get_class(o) == &lv_label_class; }

std::string label_text(lv_obj_t *o) {
    if (!is_label(o)) return "";
    const char *t = lv_label_get_text(o);
    return t ? t : "";
}

bool subtree_has_label(lv_obj_t *o, const std::string &needle, bool substring) {
    for (lv_obj_t *x : tree(o)) {
        const std::string t = label_text(x);
        if (t.empty()) continue;
        if (substring ? (t.find(needle) != std::string::npos) : (t == needle)) return true;
    }
    return false;
}

std::string screen_id();  // defined below; tap_obj's debug path uses it
void debug_dump(const char *where);

bool hidden_in_chain(lv_obj_t *o) {
    for (lv_obj_t *p = o; p != nullptr; p = lv_obj_get_parent(p)) {
        if (lv_obj_has_flag(p, LV_OBJ_FLAG_HIDDEN)) return true;
    }
    return false;
}

bool center_on_screen(lv_obj_t *o, int *cx, int *cy) {
    lv_area_t a;
    lv_obj_get_coords(o, &a);
    const int x = (a.x1 + a.x2) / 2, y = (a.y1 + a.y2) / 2;
    if (cx) *cx = x;
    if (cy) *cy = y;
    return x >= 0 && x < kHor && y >= 0 && y < kVer;
}

// The part of an object a finger can actually reach: its coords clipped
// by every ancestor (a scrolled-off tile still reports coords inside
// the display, but they land on whatever covers that spot) and by the
// display itself. Returns false when nothing of the object is visible.
bool visible_rect(lv_obj_t *o, lv_area_t *out) {
    lv_obj_get_coords(o, out);
    for (lv_obj_t *p = lv_obj_get_parent(o); p != nullptr; p = lv_obj_get_parent(p)) {
        lv_area_t pa;
        lv_obj_get_coords(p, &pa);
        if (!_lv_area_intersect(out, out, &pa)) return false;
    }
    const lv_area_t disp = {0, 0, kHor - 1, kVer - 1};
    return _lv_area_intersect(out, out, &disp);
}

// Tap point = center of the visible part of the object.
bool tap_point(lv_obj_t *o, int *cx, int *cy) {
    lv_area_t v;
    if (!visible_rect(o, &v)) return false;
    if (cx) *cx = (v.x1 + v.x2) / 2;
    if (cy) *cy = (v.y1 + v.y2) / 2;
    return true;
}

lv_obj_t *find_clickable(lv_obj_t *root, const std::string &needle, bool substring = true) {
    // Plain lv_obj containers (including screens) carry CLICKABLE by
    // default in LVGL 8, and their subtree contains every descendant
    // label — returning the first match would tap the whole screen.
    // Among all matches, the right target is the SMALLEST one: the
    // actual button, not an ancestor that merely contains it.
    lv_obj_t *best = nullptr;
    int64_t best_area = INT64_MAX;
    for (lv_obj_t *o : tree(root)) {
        if (!lv_obj_has_flag(o, LV_OBJ_FLAG_CLICKABLE)) continue;
        if (hidden_in_chain(o)) continue;
        if (!subtree_has_label(o, needle, substring)) continue;
        lv_area_t a;
        lv_obj_get_coords(o, &a);
        const int64_t area = static_cast<int64_t>(a.x2 - a.x1 + 1) * (a.y2 - a.y1 + 1);
        if (area < best_area) {
            best_area = area;
            best = o;
        }
    }
    return best;
}

// Bring an object into its ancestors' visible window by scrolling the
// nearest scrollable ancestor directly. (lv_obj_scroll_to_view is NOT
// used: in LVGL 8.4 its ancestor walk dereferences the screen's NULL
// parent — a harness crash, not a product path; the product never
// calls it.) "Visible" means the object's own center is inside the
// clipped visible rect, not merely inside the display bounds.
bool ensure_visible(lv_obj_t *o) {
    auto center_visible = [o]() {
        lv_area_t v, a;
        if (!visible_rect(o, &v)) return false;
        lv_obj_get_coords(o, &a);
        const int cx = (a.x1 + a.x2) / 2, cy = (a.y1 + a.y2) / 2;
        return cx >= v.x1 && cx <= v.x2 && cy >= v.y1 && cy <= v.y2;
    };
    if (center_visible()) return true;
    for (int attempt = 0; attempt < 10; ++attempt) {
        lv_obj_t *anc = lv_obj_get_parent(o);
        while (anc != nullptr && !lv_obj_has_flag(anc, LV_OBJ_FLAG_SCROLLABLE)) {
            anc = lv_obj_get_parent(anc);
        }
        if (anc == nullptr) return false;
        lv_area_t ca, pa;
        lv_obj_get_coords(o, &ca);
        lv_obj_get_coords(anc, &pa);
        const int dy = (ca.y1 + ca.y2) / 2 - (pa.y1 + pa.y2) / 2;
        const int dx = (ca.x1 + ca.x2) / 2 - (pa.x1 + pa.x2) / 2;
        if (dx == 0 && dy == 0) break;
        lv_obj_scroll_by(anc, static_cast<lv_coord_t>(-dx), static_cast<lv_coord_t>(-dy),
                         LV_ANIM_OFF);
        pump(25);
        if (center_visible()) return true;
    }
    return center_visible();
}

bool tap_obj(lv_obj_t *o) {
    if (o == nullptr) return false;
    if (!ensure_visible(o)) return false;
    int cx = 0, cy = 0;
    if (!tap_point(o, &cx, &cy)) return false;
    if (std::getenv("SIM_DEBUG") != nullptr) {
        lv_area_t a;
        lv_obj_get_coords(o, &a);
        std::string first;
        for (lv_obj_t *x : tree(o)) {
            if (!label_text(x).empty()) { first = label_text(x); break; }
        }
        std::printf("DEBUG tap_obj: target label='%s' coords=(%d,%d)-(%d,%d) tap=(%d,%d) "
                    "screen_before=%s parents:",
                    first.c_str(), a.x1, a.y1, a.x2, a.y2, cx, cy, screen_id().c_str());
        for (lv_obj_t *p = lv_obj_get_parent(o); p != nullptr; p = lv_obj_get_parent(p)) {
            lv_area_t pa;
            lv_obj_get_coords(p, &pa);
            std::printf(" (%d,%d)-(%d,%d)", pa.x1, pa.y1, pa.x2, pa.y2);
        }
        std::printf("\n");
        std::fflush(stdout);
    }
    tap_at(cx, cy);
    if (std::getenv("SIM_DEBUG") != nullptr) {
        std::printf("DEBUG tap_obj: screen_after=%s\n", screen_id().c_str());
        std::fflush(stdout);
    }
    return true;
}

bool tap_labelled(lv_obj_t *root, const std::string &needle) {
    return tap_obj(find_clickable(root, needle));
}

std::string screen_id() {
    lv_obj_t *act = lv_scr_act();
    if (act == nullptr) return "NULL";
    // Order matters: tile labels collide with other screens' headers
    // (the blue grid contains a "Live Feed" tile; the red grid contains
    // an "FPV Watch" tile). Header titles are checked in an order that
    // disambiguates: red and blue headers before the feed/fpv headers
    // their grids' tiles would otherwise impersonate.
    if (subtree_has_label(act, "CAPTURE", true)) return "splash";
    if (subtree_has_label(act, "ATM Malware Wall", false)) return "atm";
    if (subtree_has_label(act, "Red Team", false)) return "red";
    if (subtree_has_label(act, "Blue Team", false)) return "blue";
    if (subtree_has_label(act, "FPV Watch", false)) return "fpv";
    if (subtree_has_label(act, "Live Feed", false)) return "feed";
    if (subtree_has_label(act, "BLUE TEAM", true)) return "home";
    return "unknown";
}

void debug_dump(const char *where) {
    if (std::getenv("SIM_DEBUG") == nullptr) return;
    std::printf("DEBUG %s: screen_id=%s labels=[", where, screen_id().c_str());
    for (lv_obj_t *o : tree(lv_scr_act())) {
        const std::string t = label_text(o);
        if (!t.empty()) std::printf("'%s' ", t.c_str());
    }
    std::printf("]\n");
    std::fflush(stdout);
}

bool top_has_children() { return lv_obj_get_child_cnt(lv_layer_top()) > 0; }

bool close_top() {
    if (!top_has_children()) return false;
    // Smallest clickable on the top layer = the msgbox close button.
    // (The msgbox container itself is also clickable; tapping its
    // center hits the box body and closes nothing.)
    lv_obj_t *best = nullptr;
    int64_t best_area = INT64_MAX;
    for (lv_obj_t *o : tree(lv_layer_top())) {
        if (!lv_obj_has_flag(o, LV_OBJ_FLAG_CLICKABLE) || hidden_in_chain(o)) continue;
        int cx = 0, cy = 0;
        if (!tap_point(o, &cx, &cy)) continue;
        lv_area_t a;
        lv_obj_get_coords(o, &a);
        const int64_t area = static_cast<int64_t>(a.x2 - a.x1 + 1) * (a.y2 - a.y1 + 1);
        if (area < best_area) {
            best_area = area;
            best = o;
        }
    }
    if (best == nullptr) return false;
    int cx = 0, cy = 0;
    tap_point(best, &cx, &cy);
    tap_at(cx, cy);
    pump(60);
    return !top_has_children();
}

// ------------------------------------------------------------ check framework
int g_checks = 0;
int g_fails = 0;

void check(bool cond, const char *name) {
    ++g_checks;
    if (!cond) ++g_fails;
    std::printf("CHECK %s: %s\n", name, cond ? "OK" : "FAIL");
    std::fflush(stdout);
    if (!cond) debug_dump(name);
}

uint32_t mem_used() {
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    return mon.max_used;
}

long rss_kb() {
    FILE *f = std::fopen("/proc/self/statm", "r");
    if (f == nullptr) return -1;
    long total = 0, resident = 0;
    const int rc = std::fscanf(f, "%ld %ld", &total, &resident);
    std::fclose(f);
    if (rc != 2) return -1;
    return resident * static_cast<long>(sysconf(_SC_PAGESIZE)) / 1024;
}

} // namespace

namespace {

// ------------------------------------------------------------ phase A
// Scripted exhaustive walkthrough: every screen, every tile, every
// detail view, every back path, hold-to-confirm partial + full.
void phase_a() {
    std::printf("=== PHASE A: scripted exhaustive walkthrough ===\n");

    // Splash hands off to home on its 1200 ms timer.
    pump(200);
    check(screen_id() == "splash", "A01 splash is first screen");
    pump(1600);
    check(screen_id() == "home", "A02 splash timer loads home");

    lv_obj_t *act = lv_scr_act();

    // Home -> Blue.
    check(tap_labelled(act, "BLUE TEAM"), "A03 home BLUE TEAM button tappable");
    check(screen_id() == "blue", "A04 blue grid loads");

    // Blue grid census: 12 tiles (6 scaffold + 6 locked-feature planned).
    act = lv_scr_act();
    lv_obj_t *live_tile = find_clickable(act, "Live Feed");
    check(live_tile != nullptr, "A05 blue Live Feed tile exists");
    lv_obj_t *grid = live_tile ? lv_obj_get_parent(live_tile) : nullptr;
    check(grid != nullptr && lv_obj_get_child_cnt(grid) == 12,
          "A06 blue grid has 12 tiles");

    // Every planned Blue tile: tappable, must stay on Blue (no fake nav).
    const char *blue_planned[] = {"Baseline",   "CSI Room Sense", "Sentry",
                                  "Locate",     "Spectrum",       "Watchlist",
                                  "Attack-Against-You", "Guided Sweeps",
                                  "Echo Guard", "Door Census",    "Grid-Down"};
    bool planned_ok = true;
    for (const char *name : blue_planned) {
        lv_obj_t *t = find_clickable(lv_scr_act(), name);
        if (t == nullptr || !tap_obj(t) || screen_id() != "blue") planned_ok = false;
    }
    check(planned_ok, "A07 all 11 planned blue tiles inert (stay on blue)");

    // Grid scrolls: reset to the top first (earlier tile taps may have
    // scrolled it), then a drag up must move the offset, and the bottom
    // tile must be reachable.
    if (grid != nullptr) {
        lv_obj_scroll_to_y(grid, 0, LV_ANIM_OFF);
        pump(50);
    }
    const int32_t scroll_before = grid ? lv_obj_get_scroll_y(grid) : -1;
    drag(120, 260, 120, 90, 300);
    if (std::getenv("SIM_DEBUG") != nullptr && grid != nullptr) {
        std::printf("DEBUG A08: scroll_y %d -> %d (scrollable=%d)\n", scroll_before,
                    lv_obj_get_scroll_y(grid),
                    lv_obj_has_flag(grid, LV_OBJ_FLAG_SCROLLABLE) ? 1 : 0);
        std::fflush(stdout);
    }
    drag(120, 260, 120, 90, 300);
    const int32_t scroll_after = grid ? lv_obj_get_scroll_y(grid) : -1;
    check(scroll_after > scroll_before, "A08 blue grid drag-scrolls");
    check(tap_labelled(lv_scr_act(), "Grid-Down"),
          "A09 bottom blue tile reachable after scroll");

    // Blue -> Feed (working tile), feed populates from the stub queue.
    check(tap_labelled(lv_scr_act(), "Live Feed"), "A10 Live Feed tile tappable");
    check(screen_id() == "feed", "A11 feed screen loads");
    pump(3000);
    lv_obj_t *feed_list = nullptr;
    for (lv_obj_t *o : tree(lv_scr_act())) {
        if (lv_obj_get_class(o) == &lv_list_class) feed_list = o;
    }
    check(feed_list != nullptr && lv_obj_get_child_cnt(feed_list) > 0,
          "A12 feed list populates from scan results");
    check(subtree_has_label(lv_scr_act(), "networks seen", true),
          "A13 feed count label updates");

    // Feed back -> Blue; Blue back -> Home.
    check(tap_labelled(lv_scr_act(), "Back"), "A14 feed Back tappable");
    check(screen_id() == "blue", "A15 feed back returns to blue");
    check(tap_labelled(lv_scr_act(), "Back"), "A16 blue Back tappable");
    check(screen_id() == "home", "A17 blue back returns home");

    // Home -> Red.
    check(tap_labelled(lv_scr_act(), "RED TEAM"), "A18 home RED TEAM button tappable");
    check(screen_id() == "red", "A19 red grid loads");

    // Red grid census: 6 tiles with BOARD_HAS_FPV_RX=1.
    act = lv_scr_act();
    lv_obj_t *atm_tile = find_clickable(act, "ATM Wall");
    check(atm_tile != nullptr, "A20 red ATM Wall tile exists");
    lv_obj_t *rgrid = atm_tile ? lv_obj_get_parent(atm_tile) : nullptr;
    check(rgrid != nullptr && lv_obj_get_child_cnt(rgrid) == 6,
          "A21 red grid has 6 tiles");

    // Planned Red tiles inert.
    const char *red_planned[] = {"Camera Census", "Overwatch", "Parity tools", "Replay Lab"};
    bool rplanned_ok = true;
    for (const char *name : red_planned) {
        lv_obj_t *t = find_clickable(lv_scr_act(), name);
        if (t == nullptr || !tap_obj(t) || screen_id() != "red") rplanned_ok = false;
    }
    check(rplanned_ok, "A22 all 4 planned red tiles inert (stay on red)");

    // Hold-to-confirm: partial hold must NOT fire.
    lv_obj_t *hold = find_clickable(lv_scr_act(), "HOLD: demo action");
    check(hold != nullptr, "A23 hold-to-confirm widget exists");
    if (hold != nullptr) {
        ensure_visible(hold);
        pump(30);
        int cx = 0, cy = 0;
        center_on_screen(hold, &cx, &cy);
        press_at(cx, cy);
        pump(600);  // half of the 1200 ms hold
        check(!top_has_children(), "A24 partial hold (600/1200 ms) does not fire");
        release();
        pump(900);  // drain: 600 ms of fill drains at 2x in ~300 ms
        check(!top_has_children(), "A25 released partial hold never fires");
        // Full hold fires exactly once, while still pressed.
        press_at(cx, cy);
        pump(1500);
        check(top_has_children(), "A26 full hold (1500 ms) fires confirm msgbox");
        check(subtree_has_label(lv_layer_top(), "Hold confirmed", true),
              "A27 confirm msgbox is the demo stub message");
        release();
        pump(900);  // full drain (1200 ms of fill drains at 2x in ~600 ms):
                    // the widget re-arms only at zero, by design
        check(close_top(), "A28 confirm msgbox closes");
        // Re-arm: after a full drain the widget must fire again.
        press_at(cx, cy);
        pump(1500);
        const bool refired = top_has_children();
        release();
        pump(200);
        if (refired) close_top();
        check(refired, "A29 hold widget re-arms and fires a second time");
    }

    // Red -> ATM Wall: every family row opens its detail msgbox.
    check(tap_labelled(lv_scr_act(), "ATM Wall"), "A30 ATM Wall tile tappable");
    check(screen_id() == "atm", "A31 atm screen loads");
    lv_obj_t *atm_list = nullptr;
    for (lv_obj_t *o : tree(lv_scr_act())) {
        if (lv_obj_get_class(o) == &lv_list_class) atm_list = o;
    }
    check(atm_list != nullptr &&
              lv_obj_get_child_cnt(atm_list) == static_cast<uint32_t>(kAtmFamilyCount),
          "A32 atm list shows every family");
    bool fam_ok = true;
    for (std::size_t i = 0; i < kAtmFamilyCount; ++i) {
        if (!tap_labelled(lv_scr_act(), kAtmFamilies[i].name)) { fam_ok = false; break; }
        if (!top_has_children() ||
            !subtree_has_label(lv_layer_top(), kAtmFamilies[i].name, true)) {
            fam_ok = false;
            break;
        }
        if (!close_top()) { fam_ok = false; break; }
    }
    check(fam_ok, "A33 every atm family opens + closes its detail msgbox");
    check(tap_labelled(lv_scr_act(), "Back"), "A34 atm Back tappable");
    check(screen_id() == "red", "A35 atm back returns to red");

    // Red -> FPV Watch across the stub's sweep scenarios.
    sim_fpv_set_mode(0);
    const int starts_before = sim_fpv_start_calls();
    check(tap_labelled(lv_scr_act(), "FPV Watch"), "A36 FPV Watch tile tappable");
    check(screen_id() == "fpv", "A37 fpv screen loads");
    check(sim_fpv_start_calls() == starts_before + 1, "A38 entering fpv starts sweep");
    pump(1200);
    check(subtree_has_label(lv_scr_act(), "sweeping", true),
          "A39 fpv shows sweeping state while sweep incomplete");
    sim_fpv_set_mode(1);
    pump(1200);
    check(subtree_has_label(lv_scr_act(), "no FPV video found", true),
          "A40 fpv zero-lock state renders");
    sim_fpv_set_mode(2);
    pump(1200);
    check(subtree_has_label(lv_scr_act(), "LOCK R4", true),
          "A41 fpv lock state renders strongest lock");
    lv_obj_t *fpv_list = nullptr;
    for (lv_obj_t *o : tree(lv_scr_act())) {
        if (lv_obj_get_class(o) == &lv_list_class) fpv_list = o;
    }
    check(fpv_list != nullptr && lv_obj_get_child_cnt(fpv_list) == 3,
          "A42 fpv lock list shows all 3 locks");
    sim_fpv_set_mode(3);  // mutating snapshots: rebuild path under churn
    pump(4000);
    check(screen_id() == "fpv", "A43 fpv survives mutating snapshots");
    const int stops_before = sim_fpv_stop_calls();
    check(tap_labelled(lv_scr_act(), "Back"), "A44 fpv Back tappable");
    check(screen_id() == "red", "A45 fpv back returns to red");
    check(sim_fpv_stop_calls() == stops_before + 1, "A46 leaving fpv stops sweep");

    // Red back -> Home. Full loop closed.
    check(tap_labelled(lv_scr_act(), "Back"), "A47 red Back tappable");
    check(screen_id() == "home", "A48 red back returns home");

    std::printf("PHASE A: %d checks, %d failures\n", g_checks, g_fails);
    std::fflush(stdout);
}

// ------------------------------------------------------------ phase B
// Seeded random walk: stray taps, drags, msgbox encounters, long pumps.
int phase_b(uint32_t seed, long actions) {
    std::printf("=== PHASE B: random walk seed=%u actions=%ld ===\n", seed, actions);
    std::mt19937 rng(seed);
    std::set<std::string> sigs;
    std::set<std::string> transitions;
    long msgboxes = 0;
    uint32_t mem_start = mem_used();
    uint32_t mem_peak = mem_start;

    auto signature = []() {
        std::string s = screen_id();
        s += "|";
        for (lv_obj_t *o : tree(lv_scr_act())) {
            const std::string t = label_text(o);
            if (!t.empty()) {
                s += t;
                s += ";";
                if (s.size() > 2048) break;
            }
        }
        return s;
    };

    std::string prev = screen_id();
    sigs.insert(signature());
    for (long i = 0; i < actions; ++i) {
        const unsigned r = rng() % 100;
        if (r < 55) {
            // Tap a random visible clickable on the active screen
            // (or the top layer, if a msgbox is up).
            lv_obj_t *root = top_has_children() ? lv_layer_top() : lv_scr_act();
            std::vector<lv_obj_t *> cand;
            for (lv_obj_t *o : tree(root)) {
                int cx = 0, cy = 0;
                if (lv_obj_has_flag(o, LV_OBJ_FLAG_CLICKABLE) && !hidden_in_chain(o) &&
                    tap_point(o, &cx, &cy))
                    cand.push_back(o);
            }
            if (!cand.empty()) {
                lv_obj_t *o = cand[rng() % cand.size()];
                int cx = 0, cy = 0;
                tap_point(o, &cx, &cy);
                tap_at(cx, cy);
            } else {
                tap_at(static_cast<int>(rng() % kHor), static_cast<int>(rng() % kVer));
            }
        } else if (r < 70) {
            drag(static_cast<int>(rng() % kHor), static_cast<int>(rng() % kVer),
                 static_cast<int>(rng() % kHor), static_cast<int>(rng() % kVer),
                 120 + rng() % 300);
        } else if (r < 85) {
            tap_at(static_cast<int>(rng() % kHor), static_cast<int>(rng() % kVer));
        } else {
            pump(150 + rng() % 700);
        }
        pump(25);
        if (top_has_children()) {
            ++msgboxes;
            if (rng() % 2 == 0) close_top();
        }
        const std::string now = screen_id();
        if (now != prev) {
            transitions.insert(prev + "->" + now);
            prev = now;
        }
        if (i % 500 == 499) sigs.insert(signature());
        if (i % 250 == 249) {
            const uint32_t u = mem_used();
            if (u > mem_peak) mem_peak = u;
            lv_mem_monitor_t mon;
            lv_mem_monitor(&mon);
            std::printf("B progress actions=%ld screen=%s lv_mem_max_used=%u free=%u "
                        "frag=%u%% feed_rows_emitted=%ld rss_kb=%ld\n",
                        i + 1, now.c_str(), u, mon.free_size, mon.frag_pct,
                        sim_feed_emitted(), rss_kb());
            std::fflush(stdout);
        }
        if (lv_scr_act() == nullptr) {
            std::printf("B FINDING: active screen became NULL at action %ld\n", i);
            return 1;
        }
    }
    const uint32_t u = mem_used();
    if (u > mem_peak) mem_peak = u;
    std::printf("B DONE: distinct screen signatures=%zu transitions=%zu msgbox_encounters=%ld "
                "lv_mem start=%u peak=%u end=%u (pool %u)\n",
                sigs.size(), transitions.size(), msgboxes, mem_start, mem_peak, u,
                static_cast<unsigned>(LV_MEM_SIZE));
    std::printf("B transitions:");
    for (const auto &t : transitions) std::printf(" %s", t.c_str());
    std::printf("\n");
    std::fflush(stdout);
    return 0;
}

// ------------------------------------------------------------ phase C (flood)
int phase_c() {
    std::printf("=== PHASE C: feed flood probe (accelerated refills, unlimited budget) ===\n");
    sim_feed_set_flood(true);
    sim_feed_set_budget(-1);
    // Sub-pumped approach so the log shows exactly how far the feed
    // gets before the pool outcome — including if it never survives
    // the splash wait (which, at this refill rate, it does not).
    for (int i = 0; i < 18; ++i) {
        pump(100);
        lv_mem_monitor_t mon;
        lv_mem_monitor(&mon);
        std::printf("C pre items_emitted=%ld lv_mem_free=%u frag=%u%% screen=%s\n",
                    sim_feed_emitted(), mon.free_size, mon.frag_pct, screen_id().c_str());
        std::fflush(stdout);
    }
    if (!tap_labelled(lv_scr_act(), "BLUE TEAM")) { std::printf("C: cannot reach blue\n"); return 2; }
    if (!tap_labelled(lv_scr_act(), "Live Feed")) { std::printf("C: cannot reach feed\n"); return 2; }
    if (screen_id() != "feed") { std::printf("C: not on feed screen\n"); return 2; }
    lv_obj_t *list = nullptr;
    for (lv_obj_t *o : tree(lv_scr_act())) {
        if (lv_obj_get_class(o) == &lv_list_class) list = o;
    }
    if (list == nullptr) { std::printf("C: feed list not found\n"); return 2; }
    std::printf("C baseline: items=%u already accumulated during navigation, emitted=%ld\n",
                lv_obj_get_child_cnt(list), sim_feed_emitted());
    std::fflush(stdout);
    for (int chunk = 0; chunk < 9000; ++chunk) {
        pump(100);
        const uint32_t n = lv_obj_get_child_cnt(list);
        lv_mem_monitor_t mon;
        lv_mem_monitor(&mon);
        std::printf("C progress items=%u lv_mem_free=%u frag=%u%% emitted=%ld\n", n,
                    mon.free_size, mon.frag_pct, sim_feed_emitted());
        std::fflush(stdout);
        if (n >= 2000) {
            std::printf("C RESULT: SURVIVED to %u items (cap) — no exhaustion failure\n", n);
            return 0;
        }
    }
    std::printf("C RESULT: survived 900 s of accelerated flood below cap\n");
    return 0;
}

void sim_init() {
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
}

} // namespace

// Called by the sim assert handler (sim_assert.h) before it aborts:
// dump the LVGL pool state so a malloc assert is self-describing.
extern "C" void sim_on_assert(void) {
    lv_mem_monitor_t mon;
    lv_mem_monitor(&mon);
    std::fprintf(stderr,
                 "SIM: lv pool at assert: total=%u free=%u max_used=%u used=%u%% frag=%u%%\n",
                 mon.total_size, mon.free_size, mon.max_used, mon.used_pct, mon.frag_pct);
    std::fflush(stderr);
}

int main(int argc, char **argv) {
    const std::string mode = argc > 1 ? argv[1] : "walk";
    sim_init();
    ui_init();
    if (mode == "probe") {
        lv_mem_monitor_t mon;
        lv_mem_monitor(&mon);
        std::printf("PROBE: ui_init completed. pool total=%u free=%u max_used=%u used=%u%% "
                    "frag=%u%%\n",
                    mon.total_size, mon.free_size, mon.max_used, mon.used_pct, mon.frag_pct);
        return 0;
    }
    if (mode == "dumpred") {
        pump(1800);
        tap_labelled(lv_scr_act(), "RED TEAM");
        pump(100);
        std::printf("screen=%s\n", screen_id().c_str());
        for (lv_obj_t *o : tree(lv_scr_act())) {
            if (!lv_obj_has_flag(o, LV_OBJ_FLAG_CLICKABLE)) continue;
            lv_area_t a;
            lv_obj_get_coords(o, &a);
            std::string first;
            for (lv_obj_t *x : tree(o)) {
                if (!label_text(x).empty()) { first = label_text(x); break; }
            }
            std::printf("clickable (%d,%d)-(%d,%d) first_label='%s'\n", a.x1, a.y1, a.x2,
                        a.y2, first.c_str());
        }
        return 0;
    }
    if (mode == "flood") return phase_c();
    // Optional 4th arg: cap on total fake-scan results (feed rows) for
    // this process. -1 (default) = unbounded, matching the real device,
    // whose scan core re-reports every AP every sweep forever.
    if (argc > 4) sim_feed_set_budget(std::strtol(argv[4], nullptr, 10));
    phase_a();
    const uint32_t seed = argc > 2 ? static_cast<uint32_t>(std::strtoul(argv[2], nullptr, 10)) : 1;
    const long actions = argc > 3 ? std::strtol(argv[3], nullptr, 10) : 10000;
    const int b = phase_b(seed, actions);
    std::printf("SIM RESULT: checks=%d fails=%d phase_b_rc=%d flushes=%u\n", g_checks, g_fails,
                b, g_flush_count);
    return (g_fails == 0 && b == 0) ? 0 : 1;
}
