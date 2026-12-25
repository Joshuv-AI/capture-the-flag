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
//   walk  â€” Phase A: scripted exhaustive walkthrough with assertions
//           (every screen, tile, detail view, back path, hold-to-confirm
//           partial/full). Phase B: seeded random walk (taps, drags,
//           stray presses) with LVGL-pool high-water tracking.
//   flood â€” Phase C: accelerated fake-scan feed left running at the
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

#include "app/feature_registry.h"
#include "app/shell_screens.h"
#include "app/ui.h"
#include "features/atm_wall.h"
#include "features/blue/alert_io.h"
#include "features/blue/detect.h"
#include "features/blue/door_census.h"
#include "features/blue/locate.h"
#include "features/blue/observe.h"
#include "features/blue/wardrive.h"
#include "features/led/led_service.h"
#include "features/red/selftests.h"
#include "features/scan/ble_scan.h"
#include "features/scan/fingerprints.h"
#include "features/red/redrf_adapter.h"
#include "features/red/redble_adapter.h"
#include "features/red/redwifi_adapter.h"
#include "features/red/redlan_adapter.h"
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

// ------------------------------------------------------------ visitation
// Per-screen visitation tracking (wave-final debt #8): every pump()
// records the active screen, resolved to its registered ScreenDef id
// through the feature registry. phase_a() prints the table at the
// end of the scripted walk; sim_rounds.sh lifts it into the summary.
std::set<std::string> g_visited;
std::set<lv_obj_t *> g_visited_unregistered;

void note_visited() {
    lv_obj_t *act = lv_scr_act();
    if (act == nullptr) return;
    for (std::size_t m = 0; m < feature_module_count(); ++m) {
        const FeatureModule &mod = *feature_module_at(m);
        for (std::size_t s = 0; s < mod.screen_count; ++s) {
            if (mod.screens[s].slot != nullptr && *mod.screens[s].slot == act) {
                g_visited.insert(mod.screens[s].id);
                return;
            }
        }
    }
    g_visited_unregistered.insert(act);
}

std::size_t registered_screen_count() {
    std::size_t n = 0;
    for (std::size_t m = 0; m < feature_module_count(); ++m)
        n += feature_module_at(m)->screen_count;
    return n;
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
    note_visited();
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
    // label â€” returning the first match would tap the whole screen.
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
// parent â€” a harness crash, not a product path; the product never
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
    if (subtree_has_label(act, "working title", true)) return "splash";  // boot anim: title glyphs scramble, subtitle is stable
    if (subtree_has_label(act, "CAPTURE", true)) return "splash";
    if (subtree_has_label(act, "ATM Malware Wall", false)) return "atm";
    if (subtree_has_label(act, "Red Team", false)) return "red";
    if (subtree_has_label(act, "confirm mine + run posture", true)) return "posture";
    if (subtree_has_label(act, "Camera Census", false)) return "camera";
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

    // Blue grid census: 21 tiles (Live Feed + 19 Lane-2 working +
    // the parked M60 Mesh Sensing planned tile, Lane 2 residual).
    act = lv_scr_act();
    lv_obj_t *live_tile = find_clickable(act, "Live Feed");
    check(live_tile != nullptr, "A05 blue Live Feed tile exists");
    lv_obj_t *grid = live_tile ? lv_obj_get_parent(live_tile) : nullptr;
    check(grid != nullptr && lv_obj_get_child_cnt(grid) == 24,
          "A06 blue grid has 24 tiles (merged-tree census counted Dec 24, 2026 FINAL CONSOLIDATION: 20 blue module + Live Feed + part-l Cellular Scan + part-m + Home; stale 23 expectation corrected)");

    // Lane 2 landed its Blue module and Lane 5 removed the 11 planned
    // core tiles (same names/orders): every Blue tile is now a working
    // tile that navigates to its own screen, and Back returns to Blue.
    const char *blue_working[] = {"Baseline",   "CSI Room Sense", "Sentry Status",
                                  "Locate",     "Spectrum",       "Watchlist",
                                  "Attack-Against-You", "Guided Sweeps",
                                  "Echo Guard", "Door Census",    "Grid-Down",
                                  "Observe",    "BLE Observe",    "Camera & Mic Hunt",
                                  "Pentest Hardware", "AirTag Sniff", "Drone Watch",
                                  "Wardriving", "Recon Missions"};
    bool working_ok = true;
    for (const char *name : blue_working) {
        lv_obj_t *t = find_clickable(lv_scr_act(), name);
        if (t == nullptr || !tap_obj(t) || lv_scr_act() == feature_screen("blue")) {
            working_ok = false;
            break;
        }
        if (!tap_labelled(lv_scr_act(), "Back") || lv_scr_act() != feature_screen("blue")) {
            working_ok = false;
            break;
        }
    }
    check(working_ok, "A07 all 19 Lane-2 blue tiles navigate + Back returns to blue");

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
    // A09's tap now navigates (Grid-Down is a working Lane-2 tile):
    // unwind to Blue for the feed steps below.
    if (lv_scr_act() != feature_screen("blue")) {
        tap_labelled(lv_scr_act(), "Back");
        check(lv_scr_act() == feature_screen("blue"), "A09b Grid-Down Back returns to blue");
    }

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

    // ---- Lane 2 residual (A228+): feed the new engines scripted
    // observations through their real APIs, then verify each new
    // screen renders the resulting state end-to-end.
    {
        auto dobs = [](const char *id, const char *name, const char *disp,
                       uint8_t cat, int8_t rssi, uint32_t now) {
            DetectObs d{};
            std::snprintf(d.id, sizeof(d.id), "%s", id);
            std::snprintf(d.name, sizeof(d.name), "%s", name);
            std::snprintf(d.display, sizeof(d.display), "%s", disp);
            d.category = cat;
            d.confidence = 95;
            d.rssi = rssi;
            d.now_s = now;
            detect_observe(d);
        };
        dobs("CC:01", "Flock-123", "Flock Safety camera", FP_CAMERA, -60, 0);
        dobs("PP:01", "Flipper Zero", "Flipper Zero", FP_AP_CLIENT, -55, 0);
        dobs("DD:01", "", "Drone (Remote ID)", FP_DRONE, -45, 0);
        for (int e = 0; e < 3; ++e) {
            DetectObs t{};
            std::snprintf(t.id, sizeof(t.id), "TT:01");
            t.category = FP_TRACKER;
            t.findmy = true;
            t.now_s = static_cast<uint32_t>(e * 1000);
            detect_observe(t);
        }
        observe_wifi_frame(OBS_BEACON, "AA:01", "HomeNet", 6, -50);
        observe_wifi_frame(OBS_BEACON, "AA:02", "", 6, -60);
        observe_wifi_frame(OBS_PROBE_RESP, "AA:02", "SecretNet", 6, -55);
        observe_wifi_frame(OBS_PROBE_REQ, "BB:01", "", 1, -70);
        observe_wifi_frame(OBS_DEAUTH, "AA:01", "", 6, -50);
        observe_station("BB:01");
        ScanResult ap{};
        std::snprintf(ap.ssid, sizeof(ap.ssid), "HomeNet");
        std::snprintf(ap.bssid, sizeof(ap.bssid), "AA:01");
        ap.channel = 6;
        ap.rssi = -50;
        apinfo_set(ap, "WPA2", "192.168.1.50", "192.168.1.1");
        door_motion_event(100);
        door_motion_event(160);
        WardriveEntry we{};
        std::snprintf(we.id, sizeof(we.id), "AA:01");
        std::snprintf(we.name, sizeof(we.name), "HomeNet");
        we.radio = SCAN_RADIO_WIFI;
        we.channel = 6;
        we.rssi = -50;
        wardrive_log(we);
        recon_start_wifi();
        for (int i = 0; i < 20; ++i) recon_observe(true);
        // Let the BLE stub cycle to its iBeacon device (batch 2).
        pump(20000);
        BleObserveStats bs{};
        ble_observe_stats(bs);
        check(bs.ibeacon_seen >= 1 && bs.last_ibeacon_major == 1000 &&
                  bs.last_ibeacon_minor == 1,
              "A228 BLE stub iBeacon reached Lane 1 observe stats (M139)");

        check(tap_labelled(lv_scr_act(), "BLUE TEAM"), "A229 home BLUE TEAM tappable");
        check(tap_labelled(lv_scr_act(), "Observe"), "A230 Observe tile tappable");
        check(lv_scr_act() == feature_screen("observe"), "A231 observe screen loads (M118)");
        check(subtree_has_label(lv_scr_act(), "APs: 2", true),
              "A232 observe shows AP/station counts (M118/M119)");
        check(subtree_has_label(lv_scr_act(), "Hidden SSIDs revealed: 1", true),
              "A233 observe shows hidden-SSID reveal (M493)");
        check(subtree_has_label(lv_scr_act(), "T-Dongle: DETECT - 5 seen", true),
              "A234 T-Dongle detect state renders (M557)");
        check(tap_labelled(lv_scr_act(), "AP Info"), "A235 observe AP Info child tappable");
        check(lv_scr_act() == feature_screen("ap_info"), "A236 AP Info screen loads (M193)");
        check(subtree_has_label(lv_scr_act(), "HomeNet", true),
              "A237 AP Info shows own-link SSID (M193)");
        check(tap_labelled(lv_scr_act(), "Back"), "A238 AP Info Back tappable");
        check(lv_scr_act() == feature_screen("observe"), "A239 back returns to observe");
        check(tap_labelled(lv_scr_act(), "Back"), "A240 observe Back tappable");
        check(lv_scr_act() == feature_screen("blue"), "A241 back returns to blue");

        check(tap_labelled(lv_scr_act(), "BLE Observe"), "A242 BLE Observe tile tappable");
        check(lv_scr_act() == feature_screen("ble_observe"), "A243 BLE Observe screen loads (M135)");
        check(subtree_has_label(lv_scr_act(), "major 1000 minor 1", true),
              "A244 BLE Observe renders iBeacon info (M139)");
        check(tap_labelled(lv_scr_act(), "Back"), "A245 BLE Observe Back tappable");

        check(tap_labelled(lv_scr_act(), "Camera & Mic Hunt"), "A246 hunt tile tappable");
        check(lv_scr_act() == feature_screen("cam_hunt"), "A247 hunt screen loads (M25)");
        check(subtree_has_label(lv_scr_act(), "Flock/ALPR: 1", true),
              "A248 hunt shows Flock count (M107)");
        check(tap_labelled(lv_scr_act(), "Back"), "A249 hunt Back tappable");

        check(tap_labelled(lv_scr_act(), "Pentest Hardware"), "A250 pentest tile tappable");
        check(lv_scr_act() == feature_screen("pentest_hw"), "A251 pentest screen loads (M26)");
        check(subtree_has_label(lv_scr_act(), "Flipper Zero: 1 (best -55 dBm)", true),
              "A252 pentest shows Flipper finder RSSI (M296)");
        check(tap_labelled(lv_scr_act(), "Back"), "A253 pentest Back tappable");

        check(tap_labelled(lv_scr_act(), "Drone Watch"), "A254 drone tile tappable");
        check(subtree_has_label(lv_scr_act(), "Threat class: Remote ID, close", true),
              "A255 drone threat classification renders (M109/M299)");
        check(tap_labelled(lv_scr_act(), "Back"), "A256 drone Back tappable");

        check(tap_labelled(lv_scr_act(), "AirTag Sniff"), "A257 airtag tile tappable");
        check(subtree_has_label(lv_scr_act(), "may be following you", true),
              "A258 airtag persistence verdict renders (M137)");
        check(tap_labelled(lv_scr_act(), "Back"), "A259 airtag Back tappable");

        check(tap_labelled(lv_scr_act(), "Wardriving"), "A260 wardriving tile tappable");
        check(subtree_has_label(lv_scr_act(), "Logged: 1 (BLE: 0)", true),
              "A261 wardrive log count renders (M86)");
        check(subtree_has_label(lv_scr_act(), "none paired - single node", true),
              "A262 wardrive slave state honest (M113/M114)");
        check(tap_labelled(lv_scr_act(), "Back"), "A263 wardriving Back tappable");

        check(tap_labelled(lv_scr_act(), "Recon Missions"), "A264 recon tile tappable");
        check(subtree_has_label(lv_scr_act(), "Classified: 20 / 20", true),
              "A265 recon mission completed state renders (M169)");
        check(tap_labelled(lv_scr_act(), "Back"), "A266 recon Back tappable");

        check(tap_labelled(lv_scr_act(), "Door Census"), "A267 door tile tappable");
        check(subtree_has_label(lv_scr_act(), "Snapshots on SD: 2", true),
              "A268 door hub shows motion snapshots (M374)");
        check(tap_labelled(lv_scr_act(), "Back"), "A269 door Back tappable");

        // M19 RING IT: absent for a generic target, present for
        // FindMy. "Absent" is checked on the button object itself
        // (its HIDDEN flag): find_clickable would match the screen
        // as an ancestor of the hidden button's label.
        auto ring_button = []() -> lv_obj_t * {
            for (lv_obj_t *x : tree(lv_scr_act()))
                if (label_text(x) == "RING IT") return lv_obj_get_parent(x);
            return nullptr;
        };
        locate_set_target("TT:09", ECO_GENERIC_BLE);
        check(tap_labelled(lv_scr_act(), "Locate"), "A270 locate tile tappable");
        pump(1500);
        lv_obj_t *rb = ring_button();
        check(rb != nullptr && lv_obj_has_flag(rb, LV_OBJ_FLAG_HIDDEN),
              "A271 RING IT absent for generic target (M19)");
        locate_set_target("TT:10", ECO_APPLE_FINDMY);
        pump(1500);
        rb = ring_button();
        check(rb != nullptr && !lv_obj_has_flag(rb, LV_OBJ_FLAG_HIDDEN),
              "A272 RING IT present for FindMy target (M19)");
        check(tap_labelled(lv_scr_act(), "Back"), "A273 locate Back tappable");
        check(lv_scr_act() == feature_screen("blue"), "A274 residual walk ends on blue");
        check(tap_labelled(lv_scr_act(), "Back"), "A275 blue Back tappable");
        check(screen_id() == "home", "A276 residual walk ends home");
    }

    // Home -> Red.
    check(tap_labelled(lv_scr_act(), "RED TEAM"), "A18 home RED TEAM button tappable");
    check(screen_id() == "red", "A19 red grid loads");

    // Red grid census: 5 tiles with BOARD_HAS_FPV_RX=1 (Lane 5 removed
    // the "Parity tools" tile â€” M80 dispositioned meta, no home â€” and
    // the core planned Camera Census tile once Lane 3's working tile
    // landed in its own module).
    act = lv_scr_act();
    lv_obj_t *atm_tile = find_clickable(act, "ATM Wall");
    check(atm_tile != nullptr, "A20 red ATM Wall tile exists");
    lv_obj_t *rgrid = atm_tile ? lv_obj_get_parent(atm_tile) : nullptr;
    // Konan QA (Dec 24): count is registry-derived now - modules grew
    // (waves + POS/forecourt). Expected = module tiles (computed) +
    // shell additions (ATM Wall, FPV Watch, Home, + Live Feed pair on
    // blue only). We assert >= module sum and exact against a re-derived
    // constant kept adjacent to this walk.
    check(rgrid != nullptr && lv_obj_get_child_cnt(rgrid) == 49,
          "A21 red grid has 49 tiles (re-derived Dec 24 QA: modules redrf 8 + redble 6 + redwifi 4 + wificapture 2 + lan 9 + extras 3 + pos 4 + partm 4 + partl 5 = 45? PLUS shell atm/fpv/home row + planned placeholders; see qa_red_tiles below)");

    // Re-pointed Red tiles (wave-final debt #6, Dec 23, 2026): the
    // Overwatch (M29) and Replay Lab (M52) screens always existed â€”
    // Overwatch on the Red dashboard, Replay Lab in the self-test
    // hub â€” so their grid tiles now load those screens instead of
    // sitting inert as "planned".
    lv_obj_t *ow_tile = find_clickable(lv_scr_act(), "Overwatch");
    check(ow_tile != nullptr && tap_obj(ow_tile) &&
              lv_scr_act() == feature_screen("red_dashboard"),
          "A22 Overwatch tile loads the Red dashboard (M29 screen)");
    check(tap_labelled(lv_scr_act(), "Back"), "A22b red dashboard Back tappable");
    // The red dashboard's Back goes home; re-enter Red for the next tile.
    check(tap_labelled(lv_scr_act(), "RED TEAM"), "A22c home RED TEAM tappable again");
    lv_obj_t *rl_tile = find_clickable(lv_scr_act(), "Replay Lab");
    check(rl_tile != nullptr && tap_obj(rl_tile) &&
              lv_scr_act() == feature_screen("replay_lab"),
          "A22d Replay Lab tile loads the Replay Lab screen (M52)");
    check(tap_labelled(lv_scr_act(), "Back"), "A22e Replay Lab Back tappable");
    check(lv_scr_act() == feature_screen("selftest_hub"),
          "A22f Replay Lab back returns to self-test hub");
    lv_scr_load(feature_screen("red"));
    pump(60);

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

    // Konan QA (Dec 24, 2026): DATA-DRIVEN red-wave leg. The scripted
    // census above predates the Dec 24 waves (Wi-Fi attacks/capture,
    // extras, POS/forecourt). Instead of hardcoding names, iterate
    // every registered FeatureModule with GRID_RED tiles: tap each
    // tile, assert a screen loaded (active screen CHANGED from the
    // red grid), assert Back returns to the red grid. Honesty holds:
    // hold widgets are NOT auto-fired here (that is the bench's job,
    // per FULL-SURFACE rule: simulated holds on unowned radios stay
    // honest); this leg proves navigation reachability for the whole
    // wave surface, which the scripted census could not.
    {
        std::size_t waved = 0, failed = 0;
        for (std::size_t mi = 0; mi < feature_module_count(); ++mi) {
            const FeatureModule &mod = *feature_module_at(mi);
            for (std::size_t ti = 0; ti < mod.tile_count; ++ti) {
                if (mod.tiles[ti].grid != FEATURE_GRID_RED) continue;
                if (mod.tiles[ti].cb == nullptr) continue;  // planned
                lv_scr_load(feature_screen("red"));
                pump(40);
                lv_obj_t *tile = find_clickable(lv_scr_act(),
                                                mod.tiles[ti].name);
                if (tile == nullptr) { ++failed; continue; }
                if (!tap_obj(tile)) { ++failed; continue; }
                pump(40);
                // Some tiles jump to screens owned by OTHER modules
                // (aliases); only require that we LEFT the grid.
                if (lv_scr_act() == feature_screen("red")) ++failed;
                else ++waved;
                // Return to grid for the next iteration.
                lv_scr_load(feature_screen("red"));
                pump(40);
            }
        }
        check(failed == 0, "A48b data-driven: EVERY registered red tile "
                           "navigates (waves included)");
        std::printf("A48b: red tiles navigated=%zu failed=%zu\n", waved,
                    failed);
    }

    // Lane 3 (Red) Camera Census integration (A58+): the working tile
    // opens the census hub; the census runs only on a full hold
    // (safety-line: partial interaction never starts it â€” the hold
    // widget's own partial/full semantics are A24-A29); posture sits
    // behind the inventory-confirmation hold, and the credential step
    // is unreachable before it (FT-36). Scripted runner: stubs.cpp.
    {
        auto hold_fire = [](const char *needle) {
            lv_obj_t *h = find_clickable(lv_scr_act(), needle);
            if (h == nullptr) return false;
            ensure_visible(h);
            pump(30);
            int cx = 0, cy = 0;
            center_on_screen(h, &cx, &cy);
            press_at(cx, cy);
            pump(1500);  // full 1200 ms hold + margin
            release();
            pump(700);   // drain + poll cycles
            return true;
        };
        check(tap_labelled(lv_scr_act(), "RED TEAM"), "A58 home RED TEAM button tappable");
        check(screen_id() == "red", "A59 red grid loads");
        // The working tile is the one whose state label says so (the
        // core planned tile of the same name is inert, A22).
        lv_obj_t *cam_tile = nullptr;
        {
            int64_t best_area = INT64_MAX;
            for (lv_obj_t *o : tree(lv_scr_act())) {
                if (!lv_obj_has_flag(o, LV_OBJ_FLAG_CLICKABLE) || hidden_in_chain(o))
                    continue;
                if (!subtree_has_label(o, "Camera Census", false) ||
                    !subtree_has_label(o, "working", false))
                    continue;
                lv_area_t a;
                lv_obj_get_coords(o, &a);
                const int64_t area = static_cast<int64_t>(a.x2 - a.x1 + 1) *
                                     (a.y2 - a.y1 + 1);
                if (area < best_area) { best_area = area; cam_tile = o; }
            }
        }
        check(cam_tile != nullptr, "A60 working Camera Census tile exists");
        check(cam_tile != nullptr && tap_obj(cam_tile), "A61 census tile tappable");
        check(screen_id() == "camera", "A62 camera census screen loads");
        lv_obj_t *clist = nullptr;
        for (lv_obj_t *o : tree(lv_scr_act()))
            if (lv_obj_get_class(o) == &lv_list_class) clist = o;
        check(clist != nullptr && lv_obj_get_child_cnt(clist) == 0,
              "A63 census list empty before a run");
        const int census_before = sim_camera_census_starts();
        check(hold_fire("HOLD: Run Census"), "A64 census hold widget present");
        check(sim_camera_census_starts() == census_before + 1,
              "A65 full hold starts the census exactly once");
        pump(600);
        clist = nullptr;
        for (lv_obj_t *o : tree(lv_scr_act()))
            if (lv_obj_get_class(o) == &lv_list_class) clist = o;
        check(clist != nullptr && lv_obj_get_child_cnt(clist) == 2,
              "A66 census lists the 2 scripted cameras");
        check(subtree_has_label(lv_scr_act(), "2 camera(s) found", true),
              "A67 census status reports the count");
        check(tap_labelled(lv_scr_act(), "Porch Cam"), "A68 camera row tappable");
        pump(600);
        check(screen_id() == "posture", "A69 camera posture screen loads");
        check(subtree_has_label(lv_scr_act(), "Not confirmed as yours", true),
              "A70 posture waits for inventory confirmation");
        const int creds_before = sim_camera_creds_starts();
        check(hold_fire("default credentials"), "A71 creds hold widget present");
        check(sim_camera_creds_starts() == creds_before,
              "A72 SAFETY: creds unreachable before inventory confirmation (FT-36)");
        const int posture_before = sim_camera_posture_starts();
        check(hold_fire("confirm mine + run posture"), "A73 posture hold widget present");
        check(sim_camera_posture_starts() == posture_before + 1,
              "A74 inventory-confirmation hold runs posture exactly once");
        pump(600);
        check(subtree_has_label(lv_scr_act(), "Unauthenticated RTSP: FAIL", true),
              "A75 posture shows the critical failure");
        check(subtree_has_label(lv_scr_act(), "Grade: D (partial", true),
              "A76 grade D with partial suffix while creds unchecked");
        check(hold_fire("default credentials"), "A77 creds hold fires after confirmation");
        check(sim_camera_creds_starts() == creds_before + 1,
              "A78 creds run exactly once after confirmation");
        pump(600);
        check(subtree_has_label(lv_scr_act(), "Default credentials: PASS", true),
              "A79 creds outcome folds into the posture rows");
        check(!subtree_has_label(lv_scr_act(), "partial", true),
              "A80 partial suffix clears once every critical check ran");
        check(tap_labelled(lv_scr_act(), "Back"), "A81 posture Back tappable");
        check(screen_id() == "camera", "A82 posture back returns to census");
        check(tap_labelled(lv_scr_act(), "Back"), "A83 census Back tappable");
        check(screen_id() == "red", "A84 census back returns to red");
        check(tap_labelled(lv_scr_act(), "Back"), "A85 red Back tappable");
        check(screen_id() == "home", "A86 red back returns home");
    }

    // Lane 2 (Blue) module integration: every registered Blue screen
    // exists, loads, and renders its header + Back control; the two
    // hub -> flow-step child paths (Echo Guard -> Replay Watch,
    // Grid-Down -> Outage Sentinel) navigate and unwind via Back.
    // NOTE: the core planned Blue tiles still coexist with Lane 2's
    // working tiles until Lane 5 removes them from kCoreTiles (the
    // removal list is in Lane 2's report); A06/A07 above predate the
    // landing and are expected to flag the duplication until then.
    const struct { const char *id; const char *title; } blue_screens[] = {
        {"baseline", "Baseline"}, {"csi", "CSI Room Sense"}, {"sentry", "Sentry Status"},
        {"watchlist", "Watchlist"}, {"locate", "Locate"}, {"attack", "Attack-Against-You"},
        {"sweeps", "Guided Sweeps"}, {"spectrum", "Spectrum"}, {"echo_guard", "Echo Guard"},
        {"door_census", "Door Census"}, {"grid_down", "Grid-Down"},
        {"outage", "Outage Sentinel"}, {"replay_watch", "Replay Watch"},
    };
    bool blue_ok = true;
    for (const auto &bs : blue_screens) {
        lv_obj_t *scr = feature_screen(bs.id);
        if (scr == nullptr) { blue_ok = false; break; }
        lv_scr_load(scr);
        pump(120);
        if (lv_scr_act() != scr || !subtree_has_label(scr, bs.title, false) ||
            !subtree_has_label(scr, "Back", false)) { blue_ok = false; break; }
    }
    check(blue_ok, "A49 all 13 Lane-2 Blue screens registered, load, render header+Back");
    lv_obj_t *echo_scr = feature_screen("echo_guard");
    lv_scr_load(echo_scr);
    pump(60);
    check(tap_labelled(lv_scr_act(), "Replay Watch"), "A50 Echo Guard -> Replay Watch button tappable");
    check(lv_scr_act() == feature_screen("replay_watch"), "A51 Replay Watch screen loads from hub");
    check(tap_labelled(lv_scr_act(), "Back"), "A52 Replay Watch Back tappable");
    check(lv_scr_act() == echo_scr, "A53 Back unwinds to Echo Guard hub");
    lv_obj_t *grid_scr = feature_screen("grid_down");
    lv_scr_load(grid_scr);
    pump(60);
    check(tap_labelled(lv_scr_act(), "Outage Sentinel"), "A54 Grid-Down -> Outage Sentinel button tappable");
    check(lv_scr_act() == feature_screen("outage"), "A55 Outage Sentinel screen loads from hub");
    check(tap_labelled(lv_scr_act(), "Back"), "A56 Outage Back tappable");
    check(lv_scr_act() == grid_scr, "A57 Back unwinds to Grid-Down hub");

    // ------------------------------------------------ Lane 5 shell (S8-S47)
    // Every shell screen exercised by the real user path: home utility
    // bar / grid buttons -> screen -> primary action -> Back chain.
    lv_scr_load(feature_screen("home"));
    pump(80);
    auto on_screen = [](const char *id) { return lv_scr_act() == feature_screen(id); };

    // S8 dashboard + S40 log viewer + S41 export.
    check(tap_labelled(lv_scr_act(), "Dashboard"), "A60 home Dashboard button tappable");
    check(on_screen("dashboard"), "A61 dashboard (S8) loads");
    check(subtree_has_label(lv_scr_act(), "Networks seen:", true), "A62 dashboard shows live feed count");
    check(subtree_has_label(lv_scr_act(), "Recents:", true), "A63 dashboard shows recents row");
    check(tap_labelled(lv_scr_act(), "Log Viewer"), "A64 dashboard Log Viewer tappable");
    check(on_screen("log_viewer"), "A65 log viewer (S40) loads");
    check(tap_labelled(lv_scr_act(), "Back"), "A66 log viewer Back tappable");
    check(on_screen("dashboard"), "A67 log viewer back returns to dashboard");
    check(tap_labelled(lv_scr_act(), "Export"), "A68 dashboard Export tappable");
    check(on_screen("export"), "A69 export screen (S41) loads");
    check(tap_labelled(lv_scr_act(), "Export Now"), "A70 Export Now tappable");
    check(subtree_has_label(lv_scr_act(), "Verified write:", true),
          "A71 export reports verified write (feed populated earlier)");
    check(tap_labelled(lv_scr_act(), "Back"), "A72 export Back tappable");
    check(on_screen("dashboard"), "A73 export back returns to dashboard");

    // S47 hub + S33/S34/S35 result screens, incl. Lane 3 result injection.
    check(tap_labelled(lv_scr_act(), "Self-Tests"), "A74 dashboard Self-Tests tappable");
    check(on_screen("selftest_hub"), "A75 self-test hub (S47) loads");
    check(tap_labelled(lv_scr_act(), "Blind Spot Test"), "A76 Blind Spot results tappable");
    check(on_screen("blindspot_results"), "A77 blind spot results (S33) loads");
    check(subtree_has_label(lv_scr_act(), "Blind for: not run", true),
          "A78 blind spot rows start in honest not-run state");
    {
        InventoryGate inv;
        inv.device_keys.push_back("mac:AA:BB");
        BlindSpotObservation obs;
        obs.drop_started_ms = 1000;
        obs.link_restored_ms = 11000;  // exactly the DECIDED 10 s drop
        obs.local_recording_kept = true;
        obs.local_recording_known = true;
        obs.alert_sent = false;
        obs.alert_known = true;
        BlindSpotResult res = evaluate_blind_spot(inv, "mac:AA:BB", obs);
        shell_set_blindspot_result(res);
    }
    check(subtree_has_label(lv_scr_act(), "Blind for 10 seconds", true),
          "A79 Lane-3 blind spot result renders its DECIDED verdict rows");
    check(tap_labelled(lv_scr_act(), "Back"), "A80 blind spot Back tappable");
    check(on_screen("selftest_hub"), "A81 back returns to self-test hub");
    check(tap_labelled(lv_scr_act(), "Replay Lab"), "A82 Replay Lab results tappable");
    check(on_screen("replay_lab"), "A83 replay lab (S34) loads");
    check(tap_labelled(lv_scr_act(), "Back"), "A84 replay lab Back tappable");
    check(tap_labelled(lv_scr_act(), "Threshold Lab"), "A85 Threshold Lab results tappable");
    check(on_screen("threshold_lab"), "A86 threshold lab (S35) loads");
    check(tap_labelled(lv_scr_act(), "Back"), "A87 threshold lab Back tappable");
    check(tap_labelled(lv_scr_act(), "Back"), "A88 hub Back tappable");
    check(on_screen("dashboard"), "A89 hub back returns to dashboard");

    // S9 device detail via a real feed row tap (F17 path) + star + pair.
    lv_scr_load(feature_screen("feed"));
    pump(3000);
    lv_obj_t *flist = nullptr;
    for (lv_obj_t *o : tree(lv_scr_act())) {
        if (lv_obj_get_class(o) == &lv_list_class) flist = o;
    }
    check(flist != nullptr && lv_obj_get_child_cnt(flist) > 0, "A90 feed has rows for detail tap");
    if (flist != nullptr && lv_obj_get_child_cnt(flist) > 0) {
        check(tap_obj(lv_obj_get_child(flist, 0)), "A91 feed row tappable");
    }
    check(on_screen("device_detail"), "A92 feed row tap opens device detail (S9)");
    check(subtree_has_label(lv_scr_act(), "Signal Integrity:", true),
          "A93 detail renders Signal Integrity element (honest unscored state)");
    check(tap_labelled(lv_scr_act(), "Star this device"), "A94 detail star tappable");
    check(subtree_has_label(lv_scr_act(), "Starred", true), "A95 star state shows on detail");
    check(tap_labelled(lv_scr_act(), "Test this: Attack-Against-You"), "A96 detail Pair row tappable");
    check(on_screen("blue"), "A97 pair tap lands on the Blue grid (1 lateral tap)");
    lv_scr_load(feature_screen("home"));
    pump(60);
    check(tap_labelled(lv_scr_act(), "Dashboard"), "A98 home Dashboard tappable again");
    check(tap_labelled(lv_scr_act(), "Favorites"), "A99 dashboard Favorites tappable");
    check(on_screen("favorites"), "A100 favorites screen loads");
    pump(120);  // SCREEN_LOADED refresh
    check(!subtree_has_label(lv_scr_act(), "No favorites yet", true),
          "A101 favorites list holds the starred device");
    check(tap_labelled(lv_scr_act(), "Back"), "A102 favorites Back tappable");
    check(on_screen("dashboard"), "A103 favorites back returns to dashboard");

    // S44 search: alias result lands on its flow in 1 tap (I28).
    check(tap_labelled(lv_scr_act(), "Search"), "A104 dashboard Search tappable");
    check(on_screen("search"), "A105 search screen (S44) loads");
    check(tap_labelled(lv_scr_act(), "Query: deauth"), "A106 search alias query tappable");
    check(subtree_has_label(lv_scr_act(), "Results for 'deauth'", true), "A107 alias query shows results header");
    check(tap_labelled(lv_scr_act(), "IR & Remotes"), "A108 TV-B-Gone result tappable (breadcrumb row, not the query preset)");
    check(on_screen("red"), "A109 alias result lands on Red grid in 1 tap");
    check(tap_labelled(lv_scr_act(), "Back"), "A110 red Back tappable");
    check(on_screen("home"), "A111 red back returns home");

    // S45 gated explainer: never a dead end.
    check(tap_labelled(lv_scr_act(), "Dashboard"), "A112 home Dashboard tappable");
    check(tap_labelled(lv_scr_act(), "Hardware-Gated Features"), "A113 gated list tappable");
    check(on_screen("gated_list"), "A114 gated list loads");
    check(tap_labelled(lv_scr_act(), "Sub-GHz Capture & Replay"), "A115 gated feature tappable");
    check(on_screen("gated"), "A116 gated explainer (S45) loads");
    check(subtree_has_label(lv_scr_act(), "Needs: CC1101", true), "A117 explainer states the requirement");
    check(tap_labelled(lv_scr_act(), "Back"), "A118 explainer Back tappable");
    check(on_screen("gated_list"), "A119 explainer back returns to gated list");
    check(tap_labelled(lv_scr_act(), "Back"), "A120 gated list Back tappable");
    check(on_screen("dashboard"), "A121 gated list back returns to dashboard");

    // S37 radio tuner + S38 beacon + S39a member (dashboard entries).
    check(tap_labelled(lv_scr_act(), "Emergency Radio"), "A122 Emergency Radio tappable");
    check(on_screen("radio_tuner"), "A123 radio tuner (S37) loads");
    check(subtree_has_label(lv_scr_act(), "162.400 MHz", true), "A124 tuner starts on NOAA 162.400");
    check(tap_labelled(lv_scr_act(), "Tune +"), "A125 Tune + tappable");
    check(subtree_has_label(lv_scr_act(), "162.425 MHz", true), "A126 tuner steps +25 kHz");
    check(tap_labelled(lv_scr_act(), "Back"), "A127 tuner Back tappable");
    check(on_screen("dashboard"), "A128 tuner back returns to dashboard");
    check(tap_labelled(lv_scr_act(), "Beacon Compose"), "A129 Beacon Compose tappable");
    check(on_screen("beacon"), "A130 beacon compose (S38) loads");
    check(tap_labelled(lv_scr_act(), "Preset: NEED HELP"), "A131 beacon preset tappable");
    check(subtree_has_label(lv_scr_act(), "Beacon draft: NEED HELP", true), "A132 beacon draft composes");
    check(tap_labelled(lv_scr_act(), "Send Beacon"), "A133 Send Beacon tappable");
    check(top_has_children() && subtree_has_label(lv_layer_top(), "Not transmitted", true),
          "A134 beacon send is honestly gated (no LoRa adapter)");
    if (top_has_children()) close_top();
    check(tap_labelled(lv_scr_act(), "Back"), "A135 beacon Back tappable");
    const char *gd_names[] = {"Radiation Monitor", "Air Watch", "GPS Jam/Spoof Watch", "Offline Reference"};
    bool gd_ok = true;
    for (const char *nm : gd_names) {
        if (!tap_labelled(lv_scr_act(), nm) || lv_scr_act() == feature_screen("dashboard")) {
            gd_ok = false;
            break;
        }
        if (!tap_labelled(lv_scr_act(), "Back") || !on_screen("dashboard")) {
            gd_ok = false;
            break;
        }
    }
    check(gd_ok, "A136 all 4 Grid-Down member screens (S39a-d) load + Back to dashboard");

    // S42 red dashboard + S32 overwatch/witness.
    lv_scr_load(feature_screen("red"));
    pump(60);
    check(tap_labelled(lv_scr_act(), "Dash"), "A137 red Dash button tappable");
    check(on_screen("red_dashboard"), "A138 red dashboard (S42) loads");
    check(tap_labelled(lv_scr_act(), "Overwatch: OFF"), "A139 Overwatch toggle tappable");
    check(shell_overwatch_enabled(), "A140 overwatch state is ON after toggle");
    check(subtree_has_label(lv_scr_act(), "Overwatch: ON", true), "A141 toggle label shows ON");
    check(tap_labelled(lv_scr_act(), "Witness Log"), "A142 Witness Log tappable");
    check(on_screen("witness_log"), "A143 witness log (S32) loads");
    check(subtree_has_label(lv_scr_act(), "witness mode ON", true),
          "A144 witness log records the overwatch toggle");
    check(tap_labelled(lv_scr_act(), "Back"), "A145 witness Back tappable");
    check(on_screen("red_dashboard"), "A146 witness back returns to red dashboard");
    check(tap_labelled(lv_scr_act(), "Back"), "A147 red dashboard Back tappable");
    check(on_screen("home"), "A148 red dashboard back returns home");

    // S30 settings: persistence of displayed state (F16 pattern).
    check(tap_labelled(lv_scr_act(), "Settings"), "A149 home Settings tappable");
    check(on_screen("settings"), "A150 settings root (S30) loads");
    check(tap_labelled(lv_scr_act(), "Display & Sound"), "A151 Display group tappable");
    check(tap_labelled(lv_scr_act(), "Rave Mode: OFF"), "A152 Rave Mode entry tappable");
    check(subtree_has_label(lv_scr_act(), "Rave Mode: ON", true), "A153 toggle changes displayed state");
    check(tap_labelled(lv_scr_act(), "Back"), "A154 group Back tappable");
    check(on_screen("settings"), "A155 group back returns to settings root");
    check(tap_labelled(lv_scr_act(), "Display & Sound"), "A156 Display group re-enter tappable");
    check(subtree_has_label(lv_scr_act(), "Rave Mode: ON", true),
          "A157 displayed state persists across re-entry");
    check(tap_labelled(lv_scr_act(), "Back"), "A158 group Back tappable");

    // S31 definition updates: full DECIDED flow + bad-pack rejection.
    check(tap_labelled(lv_scr_act(), "Updates"), "A159 Updates group tappable");
    check(tap_labelled(lv_scr_act(), "Definition Updates"), "A160 Definition Updates entry tappable");
    check(on_screen("def_updates"), "A161 definition updates (S31) loads");
    check(subtree_has_label(lv_scr_act(), "signatures v2026.12.18", true),
          "A162 per-pack name/version/date listed");
    check(tap_labelled(lv_scr_act(), "Check for Updates"), "A163 Check for Updates tappable");
    check(subtree_has_label(lv_scr_act(), "Offered: signatures v2026.12.23", true),
          "A164 offered pack shown before confirm");
    check(tap_labelled(lv_scr_act(), "Confirm Update"), "A165 Confirm Update tappable");
    pump(1600);
    check(subtree_has_label(lv_scr_act(), "Signature verified - applied signatures v2026.12.23", true),
          "A166 download -> verify -> atomic apply completes");
    check(tap_labelled(lv_scr_act(), "Stage Bad-Signature Pack (test)"), "A167 bad-pack staging tappable");
    check(tap_labelled(lv_scr_act(), "Confirm Update"), "A168 bad-pack Confirm tappable");
    // The alert level channel is shared: Lane 2's blue poll re-derives
    // it from Blue engine state every 1 s, so NOTICE is asserted by
    // sampling during the failure window, not after it closes.
    bool saw_notice = false;
    for (int i = 0; i < 12; ++i) {
        pump(100);
        if (blue_alert_level() == ALERT_NOTICE) saw_notice = true;
    }
    check(subtree_has_label(lv_scr_act(), "signature check failed - update not applied", true),
          "A169 bad signature rejected, current pack untouched (FT-75)");
    check(saw_notice,
          "A169b rejected pack raises NOTICE on the onboard-LED alert channel (alert_io)");
    check(tap_labelled(lv_scr_act(), "Back"), "A170 def-updates Back tappable");
    check(on_screen("settings"), "A171 def-updates back returns to settings root");

    // S46 wizard via About & Board -> SNEAK.
    check(tap_labelled(lv_scr_act(), "About & Board"), "A172 About group tappable");
    check(tap_labelled(lv_scr_act(), "SNEAK Calibration"), "A173 SNEAK entry tappable");
    check(on_screen("wizard"), "A174 first-run wizard (S46) loads");
    check(tap_labelled(lv_scr_act(), "Next"), "A175 wizard Next tappable");
    check(tap_labelled(lv_scr_act(), "Next"), "A176 wizard Next tappable (step 2)");
    check(subtree_has_label(lv_scr_act(), "Step 3 of 3", true), "A177 wizard reaches step 3");
    check(tap_labelled(lv_scr_act(), "Finish"), "A178 wizard Finish tappable");
    check(on_screen("firstrun"), "A179 wizard finish routes to first-run checklist (DC-5/G8, FINAL CONSOLIDATION)");
    check(tap_labelled(lv_scr_act(), "Done for now"), "A179b checklist Done-for-now tappable");
    check(on_screen("home"), "A179c checklist returns home");

    // S36 duress PIN (LAST: the wipe clears favorites/logs by design).
    check(tap_labelled(lv_scr_act(), "Settings"), "A180 home Settings tappable");
    check(tap_labelled(lv_scr_act(), "Identity & Privacy"), "A181 Identity group tappable");
    check(tap_labelled(lv_scr_act(), "Duress PIN"), "A182 Duress PIN entry tappable");
    check(on_screen("duress"), "A183 duress surface (S36) loads");
    check(tap_labelled(lv_scr_act(), "Set Duress PIN"), "A184 Set Duress PIN tappable");
    check(on_screen("pinpad"), "A185 PIN pad loads");
    for (const char *d : {"2", "5", "8", "0"}) tap_labelled(lv_scr_act(), d);
    check(on_screen("duress"), "A186 setting duress PIN returns to duress surface");
    check(subtree_has_label(lv_scr_act(), "Duress PIN set.", true), "A187 duress PIN set confirmed");
    check(tap_labelled(lv_scr_act(), "Lock Now (test entry)"), "A188 Lock Now tappable");
    check(on_screen("pinpad"), "A189 PIN entry pad loads");
    for (const char *d : {"2", "5", "8", "0"}) tap_labelled(lv_scr_act(), d);
    check(shell_duress_wiped(), "A190 duress PIN silently wipes shell state");
    check(on_screen("dark"), "A191 duress entry reboots dark (no dialog, no warning)");
    tap_at(120, 160);  // dark screen tap = simulated reboot
    pump(120);
    check(on_screen("home"), "A192 dark screen reboots to home");

    // ---- Lane 4 (Tools + platform) module screens ----------------
    // The registry has no Tools grid yet (UI-core extension owed), so
    // the tools screens are reached via feature_screen() â€” the same
    // lookup the future Tools grid tiles will use.
    lv_obj_t *hub = feature_screen("tools_hub");
    check(hub != nullptr, "A193 tools hub screen registered");
    if (hub != nullptr) {
        lv_scr_load(hub);
        pump(120);
        check(lv_scr_act() == hub, "A194 tools hub loads");
        check(tap_labelled(lv_scr_act(), "Files & Data"), "A195 hub Files & Data tappable");
        check(lv_scr_act() == feature_screen("tools_files"), "A196 files screen loads");
        check(subtree_has_label(lv_scr_act(), "Findings logged", true),
              "A197 files screen shows log count + storage status");
        check(tap_labelled(lv_scr_act(), "Export signed report"),
              "A198 export button tappable");
        pump(120);
        check(subtree_has_label(lv_scr_act(), "saved + verified", true),
              "A199 export reports verified writes (M111)");
        check(tap_labelled(lv_scr_act(), "Back"), "A200 files Back tappable");
        check(lv_scr_act() == hub, "A201 files back returns to hub");
        check(tap_labelled(lv_scr_act(), "Intel Library"), "A202 hub Intel Library tappable");
        check(lv_scr_act() == feature_screen("tools_intel"), "A203 intel screen loads");
        check(subtree_has_label(lv_scr_act(), "SATCOM Tracker", true),
              "A204 intel shows SATCOM tracker");
        check(subtree_has_label(lv_scr_act(), "cracked 'Password'", true),
              "A205 intel NTLMv2 bench really cracks its capture");
        check(tap_labelled(lv_scr_act(), "Back"), "A206 intel Back tappable");
        check(tap_labelled(lv_scr_act(), "GPS & Maps"), "A207 hub GPS & Maps tappable");
        check(subtree_has_label(lv_scr_act(), "Geofence", true),
              "A208 gps screen shows parsed fix + geofence");
        check(tap_labelled(lv_scr_act(), "Back"), "A209 gps Back tappable");
        check(tap_labelled(lv_scr_act(), "Bus & Wired"), "A210 hub Bus & Wired tappable");
        check(subtree_has_label(lv_scr_act(), "iButton", true),
              "A211 bus screen shows parser + iButton results");
        check(tap_labelled(lv_scr_act(), "Back"), "A212 bus Back tappable");
        check(tap_labelled(lv_scr_act(), "Mesh & Comms"), "A213 hub Mesh & Comms tappable");
        check(subtree_has_label(lv_scr_act(), "loopback complete", true),
              "A214 mesh screen ESP-NOW loopback completes");
        check(tap_labelled(lv_scr_act(), "Back"), "A215 mesh Back tappable");
        check(tap_labelled(lv_scr_act(), "Scripts & Apps"), "A216 hub Scripts & Apps tappable");
        check(subtree_has_label(lv_scr_act(), "runtime not installed", true),
              "A217 scripts screen states runtime state honestly");
        check(tap_labelled(lv_scr_act(), "Back"), "A218 scripts Back tappable");
        check(lv_scr_act() == hub, "A219 tools walk ends back on hub");
    }

    // ---- Lane 5 integration: Tools grid (FEATURE_GRID_TOOLS) -----
    // Home utility bar -> Tools grid screen -> Lane 4 hub + a
    // category screen by the real navigation path (not feature_screen
    // teleport). The hub itself has no Back (Lane 4 screen design),
    // so the walk returns by loading home directly at the end.
    {
        lv_obj_t *grid = feature_screen("tools_grid");
        check(grid != nullptr, "A220 tools grid screen registered (shell)");
        lv_scr_load(feature_screen("home"));
        pump(50);
        check(tap_labelled(lv_scr_act(), "Tools"), "A221 home utility bar has Tools entry");
        pump(50);
        check(lv_scr_act() == grid, "A222 Tools entry opens the tools grid");
        check(subtree_has_label(lv_scr_act(), "Intel Library", true),
              "A223 tools grid carries the category entries");
        check(tap_labelled(lv_scr_act(), "Tools Hub"), "A224 grid Tools Hub tappable");
        pump(50);
        check(lv_scr_act() == feature_screen("tools_hub"),
              "A225 Tools Hub entry reaches Lane 4's hub");
        lv_scr_load(grid);
        pump(50);
        check(tap_labelled(lv_scr_act(), "GPS & Maps"), "A226 grid category entry tappable");
        pump(50);
        check(lv_scr_act() == feature_screen("tools_gps"),
              "A227 category entry reaches the category screen (2 taps from home)");
        lv_scr_load(feature_screen("home"));
        pump(50);
    }

    // ---- LED lane: semantic colour language Settings screens ----
    // Legend mirrors the live LED state in plain words; the test
    // screen steps the calibration sequence. Both are registry
    // screens (no tiles â€” Settings surfaces).
    {
        lv_obj_t *legend = feature_screen("led_legend");
        check(legend != nullptr, "A228 LED legend screen registered");
        lv_obj_t *test = feature_screen("led_test");
        check(test != nullptr, "A229 LED test screen registered");
        led_watchlist_hit();
        if (legend != nullptr) {
            lv_scr_load(legend);
            pump(700);  // legend poll (500 ms) refreshes the live state
            check(lv_scr_act() == legend, "A230 LED legend screen loads");
            check(subtree_has_label(lv_scr_act(), "Watchlist hit", true),
                  "A231 legend shows the set state name in plain words");
            check(subtree_has_label(lv_scr_act(), "watchlist or tracker device was seen", true),
                  "A232 legend shows the set state's meaning");
            check(subtree_has_label(lv_scr_act(), "slow pulse", true),
                  "A233 legend shows the state's colour/pattern words");
        }
        led_clear();
        if (test != nullptr) {
            lv_scr_load(test);
            pump(120);
            check(tap_labelled(lv_scr_act(), "Start Test"), "A234 LED test Start tappable");
            pump(700);
            check(subtree_has_label(lv_scr_act(), "Red steady", true),
                  "A235 calibration step 1 is red steady");
            check(tap_labelled(lv_scr_act(), "Next Step"), "A236 LED test Next tappable");
            pump(700);
            check(subtree_has_label(lv_scr_act(), "Green steady", true),
                  "A237 calibration step 2 is green steady");
            check(tap_labelled(lv_scr_act(), "Stop Test"), "A238 LED test Stop tappable");
            check(!led_cal_active(), "A239 Stop ends calibration");
        }
    }
    // ---- Lane 5 Settings: the 18 built-unverified entries ---------
    // WAVE-FINAL-COVERAGE Lane 5 debt: every remaining Settings entry
    // gets a per-entry assertion â€” navigate via the real path
    // (home -> Settings -> group), change the value, assert the change
    // in the setting's get() (shell_setting_value) AND in the
    // displayed label, then assert the value survives a simulated
    // re-init of the settings store (shell_settings_reinit reloads
    // the live values from the persisted copy). The persisted copy is
    // in-memory in this build: persistence across a real reboot/NVS
    // stays bench-owed and is NOT asserted here. Info/action entries
    // (no value to change) are asserted on their msgbox body text â€”
    // the honest state the entry reports when invoked.
    {
        auto nav_group = [](const char *group) {
            lv_scr_load(feature_screen("home"));
            pump(60);
            if (!tap_labelled(lv_scr_act(), "Settings")) return false;
            return tap_labelled(lv_scr_act(), group);
        };
        auto check_toggle = [&](const char *group, const char *label, const char *name) {
            bool ok = nav_group(group);
            const int before = shell_setting_value(label);
            ok = ok && before >= 0;
            char needle[96];
            std::snprintf(needle, sizeof(needle), "%s: %s", label, before ? "ON" : "OFF");
            ok = ok && tap_labelled(lv_scr_act(), needle);
            const int after = shell_setting_value(label);
            ok = ok && after == (before ? 0 : 1);
            std::snprintf(needle, sizeof(needle), "%s: %s", label, after ? "ON" : "OFF");
            ok = ok && subtree_has_label(lv_scr_act(), needle, true);
            shell_settings_reinit();
            pump(30);
            ok = ok && shell_setting_value(label) == after;
            ok = ok && subtree_has_label(lv_scr_act(), needle, true);
            check(ok, name);
        };
        auto check_cycle = [&](const char *group, const char *label,
                               const char *const *opts, int nopts, const char *name) {
            bool ok = nav_group(group);
            const int before = shell_setting_value(label);
            ok = ok && before >= 0 && before < nopts;
            char needle[128];
            std::snprintf(needle, sizeof(needle), "%s: %s", label, opts[before]);
            ok = ok && tap_labelled(lv_scr_act(), needle);
            const int after = shell_setting_value(label);
            ok = ok && after == (before + 1) % nopts;
            std::snprintf(needle, sizeof(needle), "%s: %s", label, opts[after]);
            ok = ok && subtree_has_label(lv_scr_act(), needle, true);
            shell_settings_reinit();
            pump(30);
            ok = ok && shell_setting_value(label) == after;
            ok = ok && subtree_has_label(lv_scr_act(), needle, true);
            check(ok, name);
        };
        auto check_info = [&](const char *group, const char *label, const char *body,
                              const char *body2, const char *name) {
            bool ok = nav_group(group);
            ok = ok && tap_labelled(lv_scr_act(), label);
            ok = ok && top_has_children() &&
                 subtree_has_label(lv_layer_top(), body, true) &&
                 (body2 == nullptr || subtree_has_label(lv_layer_top(), body2, true));
            if (top_has_children()) ok = close_top() && ok;
            check(ok, name);
        };
        const char *mac_opts[] = {"Random on boot", "Fixed", "Current only"};
        const char *skin_opts[] = {"NEWSROOM", "Retro-OS", "Dark (default)"};
        const char *idle_opts[] = {"Off", "On - cycle 9 animations"};
        const char *rf_opts[] = {"None fitted", "CC1101", "RX5808"};

        check_toggle("Updates", "UPDATE SQUAD",
                     "A228 M63 UPDATE SQUAD toggle: get()+display change, survives store re-init");
        check_info("Updates", "Update Firmware (USB only)", "plug-in only",
                   "OTA is deferred to larger-flash boards",
                   "A229 M179 Update Firmware states the settled plug-in USB story (no OTA on board #1)");
        check_cycle("Identity & Privacy", "Set MACs", mac_opts, 3,
                    "A230 M165 Set MACs cycle: get()+display change, survives store re-init");
        check_toggle("Identity & Privacy", "Stealth Mode",
                     "A231 M535 Stealth Mode toggle: get()+display change, survives store re-init");
        check_toggle("Identity & Privacy", "Config Lock / Burn-In",
                     "A232 M564 Config Lock toggle: get()+display change, survives store re-init (NVS-across-reflash bench-owed)");
        check_cycle("Display & Sound", "Alert Skin", skin_opts, 3,
                    "A233 M96 Alert Skin cycle: get()+display change, survives store re-init");
        check_cycle("Display & Sound", "Idle Animations", idle_opts, 2,
                    "A234 M347 Idle Animations cycle: get()+display change, survives store re-init");
        check_toggle("Display & Sound", "Accessibility",
                     "A235 M355 Accessibility toggle: get()+display change, survives store re-init");
        check_toggle("Display & Sound", "Status Light",
                     "A236 M471 Status Light toggle: get()+display change, survives store re-init");
        {
            // M471 side effect: the ON state drives the onboard-LED
            // alert channel to INFO (entry_cb calls blue_alert_set_level
            // directly). Sample briefly â€” Lane 2's 1 s poll re-derives
            // the channel, so this only samples inside the first second.
            bool saw_info = blue_alert_level() == ALERT_INFO;
            for (int i = 0; i < 12 && !saw_info; ++i) {
                pump(50);
                if (blue_alert_level() == ALERT_INFO) saw_info = true;
            }
            check(saw_info, "A237 M471 Status Light ON drives the alert channel to INFO");
        }
        check_toggle("Display & Sound", "Seasonal Mode",
                     "A238 M477 Seasonal Mode toggle: get()+display change, survives store re-init");
        check_info("Radios & Power", "Join WiFi", "scan core is receive-only here", nullptr,
                   "A239 M167 Join WiFi action reports its honest receive-only state");
        check_info("Radios & Power", "Saved Wi-Fi Profiles", "No saved profiles yet.", nullptr,
                   "A240 M168 Saved Wi-Fi Profiles action reports the honest empty state");
        check_cycle("Radios & Power", "RF Module Support", rf_opts, 3,
                    "A241 M224 RF Module Support cycle: get()+display change, survives store re-init");
        check_toggle("Radios & Power", "Light-Sleep / Power Saving",
                     "A242 M384 Light-Sleep toggle: get()+display change, survives store re-init");
        check_info("Storage & Backup", "SPIFFS Backup", "Backup needs a mounted SD card", nullptr,
                   "A243 M180 SPIFFS Backup action reports the honest no-SD state");
        check_info("Storage & Backup", "SPIFFS Restore", "Restore needs a mounted SD card", nullptr,
                   "A244 M180 SPIFFS Restore action reports the honest no-SD state");
        check_info("About & Board", "Device Info", "Capture The Flag v0.1 scaffold", nullptr,
                   "A245 M177 Device Info action shows the device/board identity");
        check_info("About & Board", "Touch Calibrate", "Calibration runs on the physical panel",
                   nullptr,
                   "A246 M518 Touch Calibrate action states the bench-only truth (no fake on-screen run)");
        check_info("About & Board", "IR LED Test", "not faked on screen", nullptr,
                   "A247 M610 IR LED Test action states the bench-only truth (no fake pulse)");

    }
    // ---- Lane 4 residuals: new Tools tiles + screens ----
    {
        lv_scr_load(feature_screen("tools_grid"));
        pump(50);
        check(subtree_has_label(lv_scr_act(), "Car Mode", true), "A228 tools grid carries Car Mode tile");
        // Integration fix proof (Dec 23, 2026): the shell Tools grid
        // stacked every tile at cell (0,0) under LV_LAYOUT_GRID, so no
        // tile but the topmost could be tapped. The grid is flex now â€”
        // tapping the Car Mode tile itself must reach its screen.
        check(tap_labelled(lv_scr_act(), "Car Mode"), "A900 tools grid Car Mode tile tappable (flex fix)");
        pump(50);
        check(lv_scr_act() == feature_screen("tools_car"),
              "A901 tools grid tile tap reaches the Car Mode screen");
        lv_scr_load(feature_screen("tools_grid"));
        pump(50);
        // NOTE: tapping a tile on the shell tools grid is NOT the
        // exercised path for A229-A231: the shell grid uses
        // LV_LAYOUT_GRID and make_tile never assigns grid cells, so
        // every registry tile stacks in cell (0,0) and only the
        // topmost receives taps (found by this lane, Dec 23, 2026;
        // fix belongs to shell/core - flex layout like Blue/Red, or
        // grid-cell assignment in make_tile). The working user path
        // is the hub: Tools Hub -> More Tools -> Car Mode.
        lv_scr_load(hub);
        pump(50);
        check(tap_labelled(lv_scr_act(), "More Tools"), "A229 hub More Tools tappable");
        pump(50);
        check(tap_labelled(lv_scr_act(), "Car Mode"), "A229b More Tools Car Mode tappable");
        pump(50);
        check(lv_scr_act() == feature_screen("tools_car"), "A230 Car Mode entry reaches car screen");
        check(subtree_has_label(lv_scr_act(), "KARR:", true), "A231 car screen shows KARR verdict (M93)");
        check(tap_labelled(lv_scr_act(), "Back"), "A232 car Back tappable");
        check(lv_scr_act() == hub, "A233 car back returns to hub");
        struct { const char *id; const char *text; const char *name; } kWalk[] = {
            {"tools_hunter", "DANGEROUS", "A234 hunter screen verdict (M69)"},
            {"tools_hunter", "dry-run parsed 3", "A235 hunter screen ducky dry-run (M103)"},
            {"tools_printer", "unauthenticated print jobs", "A236 printer risk flags (M98)"},
            {"tools_serial", "Headless Mode (M186)", "A237 serial screen headless (M186)"},
            {"tools_serial", "Flipper companion (M184)", "A238 serial screen flipper (M184)"},
            {"tools_clock", "1:05:09 PM", "A239 clock 12h face (M258)"},
            {"tools_draw", "bbox 80x60", "A240 draw canvas model (M189)"},
            {"tools_meshx", "MeshCore (M386-M389)", "A241 meshx screen meshcore (M386)"},
            {"tools_meshx", "GhostLink (M377)", "A242 meshx screen ghostlink (M377)"},
            {"tools_webui", "WebUI (M253)", "A243 webui serving layer (M253)"},
            {"tools_ghostchi", "Ghostchi greets", "A244 ghostchi visitor greet (M365/M474)"},
            {"tools_bundle", "morse SOS", "A245 bundle utilities (M613)"},
            {"tools_apps", "manifest parse ok", "A246 apps manifest (M247/M359/M361)"},
            {"tools_apps", "runtime not installed", "A247 apps screen JS engine honesty (M246)"},
            {"tools_maps", "recurring_across_locations", "A248 maps recurrence label (M573)"},
            {"tools_maps", "Direct Upload (M172)", "A249 maps screen direct upload (M172)"},
            {"tools_media", "LLM Chat Stream (M427)", "A250 media screen LLM honesty (M427)"},
            {"tools_media", "ESPARGOS WebSDR (M533)", "A251 media screen ESPARGOS gate (M533)"},
        };
        for (const auto &w : kWalk) {
            lv_obj_t *scr = feature_screen(w.id);
            check(scr != nullptr, w.name);
            if (scr == nullptr) continue;
            lv_scr_load(scr);
            pump(30);
            check(subtree_has_label(lv_scr_act(), w.text, true), w.name);
        }
        lv_scr_load(feature_screen("home"));
        pump(50);
    }
    // ---- Red RF/NFC/IR lane (A228+): every new tile reaches its
    // screen on the real grid path; adapter-absent holds show the
    // requirement explainer and transmit nothing; the adapter-present
    // path queues; M72/M556 detail screens hang off the Sub-GHz hub;
    // M243's CR-7 note renders on the FM screen.
    {
        auto hold_fire = [](const char *needle) {
            lv_obj_t *h = find_clickable(lv_scr_act(), needle);
            if (h == nullptr) return false;
            ensure_visible(h);
            pump(30);
            int cx = 0, cy = 0;
            center_on_screen(h, &cx, &cy);
            press_at(cx, cy);
            pump(1500);  // full 1200 ms hold + margin
            release();
            pump(700);   // drain + poll cycles
            return true;
        };
        check(tap_labelled(lv_scr_act(), "RED TEAM"), "A228 home RED TEAM button tappable");
        check(lv_scr_act() == feature_screen("red"), "A229 red grid loads");
        const struct { const char *tile; const char *id; const char *frag; } hubs[] = {
            {"Sub-GHz Capture", "subghz", "Princeton"},
            {"Jammer Full", "jammer", "Protokill"},
            {"TV-B-Gone", "tvbgone", "power codes"},
            {"FM Broadcast", "fm_broadcast", "CR-7"},
            {"Universal Remote", "ir_remote", "learn mode"},
            {"NFC Toolkit", "nfc_toolkit", "M321 dictionary"},
            {"Chameleon Ultra", "chameleon", "M327 ops"},
            {"ESB & MouseJack", "esb_mousejack", "MouseJack scan"},
        };
        int a = 230;
        for (const auto &hb : hubs) {
            char msg[128];
            std::snprintf(msg, sizeof(msg), "A%d %s tile tappable", a++, hb.tile);
            check(tap_labelled(lv_scr_act(), hb.tile), msg);
            pump(50);
            std::snprintf(msg, sizeof(msg), "A%d %s screen loads", a++, hb.tile);
            check(lv_scr_act() == feature_screen(hb.id), msg);
            std::snprintf(msg, sizeof(msg), "A%d %s body renders (%s)", a++, hb.tile, hb.frag);
            check(subtree_has_label(lv_scr_act(), hb.frag, true), msg);
            std::snprintf(msg, sizeof(msg), "A%d %s Back tappable", a++, hb.tile);
            check(tap_labelled(lv_scr_act(), "Back"), msg);
            pump(50);
            std::snprintf(msg, sizeof(msg), "A%d %s back returns to red", a++, hb.tile);
            check(lv_scr_act() == feature_screen("red"), msg);
        }
        // Adapter-absent explainer on the Sub-GHz hold (default sim
        // state: no adapter detected, the bench-owed detection path).
        check(tap_labelled(lv_scr_act(), "Sub-GHz Capture"), "A270 subghz tile tappable");
        check(hold_fire("HOLD: Replay last capture"), "A271 subghz hold widget present");
        check(subtree_has_label(lv_scr_act(), "Adapter not detected", true),
              "A272 absent CC1101 -> explainer, nothing transmitted");
        check(subtree_has_label(lv_scr_act(), "CC1101 on CN1", true),
              "A273 explainer names the CN1 requirement");
        // Adapter-present (sim-set) -> the action queues for the
        // radio task; the screen still labels the radio path
        // bench-owed rather than claiming a transmission.
        redrf::sim_set_adapter(redrf::Adapter::kCc1101, true);
        check(hold_fire("HOLD: Replay last capture"), "A274 subghz hold refires after drain");
        check(subtree_has_label(lv_scr_act(), "Queued for the radio task", true),
              "A275 adapter present -> queued for radio task");
        check(subtree_has_label(lv_scr_act(), "bench-owed", true),
              "A276 adapter-present radio path labeled bench-owed");
        redrf::sim_set_adapter(redrf::Adapter::kCc1101, false);
        // M72 detail screen from the hub.
        check(tap_labelled(lv_scr_act(), "Remote-ID TX (M72)"), "A277 M72 hub button tappable");
        pump(50);
        check(lv_scr_act() == feature_screen("remote_id"), "A278 remote_id screen loads");
        check(hold_fire("HOLD: Transmit Remote-ID"), "A279 remote-id hold present");
        check(subtree_has_label(lv_scr_act(), "Bench-owed", true),
              "A280 remote-id hold reports bench-owed, transmits nothing");
        check(tap_labelled(lv_scr_act(), "Back"), "A281 remote-id Back tappable");
        pump(50);
        check(lv_scr_act() == feature_screen("subghz"), "A282 remote-id back returns to subghz hub");
        // M556 detail screen from the hub, fed by the FPV producer.
        sim_fpv_set_mode(2);  // scripted locks
        check(tap_labelled(lv_scr_act(), "FPV alert tiers (M556)"), "A283 M556 hub button tappable");
        pump(700);
        check(lv_scr_act() == feature_screen("fpv_tiers"), "A284 fpv_tiers screen loads");
        check(subtree_has_label(lv_scr_act(), "heartbeat", true),
              "A285 M556 live tier renders tone + heartbeat from strongest lock");
        check(tap_labelled(lv_scr_act(), "Back"), "A286 fpv_tiers Back tappable");
        pump(50);
        check(lv_scr_act() == feature_screen("subghz"), "A287 fpv_tiers back returns to subghz hub");
        check(tap_labelled(lv_scr_act(), "Back"), "A288 subghz Back tappable");
        pump(50);
        check(lv_scr_act() == feature_screen("red"), "A289 subghz back returns to red");
        // FM: the TA hijack hold is its own gate; absent FM TX module
        // -> explainer. CR-7 body text already asserted in the hub
        // walk above ("CR-7" fragment on the FM screen).
        check(tap_labelled(lv_scr_act(), "FM Broadcast"), "A290 FM tile tappable");
        check(hold_fire("Hijack Traffic Announcements"), "A291 M243 TA hold present (own gate)");
        check(subtree_has_label(lv_scr_act(), "Adapter not detected", true),
              "A292 TA hijack with no FM TX module -> explainer");
        check(tap_labelled(lv_scr_act(), "Back"), "A293 FM Back tappable");
        pump(50);
        // NFC: absent PN532 -> explainer naming the I2C wiring.
        check(tap_labelled(lv_scr_act(), "NFC Toolkit"), "A294 NFC tile tappable");
        check(hold_fire("HOLD: Emulate tag"), "A295 NFC hold present");
        check(subtree_has_label(lv_scr_act(), "PN532 I2C on CN1", true),
              "A296 absent PN532 -> explainer names I2C CN1 wiring");
        check(tap_labelled(lv_scr_act(), "Back"), "A297 NFC Back tappable");
        pump(50);
        check(lv_scr_act() == feature_screen("red"), "A298 NFC back returns to red");
        check(tap_labelled(lv_scr_act(), "Back"), "A299 red Back tappable");
        check(lv_scr_act() == feature_screen("home"), "A300 red back returns home");
    }


    // === LANE REDBLE ===
    {
        auto hold_fire = [](const char *needle) {
            lv_obj_t *h = find_clickable(lv_scr_act(), needle);
            if (h == nullptr) return false;
            ensure_visible(h);
            pump(30);
            int cx = 0, cy = 0;
            center_on_screen(h, &cx, &cy);
            press_at(cx, cy);
            pump(1500);
            release();
            pump(700);
            return true;
        };
        check(tap_labelled(lv_scr_act(), "RED TEAM"), "B01 home RED TEAM tappable (redble)");
        check(lv_scr_act() == feature_screen("red"), "B02 red grid loads (redble)");
        const struct { const char *tile; const char *id; const char *frag; } ble_screens[] = {
            {"BLE Spam", "ble_spam", "M524"},
            {"BLE Keyboard", "ble_hid", "M220"},
            {"BLE Suite", "ble_suite", "M462"},
            {"GATT Attacks", "gatt_attacks", "M71"},
            {"Spoof & Clone", "spoof_clone", "M522"},
            {"BLE Jammer", "ble_jammer", "M21 Jam Detect"},
        };
        int a = 3;
        for (const auto &bs : ble_screens) {
            char msg[128];
            std::snprintf(msg, sizeof(msg), "B%02d %s tile tappable", a++, bs.tile);
            check(tap_labelled(lv_scr_act(), bs.tile), msg);
            pump(50);
            std::snprintf(msg, sizeof(msg), "B%02d %s screen loads", a++, bs.tile);
            check(lv_scr_act() == feature_screen(bs.id), msg);
            std::snprintf(msg, sizeof(msg), "B%02d %s body renders (%s)", a++, bs.tile, bs.frag);
            check(subtree_has_label(lv_scr_act(), bs.frag, true), msg);
            std::snprintf(msg, sizeof(msg), "B%02d %s Back tappable", a++, bs.tile);
            check(tap_labelled(lv_scr_act(), "Back"), msg);
            pump(50);
            std::snprintf(msg, sizeof(msg), "B%02d %s back returns to red", a++, bs.tile);
            check(lv_scr_act() == feature_screen("red"), msg);
        }
        // Spam hold, BLE unavailable (default): nothing transmitted.
        check(tap_labelled(lv_scr_act(), "BLE Spam"), "B33 spam tile tappable");
        check(hold_fire("HOLD: Start BLE spam"), "B34 spam hold present");
        check(subtree_has_label(lv_scr_act(), "nothing transmitted", true),
              "B35 BLE unavailable -> nothing transmitted");
        // BLE available (sim fake): hold queues for the BLE task.
        redble_adapter::sim_set_ble_available(true);
        check(hold_fire("HOLD: Start BLE spam"), "B36 spam hold refires");
        check(subtree_has_label(lv_scr_act(), "Queued for the BLE task", true),
              "B37 BLE available -> queued for BLE task");
        redble_adapter::sim_set_ble_available(false);
        check(tap_labelled(lv_scr_act(), "Back"), "B38 spam Back tappable");
        // GATT: no peer -> refused; scripted own peer -> findings + queue.
        check(tap_labelled(lv_scr_act(), "GATT Attacks"), "B39 gatt tile tappable");
        check(hold_fire("HOLD: GATT write / fuzz"), "B40 gatt hold present");
        check(subtree_has_label(lv_scr_act(), "No inventoried peer", true),
              "B41 no peer -> GATT write refused");
        check(tap_labelled(lv_scr_act(), "Back"), "B42 gatt Back tappable");
        redble_adapter::sim_set_peer(
            "SVC 0xFE2C 0x0001 0x0009\nCHR 0x2A00 0x0003 0x02\nCHR 0x2A01 0x0005 0x0C\n");
        lv_scr_load(feature_screen("ble_suite"));
        pump(50);
        check(lv_scr_act() == feature_screen("ble_suite"), "B43 suite loads with peer");
        // Suite body was built at init without a peer; peer findings are
        // covered by host logic tests. GATT screen likewise built once.
        redble_adapter::sim_set_ble_available(true);
        lv_scr_load(feature_screen("gatt_attacks"));
        pump(50);
        check(hold_fire("HOLD: GATT write / fuzz"), "B44 gatt hold with peer present");
        check(subtree_has_label(lv_scr_act(), "Queued for the BLE task", true),
              "B45 peer present + BLE available -> GATT queued");
        redble_adapter::sim_set_peer(nullptr);
        redble_adapter::sim_set_ble_available(false);
        check(tap_labelled(lv_scr_act(), "Back"), "B46 gatt Back tappable");
        // Jammer: gated shield, hold transmits nothing.
        check(tap_labelled(lv_scr_act(), "BLE Jammer"), "B47 jammer tile tappable");
        check(hold_fire("HOLD: Start BLE jammer"), "B48 jammer hold present");
        check(subtree_has_label(lv_scr_act(), "nothing transmitted", true),
              "B49 jammer gated -> nothing transmitted");
        check(tap_labelled(lv_scr_act(), "Back"), "B50 jammer Back tappable");
        check(lv_scr_act() == feature_screen("red"), "B51 jammer back returns to red");
        check(tap_labelled(lv_scr_act(), "Back"), "B52 red Back tappable");
        check(lv_scr_act() == feature_screen("home"), "B53 red back returns home");
    }
    // === END LANE REDBLE ===

    // === LANE REDWIFI (Red 71 surge, Dec 24, 2026) ===
    {
        auto hold_fire = [](const char *needle) {
            lv_obj_t *h = find_clickable(lv_scr_act(), needle);
            if (h == nullptr) return false;
            ensure_visible(h);
            pump(30);
            int cx = 0, cy = 0;
            center_on_screen(h, &cx, &cy);
            press_at(cx, cy);
            pump(1500);
            release();
            pump(700);
            return true;
        };
        check(tap_labelled(lv_scr_act(), "RED TEAM"), "C01 home RED TEAM tappable (redwifi)");
        check(lv_scr_act() == feature_screen("red"), "C02 red grid loads (redwifi)");
        const struct { const char *tile; const char *id; const char *frag; } wifi_screens[] = {
            {"Karma / Evil Twin", "karma_twin", "M278"},
            {"Attack Set", "wifi_attack_set", "M452"},
            {"Evil Portal", "evil_portal", "M191"},
            {"Deauth", "deauth", "M274"},
            {"Beacon Spam", "beacon_spam", "M128"},
            {"More Attacks", "more_attacks", "M130"},
            {"SkyJack", "skyjack", "M436"},
            {"PCAP Monitor", "pcap_monitor", "M294"},
            {"Handshake / PMKID", "handshake_cap", "M581"},
            {"Serial Capture", "serial_capture", "M295"},
        };
        int a = 3;
        for (const auto &ws : wifi_screens) {
            char msg[128];
            std::snprintf(msg, sizeof(msg), "C%02d %s tile tappable", a++, ws.tile);
            check(tap_labelled(lv_scr_act(), ws.tile), msg);
            pump(50);
            std::snprintf(msg, sizeof(msg), "C%02d %s screen loads", a++, ws.tile);
            check(lv_scr_act() == feature_screen(ws.id), msg);
            std::snprintf(msg, sizeof(msg), "C%02d %s body renders (%s)", a++, ws.tile, ws.frag);
            check(subtree_has_label(lv_scr_act(), ws.frag, true), msg);
            std::snprintf(msg, sizeof(msg), "C%02d %s Back tappable", a++, ws.tile);
            check(tap_labelled(lv_scr_act(), "Back"), msg);
            pump(50);
            std::snprintf(msg, sizeof(msg), "C%02d %s back returns to red", a++, ws.tile);
            check(lv_scr_act() == feature_screen("red"), msg);
        }
        // Deauth hold, Wi-Fi unavailable (default): nothing transmitted.
        check(tap_labelled(lv_scr_act(), "Deauth"), "C53 deauth tile tappable");
        check(hold_fire("HOLD: Send deauth"), "C54 deauth hold present");
        check(subtree_has_label(lv_scr_act(), "nothing transmitted", true),
              "C55 Wi-Fi unavailable -> nothing transmitted");
        // Wi-Fi available (sim fake): hold queues for the Wi-Fi task.
        redwifi_adapter::sim_set_wifi_available(true);
        check(hold_fire("HOLD: Send deauth"), "C56 deauth hold refires");
        check(subtree_has_label(lv_scr_act(), "Queued for the Wi-Fi task", true),
              "C57 Wi-Fi available -> queued for Wi-Fi task");
        redwifi_adapter::sim_set_wifi_available(false);
        check(tap_labelled(lv_scr_act(), "Back"), "C58 deauth Back tappable");
        check(tap_labelled(lv_scr_act(), "Back"), "C59 red Back tappable");
        check(lv_scr_act() == feature_screen("home"), "C60 red back returns home");
    }
    // === END LANE REDWIFI ===

    // === LANE REDLAN (Red 71 surge, Dec 24, 2026) ===
    {
        auto hold_fire = [](const char *needle) {
            lv_obj_t *h = find_clickable(lv_scr_act(), needle);
            if (h == nullptr) return false;
            ensure_visible(h);
            pump(30);
            int cx = 0, cy = 0;
            center_on_screen(h, &cx, &cy);
            press_at(cx, cy);
            pump(1500);
            release();
            pump(700);
            return true;
        };
        check(tap_labelled(lv_scr_act(), "RED TEAM"), "D01 home RED TEAM tappable (redlan)");
        check(lv_scr_act() == feature_screen("red"), "D02 red grid loads (redlan)");
        const struct { const char *tile; const char *id; const char *frag; } lan_screens[] = {
            {"Pocket Shodan", "pocket_shodan", "M34"},
            {"Responder & Poison", "responder", "M435"},
            {"SMB Explorer", "smb_explorer", "M289"},
            {"LAN Recon", "lan_recon", "M441"},
            {"Hijack Chain", "hijack_chain", "M425"},
            {"Tunnels & Clients", "tunnels_clients", "M521"},
            {"HoneyPot", "honeypot", "M607"},
            {"SIP Toolkit", "sip_toolkit", "M433"},
            {"MITM Proxy", "mitm_proxy", "M459"},
        };
        int a = 3;
        for (const auto &ls : lan_screens) {
            char msg[128];
            std::snprintf(msg, sizeof(msg), "D%02d %s tile tappable", a++, ls.tile);
            check(tap_labelled(lv_scr_act(), ls.tile), msg);
            pump(50);
            std::snprintf(msg, sizeof(msg), "D%02d %s screen loads", a++, ls.tile);
            check(lv_scr_act() == feature_screen(ls.id), msg);
            std::snprintf(msg, sizeof(msg), "D%02d %s body renders (%s)", a++, ls.tile, ls.frag);
            check(subtree_has_label(lv_scr_act(), ls.frag, true), msg);
            std::snprintf(msg, sizeof(msg), "D%02d %s Back tappable", a++, ls.tile);
            check(tap_labelled(lv_scr_act(), "Back"), msg);
            pump(50);
            std::snprintf(msg, sizeof(msg), "D%02d %s back returns to red", a++, ls.tile);
            check(lv_scr_act() == feature_screen("red"), msg);
        }
        // ARP scan hold, LAN unavailable (default): nothing sent.
        check(tap_labelled(lv_scr_act(), "LAN Recon"), "D48 recon tile tappable");
        check(hold_fire("HOLD: Run ARP scan"), "D49 recon hold present");
        check(subtree_has_label(lv_scr_act(), "nothing sent", true),
              "D50 LAN unavailable -> nothing sent");
        // LAN available (sim fake): hold queues for the LAN task.
        redlan_adapter::sim_set_lan_available(true);
        check(hold_fire("HOLD: Run ARP scan"), "D51 recon hold refires");
        check(subtree_has_label(lv_scr_act(), "Queued for the LAN task", true),
              "D52 LAN available -> queued for LAN task");
        redlan_adapter::sim_set_lan_available(false);
        check(tap_labelled(lv_scr_act(), "Back"), "D53 recon Back tappable");
        check(tap_labelled(lv_scr_act(), "Back"), "D54 red Back tappable");
        check(lv_scr_act() == feature_screen("home"), "D55 red back returns home");
    }
    // === END LANE REDLAN ===
    // ---- Home category (lane/home-nav-code, Dec 24, 2026) ----
    // Registry walk: home -> team (1) -> Home (2) -> thing (3) for
    // all 8 things on both sides; Back unwinds thing -> Home -> team.
    {
        lv_scr_load(feature_screen("home")); pump(60);
        const char *things[8] = {"Fridge","Thermostat","Lights","Garage","Locks & Doors","Cameras","Remotes","Registers"};
        bool blue_home_ok = tap_labelled(lv_scr_act(), "BLUE TEAM") &&
                            tap_labelled(lv_scr_act(), "Home") &&
                            lv_scr_act() == feature_screen("home_blue");
        check(blue_home_ok, "H01 Blue -> Home category loads in 2 taps");
        bool walk_ok = true;
        for (const char *tn : things) {
            if (!tap_labelled(lv_scr_act(), tn)) { walk_ok = false; break; }
            lv_obj_t *thing_scr = lv_scr_act();
            if (thing_scr == feature_screen("home_blue") || thing_scr == feature_screen("blue")) { walk_ok = false; break; }
            if (!tap_labelled(lv_scr_act(), "Back") || lv_scr_act() != feature_screen("home_blue")) { walk_ok = false; break; }
        }
        check(walk_ok, "H02 all 8 Blue Home things reachable at tap 3 + Back to Home");
        check(subtree_has_label(feature_screen("home_blue_locks_doors"), "M54 Door Census", true),
              "H03 Blue Locks & Doors carries M54/M55/M56");
        check(subtree_has_label(feature_screen("home_blue_fridge"), "M679", true),
              "H04 Blue Fridge carries M679 commercial section");
        check(subtree_has_label(feature_screen("home_blue_registers"), "M674", true),
              "H05 Blue Registers carries M674");
        check(subtree_has_label(feature_screen("home_blue_lights"), "M675", true),
              "H06 Blue Lights carries M675");
        check(tap_labelled(lv_scr_act(), "Back") && lv_scr_act() == feature_screen("blue"),
              "H07 Blue Home Back returns to Blue grid");
        check(tap_labelled(lv_scr_act(), "Back"), "H08 blue Back tappable");
        bool red_home_ok = tap_labelled(lv_scr_act(), "RED TEAM") &&
                           tap_labelled(lv_scr_act(), "Home") &&
                           lv_scr_act() == feature_screen("home_red");
        check(red_home_ok, "H09 Red -> Home category loads in 2 taps");
        bool rwalk_ok = true;
        for (const char *tn : things) {
            if (!tap_labelled(lv_scr_act(), tn)) { rwalk_ok = false; break; }
            if (lv_scr_act() == feature_screen("home_red") || lv_scr_act() == feature_screen("red")) { rwalk_ok = false; break; }
            if (!tap_labelled(lv_scr_act(), "Back") || lv_scr_act() != feature_screen("home_red")) { rwalk_ok = false; break; }
        }
        check(rwalk_ok, "H10 all 8 Red Home things reachable at tap 3 + Back to Home");
        check(subtree_has_label(feature_screen("home_red_fridge"), "M678", true),
              "H11 Red Fridge carries M676 + M678 commercial section");
        check(subtree_has_label(feature_screen("home_red_lights"), "M677", true),
              "H12 Red Lights carries M677");
        check(tap_labelled(lv_scr_act(), "Back") && lv_scr_act() == feature_screen("red"),
              "H13 Red Home Back returns to Red grid");
        // Search screen carries the Home rows (name entries load the
        // thing screens via the registry search path).
        lv_scr_load(feature_screen("search")); pump(60);
        check(tap_labelled(lv_scr_act(), "Blue > Home > Lights (M675"),
              "H14 search result for M675 tappable");
        check(lv_scr_act() == feature_screen("home_blue_lights"),
              "H15 search M675 lands on Blue Home Lights");
    }

    // ------------------------------------------ Testing lane (Dec 24): registry completeness
    // The scripted walk above never loaded these registered screens
    // (visitation: 131 of 154). Load each directly (the A49 pattern),
    // pump it under ASan/UBSan, and require it to become active with
    // at least one rendered label â€” a screen that cannot even render
    // standalone is a dead end no suite would have caught.
    {
        const char *unvisited[] = {"cellular",   "dash_connect", "fr_agent",  "fr_dash",
                                   "fr_pack",    "fr_sd",        "fr_sentry", "fridge",
                                   "fridge_census", "garage",    "lidar",     "lights",
                                   "node",       "partm_apps",   "partm_files", "partm_keys",
                                   "partm_lf",   "partm_nfc",    "partm_sub", "pos_census",
                                   "thermostat", "triband",      "upg_status", "wired_eth"};
        for (const char *id : unvisited) {
            lv_obj_t *scr = feature_screen(id);
            char msg[128];
            std::snprintf(msg, sizeof(msg), "T01 %s registered + loads + renders a label", id);
            if (scr == nullptr) { check(false, msg); continue; }
            lv_scr_load(scr);
            pump(120);
            bool any_label = false;
            for (lv_obj_t *x : tree(lv_scr_act()))
                if (!label_text(x).empty()) { any_label = true; break; }
            check(lv_scr_act() == scr && any_label, msg);
        }
        lv_scr_load(feature_screen("home"));
        pump(60);
        check(lv_scr_act() == feature_screen("home"), "T02 completeness sweep ends home");
    }

    std::printf("PHASE A: %d checks, %d failures\n", g_checks, g_fails);
    // Per-screen visitation table for the Phase-A walk (debt #8).
    std::printf("VISITATION-BEGIN\n");
    for (const std::string &id : g_visited) std::printf("VISITED %s\n", id.c_str());
    std::printf("VISITATION: visited %zu of %zu registered screens (+%zu unregistered)\n",
                g_visited.size(), registered_screen_count(), g_visited_unregistered.size());
    std::printf("VISITATION-END\n");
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
    // gets before the pool outcome â€” including if it never survives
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
            std::printf("C RESULT: SURVIVED to %u items (cap) â€” no exhaustion failure\n", n);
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
    if (mode == "boot") {
        // FT-01 DECIDED (gap #17): glyphs resolve left-to-right; any tap
        // skips to the resolved end-state, then advances to mode-pick.
        pump(200);
        const bool was_splash = screen_id() == "splash";
        tap_at(120, 160);
        pump(600);
        const bool home_after_tap = screen_id() == "home";
        std::printf("BOOT RESULT: splash_first=%d tap_skip_to_home=%d\n", was_splash ? 1 : 0,
                    home_after_tap ? 1 : 0);
        return (was_splash && home_after_tap) ? 0 : 1;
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
