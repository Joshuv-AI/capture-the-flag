#include "ui.h"

#include <Arduino.h>
#include <lvgl.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

#include <boards/board_config.h>

#include "core/scan_core.h"
#include "feature_registry.h"
#include "features/atm_wall.h"
#include "features/fpv_watch.h"
#include "hold_confirm.h"

// ---------------------------------------------------------------------
// Design tokens (UI polish pass, docs/STRESS-TESTS.md): the design
// mockups in design-mockups/ are a dark theme — near-black blue-grey
// screens, a darker top bar with a colored status dot, card rows with
// hairline borders, navy tiles on Blue, dark-red tiles on Red, and
// amber/orange accents on FPV. Everything below is presentation only;
// screens, tiles, flows, and texts are unchanged from the scaffold.
namespace {

constexpr uint32_t kColBg = 0x10141B;       // screen background
constexpr uint32_t kColTopbar = 0x0D1117;   // header bar
constexpr uint32_t kColBorder = 0x232A36;   // hairline borders / tracks
constexpr uint32_t kColCard = 0x151B25;     // card / row background
constexpr uint32_t kColCardPress = 0x1B2330;
constexpr uint32_t kColGhostBrd = 0x2C3646; // ghost button border
constexpr uint32_t kColText = 0xE8ECF1;     // primary text
constexpr uint32_t kColSub = 0xC8D2E0;      // secondary text
constexpr uint32_t kColMuted = 0x8B94A3;    // muted text
constexpr uint32_t kColBlue = 0x3D9BFF;
constexpr uint32_t kColTileBlueBg = 0x12283F;
constexpr uint32_t kColTileBlueBrd = 0x1D4E79;
constexpr uint32_t kColTileRedBg = 0x1A1216;
constexpr uint32_t kColTileRedBrd = 0x3A1F28;
constexpr uint32_t kColAmber = 0xFBBF24;
constexpr uint32_t kColOrange = 0xFB923C;
constexpr uint32_t kColRed = 0xEF4444;
constexpr uint32_t kColGreen = 0x4ADE80;

lv_color_t C(uint32_t hex) { return lv_color_hex(hex); }

void style_screen(lv_obj_t *scr) {
    lv_obj_set_style_bg_color(scr, C(kColBg), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(scr, C(kColText), 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
}

// One list row as a design card: dark fill, hairline border, rounded.
void style_list_btn(lv_obj_t *btn) {
    lv_obj_set_style_bg_color(btn, C(kColCard), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn, C(kColCardPress), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, C(kColBorder), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 9, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_text_color(btn, C(kColText), 0);
    lv_obj_set_style_pad_all(btn, 8, 0);
    // The row's label carries the theme's own text color; restate it.
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(btn); ++i) {
        lv_obj_t *ch = lv_obj_get_child(btn, i);
        if (lv_obj_get_class(ch) == &lv_label_class)
            lv_obj_set_style_text_color(ch, C(kColText), 0);
    }
}

void style_list(lv_obj_t *list) {
    lv_obj_set_style_bg_opa(list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(list, 0, 0);
    lv_obj_set_style_pad_all(list, 8, 0);
    lv_obj_set_style_pad_row(list, 6, 0);
    lv_obj_set_style_bg_color(list, C(kColBorder), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_SCROLLBAR);
}

// Dark msgbox to match the design language (ATM detail, hold toast).
void style_msgbox(lv_obj_t *box) {
    lv_obj_set_style_bg_color(box, C(kColCard), 0);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(box, C(kColBorder), 0);
    lv_obj_set_style_border_width(box, 1, 0);
    lv_obj_set_style_radius(box, 12, 0);
    lv_obj_t *stack[16];
    int sp = 0;
    stack[sp++] = box;
    while (sp > 0) {
        lv_obj_t *o = stack[--sp];
        for (uint32_t i = 0; i < lv_obj_get_child_cnt(o) && sp < 16; ++i) {
            lv_obj_t *ch = lv_obj_get_child(o, i);
            if (lv_obj_get_class(ch) == &lv_label_class) {
                lv_obj_set_style_text_color(ch, C(kColText), 0);
            } else if (lv_obj_get_class(ch) == &lv_btn_class) {
                lv_obj_set_style_bg_color(ch, C(kColBorder), 0);
                lv_obj_set_style_bg_opa(ch, LV_OPA_COVER, 0);
                lv_obj_set_style_border_color(ch, C(kColGhostBrd), 0);
                lv_obj_set_style_border_width(ch, 1, 0);
                lv_obj_set_style_radius(ch, 8, 0);
                lv_obj_set_style_shadow_width(ch, 0, 0);
            }
            stack[sp++] = ch;
        }
    }
}

} // namespace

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
        snprintf(line, sizeof(line), "%c%u  %u MHz\n%u%%", locks[i].channel.band,
                 locks[i].channel.index, locks[i].channel.freq_mhz, locks[i].rssi_pct);
        lv_obj_t *btn = lv_list_add_btn(fpv_list, nullptr, line);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        style_list_btn(btn);
        // Design lock rows carry a blue pill on the right; ours shows
        // the lock's trend word (the same word the status line uses).
        lv_obj_t *chip = lv_label_create(btn);
        lv_label_set_text(chip, locks[i].trend > 3 ? "approaching"
                                : locks[i].trend < -3 ? "leaving" : "steady");
        lv_obj_set_style_text_font(chip, &lv_font_montserrat_14, 0);
        lv_obj_set_style_bg_color(chip, C(0x12283F), 0);
        lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(chip, C(kColBlue), 0);
        lv_obj_set_style_border_color(chip, C(0x1D4E79), 0);
        lv_obj_set_style_border_width(chip, 1, 0);
        lv_obj_set_style_radius(chip, 6, 0);
        lv_obj_set_style_pad_left(chip, 6, 0);
        lv_obj_set_style_pad_right(chip, 6, 0);
        lv_obj_set_style_pad_top(chip, 2, 0);
        lv_obj_set_style_pad_bottom(chip, 2, 0);
        lv_obj_add_flag(chip, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_align(chip, LV_ALIGN_RIGHT_MID, -8, 0);
    }
}

void atm_family_cb(lv_event_t *e) {
    const auto idx = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    if (idx >= kAtmFamilyCount) return;
    const AtmFamily &f = kAtmFamilies[idx];
    char body[384];
    snprintf(body, sizeof(body), "First seen %s - %s\n\n%s", f.first_seen, f.tag, f.summary);
    lv_obj_t *box = lv_msgbox_create(nullptr, f.name, body, nullptr, true);
    style_msgbox(box);
    lv_obj_center(box);
}

void splash_done_cb(lv_timer_t *timer) {
    lv_timer_del(timer);
    load(scr_home);
}

// Drain scan results into the feed list. Runs on the UI core via LVGL timer,
// so list mutation never races the renderer. Rows are keyed by BSSID and
// capped — see the FeedRow table above (Fix F-2).
// Results come from every registered FeedSourceDef (feature registry):
// Wi-Fi today; BLE / sub-GHz producers register their own source and
// are drained here without this code changing.
void feed_poll_cb(lv_timer_t *) {
    ScanResult r;
    for (std::size_t m = 0; m < feature_module_count(); ++m) {
        const FeatureModule &mod = *feature_module_at(m);
        for (std::size_t s = 0; s < mod.feed_source_count; ++s) {
            while (mod.feed_sources[s].poll(r)) {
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
        style_list_btn(row->btn);
            }
        }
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
    style_msgbox(toast);
    lv_obj_center(toast);
}

// Design top bar: darker band, hairline bottom border, colored status
// dot + title on the left, ghost Back button on the right.
lv_obj_t *make_header(lv_obj_t *scr, const char *title, uint32_t dot_hex, lv_event_cb_t back_cb) {
    lv_obj_t *hdr = lv_obj_create(scr);
    lv_obj_set_size(hdr, lv_pct(100), 38);
    lv_obj_set_style_bg_color(hdr, C(kColTopbar), 0);
    lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(hdr, C(kColBorder), 0);
    lv_obj_set_style_border_width(hdr, 1, 0);
    lv_obj_set_style_border_side(hdr, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_radius(hdr, 0, 0);
    lv_obj_set_style_pad_all(hdr, 0, 0);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *dot = lv_obj_create(hdr);
    lv_obj_set_size(dot, 9, 9);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(dot, C(dot_hex), 0);
    lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(dot, 0, 0);
    lv_obj_set_style_pad_all(dot, 0, 0);
    lv_obj_align(dot, LV_ALIGN_LEFT_MID, 12, 0);
    lv_obj_clear_flag(dot, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *t = lv_label_create(hdr);
    lv_label_set_text(t, title);
    lv_obj_set_style_text_font(t, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(t, C(kColText), 0);
    lv_obj_align(t, LV_ALIGN_LEFT_MID, 30, 0);

    lv_obj_t *back = lv_btn_create(hdr);
    lv_obj_set_size(back, 62, 26);
    lv_obj_align(back, LV_ALIGN_RIGHT_MID, -8, 0);
    lv_obj_set_style_bg_color(back, C(kColCard), 0);
    lv_obj_set_style_bg_opa(back, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(back, C(kColGhostBrd), 0);
    lv_obj_set_style_border_width(back, 1, 0);
    lv_obj_set_style_radius(back, 8, 0);
    lv_obj_set_style_shadow_width(back, 0, 0);
    lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *bl = lv_label_create(back);
    lv_label_set_text(bl, "Back");
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(bl, C(kColSub), 0);
    lv_obj_center(bl);
    return hdr;
}

// A grid tile. Planned features are shown but clearly marked, per the
// project's no-fake-results rule: a tile that does nothing says so.
lv_obj_t *make_tile(lv_obj_t *parent, const char *name, const char *state,
                    lv_event_cb_t cb, bool red) {
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_size(btn, 104, 74);
    lv_obj_set_style_bg_color(btn, C(red ? kColTileRedBg : kColTileBlueBg), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(btn, C(kColCardPress), LV_STATE_PRESSED);
    lv_obj_set_style_border_color(btn, C(red ? kColTileRedBrd : kColTileBlueBrd), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 10, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    if (cb != nullptr) lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);

    lv_obj_t *n = lv_label_create(btn);
    lv_label_set_text(n, name);
    lv_label_set_long_mode(n, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(n, 96);
    lv_obj_set_style_text_align(n, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(n, C(kColText), 0);
    lv_obj_align(n, LV_ALIGN_TOP_MID, 0, 4);

    lv_obj_t *s = lv_label_create(btn);
    lv_label_set_text(s, state);
    lv_obj_set_style_text_font(s, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(s, C(std::strcmp(state, "working") == 0 ? kColGreen : kColMuted), 0);
    lv_obj_align(s, LV_ALIGN_BOTTOM_MID, 0, -4);
    return btn;
}

lv_obj_t *make_grid(lv_obj_t *scr) {
    lv_obj_t *grid = lv_obj_create(scr);
    lv_obj_set_size(grid, lv_pct(100), 272);
    lv_obj_set_y(grid, 44);
    lv_obj_set_style_bg_opa(grid, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(grid, 0, 0);
    lv_obj_set_style_pad_all(grid, 8, 0);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(grid, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(grid, 8, 0);
    lv_obj_set_style_pad_column(grid, 8, 0);
    lv_obj_set_style_bg_color(grid, C(kColBorder), LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(grid, LV_OPA_COVER, LV_PART_SCROLLBAR);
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
    style_screen(scr_splash);
    lv_obj_t *title = lv_label_create(scr_splash);
    lv_label_set_text(title, "CAPTURE THE FLAG");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_letter_space(title, 2, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(title, C(kColText), 0);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -28);

    lv_obj_t *sub = lv_label_create(scr_splash);
    lv_label_set_text(sub, "working title - v0.1 scaffold");
    lv_obj_set_style_text_color(sub, C(kColMuted), 0);
    lv_obj_set_style_text_letter_space(sub, 1, 0);
    lv_obj_align(sub, LV_ALIGN_CENTER, 0, 8);

    // Design boot bar: thin track, blue fill. Decorative — the splash
    // hands off on its timer below, as before.
    lv_obj_t *bar = lv_bar_create(scr_splash);
    lv_obj_set_size(bar, 150, 6);
    lv_obj_align(bar, LV_ALIGN_CENTER, 0, 44);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, 68, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, C(kColBorder), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(bar, 3, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, C(kColBlue), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(bar, 3, LV_PART_INDICATOR);
    // Splash animation (text-decode boot effect from the UI notes) is a
    // later pass; v0.1 holds the splash briefly, then hands off to home.
    lv_timer_create(splash_done_cb, 1200, nullptr);
}

void build_home() {
    scr_home = lv_obj_create(nullptr);
    style_screen(scr_home);

    // Joshua's layout rule: Blue Team on top (defensive first), Red below.
    // Design mode pick: two full-bleed gradient halves, title left,
    // chevron right.
    lv_obj_t *blue = lv_btn_create(scr_home);
    lv_obj_set_size(blue, lv_pct(100), 160);
    lv_obj_set_pos(blue, 0, 0);
    lv_obj_set_style_bg_color(blue, C(0x0D2F52), 0);
    lv_obj_set_style_bg_grad_color(blue, C(0x0A1F38), 0);
    lv_obj_set_style_bg_grad_dir(blue, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(blue, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(blue, 0, 0);
    lv_obj_set_style_border_width(blue, 0, 0);
    lv_obj_set_style_shadow_width(blue, 0, 0);
    lv_obj_add_event_cb(blue, go_blue_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *bl = lv_label_create(blue);
    lv_label_set_text(bl, "BLUE TEAM");
    lv_obj_set_style_text_font(bl, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(bl, C(kColText), 0);
    lv_obj_align(bl, LV_ALIGN_LEFT_MID, 18, -16);
    lv_obj_t *bs = lv_label_create(blue);
    lv_label_set_text(bs, "defense - detect, watch, locate");
    lv_obj_set_style_text_font(bs, &lv_font_montserrat_12, 0);
    lv_obj_set_width(bs, 190);
    lv_label_set_long_mode(bs, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_color(bs, C(0xAEB9C8), 0);
    lv_obj_align(bs, LV_ALIGN_LEFT_MID, 18, 14);
    lv_obj_t *bc = lv_label_create(blue);
    lv_label_set_text(bc, ">");
    lv_obj_set_style_text_font(bc, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(bc, C(0xAEB9C8), 0);
    lv_obj_align(bc, LV_ALIGN_RIGHT_MID, -14, 0);

    lv_obj_t *red = lv_btn_create(scr_home);
    lv_obj_set_size(red, lv_pct(100), 160);
    lv_obj_set_pos(red, 0, 160);
    lv_obj_set_style_bg_color(red, C(0x4A1220), 0);
    lv_obj_set_style_bg_grad_color(red, C(0x2A0A12), 0);
    lv_obj_set_style_bg_grad_dir(red, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(red, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(red, 0, 0);
    lv_obj_set_style_border_width(red, 0, 0);
    lv_obj_set_style_shadow_width(red, 0, 0);
    lv_obj_add_event_cb(red, go_red_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *rl = lv_label_create(red);
    lv_label_set_text(rl, "RED TEAM");
    lv_obj_set_style_text_font(rl, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(rl, C(kColText), 0);
    lv_obj_align(rl, LV_ALIGN_LEFT_MID, 18, -16);
    lv_obj_t *rs = lv_label_create(red);
    lv_label_set_text(rs, "offense - authorized testing only");
    lv_obj_set_style_text_font(rs, &lv_font_montserrat_12, 0);
    lv_obj_set_width(rs, 190);
    lv_label_set_long_mode(rs, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_color(rs, C(0xAEB9C8), 0);
    lv_obj_align(rs, LV_ALIGN_LEFT_MID, 18, 14);
    lv_obj_t *rc = lv_label_create(red);
    lv_label_set_text(rc, ">");
    lv_obj_set_style_text_font(rc, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(rc, C(0xAEB9C8), 0);
    lv_obj_align(rc, LV_ALIGN_RIGHT_MID, -14, 0);
}

// Grid tiles are data, not hand-built call sites — and since the
// feature registry (feature_registry.h) they are MODULE data: each
// feature lane registers its own tiles from its own files, and the
// grids below render whatever registered, sorted by FeatureTile::order
// (the navigation model, docs/NAVIGATION-MODEL.md). The core module
// further down owns the tiles for features that have no lane yet:
// their entries move to the lane's module, unchanged, when it lands.
// A null cb renders a "planned" tile with no action (no fake results).

// Collect one grid's tiles from every registered module, sorted by
// `order` (stable insertion sort — tile counts are tens, not
// thousands, and this runs once at build time).
void build_grid_tiles(lv_obj_t *grid, FeatureGrid side, bool red) {
    const FeatureTile *tiles[64];
    std::size_t n = 0;
    for (std::size_t m = 0; m < feature_module_count(); ++m) {
        const FeatureModule &mod = *feature_module_at(m);
        for (std::size_t i = 0; i < mod.tile_count; ++i) {
            const FeatureTile &t = mod.tiles[i];
            if (t.grid != side) continue;
            if (t.fpv_only && !BOARD_HAS_FPV_RX) continue;
            if (n < CTF_ARRAY_LEN(tiles)) tiles[n++] = &t;
        }
    }
    for (std::size_t i = 1; i < n; ++i) {
        const FeatureTile *key = tiles[i];
        std::size_t j = i;
        while (j > 0 && tiles[j - 1]->order > key->order) {
            tiles[j] = tiles[j - 1];
            --j;
        }
        tiles[j] = key;
    }
    for (std::size_t i = 0; i < n; ++i) {
        make_tile(grid, tiles[i]->name, tiles[i]->state, tiles[i]->cb, red);
    }
}

void build_blue() {
    scr_blue = lv_obj_create(nullptr);
    style_screen(scr_blue);
    make_header(scr_blue, "Blue Team", kColBlue, go_home_cb);
    lv_obj_t *grid = make_grid(scr_blue);
    build_grid_tiles(grid, FEATURE_GRID_BLUE, false);
}

void build_red() {
    scr_red = lv_obj_create(nullptr);
    style_screen(scr_red);
    make_header(scr_red, "Red Team", kColRed, go_home_cb);

    lv_obj_t *note = lv_label_create(scr_red);
    lv_label_set_text(note, "Red actions require hold-to-confirm.");
    lv_obj_set_style_text_color(note, C(kColMuted), 0);
    lv_obj_set_style_text_font(note, &lv_font_montserrat_12, 0);
    lv_obj_set_y(note, 50);
    lv_obj_set_x(note, 10);

    lv_obj_t *demo = hold_confirm_create(scr_red, "HOLD: demo action (stub)", 1200,
                                         red_demo_confirmed);
    lv_obj_set_size(demo, 220, 62);
    lv_obj_set_pos(demo, 10, 78);
    // Restyle the hold widget in place (dark-red card, amber-red fill
    // bar) — its press/hold semantics live in hold_confirm.cpp and
    // are untouched.
    lv_obj_set_style_bg_color(demo, C(kColTileRedBg), 0);
    lv_obj_set_style_bg_opa(demo, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(demo, C(kColTileRedBrd), 0);
    lv_obj_set_style_border_width(demo, 1, 0);
    lv_obj_set_style_radius(demo, 10, 0);
    lv_obj_set_style_shadow_width(demo, 0, 0);
    for (uint32_t i = 0; i < lv_obj_get_child_cnt(demo); ++i) {
        lv_obj_t *ch = lv_obj_get_child(demo, i);
        if (lv_obj_get_class(ch) == &lv_label_class) {
            lv_obj_set_style_text_color(ch, C(kColText), 0);
        } else if (lv_obj_get_class(ch) == &lv_bar_class) {
            lv_obj_set_style_bg_color(ch, C(kColBorder), LV_PART_MAIN);
            lv_obj_set_style_bg_opa(ch, LV_OPA_COVER, LV_PART_MAIN);
            lv_obj_set_style_radius(ch, 5, LV_PART_MAIN);
            lv_obj_set_style_bg_color(ch, C(kColAmber), LV_PART_INDICATOR);
            lv_obj_set_style_bg_grad_color(ch, C(kColRed), LV_PART_INDICATOR);
            lv_obj_set_style_bg_grad_dir(ch, LV_GRAD_DIR_HOR, LV_PART_INDICATOR);
            lv_obj_set_style_bg_opa(ch, LV_OPA_COVER, LV_PART_INDICATOR);
            lv_obj_set_style_radius(ch, 5, LV_PART_INDICATOR);
        }
    }

    lv_obj_t *grid = make_grid(scr_red);
    lv_obj_set_y(grid, 152);
    lv_obj_set_height(grid, 164);
    build_grid_tiles(grid, FEATURE_GRID_RED, true);
}

void build_atm() {
    scr_atm = lv_obj_create(nullptr);
    style_screen(scr_atm);
    make_header(scr_atm, "ATM Malware Wall", kColRed, go_red_cb);

    lv_obj_t *sub = lv_label_create(scr_atm);
    char buf[80];
    snprintf(buf, sizeof(buf), "%d sample indicators - %u families - intel only",
             kAtmWallSampleRecords, static_cast<unsigned>(kAtmFamilyCount));
    lv_label_set_text(sub, buf);
    lv_obj_set_style_text_color(sub, C(kColMuted), 0);
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(sub, 10, 48);
    lv_obj_set_width(sub, 220);
    lv_label_set_long_mode(sub, LV_LABEL_LONG_WRAP);

    lv_obj_t *list = lv_list_create(scr_atm);
    lv_obj_set_size(list, lv_pct(100), 238);
    lv_obj_set_y(list, 78);
    style_list(list);
    for (std::size_t i = 0; i < kAtmFamilyCount; ++i) {
        const AtmFamily &f = kAtmFamilies[i];
        // Design row structure: family name over a muted "First seen
        // YYYY" line, with the behavior tag as a colored pill on the
        // right (red for jackpotting, amber for card data, blue else).
        char line[96];
        snprintf(line, sizeof(line), "%s\nFirst seen %.4s", f.name, f.first_seen);
        lv_obj_t *btn = lv_list_add_btn(list, nullptr, line);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        style_list_btn(btn);

        lv_obj_t *chip = lv_label_create(btn);
        lv_label_set_text(chip, f.tag);
        lv_obj_set_style_text_font(chip, &lv_font_montserrat_14, 0);
        uint32_t chip_bg = 0x12283F, chip_fg = kColBlue, chip_brd = 0x1D4E79;
        if (std::strcmp(f.tag, "JACKPOT") == 0) {
            chip_bg = 0x4A1220; chip_fg = kColRed; chip_brd = 0x7A2436;
        } else if (std::strcmp(f.tag, "CARD DATA") == 0) {
            chip_bg = 0x3A2B07; chip_fg = kColAmber; chip_brd = 0x92600A;
        }
        lv_obj_set_style_bg_color(chip, C(chip_bg), 0);
        lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
        lv_obj_set_style_text_color(chip, C(chip_fg), 0);
        lv_obj_set_style_border_color(chip, C(chip_brd), 0);
        lv_obj_set_style_border_width(chip, 1, 0);
        lv_obj_set_style_radius(chip, 6, 0);
        lv_obj_set_style_pad_left(chip, 6, 0);
        lv_obj_set_style_pad_right(chip, 6, 0);
        lv_obj_set_style_pad_top(chip, 2, 0);
        lv_obj_set_style_pad_bottom(chip, 2, 0);
        lv_obj_add_flag(chip, LV_OBJ_FLAG_IGNORE_LAYOUT);
        lv_obj_align(chip, LV_ALIGN_RIGHT_MID, -8, -11);

        lv_obj_add_event_cb(btn, atm_family_cb, LV_EVENT_CLICKED,
                            reinterpret_cast<void *>(static_cast<std::uintptr_t>(i)));
    }
}

void build_fpv() {
    scr_fpv = lv_obj_create(nullptr);
    style_screen(scr_fpv);
    make_header(scr_fpv, "FPV Watch", kColAmber, go_red_stop_fpv_cb);

    fpv_status = lv_label_create(scr_fpv);
    lv_label_set_text(fpv_status, "starting sweep...");
    lv_obj_set_style_text_font(fpv_status, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(fpv_status, C(kColAmber), 0);
    lv_obj_set_pos(fpv_status, 10, 50);
    lv_obj_set_width(fpv_status, 220);
    lv_label_set_long_mode(fpv_status, LV_LABEL_LONG_WRAP);

    fpv_bar = lv_bar_create(scr_fpv);
    lv_obj_set_size(fpv_bar, 220, 22);
    lv_obj_set_pos(fpv_bar, 10, 108);
    lv_bar_set_range(fpv_bar, 0, 100);
    lv_obj_set_style_bg_color(fpv_bar, C(kColBorder), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(fpv_bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(fpv_bar, 7, LV_PART_MAIN);
    lv_obj_set_style_bg_color(fpv_bar, C(kColAmber), LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_color(fpv_bar, C(kColOrange), LV_PART_INDICATOR);
    lv_obj_set_style_bg_grad_dir(fpv_bar, LV_GRAD_DIR_HOR, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(fpv_bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(fpv_bar, 7, LV_PART_INDICATOR);

    fpv_list = lv_list_create(scr_fpv);
    lv_obj_set_size(fpv_list, lv_pct(100), 182);
    lv_obj_set_y(fpv_list, 132);
    style_list(fpv_list);
    // The 500 ms fpv_poll_cb timer is registered as a PollDef in
    // kFpvModule below; ui_init() creates it from the registry.
}

void build_feed() {
    scr_feed = lv_obj_create(nullptr);
    style_screen(scr_feed);
    make_header(scr_feed, "Live Feed", kColBlue, go_blue_cb);

    feed_count_label = lv_label_create(scr_feed);
    lv_label_set_text(feed_count_label, "scanning...");
    lv_obj_set_style_text_color(feed_count_label, C(kColMuted), 0);
    lv_obj_set_style_text_font(feed_count_label, &lv_font_montserrat_14, 0);
    lv_obj_set_pos(feed_count_label, 10, 48);

    feed_list = lv_list_create(scr_feed);
    lv_obj_set_size(feed_list, lv_pct(100), 242);
    lv_obj_set_y(feed_list, 74);
    style_list(feed_list);
    // The 250 ms feed_poll_cb timer is registered as a PollDef in
    // kCoreModule below; ui_init() creates it from the registry.
}

// ---------------------------------------------------------------------
// Feature-module records for the screens this file still owns
// (docs/FEATURE-MODULE-INTERFACE.md). TRANSITION NOTE: the atm / fpv
// screen builders live here today, so their module records do too.
// When a lane extracts a screen into src/features/<area>/, the
// builder AND its record move together in the same commit, and
// ui.cpp loses both. New features never add records here — the core
// module below is closed except for removing a planned tile when its
// lane lands (the tile reappears in the lane's own module).

// Core UI: the Live Feed screen's poll + the Wi-Fi feed source, and
// the planned tiles for locked features that have no lane yet.
// Door Census is Blue, Echo Guard is Blue countermeasures, and
// Grid-Down is the survival lane, placed Blue. Replay Lab is the Red
// pair to Echo Guard: self-test against Joshua's own gear/mesh only.
const FeatureTile kCoreTiles[] = {
    {"Live Feed", "working", go_feed_cb, false, FEATURE_GRID_BLUE, 10},
    {"Baseline", "planned", nullptr, false, FEATURE_GRID_BLUE, 20},
    {"CSI Room Sense", "planned", nullptr, false, FEATURE_GRID_BLUE, 30},
    {"Sentry", "planned", nullptr, false, FEATURE_GRID_BLUE, 40},
    {"Locate", "planned", nullptr, false, FEATURE_GRID_BLUE, 50},
    {"Spectrum", "planned", nullptr, false, FEATURE_GRID_BLUE, 60},
    {"Watchlist", "planned", nullptr, false, FEATURE_GRID_BLUE, 70},
    {"Attack-Against-You", "planned", nullptr, false, FEATURE_GRID_BLUE, 80},
    {"Guided Sweeps", "planned", nullptr, false, FEATURE_GRID_BLUE, 90},
    {"Echo Guard", "planned", nullptr, false, FEATURE_GRID_BLUE, 100},
    {"Door Census", "planned", nullptr, false, FEATURE_GRID_BLUE, 110},
    {"Grid-Down", "planned", nullptr, false, FEATURE_GRID_BLUE, 120},
    {"Camera Census", "planned", nullptr, false, FEATURE_GRID_RED, 20},
    {"Overwatch", "planned", nullptr, false, FEATURE_GRID_RED, 40},
    {"Parity tools", "planned", nullptr, false, FEATURE_GRID_RED, 50},
    {"Replay Lab", "planned", nullptr, false, FEATURE_GRID_RED, 60},
};
const PollDef kCorePolls[] = {
    {"feed", feed_poll_cb, 250},
};
const FeedSourceDef kCoreFeedSources[] = {
    {"wifi", scan_core_poll},
};
const FeatureModule kCoreModule = {
    "core", kCoreTiles, CTF_ARRAY_LEN(kCoreTiles),
    nullptr, 0,
    kCorePolls, CTF_ARRAY_LEN(kCorePolls),
    kCoreFeedSources, CTF_ARRAY_LEN(kCoreFeedSources),
    nullptr, 0,
};
CTF_REGISTER_MODULE(kCoreModule);

const FeatureTile kAtmTiles[] = {
    {"ATM Wall", "working", go_atm_cb, false, FEATURE_GRID_RED, 10},
};
const ScreenDef kAtmScreens[] = {
    {"atm", &scr_atm, build_atm},
};
const FeatureModule kAtmModule = {
    "atm_wall", kAtmTiles, CTF_ARRAY_LEN(kAtmTiles),
    kAtmScreens, CTF_ARRAY_LEN(kAtmScreens),
    nullptr, 0, nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kAtmModule);

const FeatureTile kFpvTiles[] = {
    {"FPV Watch", "working", go_fpv_cb, true, FEATURE_GRID_RED, 30},
};
const ScreenDef kFpvScreens[] = {
    {"fpv", &scr_fpv, build_fpv},
};
const PollDef kFpvPolls[] = {
    {"fpv", fpv_poll_cb, 500},
};
const FeatureModule kFpvModule = {
    "fpv_watch", kFpvTiles, CTF_ARRAY_LEN(kFpvTiles),
    kFpvScreens, CTF_ARRAY_LEN(kFpvScreens),
    kFpvPolls, CTF_ARRAY_LEN(kFpvPolls),
    nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kFpvModule);

} // namespace

void ui_init() {
    // Core screens first: the grids consume the tile registry, so
    // they build after every module has self-registered (static init,
    // before setup()) — which is guaranteed by program structure.
    build_splash();
    build_home();
    build_blue();
    build_red();
    build_feed();
    // Feature-module screens and polls come from the registry only:
    // ui_init never names a feature. A lane's screen builds itself by
    // being registered, and its polls start here too.
    for (std::size_t m = 0; m < feature_module_count(); ++m) {
        const FeatureModule &mod = *feature_module_at(m);
        for (std::size_t s = 0; s < mod.screen_count; ++s) {
            mod.screens[s].build();
        }
    }
    for (std::size_t m = 0; m < feature_module_count(); ++m) {
        const FeatureModule &mod = *feature_module_at(m);
        for (std::size_t p = 0; p < mod.poll_count; ++p) {
            lv_timer_create(mod.polls[p].cb, mod.polls[p].period_ms, nullptr);
        }
    }
    load(scr_splash);
}
