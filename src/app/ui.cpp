#include "ui.h"

#include <Arduino.h>
#include <lvgl.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

#include <boards/board_config.h>

#include "core/scan_core.h"
#include "features/atm_wall.h"
#include "features/fpv_watch.h"
#include "hold_confirm.h"

namespace {

lv_obj_t *scr_splash;
lv_obj_t *scr_home;
lv_obj_t *scr_blue;
lv_obj_t *scr_red;
lv_obj_t *scr_feed;
lv_obj_t *scr_atm;
lv_obj_t *scr_fpv;
lv_obj_t *fpv_status;
lv_obj_t *fpv_bar;
lv_obj_t *fpv_list;

lv_obj_t *feed_list;
lv_obj_t *feed_count_label;
uint32_t feed_count = 0;

// Live Feed row table (Fix F-2, docs/STRESS-TESTS.md): one row per
// distinct BSSID, capped at kFeedMaxRows. Re-sightings refresh the
// existing row in place; when the table is full and a new BSSID
// arrives, the least-recently-seen row is evicted. Deterministic:
// the same scan stream always produces the same list. Before this
// fix the feed appended one row per scan result forever and
// exhausted the LVGL pool in under a minute of real scanning.
constexpr std::size_t kFeedMaxRows = 50;
struct FeedRow {
    char bssid[18];
    lv_obj_t *btn;
    uint32_t last_seen;  // feed_tick value at most recent sighting
};
FeedRow feed_rows[kFeedMaxRows];
std::size_t feed_row_count = 0;
uint32_t feed_tick = 0;

void load(lv_obj_t *scr) { lv_scr_load(scr); }

void go_home_cb(lv_event_t *) { load(scr_home); }
void go_blue_cb(lv_event_t *) { load(scr_blue); }
void go_red_cb(lv_event_t *) { load(scr_red); }
void go_feed_cb(lv_event_t *) { load(scr_feed); }
void go_atm_cb(lv_event_t *) { load(scr_atm); }

void go_fpv_cb(lv_event_t *) {
    load(scr_fpv);
    fpv_watch_start();
}
void go_red_stop_fpv_cb(lv_event_t *) {
    fpv_watch_stop();
    load(scr_red);
}

// Refresh the FPV screen from sweep snapshots (UI core, via LVGL timer).
// The list is rebuilt only when the snapshot actually changed — cleaning
// and rebuilding it every 500 ms regardless made it flicker, reset its
// scroll, and could swallow a tap mid-press.
void fpv_poll_cb(lv_timer_t *) {
    if (lv_scr_act() != scr_fpv) return;
    FpvLock locks[8];
    std::size_t n = fpv_watch_snapshot(locks, 8);
    if (!fpv_watch_sweep_done()) {
        lv_label_set_text(fpv_status, "sweeping 5.8 GHz grid...");
        return;
    }
    static uint32_t prev_sig = 0xFFFFFFFFu;
    uint32_t sig = static_cast<uint32_t>(n);
    for (std::size_t i = 0; i < n; ++i) {
        sig = sig * 131u + locks[i].channel.freq_mhz;
        sig = sig * 131u + locks[i].rssi_pct;
        sig = sig * 131u + static_cast<uint8_t>(locks[i].trend);
    }
    if (sig == prev_sig) return;
    prev_sig = sig;
    lv_obj_clean(fpv_list);
    if (n == 0) {
        lv_label_set_text(fpv_status, "no FPV video found - still sweeping");
        lv_bar_set_value(fpv_bar, 0, LV_ANIM_OFF);
        return;
    }
    char buf[96];
    snprintf(buf, sizeof(buf), "LOCK %c%u %u MHz - %s", locks[0].channel.band,
             locks[0].channel.index, locks[0].channel.freq_mhz,
             locks[0].trend > 3 ? "approaching" : locks[0].trend < -3 ? "leaving" : "steady");
    lv_label_set_text(fpv_status, buf);
    lv_bar_set_value(fpv_bar, locks[0].rssi_pct, LV_ANIM_OFF);
    for (std::size_t i = 0; i < n; ++i) {
        char line[64];
        snprintf(line, sizeof(line), "%c%u  %u MHz  %u%%", locks[i].channel.band,
                 locks[i].channel.index, locks[i].channel.freq_mhz, locks[i].rssi_pct);
        lv_obj_t *btn = lv_list_add_btn(fpv_list, nullptr, line);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
    }
}

void atm_family_cb(lv_event_t *e) {
    const auto idx = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    if (idx >= kAtmFamilyCount) return;
    const AtmFamily &f = kAtmFamilies[idx];
    char body[384];
    snprintf(body, sizeof(body), "First seen %s - %s\n\n%s", f.first_seen, f.tag, f.summary);
    lv_obj_t *box = lv_msgbox_create(nullptr, f.name, body, nullptr, true);
    lv_obj_center(box);
}

void splash_done_cb(lv_timer_t *timer) {
    lv_timer_del(timer);
    load(scr_home);
}

// Drain scan results into the feed list. Runs on the UI core via LVGL timer,
// so list mutation never races the renderer. Rows are keyed by BSSID and
// capped — see the FeedRow table above (Fix F-2).
void feed_poll_cb(lv_timer_t *) {
    ScanResult r;
    while (scan_core_poll(r)) {
        ++feed_tick;
        char line[96];
        snprintf(line, sizeof(line), "%s\n%d dBm  ch %u%s", r.ssid, r.rssi,
                 r.channel, r.open_network ? "  OPEN" : "");
        FeedRow *row = nullptr;
        for (std::size_t i = 0; i < feed_row_count; ++i) {
            if (std::strcmp(feed_rows[i].bssid, r.bssid) == 0) {
                row = &feed_rows[i];
                break;
            }
        }
        if (row != nullptr) {
            // Re-sighting: refresh the row's text in place (the label is
            // the list button's last child) and mark it recently seen.
            row->last_seen = feed_tick;
            lv_label_set_text(lv_obj_get_child(row->btn, lv_obj_get_child_cnt(row->btn) - 1), line);
            continue;
        }
        ++feed_count;  // distinct networks seen this session
        if (feed_row_count == kFeedMaxRows) {
            // Full: evict the least-recently-seen row and reuse its slot.
            std::size_t lru = 0;
            for (std::size_t i = 1; i < feed_row_count; ++i) {
                if (feed_rows[i].last_seen < feed_rows[lru].last_seen) lru = i;
            }
            lv_obj_del(feed_rows[lru].btn);
            row = &feed_rows[lru];
        } else {
            row = &feed_rows[feed_row_count++];
        }
        std::strncpy(row->bssid, r.bssid, sizeof(row->bssid) - 1);
        row->bssid[sizeof(row->bssid) - 1] = '\0';
        row->last_seen = feed_tick;
        row->btn = lv_list_add_btn(feed_list, nullptr, line);
        lv_obj_set_style_text_font(row->btn, &lv_font_montserrat_14, 0);
    }
    if (feed_count > 0) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%lu networks seen", static_cast<unsigned long>(feed_count));
        lv_label_set_text(feed_count_label, buf);
    }
}

void red_demo_confirmed() {
    // Stub: a real Red action would start here, only after the full hold.
    lv_obj_t *toast = lv_msgbox_create(nullptr, "Hold confirmed",
                                       "Red action stub - nothing executed.", nullptr, true);
    lv_obj_center(toast);
}

lv_obj_t *make_header(lv_obj_t *scr, const char *title, lv_event_cb_t back_cb) {
    lv_obj_t *hdr = lv_obj_create(scr);
    lv_obj_set_size(hdr, lv_pct(100), 44);
    lv_obj_set_style_pad_all(hdr, 6, 0);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *back = lv_btn_create(hdr);
    lv_obj_set_size(back, 56, 30);
    lv_obj_align(back, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *bl = lv_label_create(back);
    lv_label_set_text(bl, "Back");
    lv_obj_center(bl);

    lv_obj_t *t = lv_label_create(hdr);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_20, 0);
    lv_obj_align(t, LV_ALIGN_CENTER, 20, 0);
    return hdr;
}

// A grid tile. Planned features are shown but clearly marked, per the
// project's no-fake-results rule: a tile that does nothing says so.
lv_obj_t *make_tile(lv_obj_t *parent, const char *name, const char *state,
                    lv_event_cb_t cb) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 104, 74);
    if (cb != nullptr) lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *n = lv_label_create(btn);
    lv_label_set_text(n, name);
    lv_label_set_long_mode(n, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(n, 96);
    lv_obj_set_style_text_align(n, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(n, LV_ALIGN_TOP_MID, 0, 4);

    lv_obj_t *s = lv_label_create(btn);
    lv_label_set_text(s, state);
    lv_obj_set_style_text_font(s, &lv_font_montserrat_14, 0);
    lv_obj_align(s, LV_ALIGN_BOTTOM_MID, 0, -4);
    return btn;
}

lv_obj_t *make_grid(lv_obj_t *scr) {
    lv_obj_t *grid = lv_obj_create(scr);
    lv_obj_set_size(grid, lv_pct(100), 268);
    lv_obj_set_y(grid, 48);
    lv_obj_set_style_pad_all(grid, 6, 0);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(grid, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(grid, 6, 0);
    lv_obj_set_style_pad_column(grid, 6, 0);
    // Tile count now exceeds the visible grid height (Blue: 12 tiles =
    // 6 rows of 74px in a 268px grid; Red: 3 rows in 156px), so the
    // grid must scroll vertically to reach the lower rows.
    lv_obj_add_flag(grid, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(grid, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(grid, LV_SCROLLBAR_MODE_AUTO);
    return grid;
}

void build_splash() {
    scr_splash = lv_obj_create(nullptr);
    lv_obj_t *title = lv_label_create(scr_splash);
    lv_label_set_text(title, "CAPTURE\nTHE FLAG");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -30);

    lv_obj_t *sub = lv_label_create(scr_splash);
    lv_label_set_text(sub, "working title - v0.1 scaffold");
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 30);
    // Splash animation (text-decode boot effect from the UI notes) is a
    // later pass; v0.1 holds the splash briefly, then hands off to home.
    lv_timer_create(splash_done_cb, 1200, nullptr);
}

void build_home() {
    scr_home = lv_obj_create(nullptr);
    lv_obj_set_flex_flow(scr_home, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(scr_home, 10, 0);
    lv_obj_set_style_pad_row(scr_home, 10, 0);

    // Joshua's layout rule: Blue Team on top (defensive first), Red below.
    lv_obj_t *blue = lv_btn_create(scr_home);
    lv_obj_set_size(blue, lv_pct(100), 130);
    lv_obj_add_event_cb(blue, go_blue_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *bl = lv_label_create(blue);
    lv_label_set_text(bl, "BLUE TEAM\ndefense - detect, watch, locate");
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_align(bl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(bl);

    lv_obj_t *red = lv_btn_create(scr_home);
    lv_obj_set_size(red, lv_pct(100), 130);
    lv_obj_add_event_cb(red, go_red_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *rl = lv_label_create(red);
    lv_label_set_text(rl, "RED TEAM\noffense - authorized testing only");
    lv_obj_set_style_text_font(rl, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_align(rl, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(rl);
}

void build_blue() {
    scr_blue = lv_obj_create(nullptr);
    make_header(scr_blue, "Blue Team", go_home_cb);
    lv_obj_t *grid = make_grid(scr_blue);
    make_tile(grid, "Live Feed", "working", go_feed_cb);
    make_tile(grid, "Baseline", "planned", nullptr);
    make_tile(grid, "CSI Room Sense", "planned", nullptr);
    make_tile(grid, "Sentry", "planned", nullptr);
    make_tile(grid, "Locate", "planned", nullptr);
    make_tile(grid, "Spectrum", "planned", nullptr);
    // Locked Blue/defensive features (CURATED-FEATURES.md) awaiting
    // implementation: shown honestly as planned, no fake action.
    // Door Census is Blue, Echo Guard is Blue countermeasures, and
    // Grid-Down is the survival lane, placed Blue.
    make_tile(grid, "Watchlist", "planned", nullptr);
    make_tile(grid, "Attack-Against-You", "planned", nullptr);
    make_tile(grid, "Guided Sweeps", "planned", nullptr);
    make_tile(grid, "Echo Guard", "planned", nullptr);
    make_tile(grid, "Door Census", "planned", nullptr);
    make_tile(grid, "Grid-Down", "planned", nullptr);
}

void build_red() {
    scr_red = lv_obj_create(nullptr);
    make_header(scr_red, "Red Team", go_home_cb);

    lv_obj_t *note = lv_label_create(scr_red);
    lv_label_set_text(note, "Red actions require hold-to-confirm.");
    lv_obj_set_y(note, 52);
    lv_obj_set_x(note, 10);

    lv_obj_t *demo = hold_confirm_create(scr_red, "HOLD: demo action (stub)", 1200,
                                         red_demo_confirmed);
    lv_obj_set_size(demo, 220, 64);
    lv_obj_set_pos(demo, 10, 84);

    lv_obj_t *grid = make_grid(scr_red);
    lv_obj_set_y(grid, 160);
    lv_obj_set_height(grid, 156);
    make_tile(grid, "ATM Wall", "working", go_atm_cb);
    make_tile(grid, "Camera Census", "planned", nullptr);
#if BOARD_HAS_FPV_RX
    make_tile(grid, "FPV Watch", "working", go_fpv_cb);
#endif
    make_tile(grid, "Overwatch", "planned", nullptr);
    make_tile(grid, "Parity tools", "planned", nullptr);
    // Replay Lab is the Red pair to Echo Guard: self-test against
    // Joshua's own gear/mesh only.
    make_tile(grid, "Replay Lab", "planned", nullptr);
}

void build_atm() {
    scr_atm = lv_obj_create(nullptr);
    make_header(scr_atm, "ATM Malware Wall", go_red_cb);

    lv_obj_t *sub = lv_label_create(scr_atm);
    char buf[80];
    snprintf(buf, sizeof(buf), "%d sample indicators - %u families - intel only",
             kAtmWallSampleRecords, static_cast<unsigned>(kAtmFamilyCount));
    lv_label_set_text(sub, buf);
    lv_obj_set_pos(sub, 10, 50);

    lv_obj_t *list = lv_list_create(scr_atm);
    lv_obj_set_size(list, lv_pct(100), 240);
    lv_obj_set_y(list, 76);
    for (std::size_t i = 0; i < kAtmFamilyCount; ++i) {
        const AtmFamily &f = kAtmFamilies[i];
        char line[96];
        snprintf(line, sizeof(line), "%s\n%.4s  %s", f.name, f.first_seen, f.tag);
        lv_obj_t *btn = lv_list_add_btn(list, nullptr, line);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        lv_obj_add_event_cb(btn, atm_family_cb, LV_EVENT_CLICKED,
                            reinterpret_cast<void *>(static_cast<std::uintptr_t>(i)));
    }
}

void build_fpv() {
    scr_fpv = lv_obj_create(nullptr);
    make_header(scr_fpv, "FPV Watch", go_red_stop_fpv_cb);

    fpv_status = lv_label_create(scr_fpv);
    lv_label_set_text(fpv_status, "starting sweep...");
    lv_obj_set_pos(fpv_status, 10, 50);
    lv_obj_set_width(fpv_status, 220);
    lv_label_set_long_mode(fpv_status, LV_LABEL_LONG_WRAP);

    fpv_bar = lv_bar_create(scr_fpv);
    lv_obj_set_size(fpv_bar, 220, 16);
    lv_obj_set_pos(fpv_bar, 10, 92);
    lv_bar_set_range(fpv_bar, 0, 100);

    fpv_list = lv_list_create(scr_fpv);
    lv_obj_set_size(fpv_list, lv_pct(100), 190);
    lv_obj_set_y(fpv_list, 118);

    lv_timer_create(fpv_poll_cb, 500, nullptr);
}

void build_feed() {
    scr_feed = lv_obj_create(nullptr);
    make_header(scr_feed, "Live Feed", go_blue_cb);

    feed_count_label = lv_label_create(scr_feed);
    lv_label_set_text(feed_count_label, "scanning...");
    lv_obj_set_pos(feed_count_label, 10, 50);

    feed_list = lv_list_create(scr_feed);
    lv_obj_set_size(feed_list, lv_pct(100), 240);
    lv_obj_set_y(feed_list, 76);

    lv_timer_create(feed_poll_cb, 250, nullptr);
}

} // namespace

void ui_init() {
    build_splash();
    build_home();
    build_blue();
    build_red();
    build_feed();
    build_atm();
    build_fpv();
    load(scr_splash);
}
