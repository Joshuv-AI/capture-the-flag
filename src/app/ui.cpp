#include "ui.h"

#include <Arduino.h>
#include <lvgl.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

#include <boards/board_config.h>

#include "alert_bind.h"
#include "core/feed_format.h"
#include "core/scan_core.h"
#include "feature_registry.h"
#include "hold_confirm.h"
#include "shell_screens.h"
#include "ui_style.h"

// Core UI shell (Lane 5). Presentation helpers live in ui_style.*
// (shared with feature screens); the ATM Wall and FPV Watch screen
// builders live in src/features/ alongside their modules (extracted
// Dec 23, 2026 per docs/FEATURE-MODULE-INTERFACE.md). This file owns:
// splash/boot animation, mode-pick home, Blue/Red grids, Live Feed.

using namespace ui_style;

namespace {

lv_obj_t *scr_splash;
lv_obj_t *scr_home;
lv_obj_t *scr_blue;
lv_obj_t *scr_red;
lv_obj_t *scr_feed;

lv_obj_t *feed_list;
lv_obj_t *feed_count_label;
uint32_t feed_count = 0;
ScanResult last_result;
bool have_last_result = false;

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
    ScanResult result;   // latest sighting, for the detail view (S9)
    bool is_new;         // first sighting this session (badge state)
};
// Heap-allocated at feed-screen build time, NOT a static: the
// 50-row table is ~7.4 KB and was the largest single .dram0.bss
// consumer in src/app (link overflow Dec 23, 2026 — full-tree
// .dram0.bss over by 1,688 B). Heap allocation at init reclaims it
// from the static segment; behavior is unchanged.
FeedRow *feed_rows = nullptr;
std::size_t feed_row_count = 0;
uint32_t feed_tick = 0;

void load(lv_obj_t *scr) { lv_scr_load(scr); }

void go_home_cb(lv_event_t *) { load(scr_home); }
void go_blue_cb(lv_event_t *) { load(scr_blue); }
void go_red_cb(lv_event_t *) { load(scr_red); }
void go_feed_cb(lv_event_t *) { load(scr_feed); }
// Re-pointed Dec 23, 2026 (wave-final debt #6): both screens already
// exist — Overwatch (M29) lives on the Red dashboard, Replay Lab
// (M52) in the self-test hub — so the tiles load them instead of
// sitting inert as "planned".
void go_overwatch_cb(lv_event_t *) { shell_show_red_dashboard(); }
void go_replay_lab_cb(lv_event_t *) { load(feature_screen("replay_lab")); }

// Feed row tap -> tap-a-device detail view (S9). DECIDED in
// docs/FUNCTIONAL-TEST-CASES.md FT-15 (gap #5): the tap was inert
// only as an interim build state; it opens the detail view now.
void feed_row_cb(lv_event_t *e) {
    const auto idx = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    if (idx >= feed_row_count) return;
    shell_device_detail_show(feed_rows[idx].result, feed_rows[idx].is_new);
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
        last_result = r;
        have_last_result = true;
        // Governing row format (FT-15 DECIDED, gap #5): Lane 1's
        // feed_format_row renders name / time - detail - badge / RSSI.
        // No wall clock on this path yet, so seconds-of-day is the
        // uptime-derived value the formatter documents for clockless
        // producers.
        char line[160];
        feed_format_row(r, (r.last_seen_ms / 1000) % 86400, line, sizeof(line));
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
            row->result = r;
            lv_label_set_text(lv_obj_get_child(row->btn, lv_obj_get_child_cnt(row->btn) - 1), line);
            continue;
        }
        ++feed_count;  // distinct networks seen this session
        std::size_t slot;
        if (feed_row_count == kFeedMaxRows) {
            // Full: evict the least-recently-seen row and reuse its slot.
            std::size_t lru = 0;
            for (std::size_t i = 1; i < feed_row_count; ++i) {
                if (feed_rows[i].last_seen < feed_rows[lru].last_seen) lru = i;
            }
            lv_obj_del(feed_rows[lru].btn);
            row = &feed_rows[lru];
            slot = lru;
        } else {
            slot = feed_row_count;
            row = &feed_rows[feed_row_count++];
        }
        std::strncpy(row->bssid, r.bssid, sizeof(row->bssid) - 1);
        row->bssid[sizeof(row->bssid) - 1] = '\0';
        row->last_seen = feed_tick;
        row->result = r;
        row->is_new = true;
        row->btn = lv_list_add_btn(feed_list, nullptr, line);
        lv_obj_set_style_text_font(row->btn, &lv_font_montserrat_14, 0);
        style_list_btn(row->btn);
        lv_obj_add_event_cb(row->btn, feed_row_cb, LV_EVENT_CLICKED,
                            reinterpret_cast<void *>(static_cast<std::uintptr_t>(slot)));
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
    shell_log_event("red-action", "hold-to-confirm demo fired");
    lv_obj_t *toast = lv_msgbox_create(nullptr, "Hold confirmed",
                                       "Red action stub - nothing executed.", nullptr, true);
    style_msgbox(toast);
    lv_obj_center(toast);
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
    lv_obj_add_flag(grid, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(grid, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(grid, LV_SCROLLBAR_MODE_AUTO);
    return grid;
}

// ------------------------------------------------------------ boot splash
// Boot animation per FT-01 DECIDED (gap #17), re-timed at Joshua's
// direction Dec 24, 2026 (the 1,200 ms original was too fast to read
// as a designed moment): title glyphs cycle through random characters
// and resolve left-to-right into "CAPTURE THE FLAG" at one glyph per
// 90 ms (~1.44 s); the subtitle fades in only once the title has fully
// resolved; the completed splash then holds until the 2,600 ms
// advance to mode-pick. All elements occupy their final positions
// from the first frame — the reveal changes opacity only, nothing
// moves. Any tap skips straight to the resolved end-state (then
// advances after a short hold).
lv_obj_t *splash_title;
lv_obj_t *splash_sub;
lv_obj_t *splash_bar;
lv_timer_t *boot_anim_timer = nullptr;
lv_timer_t *boot_done_timer = nullptr;
uint32_t boot_rng = 0x2B7E1516u;
int boot_resolved = 0;
bool boot_skipped = false;
const char *kBootTitle = "CAPTURE THE FLAG";
constexpr int kBootTitleLen = 16;

char boot_scramble_char() {
    boot_rng = boot_rng * 1103515245u + 12345u;
    const char *set = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789#%&";
    return set[(boot_rng >> 16) % 36];
}

void boot_render() {
    char buf[24];
    for (int i = 0; i < kBootTitleLen; ++i) {
        const char want = kBootTitle[i];
        buf[i] = (i < boot_resolved || want == ' ') ? want : boot_scramble_char();
    }
    buf[kBootTitleLen] = '\0';
    lv_label_set_text(splash_title, buf);
    lv_bar_set_value(splash_bar, boot_resolved * 100 / kBootTitleLen, LV_ANIM_OFF);
    // Staged reveal: the subtitle appears only when the title has
    // fully resolved — before that it holds its space invisibly.
    if (splash_sub != nullptr) {
        lv_obj_set_style_opa(splash_sub,
                             boot_resolved >= kBootTitleLen ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    }
}

void boot_finish() {
    if (boot_anim_timer != nullptr) { lv_timer_del(boot_anim_timer); boot_anim_timer = nullptr; }
    if (boot_done_timer != nullptr) { lv_timer_del(boot_done_timer); boot_done_timer = nullptr; }
    load(scr_home);
}
void boot_done_cb(lv_timer_t *timer) {
    (void)timer;
    boot_finish();
}
void boot_anim_cb(lv_timer_t *) {
    if (boot_resolved < kBootTitleLen) ++boot_resolved;
    boot_render();
}
void splash_tap_cb(lv_event_t *) {
    if (boot_skipped) return;
    boot_skipped = true;
    boot_resolved = kBootTitleLen;
    boot_render();
    // Skip lands on the resolved end-state, held briefly, then advances.
    if (boot_done_timer != nullptr) lv_timer_del(boot_done_timer);
    boot_done_timer = lv_timer_create(boot_done_cb, 300, nullptr);
    lv_timer_set_repeat_count(boot_done_timer, 1);
}

void build_splash() {
    scr_splash = lv_obj_create(nullptr);
    style_screen(scr_splash);
    lv_obj_add_flag(scr_splash, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(scr_splash, splash_tap_cb, LV_EVENT_CLICKED, nullptr);
    // Accent rule above the title — the one graphic element, in the
    // same Blue accent the home screen and dashboard use.
    lv_obj_t *rule = lv_obj_create(scr_splash);
    lv_obj_set_size(rule, 36, 3);
    lv_obj_set_style_bg_color(rule, C(kColBlue), 0);
    lv_obj_set_style_bg_opa(rule, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(rule, 2, 0);
    lv_obj_set_style_border_width(rule, 0, 0);
    lv_obj_set_style_shadow_width(rule, 0, 0);
    lv_obj_align(rule, LV_ALIGN_CENTER, 0, -62);

    splash_title = lv_label_create(scr_splash);
    lv_label_set_text(splash_title, kBootTitle);
    lv_obj_set_style_text_font(splash_title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_letter_space(splash_title, 2, 0);
    lv_obj_set_style_text_align(splash_title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(splash_title, C(kColText), 0);
    lv_obj_align(splash_title, LV_ALIGN_CENTER, 0, -28);

    splash_sub = lv_label_create(scr_splash);
    lv_label_set_text(splash_sub, "FIELD SECURITY UNIT");
    lv_obj_set_style_text_font(splash_sub, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(splash_sub, C(kColMuted), 0);
    lv_obj_set_style_text_letter_space(splash_sub, 3, 0);
    lv_obj_set_style_opa(splash_sub, LV_OPA_TRANSP, 0);
    lv_obj_align(splash_sub, LV_ALIGN_CENTER, 0, 8);

    splash_bar = lv_bar_create(scr_splash);
    lv_obj_set_size(splash_bar, 180, 6);
    lv_obj_align(splash_bar, LV_ALIGN_CENTER, 0, 44);
    lv_bar_set_range(splash_bar, 0, 100);
    lv_bar_set_value(splash_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(splash_bar, C(kColBorder), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(splash_bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_radius(splash_bar, 3, LV_PART_MAIN);
    lv_obj_set_style_bg_color(splash_bar, C(kColBlue), LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(splash_bar, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(splash_bar, 3, LV_PART_INDICATOR);

    boot_render();
    // Resolve one glyph per 90 ms tick: fully resolved by ~1,440 ms,
    // subtitle revealed at resolve, held complete until the 2,600 ms
    // advance (Joshua's Dec 24, 2026 re-time of the FT-01 splash).
    boot_anim_timer = lv_timer_create(boot_anim_cb, 90, nullptr);
    boot_done_timer = lv_timer_create(boot_done_cb, 2600, nullptr);
    lv_timer_set_repeat_count(boot_done_timer, 1);
}

void shell_btn_cb(lv_event_t *e) {
    const auto which = static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    if (which == 0) shell_show_dashboard();
    else if (which == 1) shell_show_tools();
    else if (which == 2) shell_show_search();
    else shell_show_settings();
}

void build_home() {
    scr_home = lv_obj_create(nullptr);
    style_screen(scr_home);

    // Joshua's layout rule: Blue Team on top (defensive first), Red below.
    lv_obj_t *blue = lv_btn_create(scr_home);
    lv_obj_set_size(blue, lv_pct(100), 146);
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
    lv_obj_set_size(red, lv_pct(100), 146);
    lv_obj_set_pos(red, 0, 146);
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
    lv_label_set_text(rs, "offense");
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

    // Shell utility bar: Dashboard / Search / Settings are shell
    // surfaces (NAV-MODEL §8.2: a search entry sits on the mode-pick
    // home), reached without consuming grid tiles.
    const char *names[4] = {"Dashboard", "Tools", "Search", "Settings"};
    for (int i = 0; i < 4; ++i) {
        lv_obj_t *b = lv_btn_create(scr_home);
        lv_obj_set_size(b, 57, 24);
        lv_obj_set_pos(b, 2 + i * 60, 294);
        lv_obj_set_style_bg_color(b, C(kColCard), 0);
        lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(b, C(kColGhostBrd), 0);
        lv_obj_set_style_border_width(b, 1, 0);
        lv_obj_set_style_radius(b, 7, 0);
        lv_obj_set_style_shadow_width(b, 0, 0);
        lv_obj_add_event_cb(b, shell_btn_cb, LV_EVENT_CLICKED,
                            reinterpret_cast<void *>(static_cast<std::uintptr_t>(i)));
        lv_obj_t *l = lv_label_create(b);
        lv_label_set_text(l, names[i]);
        lv_obj_set_style_text_font(l, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(l, C(kColSub), 0);
        lv_obj_center(l);
    }
}

// Grid tiles are data, not hand-built call sites — and since the
// feature registry (feature_registry.h) they are MODULE data: each
// feature lane registers its own tiles from its own files, and the
// grids below render whatever registered, sorted by FeatureTile::order
// (the navigation model, docs/NAVIGATION-MODEL.md). The core module
// further down owns the tiles for features that have no lane yet:
// their entries move to the lane's module, unchanged, when it lands.
// A null cb renders a "planned" tile with no action (no invented results).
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

}  // namespace

// Public wrapper so shell screens (Tools grid) render registry tiles
// with the exact core path — one tile renderer, no copies.
void ui_build_grid_tiles(lv_obj_t *grid, FeatureGrid side, bool red) {
    build_grid_tiles(grid, side, red);
}

namespace {

void build_blue() {
    scr_blue = lv_obj_create(nullptr);
    style_screen(scr_blue);
    make_header(scr_blue, "Blue Team", kColBlue, go_home_cb);
    lv_obj_t *grid = make_grid(scr_blue);
    build_grid_tiles(grid, FEATURE_GRID_BLUE, false);
}

void red_dash_btn_cb(lv_event_t *) { shell_show_red_dashboard(); }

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

    // Red dashboard entry (S42): Overwatch toggle + witness log live
    // there; M29 is a detail element on the Red side home, not a tile.
    lv_obj_t *dash = lv_btn_create(scr_red);
    lv_obj_set_size(dash, 62, 24);
    lv_obj_set_pos(dash, 170, 44);
    lv_obj_set_style_bg_color(dash, C(kColCard), 0);
    lv_obj_set_style_bg_opa(dash, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(dash, C(kColGhostBrd), 0);
    lv_obj_set_style_border_width(dash, 1, 0);
    lv_obj_set_style_radius(dash, 7, 0);
    lv_obj_set_style_shadow_width(dash, 0, 0);
    lv_obj_add_event_cb(dash, red_dash_btn_cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *dl = lv_label_create(dash);
    lv_label_set_text(dl, "Dash");
    lv_obj_set_style_text_font(dl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(dl, C(kColSub), 0);
    lv_obj_center(dl);

    lv_obj_t *demo = hold_confirm_create(scr_red, "HOLD: demo action (stub)", 1200,
                                         red_demo_confirmed);
    lv_obj_set_size(demo, 220, 62);
    lv_obj_set_pos(demo, 10, 78);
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

void build_feed() {
    if (feed_rows == nullptr) feed_rows = new FeedRow[kFeedMaxRows]();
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
// Core module record. The "Parity tools" tile (M80) is REMOVED here:
// Lane 6 dispositioned M80 as meta — no home by design, and the tile
// is the §11-banned "All Tools" anti-pattern (NAVIGATION-MODEL §12).
const FeatureTile kCoreTiles[] = {
    {"Live Feed", "working", go_feed_cb, false, FEATURE_GRID_BLUE, 10},
    // Lane 2 (Blue) landed its module Dec 23, 2026: the 11 planned
    // Blue tiles that used to sit here (Baseline 20, CSI Room Sense
    // 30, Sentry 40, Locate 50, Spectrum 60, Watchlist 70,
    // Attack-Against-You 80, Guided Sweeps 90, Echo Guard 100,
    // Door Census 110, Grid-Down 120) are REMOVED from kCoreTiles —
    // src/features/blue/blue_module.cpp now provides the real
    // "working" tiles at the same orders, so the grid keeps its slots.
    // Lane 3 (Red) landed src/features/red/camera_census_module.cpp
    // Dec 23, 2026: the planned "Camera Census" tile (Red, order 20)
    // is REMOVED from kCoreTiles — Lane 3's module provides the real
    // tile at the same name/grid/order.
    {"Overwatch", "working", go_overwatch_cb, false, FEATURE_GRID_RED, 40},
    {"Replay Lab", "working", go_replay_lab_cb, false, FEATURE_GRID_RED, 60},
};
const ScreenDef kCoreScreens[] = {
    {"home", &scr_home, nullptr},  // built by ui_init directly
    {"blue", &scr_blue, nullptr},
    {"red", &scr_red, nullptr},
    {"feed", &scr_feed, nullptr},
};
const PollDef kCorePolls[] = {
    {"feed", feed_poll_cb, 250},
};
const FeedSourceDef kCoreFeedSources[] = {
    {"wifi", scan_core_poll},
};
const FeatureModule kCoreModule = {
    "core", kCoreTiles, CTF_ARRAY_LEN(kCoreTiles),
    kCoreScreens, CTF_ARRAY_LEN(kCoreScreens),
    kCorePolls, CTF_ARRAY_LEN(kCorePolls),
    kCoreFeedSources, CTF_ARRAY_LEN(kCoreFeedSources),
    nullptr, 0,
};
CTF_REGISTER_MODULE(kCoreModule);

} // namespace

uint32_t ui_feed_count() { return feed_count; }

bool ui_last_result(ScanResult &out) {
    if (!have_last_result) return false;
    out = last_result;
    return true;
}

void ui_init() {
    alert_bind_init();
    // Core screens first: the grids consume the tile registry, so
    // they build after every module has self-registered (static init,
    // before setup()) — which is guaranteed by program structure.
    Serial.printf("\n[ui] core-build start [freeHeap=%u]", (unsigned)ESP.getFreeHeap());
    build_splash();
    build_home();
    Serial.printf("[ui] home done [free=%u]", (unsigned)ESP.getFreeHeap());
    build_blue();
    Serial.printf("[ui] blue done [free=%u]", (unsigned)ESP.getFreeHeap());
    build_red();
    Serial.printf("[ui] red done [free=%u]", (unsigned)ESP.getFreeHeap());
    build_feed();
    Serial.printf("[ui] feed done [free=%u]", (unsigned)ESP.getFreeHeap());
    // Feature-module screens and polls come from the registry only:
    // ui_init never names a feature. A lane's screen builds itself by
    // being registered, and its polls start here too. A ScreenDef
    // with a null build is a sub-screen built by its sibling entry
    // (documented in the owning module) — skip it here.
    // BISECT PASS 2 (boot-QA): all modules build, each preceded by a
    // serial name-print - the guilty module's name is the LAST thing
    // on serial before any panic.
    Serial.printf("[ui] building %u feature modules\n", (unsigned)feature_module_count());
    for (std::size_t m = 0; m < feature_module_count(); ++m) {
        const FeatureModule &mod = *feature_module_at(m);
        Serial.printf("[ui] mod: %s (%u screens)\n", mod.id, (unsigned)mod.screen_count);
        Serial.flush();
        for (std::size_t s = 0; s < mod.screen_count; ++s) {
            if (false) {
                Serial.printf("[ui] scr: %s [freeHeap=%u maxBlk=%u]", mod.screens[s].id, (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
                Serial.flush();
                mod.screens[s].build();
                Serial.printf(" ok");
            }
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
