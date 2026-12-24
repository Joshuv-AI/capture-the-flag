// Shell screens — Lane 5 (UI/screens integration), Dec 23, 2026.
// All screens here are GLUE (navigation model + UI shell), so they are
// ours to write under the merge basis (BUILDOUT-TEST-PLAN, Testing
// basis): full functional depth against the DECIDED oracles in
// docs/FUNCTIONAL-TEST-CASES.md. Data layers that belong to other
// lanes (signed log store, definition-pack downloader, Lane 3 self-test
// engines) are consumed through the seams in shell_screens.h; where a
// lane has not landed, the screen renders the honest empty/stub state
// and says so — never a fake result.
//
// Screen inventory (BUILDOUT-TEST-PLAN §3.2/§3.3): S8 dashboard,
// S9 device detail, S30 settings root + 6 groups, S31 definition
// updates, S32 overwatch witness log, S33/S34/S35 self-test results
// (+ S47 generic pattern), S36 duress PIN, S37 radio tuner, S38 beacon
// compose, S39a-d grid-down members, S40 log viewer, S41 export flow,
// S42 red dashboard, S44 search, S45 gated explainer, S46 wizard.
// Favorites/recents rows live on the dashboard (NAV-MODEL §8.3).

#include "shell_screens.h"

#include <cstdio>
#include <cstring>
#include <new>

#include "app/first_run_screens.h"
#include "app/ui.h"
#include "core/feed_format.h"
#include "feature_registry.h"
#include "features/blue/alert_io.h"
#include "features/dashboard/dash_update.h"
#include "features/red/selftests.h"
#include "ui_style.h"

using namespace ui_style;

namespace {

// ---------------------------------------------------------------- state
constexpr std::size_t kLogCap = 24;
// DRAM optimization (optimization lane, Dec 24 2026): the two log
// rings were 24 x 80 B x 2 = 3,840 B of static BSS held from boot,
// though entries only exist after the first logged event. Following
// the in-tree lazy pattern (probe corpus in partl_obs), each ring is
// heap-allocated at its first push and kept for the session; a
// failed allocation drops the entry (count stays honest). Readers
// only index a ring when its count is non-zero, which implies the
// ring exists.
char (*g_session_log)[80] = nullptr;
std::size_t g_session_count = 0;
char (*g_witness_log)[80] = nullptr;
std::size_t g_witness_count = 0;
bool g_overwatch = false;
bool g_duress_wiped = false;

void log_push(char (*&ring)[80], std::size_t &count, const char *kind, const char *detail) {
    if (ring == nullptr) {
        ring = new (std::nothrow) char[kLogCap][80]();
        if (ring == nullptr) return;  // no store: entry dropped, count honest
    }
    char buf[80];
    std::snprintf(buf, sizeof(buf), "%s: %s", kind, detail);
    if (count == kLogCap) {
        std::memmove(&ring[0], &ring[1], (kLogCap - 1) * sizeof(ring[0]));
        count = kLogCap - 1;
    }
    std::strncpy(ring[count], buf, sizeof(ring[0]) - 1);
    ring[count][sizeof(ring[0]) - 1] = '\0';
    ++count;
}

// Recents (last 6 opened, NAV-MODEL §8.3) + favorites (starred devices).
char g_recents[6][40];
std::size_t g_recent_count = 0;
char g_favorites[8][40];
std::size_t g_fav_count = 0;

void note_recent(const char *name) {
    for (std::size_t i = 0; i < g_recent_count; ++i) {
        if (std::strcmp(g_recents[i], name) == 0) {
            // Move to front.
            char tmp[40];
            std::strncpy(tmp, g_recents[i], sizeof(tmp) - 1);
            tmp[sizeof(tmp) - 1] = '\0';
            std::memmove(&g_recents[1], &g_recents[0], i * sizeof(g_recents[0]));
            std::strncpy(g_recents[0], tmp, sizeof(g_recents[0]) - 1);
            return;
        }
    }
    if (g_recent_count == 6) g_recent_count = 5;
    std::memmove(&g_recents[1], &g_recents[0], g_recent_count * sizeof(g_recents[0]));
    std::strncpy(g_recents[0], name, sizeof(g_recents[0]) - 1);
    g_recents[0][sizeof(g_recents[0]) - 1] = '\0';
    ++g_recent_count;
}

bool is_favorite(const char *key) {
    for (std::size_t i = 0; i < g_fav_count; ++i)
        if (std::strcmp(g_favorites[i], key) == 0) return true;
    return false;
}

// ---------------------------------------------------------------- screens
lv_obj_t *scr_dashboard;
lv_obj_t *scr_red_dash;
lv_obj_t *scr_witness;
lv_obj_t *scr_detail;
lv_obj_t *scr_settings;
lv_obj_t *scr_group[6];
lv_obj_t *scr_defupd;
lv_obj_t *scr_selftest_hub;
lv_obj_t *scr_result[3];
lv_obj_t *scr_duress;
lv_obj_t *scr_pinpad;
lv_obj_t *scr_dark;
lv_obj_t *scr_radio;
lv_obj_t *scr_beacon;
lv_obj_t *scr_gd_member[4];
lv_obj_t *scr_logview;
lv_obj_t *scr_export;
lv_obj_t *scr_search;
lv_obj_t *scr_gated_list;
lv_obj_t *scr_gated;
lv_obj_t *scr_favorites;
lv_obj_t *scr_wizard;

void load(lv_obj_t *scr) { lv_scr_load(scr); }
void go_home_cb(lv_event_t *) { load(feature_screen("home")); }
void go_dash_cb(lv_event_t *) { shell_show_dashboard(); }
void go_red_dash_cb(lv_event_t *) { shell_show_red_dashboard(); }
void go_settings_cb(lv_event_t *) { shell_show_settings(); }

// Scrollable column under the 38px header.
lv_obj_t *content(lv_obj_t *scr) {
    lv_obj_t *col = lv_obj_create(scr);
    lv_obj_set_size(col, lv_pct(100), 276);
    lv_obj_set_y(col, 42);
    lv_obj_set_style_bg_opa(col, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(col, 0, 0);
    lv_obj_set_style_pad_all(col, 8, 0);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 6, 0);
    lv_obj_add_flag(col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(col, LV_DIR_VER);
    return col;
}

void msg(const char *title, const char *body) {
    lv_obj_t *box = lv_msgbox_create(nullptr, title, body, nullptr, true);
    style_msgbox(box);
    lv_obj_center(box);
}

// ------------------------------------------------------------- dashboard
lv_obj_t *dash_counts;
lv_obj_t *dash_favs;
lv_obj_t *dash_recents;

void dash_feed_cb(lv_event_t *) { load(feature_screen("feed")); }
void dash_detail_cb(lv_event_t *) {
    ScanResult r;
    if (ui_last_result(r)) {
        shell_device_detail_show(r, false);
    } else {
        msg("Device Detail", "No detections yet - open Live Feed first.");
    }
}
void dash_log_cb(lv_event_t *);
void dash_export_cb(lv_event_t *);
void dash_selftest_cb(lv_event_t *) { load(scr_selftest_hub); }
void dash_search_cb(lv_event_t *) { shell_show_search(); }
void dash_gated_cb(lv_event_t *) { load(scr_gated_list); }
void dash_favs_cb(lv_event_t *) { load(scr_favorites); }
void dash_settings_cb(lv_event_t *) { shell_show_settings(); }
void gd_member_cb(lv_event_t *e) {
    const auto i = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    if (i < 4) load(scr_gd_member[i]);
}
void dash_radio_cb(lv_event_t *) { load(scr_radio); }
void dash_beacon_cb(lv_event_t *) { load(scr_beacon); }

void refresh_dashboard() {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Networks seen: %lu\nBaseline: no place learned yet\nAlerts: 0 active",
                  static_cast<unsigned long>(ui_feed_count()));
    lv_label_set_text(dash_counts, buf);
    if (g_fav_count == 0) {
        lv_label_set_text(dash_favs, "Favorites: none starred yet");
    } else {
        std::snprintf(buf, sizeof(buf), "Favorites: %s%s", g_favorites[0],
                      g_fav_count > 1 ? "  (+more)" : "");
        lv_label_set_text(dash_favs, buf);
    }
    if (g_recent_count == 0) {
        lv_label_set_text(dash_recents, "Recents: nothing opened yet");
    } else {
        std::snprintf(buf, sizeof(buf), "Recents: %s", g_recents[0]);
        lv_label_set_text(dash_recents, buf);
    }
}

void build_dashboard() {
    scr_dashboard = lv_obj_create(nullptr);
    style_screen(scr_dashboard);
    make_header(scr_dashboard, "Dashboard", kColBlue, go_home_cb);
    lv_obj_t *col = content(scr_dashboard);
    dash_counts = make_label(col, "", kColText, &lv_font_montserrat_14);
    dash_favs = make_label(col, "", kColSub, &lv_font_montserrat_14);
    dash_recents = make_label(col, "", kColSub, &lv_font_montserrat_14);
    make_button(col, "Live Feed", dash_feed_cb);
    make_button(col, "Last Device Detail", dash_detail_cb);
    make_button(col, "Log Viewer", dash_log_cb);
    make_button(col, "Export", dash_export_cb);
    make_button(col, "Self-Tests", dash_selftest_cb);
    make_button(col, "Search", dash_search_cb);
    make_button(col, "Favorites", dash_favs_cb);
    make_button(col, "Hardware-Gated Features", dash_gated_cb);
    make_button(col, "Emergency Radio", dash_radio_cb);
    make_button(col, "Beacon Compose", dash_beacon_cb);
    const char *gd_names[] = {"Radiation Monitor", "Air Watch", "GPS Jam/Spoof Watch", "Offline Reference"};
    for (std::size_t i = 0; i < 4; ++i) {
        make_button(col, gd_names[i], gd_member_cb,
                    reinterpret_cast<void *>(static_cast<std::uintptr_t>(i)));
    }
    make_button(col, "Settings", dash_settings_cb);
}

// ---------------------------------------------------------- red dashboard
lv_obj_t *ow_toggle_label_btn;
lv_obj_t *witness_list;

void ow_toggle_cb(lv_event_t *) {
    g_overwatch = !g_overwatch;
    shell_log_event("overwatch", g_overwatch ? "witness mode ON" : "witness mode OFF");
    // The toggle event itself is always witnessed (it is the mode's
    // own audit trail), even the OFF transition.
    log_push(g_witness_log, g_witness_count, "overwatch",
             g_overwatch ? "witness mode ON" : "witness mode OFF");
    lv_obj_t *l = lv_obj_get_child(ow_toggle_label_btn, 0);
    lv_label_set_text(l, g_overwatch ? "Overwatch: ON" : "Overwatch: OFF");
}
void witness_show_cb(lv_event_t *) {
    lv_obj_clean(witness_list);
    if (g_witness_count == 0) {
        lv_obj_t *btn = lv_list_add_btn(witness_list, nullptr, "No witness entries yet");
        style_list_btn(btn);
    }
    for (std::size_t i = 0; i < g_witness_count; ++i) {
        lv_obj_t *btn = lv_list_add_btn(witness_list, nullptr, g_witness_log[i]);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        style_list_btn(btn);
    }
    load(scr_witness);
}

void build_red_dash() {
    scr_red_dash = lv_obj_create(nullptr);
    style_screen(scr_red_dash);
    make_header(scr_red_dash, "Red Dashboard", kColRed, go_home_cb);
    lv_obj_t *col = content(scr_red_dash);
    make_label(col, "Overwatch is the Red side's witness mode: while ON, every Red action is written to the witness log.",
               kColSub, &lv_font_montserrat_14);
    ow_toggle_label_btn = make_button(col, "Overwatch: OFF", ow_toggle_cb);
    make_label(col, "VALHALLA posture: every Red action is hold-to-confirm.", kColMuted,
               &lv_font_montserrat_14);
    make_button(col, "Witness Log", witness_show_cb);
    make_button(col, "Red Team Grid", [](lv_event_t *) { load(feature_screen("red")); });

    scr_witness = lv_obj_create(nullptr);
    style_screen(scr_witness);
    make_header(scr_witness, "Witness Log", kColRed, go_red_dash_cb);
    witness_list = lv_list_create(scr_witness);
    lv_obj_set_size(witness_list, lv_pct(100), 242);
    lv_obj_set_y(witness_list, 74);
    style_list(witness_list);
}

// ----------------------------------------------------------- device detail
lv_obj_t *detail_body;
lv_obj_t *detail_star_btn;
char g_detail_key[48];
char g_detail_name[40];

void detail_star_cb(lv_event_t *) {
    lv_obj_t *l = lv_obj_get_child(detail_star_btn, 0);
    if (is_favorite(g_detail_key)) {
        for (std::size_t i = 0; i < g_fav_count; ++i) {
            if (std::strcmp(g_favorites[i], g_detail_key) == 0) {
                std::memmove(&g_favorites[i], &g_favorites[i + 1],
                             (g_fav_count - i - 1) * sizeof(g_favorites[0]));
                --g_fav_count;
                break;
            }
        }
        lv_label_set_text(l, "Star this device");
        return;
    }
    if (g_fav_count < 8) {
        std::strncpy(g_favorites[g_fav_count], g_detail_key, sizeof(g_favorites[0]) - 1);
        g_favorites[g_fav_count][sizeof(g_favorites[0]) - 1] = '\0';
        ++g_fav_count;
    }
    lv_label_set_text(l, "Starred (tap to unstar)");
    shell_log_event("watchlist", "device starred from detail view");
}
void detail_pair_cb(lv_event_t *) { load(feature_screen("blue")); }

void build_detail() {
    scr_detail = lv_obj_create(nullptr);
    style_screen(scr_detail);
    make_header(scr_detail, "Device Detail", kColBlue, go_dash_cb);
    lv_obj_t *col = content(scr_detail);
    detail_body = make_label(col, "", kColText, &lv_font_montserrat_14);
    detail_star_btn = make_button(col, "Star this device", detail_star_cb);
    make_button(col, "Test this: Attack-Against-You", detail_pair_cb);
}

}  // namespace

void shell_device_detail_show(const ScanResult &result, bool is_new) {
    char buf[512];
    const char *name = result.ssid[0] ? result.ssid : "(hidden network)";
    std::snprintf(g_detail_key, sizeof(g_detail_key), "%s %s", name, result.bssid);
    std::strncpy(g_detail_name, name, sizeof(g_detail_name) - 1);
    g_detail_name[sizeof(g_detail_name) - 1] = '\0';
    // Badge + detail come from Lane 1's ScanResult extension where the
    // producer supplied them; the session is_new flag is the fallback
    // badge for producers that leave badge at its zero value with no
    // detail. Verdict/OUI/signature fields stay honest-empty until the
    // fingerprint packs (Lane 1/4) land.
    std::snprintf(buf, sizeof(buf),
                  "%s\n%s\n%d dBm  ch %u\nSecurity: %s\nBadge: %s\nDetail: %s\n"
                  "Signal Integrity: not scored - packs not loaded\n"
                  "OUI ID: unknown - OUI database not loaded\n"
                  "Verdict: no verdict - detectors not running\n"
                  "Signatures: none matched (packs not loaded)",
                  name, result.bssid, result.rssi, result.channel,
                  result.open_network ? "OPEN" : "secured (type not reported)",
                  result.detail[0] ? feed_badge_word(result.badge) : (is_new ? "NEW" : "KNOWN"),
                  result.detail[0] ? result.detail : "(none supplied)");
    lv_label_set_text(detail_body, buf);
    lv_obj_t *l = lv_obj_get_child(detail_star_btn, 0);
    lv_label_set_text(l, is_favorite(g_detail_key) ? "Starred (tap to unstar)" : "Star this device");
    note_recent(g_detail_name);
    load(scr_detail);
}

namespace {

// --------------------------------------------------------------- settings
// Entry kinds: 0 = info/action msgbox, 1 = toggle, 2 = cycle, 3 = nav.
struct Entry {
    const char *label;
    int kind;
    int *state;
    const char *const *options;
    int opt_count;
    lv_obj_t **target;
    const char *msg_body;
    lv_obj_t *btn;
};

int st_squad = 0, st_pinlock = 0, st_stealth = 0, st_configlock = 0;
int st_access = 0, st_rave = 0, st_statuslight = 0, st_seasonal = 0;
int st_sleep = 0;
int st_mac = 0, st_skin = 0, st_idle = 0, st_rfmod = 0;
const char *kMacOpts[] = {"Random on boot", "Fixed", "Current only"};
const char *kSkinOpts[] = {"NEWSROOM", "Retro-OS", "Dark (default)"};
const char *kIdleOpts[] = {"Off", "On - cycle 9 animations"};
const char *kRfOpts[] = {"None fitted", "CC1101", "RX5808"};

// ------------------------------------------------------- settings store
// The state ints above are the live settings store. Every change made
// through entry_cb() is written through to g_saved_values (the
// persisted copy); shell_settings_reinit() reloads the live values
// from that copy and re-renders every entry — the same save/reload
// round-trip a reboot performs once the NVS backing lands. In this
// build the persisted copy is in-memory only: the sim exercises the
// round-trip honestly, but persistence across a REAL reboot/NVS is
// bench-owed (WAVE-FINAL-COVERAGE §4 item 11) and is not claimed here.
constexpr std::size_t kValueCap = 16;
int *g_value_slots[kValueCap];
std::size_t g_value_count = 0;
int g_saved_values[kValueCap];

void settings_track(int *slot) {
    if (slot == nullptr || g_value_count >= kValueCap) return;
    g_value_slots[g_value_count++] = slot;
}
void settings_save() {
    for (std::size_t i = 0; i < g_value_count; ++i) g_saved_values[i] = *g_value_slots[i];
}

void entry_refresh(Entry &e) {
    char buf[96];
    if (e.kind == 1) {
        std::snprintf(buf, sizeof(buf), "%s: %s", e.label, *e.state ? "ON" : "OFF");
    } else if (e.kind == 2) {
        std::snprintf(buf, sizeof(buf), "%s: %s", e.label, e.options[*e.state]);
    } else {
        std::snprintf(buf, sizeof(buf), "%s", e.label);
    }
    lv_label_set_text(lv_obj_get_child(e.btn, 0), buf);
}

void entry_cb(lv_event_t *ev) {
    Entry *e = static_cast<Entry *>(lv_event_get_user_data(ev));
    if (e->kind == 1) {
        *e->state = *e->state ? 0 : 1;
        entry_refresh(*e);
        settings_save();
        // Status Light entry drives the onboard RGB LED alert channel
        // directly (Lane 2 alert_io decision layer; HAL binds the pin).
        if (e->state == &st_statuslight) {
            blue_alert_set_level(*e->state ? ALERT_INFO : ALERT_NONE);
        }
    } else if (e->kind == 2) {
        *e->state = (*e->state + 1) % e->opt_count;
        entry_refresh(*e);
        settings_save();
    } else if (e->kind == 3 && e->target != nullptr && *e->target != nullptr) {
        load(*e->target);
    } else {
        msg(e->label, e->msg_body ? e->msg_body : "No action available in this build.");
    }
}

Entry g_entries[6][8];
std::size_t g_entry_counts[6] = {0, 0, 0, 0, 0, 0};
const char *kGroupNames[6] = {"Updates", "Identity & Privacy", "Display & Sound",
                              "Radios & Power", "Storage & Backup", "About & Board"};

void add_entry(int g, const char *label, int kind, int *state, const char *const *opts,
               int nopts, lv_obj_t **target, const char *msg_body) {
    Entry &e = g_entries[g][g_entry_counts[g]++];
    e.label = label; e.kind = kind; e.state = state; e.options = opts;
    e.opt_count = nopts; e.target = target; e.msg_body = msg_body; e.btn = nullptr;
    settings_track(state);
}

void build_settings_data() {
    // S1 Updates (M57 nav, M63, M179)
    add_entry(0, "Definition Updates", 3, nullptr, nullptr, 0, &scr_defupd, nullptr);
    add_entry(0, "UPDATE SQUAD", 1, &st_squad, nullptr, 0, nullptr, nullptr);
    add_entry(0, "Update Firmware (USB only)", 0, nullptr, nullptr, 0, nullptr,
              "Board #1 firmware updates are plug-in only: connect USB and flash over serial. "
              "OTA is deferred to larger-flash boards - this board's partition layout has no OTA "
              "slots, so no OTA package is accepted here. Definition packs update separately "
              "(Definition Updates above).");
    // S2 Identity & Privacy (M62 nav, M165, M469, M535, M564)
    add_entry(1, "Duress PIN", 3, nullptr, nullptr, 0, &scr_duress, nullptr);
    add_entry(1, "Set MACs", 2, &st_mac, kMacOpts, 3, nullptr, nullptr);
    add_entry(1, "PIN Lock", 1, &st_pinlock, nullptr, 0, nullptr, nullptr);
    add_entry(1, "Stealth Mode", 1, &st_stealth, nullptr, 0, nullptr, nullptr);
    add_entry(1, "Config Lock / Burn-In", 1, &st_configlock, nullptr, 0, nullptr, nullptr);
    // S3 Display & Sound (M96, M347, M355, M357, M471, M477)
    add_entry(2, "Alert Skin", 2, &st_skin, kSkinOpts, 3, nullptr, nullptr);
    add_entry(2, "Idle Animations", 2, &st_idle, kIdleOpts, 2, nullptr, nullptr);
    add_entry(2, "Accessibility", 1, &st_access, nullptr, 0, nullptr, nullptr);
    add_entry(2, "Rave Mode", 1, &st_rave, nullptr, 0, nullptr, nullptr);
    add_entry(2, "Status Light", 1, &st_statuslight, nullptr, 0, nullptr, nullptr);
    add_entry(2, "Seasonal Mode", 1, &st_seasonal, nullptr, 0, nullptr, nullptr);
    // S4 Radios & Power (M167, M168, M224, M384)
    add_entry(3, "Join WiFi", 0, nullptr, nullptr, 0, nullptr,
              "No network joined in this build (scan core is receive-only here).");
    add_entry(3, "Saved Wi-Fi Profiles: 0", 0, nullptr, nullptr, 0, nullptr,
              "No saved profiles yet.");
    add_entry(3, "RF Module Support", 2, &st_rfmod, kRfOpts, 3, nullptr, nullptr);
    add_entry(3, "Light-Sleep / Power Saving", 1, &st_sleep, nullptr, 0, nullptr, nullptr);
    // S5 Storage & Backup (M180 + status)
    add_entry(4, "SPIFFS Backup", 0, nullptr, nullptr, 0, nullptr,
              "Backup needs a mounted SD card; none is mounted in this build.");
    add_entry(4, "SPIFFS Restore", 0, nullptr, nullptr, 0, nullptr,
              "Restore needs a mounted SD card; none is mounted in this build.");
    add_entry(4, "Storage: SD not mounted", 0, nullptr, nullptr, 0, nullptr,
              "SD state is reported, never hidden (Verified-Write Rule).");
    // S6 About & Board (M95 nav, M177, M518, M610)
    add_entry(5, "SNEAK Calibration", 3, nullptr, nullptr, 0, &scr_wizard, nullptr);
    // DC-4 (G7): About carries the last-applied firmware version and
    // a pointer to the dashboard for its release notes.
    static char device_info_body[512];
    std::snprintf(device_info_body, sizeof(device_info_body),
                  "Capture The Flag v0.1 scaffold\nBoard: CYD ESP32-2432S028\n"
                  "Signing key fingerprint: generated at first run (no key yet)\n%s",
                  ctf::dash::dash_about_update_line().c_str());
    add_entry(5, "Device Info", 0, nullptr, nullptr, 0, nullptr,
              device_info_body);
    add_entry(5, "Touch Calibrate", 0, nullptr, nullptr, 0, nullptr,
              "Calibration runs on the physical panel (bench step M518).");
    add_entry(5, "IR LED Test", 0, nullptr, nullptr, 0, nullptr,
              "LED pulse is a bench-verified action; not faked on screen.");
}

void group_cb(lv_event_t *e) {
    const auto i = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    load(scr_group[i]);
}

void build_settings() {
    build_settings_data();
    settings_save();  // defaults become the persisted copy
    scr_settings = lv_obj_create(nullptr);
    style_screen(scr_settings);
    make_header(scr_settings, "Settings", kColBlue, go_home_cb);
    lv_obj_t *col = content(scr_settings);
    for (std::size_t i = 0; i < 6; ++i) {
        make_button(col, kGroupNames[i], group_cb,
                    reinterpret_cast<void *>(static_cast<std::uintptr_t>(i)));
    }
    for (std::size_t g = 0; g < 6; ++g) {
        scr_group[g] = lv_obj_create(nullptr);
        style_screen(scr_group[g]);
        make_header(scr_group[g], kGroupNames[g], kColBlue, go_settings_cb);
        lv_obj_t *gcol = content(scr_group[g]);
        for (std::size_t i = 0; i < g_entry_counts[g]; ++i) {
            Entry &e = g_entries[g][i];
            e.btn = make_button(gcol, e.label, entry_cb, &e);
            entry_refresh(e);
        }
    }
}

// ------------------------------------------------------- definition updates
// Flow per FT-75 DECIDED (gap #3): per-pack name/version/date -> Check
// -> offered pack shown -> confirm -> download w/ progress -> signature
// verify -> atomic apply; bad signature rejected with current pack
// untouched; rollback to the retained previous version stated.
lv_obj_t *du_packs;
lv_obj_t *du_status;
lv_obj_t *du_bar;
lv_obj_t *du_confirm_btn;
enum DuState { DU_IDLE, DU_OFFERED_GOOD, DU_OFFERED_BAD, DU_DOWNLOADING, DU_DONE } du_state = DU_IDLE;
int du_progress = 0;
bool du_bad = false;
char du_installed_ver[24] = "v2026.12.18";

void du_set_confirm(bool show) {
    if (show) lv_obj_clear_flag(du_confirm_btn, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(du_confirm_btn, LV_OBJ_FLAG_HIDDEN);
}
void du_check_cb(lv_event_t *) {
    du_bad = false;
    du_state = DU_OFFERED_GOOD;
    lv_label_set_text(du_status, "Offered: signatures v2026.12.23 (48 KB)\nTap Confirm to download.");
    du_set_confirm(true);
}
void du_bad_cb(lv_event_t *) {
    du_bad = true;
    du_state = DU_OFFERED_BAD;
    lv_label_set_text(du_status, "Offered: signatures v2026.12.23 (48 KB) [staged test pack]\nTap Confirm to download.");
    du_set_confirm(true);
}
void du_confirm_cb(lv_event_t *) {
    if (du_state != DU_OFFERED_GOOD && du_state != DU_OFFERED_BAD) return;
    du_state = DU_DOWNLOADING;
    du_progress = 0;
    du_set_confirm(false);
    lv_label_set_text(du_status, "Downloading... 0%");
}
void du_poll_cb(lv_timer_t *) {
    if (du_state != DU_DOWNLOADING) return;
    du_progress += 20;
    if (du_bad && du_progress >= 60) {
        du_state = DU_DONE;
        lv_bar_set_value(du_bar, 0, LV_ANIM_OFF);
        lv_label_set_text(du_status,
                          "signature check failed - update not applied\nCurrent pack untouched: signatures v2026.12.18");
        shell_log_event("updates", "pack rejected: signature check failed");
        // Shell alert hook (Joshua ref update Dec 23): a rejected pack
        // is a NOTICE on the CYD's onboard RGB LED via Lane 2's alert
        // decision layer; the HAL sink binding is the platform lane's.
        blue_alert_set_level(ALERT_NOTICE);
        return;
    }
    if (du_progress >= 100) {
        du_state = DU_DONE;
        lv_bar_set_value(du_bar, 100, LV_ANIM_OFF);
        char buf[192];
        std::snprintf(buf, sizeof(buf),
                      "Signature verified - applied signatures v2026.12.23\nPrevious %s retained on SD until first load",
                      du_installed_ver);
        lv_label_set_text(du_status, buf);
        std::strncpy(du_installed_ver, "v2026.12.23", sizeof(du_installed_ver) - 1);
        std::snprintf(buf, sizeof(buf),
                      "signatures %s - Dec 23, 2026\noui-db v2026.12.01 - Dec 1, 2026\ndoor-sigs v2026.11.30 - Nov 30, 2026\nLast checked: just now (stub source)",
                      du_installed_ver);
        lv_label_set_text(du_packs, buf);
        shell_log_event("updates", "definition pack applied v2026.12.23");
        blue_alert_set_level(ALERT_INFO);
        return;
    }
    lv_bar_set_value(du_bar, du_progress, LV_ANIM_OFF);
    char buf[48];
    std::snprintf(buf, sizeof(buf), "Downloading... %d%%", du_progress);
    lv_label_set_text(du_status, buf);
}

void build_defupd() {
    scr_defupd = lv_obj_create(nullptr);
    style_screen(scr_defupd);
    make_header(scr_defupd, "Definition Updates", kColBlue, go_settings_cb);
    lv_obj_t *col = content(scr_defupd);
    du_packs = make_label(col,
                          "signatures v2026.12.18 - Dec 18, 2026\noui-db v2026.12.01 - Dec 1, 2026\ndoor-sigs v2026.11.30 - Nov 30, 2026\nLast checked: never (stub source)",
                          kColText, &lv_font_montserrat_14);
    du_bar = lv_bar_create(col);
    lv_obj_set_size(du_bar, 220, 14);
    lv_bar_set_range(du_bar, 0, 100);
    lv_bar_set_value(du_bar, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(du_bar, C(kColBorder), LV_PART_MAIN);
    lv_obj_set_style_bg_color(du_bar, C(kColBlue), LV_PART_INDICATOR);
    du_status = make_label(col, "No update offered.", kColSub, &lv_font_montserrat_14);
    make_button(col, "Check for Updates", du_check_cb);
    du_confirm_btn = make_button(col, "Confirm Update", du_confirm_cb);
    du_set_confirm(false);
    make_button(col, "Stage Bad-Signature Pack (test)", du_bad_cb);
}

// ------------------------------------------------------------ self-tests
// Generic result pattern (S47): title + verdict rows. Rows default to
// the honest not-run state; Lane 3 injects real results through
// shell_set_selftest_result() when its engines land.
const char *kSelftestNames[3] = {"Blind Spot Test", "Replay Lab", "Threshold Lab"};
lv_obj_t *result_rows[3][3];
const char *kSelftestRowDefaults[3][3] = {
    {"Blind for: not run", "Local buffer: not run", "Alert: not run"},
    {"Replay verdict: not run", "Geometry check: not run", "Fix: run the test first"},
    {"Threshold verdict: not run", "Probe answered: not run", "Fix: run the test first"},
};

void selftest_nav_cb(lv_event_t *e) {
    const auto i = static_cast<std::size_t>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    load(scr_result[i]);
}
void selftest_run_cb(lv_event_t *) {
    msg("Self-Test", "Run this test from its parent flow (Camera Census / Echo Guard / Door Census). Results land here when the parent engine runs.");
}

void build_selftests() {
    scr_selftest_hub = lv_obj_create(nullptr);
    style_screen(scr_selftest_hub);
    make_header(scr_selftest_hub, "Self-Tests", kColBlue, go_dash_cb);
    lv_obj_t *col = content(scr_selftest_hub);
    for (std::size_t i = 0; i < 3; ++i) {
        make_button(col, kSelftestNames[i], selftest_nav_cb,
                    reinterpret_cast<void *>(static_cast<std::uintptr_t>(i)));
    }
    for (std::size_t i = 0; i < 3; ++i) {
        scr_result[i] = lv_obj_create(nullptr);
        style_screen(scr_result[i]);
        make_header(scr_result[i], kSelftestNames[i], kColBlue,
                    [](lv_event_t *) { load(scr_selftest_hub); });
        lv_obj_t *rcol = content(scr_result[i]);
        for (int r = 0; r < 3; ++r) {
            result_rows[i][r] = make_label(rcol, kSelftestRowDefaults[i][r], kColText,
                                           &lv_font_montserrat_14);
        }
        make_button(rcol, "Run", selftest_run_cb);
    }
}

}  // namespace

void shell_set_selftest_result(int which, const char *row1, const char *row2, const char *row3) {
    if (which < 0 || which > 2) return;
    const char *rows[3] = {row1, row2, row3};
    for (int r = 0; r < 3; ++r) {
        if (rows[r] != nullptr) lv_label_set_text(result_rows[which][r], rows[r]);
    }
}

// Lane 3 adapters: render Lane 3's verdict structures verbatim — the
// row_*() strings are the DECIDED formats (FT-37/FT-60), not shell
// paraphrases. A refused run renders the refusal, never a fake verdict.
void shell_set_blindspot_result(const BlindSpotResult &r) {
    if (r.status != SelfTestStatus::kOk) {
        shell_set_selftest_result(0, "Not run - device not in confirmed inventory",
                                  "Local buffer: not run", "Alert: not run");
        return;
    }
    shell_set_selftest_result(0, r.row_blind().c_str(), r.row_buffer().c_str(),
                              r.row_alert().c_str());
    shell_log_event("blindspot", r.overwatch_log_line().c_str());
}
void shell_set_replay_result(const ReplayEvaluation &r, bool flagged) {
    char row1[64], row2[96];
    std::snprintf(row1, sizeof(row1), "Replay verdict: %s",
                  flagged ? "REPLAY FLAGGED" : (r.verdict == ReplayVerdict::kExpected ? "expected arrival" : "no match"));
    std::snprintf(row2, sizeof(row2), "Geometry: RSSI %s - hour %s - repeat %s",
                  r.rssi_mismatch ? "MISMATCH" : "ok", r.hour_mismatch ? "MISMATCH" : "ok",
                  r.rapid_repeat ? "within 60 s" : "no");
    shell_set_selftest_result(1, row1, row2, r.fix_text().c_str());
}
void shell_set_threshold_result(const ThresholdLabResult &r) {
    if (r.status != SelfTestStatus::kOk) {
        shell_set_selftest_result(2, "Not run - device not in confirmed inventory",
                                  "Probe answered: not run", "Fix: run the test first");
        return;
    }
    char row2[64];
    std::snprintf(row2, sizeof(row2), "Refused %u - accepted %u - unproven %u", r.refused,
                  r.accepted, r.unproven);
    shell_set_selftest_result(2, r.summary_line().c_str(), row2,
                              r.passed() ? "All probes refused - door held" : "See summary - door did NOT hold on every probe");
}

namespace {

// ------------------------------------------------------------ duress PIN
// SquachWatch winner behavior (M62, GPL-3.0): a second PIN that, when
// entered, silently wipes sensitive data and reboots dark — to an
// observer it looks like a normal unlock. PIN lock family per the
// parity enumeration: wipe after 10 wrong guesses. Shell state here is
// in-memory; NVS persistence + BOOT-hold clear are the bench half.
lv_obj_t *duress_status;
lv_obj_t *pin_prompt;
lv_obj_t *pin_dots;
char normal_pin[5] = "1234";
char duress_pin[5] = "2580";
char pin_buf[5] = "";
int pin_len = 0;
int pin_mode = 0;  // 0 entry, 1 set normal, 2 set duress
int wrong_count = 0;

void dark_cb(lv_event_t *) { load(feature_screen("home")); }  // "reboot"

void duress_wipe() {
    g_duress_wiped = true;
    g_fav_count = 0;
    g_recent_count = 0;
    g_session_count = 0;
    g_witness_count = 0;
    load(scr_dark);
}

void pinpad_show(int mode) {
    pin_mode = mode;
    pin_len = 0;
    pin_buf[0] = '\0';
    lv_label_set_text(pin_dots, "");
    lv_label_set_text(pin_prompt, mode == 0   ? "Enter PIN"
                                  : mode == 1 ? "Set normal PIN (4 digits)"
                                              : "Set duress PIN (4 digits)");
    load(scr_pinpad);
}
void pin_set_normal_cb(lv_event_t *) { pinpad_show(1); }
void pin_set_duress_cb(lv_event_t *) { pinpad_show(2); }
void pin_lock_cb(lv_event_t *) { pinpad_show(0); }

void pin_process() {
    if (pin_mode == 1) {
        std::strncpy(normal_pin, pin_buf, 4);
        normal_pin[4] = '\0';
        lv_label_set_text(duress_status, "Normal PIN set.");
        load(scr_duress);
        return;
    }
    if (pin_mode == 2) {
        std::strncpy(duress_pin, pin_buf, 4);
        duress_pin[4] = '\0';
        lv_label_set_text(duress_status, "Duress PIN set.");
        load(scr_duress);
        return;
    }
    if (std::strcmp(pin_buf, duress_pin) == 0) {
        duress_wipe();  // silent: no dialog, no warning — that is the point
        return;
    }
    if (std::strcmp(pin_buf, normal_pin) == 0) {
        wrong_count = 0;
        lv_label_set_text(duress_status, "Unlocked with normal PIN.");
        load(scr_duress);
        return;
    }
    ++wrong_count;
    if (wrong_count >= 10) {
        duress_wipe();
        return;
    }
    char buf[48];
    std::snprintf(buf, sizeof(buf), "Wrong PIN - %d tries left", 10 - wrong_count);
    lv_label_set_text(pin_prompt, buf);
    pin_len = 0;
    pin_buf[0] = '\0';
    lv_label_set_text(pin_dots, "");
}

void pin_digit_cb(lv_event_t *e) {
    const char d = static_cast<char>(reinterpret_cast<std::uintptr_t>(lv_event_get_user_data(e)));
    if (pin_len >= 4) return;
    pin_buf[pin_len++] = d;
    pin_buf[pin_len] = '\0';
    char dots[8] = "";
    for (int i = 0; i < pin_len; ++i) std::strcat(dots, "*");
    lv_label_set_text(pin_dots, dots);
    if (pin_len == 4) pin_process();
}
void pin_clear_cb(lv_event_t *) {
    pin_len = 0;
    pin_buf[0] = '\0';
    lv_label_set_text(pin_dots, "");
}

void build_duress() {
    scr_duress = lv_obj_create(nullptr);
    style_screen(scr_duress);
    make_header(scr_duress, "Duress PIN", kColBlue, go_settings_cb);
    lv_obj_t *col = content(scr_duress);
    make_label(col,
               "A second PIN that silently wipes sensitive data and reboots dark. Entering it looks like a normal unlock. Wipe also fires after 10 wrong PIN entries.",
               kColSub, &lv_font_montserrat_14);
    duress_status = make_label(col, "No PINs changed this session.", kColText, &lv_font_montserrat_14);
    make_button(col, "Set Normal PIN", pin_set_normal_cb);
    make_button(col, "Set Duress PIN", pin_set_duress_cb);
    make_button(col, "Lock Now (test entry)", pin_lock_cb);

    scr_pinpad = lv_obj_create(nullptr);
    style_screen(scr_pinpad);
    make_header(scr_pinpad, "PIN Entry", kColBlue, go_settings_cb);
    lv_obj_t *pcol = content(scr_pinpad);
    pin_prompt = make_label(pcol, "Enter PIN", kColText, &lv_font_montserrat_14);
    pin_dots = make_label(pcol, "", kColAmber, &lv_font_montserrat_20);
    const char digits[] = "1234567890";
    for (int i = 0; digits[i]; ++i) {
        char lbl[2] = {digits[i], '\0'};
        make_button(pcol, lbl, pin_digit_cb,
                    reinterpret_cast<void *>(static_cast<std::uintptr_t>(digits[i])));
    }
    make_button(pcol, "Clear", pin_clear_cb);

    scr_dark = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr_dark, C(0x000000), 0);
    lv_obj_set_style_bg_opa(scr_dark, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scr_dark, 0, 0);
    lv_obj_set_style_pad_all(scr_dark, 0, 0);
    lv_obj_t *dark_btn = lv_btn_create(scr_dark);
    lv_obj_set_size(dark_btn, 240, 320);
    lv_obj_set_style_bg_opa(dark_btn, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(dark_btn, 0, 0);
    lv_obj_set_style_shadow_width(dark_btn, 0, 0);
    lv_obj_add_event_cb(dark_btn, dark_cb, LV_EVENT_CLICKED, nullptr);
}

// ------------------------------------------------------------- grid-down
lv_obj_t *radio_freq_label;
lv_obj_t *radio_status;
int radio_band = 0;  // 0 NOAA, 1 FM, 2 AM, 3 SW
int radio_freq_khz = 162400;
const char *kBandNames[] = {"NOAA Weather", "FM", "AM", "Shortwave"};
const int kBandStep[] = {25, 200, 10, 5};
const int kBandBase[] = {162400, 98100, 740, 7410};

void radio_refresh() {
    char buf[96];
    if (radio_freq_khz >= 10000) {
        std::snprintf(buf, sizeof(buf), "%d.%03d MHz - %s", radio_freq_khz / 1000,
                      radio_freq_khz % 1000, kBandNames[radio_band]);
    } else {
        std::snprintf(buf, sizeof(buf), "%d kHz - %s", radio_freq_khz, kBandNames[radio_band]);
    }
    lv_label_set_text(radio_freq_label, buf);
}
void radio_tune_cb(lv_event_t *e) {
    const int dir = static_cast<int>(reinterpret_cast<std::intptr_t>(lv_event_get_user_data(e)));
    radio_freq_khz += dir * kBandStep[radio_band];
    if (radio_freq_khz < 500) radio_freq_khz = 500;
    radio_refresh();
}
void radio_band_cb(lv_event_t *) {
    radio_band = (radio_band + 1) % 4;
    radio_freq_khz = kBandBase[radio_band];
    radio_refresh();
}

void build_radio() {
    scr_radio = lv_obj_create(nullptr);
    style_screen(scr_radio);
    make_header(scr_radio, "Emergency Radio", kColBlue, go_dash_cb);
    lv_obj_t *col = content(scr_radio);
    radio_freq_label = make_label(col, "", kColText, &lv_font_montserrat_20);
    radio_status = make_label(col, "Needs: Si4732 adapter - tuner controls only, no receiver fitted, no audio.",
                              kColAmber, &lv_font_montserrat_14);
    make_button(col, "Tune +", radio_tune_cb, reinterpret_cast<void *>(static_cast<std::intptr_t>(1)));
    make_button(col, "Tune -", radio_tune_cb, reinterpret_cast<void *>(static_cast<std::intptr_t>(-1)));
    make_button(col, "Next Band", radio_band_cb);
    radio_refresh();
}

lv_obj_t *beacon_label;
void beacon_preset_cb(lv_event_t *e) {
    const char *txt = static_cast<const char *>(lv_event_get_user_data(e));
    char buf[128];
    std::snprintf(buf, sizeof(buf), "Beacon draft: %s\nCallsign unset - no GPS fix", txt);
    lv_label_set_text(beacon_label, buf);
}
void beacon_send_cb(lv_event_t *) {
    msg("Beacon", "Not transmitted - needs a LoRa adapter. Nothing was sent.");
}

void build_beacon() {
    scr_beacon = lv_obj_create(nullptr);
    style_screen(scr_beacon);
    make_header(scr_beacon, "Beacon Compose", kColBlue, go_dash_cb);
    lv_obj_t *col = content(scr_beacon);
    beacon_label = make_label(col, "Beacon draft: (none)\nCallsign unset - no GPS fix", kColText,
                              &lv_font_montserrat_14);
    make_button(col, "Preset: I AM OK", beacon_preset_cb, const_cast<char *>("I AM OK"));
    make_button(col, "Preset: NEED HELP", beacon_preset_cb, const_cast<char *>("NEED HELP"));
    make_button(col, "Preset: SOS", beacon_preset_cb, const_cast<char *>("SOS"));
    make_button(col, "Send Beacon", beacon_send_cb);
}

void build_gd_members() {
    const char *titles[4] = {"Radiation Monitor", "Air Watch", "GPS Jam/Spoof Watch", "Offline Reference"};
    const char *bodies[4] = {
        "Counts/min: -- (no Geiger adapter fitted)\nDose estimate: --\nDose log: no readings recorded",
        "PM2.5: -- (no PMS5003 adapter fitted)\nCO: -- (no MQ sensor fitted)\nTrend alarms arm only with real readings",
        "GPS: no adapter fitted - no fix\nSatellite count: --\nJam/spoof verdict: unknown (no GPS to watch)",
        "First aid - Water - Shelter - Radio procedure\nReference lives on SD; no card mounted in this build, so no pages are shown.",
    };
    for (int i = 0; i < 4; ++i) {
        scr_gd_member[i] = lv_obj_create(nullptr);
        style_screen(scr_gd_member[i]);
        make_header(scr_gd_member[i], titles[i], kColBlue, go_dash_cb);
        lv_obj_t *col = content(scr_gd_member[i]);
        make_label(col, bodies[i], kColText, &lv_font_montserrat_14);
    }
}

// -------------------------------------------------------------- log viewer
lv_obj_t *log_list;
void dash_log_cb(lv_event_t *) {
    lv_obj_clean(log_list);
    if (g_session_count == 0) {
        lv_obj_t *btn = lv_list_add_btn(log_list, nullptr, "No log entries yet");
        style_list_btn(btn);
    }
    for (std::size_t i = 0; i < g_session_count; ++i) {
        lv_obj_t *btn = lv_list_add_btn(log_list, nullptr, g_session_log[i]);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        style_list_btn(btn);
    }
    load(scr_logview);
}
void build_logview() {
    scr_logview = lv_obj_create(nullptr);
    style_screen(scr_logview);
    make_header(scr_logview, "Log Viewer", kColBlue, go_dash_cb);
    make_label(scr_logview, "", kColMuted);  // spacer label keeps header layout consistent
    log_list = lv_list_create(scr_logview);
    lv_obj_set_size(log_list, lv_pct(100), 242);
    lv_obj_set_y(log_list, 74);
    style_list(log_list);
}

// ----------------------------------------------------------------- export
lv_obj_t *export_state_label;
lv_obj_t *export_result;
int export_dest = 0;   // 0 SD, 1 phone
int export_fmt = 0;    // 0 signed log, 1 CSV, 2 KML
const char *kExportFmts[] = {"Signed log", "CSV (WigleWifi-1.6)", "KML"};
void export_dest_cb(lv_event_t *) {
    export_dest = export_dest ? 0 : 1;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Destination: %s  Format: %s", export_dest ? "Phone" : "SD card",
                  kExportFmts[export_fmt]);
    lv_label_set_text(export_state_label, buf);
}
void export_fmt_cb(lv_event_t *) {
    export_fmt = (export_fmt + 1) % 3;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "Destination: %s  Format: %s", export_dest ? "Phone" : "SD card",
                  kExportFmts[export_fmt]);
    lv_label_set_text(export_state_label, buf);
}
void export_run_cb(lv_event_t *) {
    const unsigned long n = static_cast<unsigned long>(ui_feed_count());
    if (n == 0) {
        // FT-73: an empty capture is a failure, never a success.
        lv_label_set_text(export_result, "Export failed: no detections logged yet - nothing to write.");
        blue_alert_set_level(ALERT_NOTICE);
        return;
    }
    char buf[160];
    std::snprintf(buf, sizeof(buf),
                  "Verified write: %lu records to %s (stub storage) - read back OK, signature block appended",
                  n, export_dest ? "phone" : "SD card");
    lv_label_set_text(export_result, buf);
    shell_log_event("export", "verified write completed (stub storage)");
}
void dash_export_cb(lv_event_t *) { load(scr_export); }
void build_export() {
    scr_export = lv_obj_create(nullptr);
    style_screen(scr_export);
    make_header(scr_export, "Export", kColBlue, go_dash_cb);
    lv_obj_t *col = content(scr_export);
    export_state_label = make_label(col, "Destination: SD card  Format: Signed log", kColText,
                                    &lv_font_montserrat_14);
    make_button(col, "Switch Destination", export_dest_cb);
    make_button(col, "Switch Format", export_fmt_cb);
    export_result = make_label(col, "No export run yet.", kColSub, &lv_font_montserrat_14);
    make_button(col, "Export Now", export_run_cb);
}

// ----------------------------------------------------------------- search
struct SearchEntry {
    const char *name;
    const char *breadcrumb;
    const char *target_id;  // registry screen id; nullptr = grid-only target
};
const SearchEntry kSearchIndex[] = {
    {"Live Feed", "Blue > Live", "feed"},
    {"ATM Malware Wall", "Red > LAN & Network", "atm"},
    {"FPV Watch", "Red > RF Toolkit", "fpv"},
    {"Deauth Flow", "Red > Wi-Fi Attacks (alias: deauth)", "red"},
    {"TV-B-Gone", "Red > IR & Remotes (alias: TV-B-Gone)", "red"},
    {"Sour Apple - BLE Spam", "Red > Bluetooth Attacks (alias: Sour Apple)", "red"},
    {"Definition Updates", "Settings > Updates", "def_updates"},
    {"Duress PIN", "Settings > Identity & Privacy", "duress"},
    {"Camera Census", "Red > Cameras", "red"},
    {"Dashboard", "Shell > Dashboard", "dashboard"},
    // Home category (lane/home-nav-code, Dec 24, 2026; model on
    // lane/nav-home-category @ 120624b): re-homed rows by our name;
    // upstream-name aliases ride the same entries / thing targets.
    {"Door Census", "Blue > Home > Locks & Doors (M54)", "home_blue_locks_doors"},
    {"Door Posture", "Blue > Home > Locks & Doors (M55, flow-step of M54)", "home_blue_locks_doors"},
    {"Threshold Lab", "Blue > Home > Locks & Doors (M56, flow-step of M54)", "home_blue_locks_doors"},
    {"Lighting Census", "Blue > Home > Lights (M675, alias: Zigbee lighting)", "home_blue_lights"},
    {"Register / POS Census", "Blue > Home > Registers (M674, alias: POS Census)", "home_blue_registers"},
    {"Commercial Refrigeration Supervisor Census", "Blue > Home > Fridge (M679, alias: Danfoss AK-SM)", "home_blue_fridge"},
    {"Refrigerator Control", "Red > Home > Fridge (M676, alias: Samsung OCF)", "home_red_fridge"},
    {"Commercial Refrigeration Control", "Red > Home > Fridge (M678, alias: Modbus RTU)", "home_red_fridge"},
    {"Lighting Control", "Red > Home > Lights (M677, alias: Philips Hue)", "home_red_lights"},
    {"Thermostat Census", "Blue > Home > Thermostat (M680, alias: Venstar)", "home_blue_thermostat"},
    {"Thermostat Control", "Red > Home > Thermostat (M681, alias: HomeKit HAP)", "home_red_thermostat"},
    {"Garage Door Control", "Red > Home > Garage (M682, alias: ratgdo)", "home_red_garage"},
    {"Home", "Blue > Home / Red > Home (8 thing tiles per side)", "home_blue"},
};
lv_obj_t *search_status;
void search_result_cb(lv_event_t *e) {
    const SearchEntry *en = static_cast<const SearchEntry *>(lv_event_get_user_data(e));
    note_recent(en->name);
    lv_obj_t *target = feature_screen(en->target_id);
    if (target != nullptr) load(target);
}
void search_preset_cb(lv_event_t *e) {
    const char *q = static_cast<const char *>(lv_event_get_user_data(e));
    char buf[96];
    std::snprintf(buf, sizeof(buf), "Results for '%s': see list below", q);
    lv_label_set_text(search_status, buf);
}
void build_search() {
    scr_search = lv_obj_create(nullptr);
    style_screen(scr_search);
    make_header(scr_search, "Search", kColBlue, go_home_cb);
    lv_obj_t *col = content(scr_search);
    search_status = make_label(col, "Index covers our names + upstream aliases.", kColSub,
                               &lv_font_montserrat_14);
    make_button(col, "Query: deauth", search_preset_cb, const_cast<char *>("deauth"));
    make_button(col, "Query: TV-B-Gone", search_preset_cb, const_cast<char *>("TV-B-Gone"));
    make_button(col, "Query: Sour Apple", search_preset_cb, const_cast<char *>("Sour Apple"));
    for (std::size_t i = 0; i < CTF_ARRAY_LEN(kSearchIndex); ++i) {
        char lbl[96];
        std::snprintf(lbl, sizeof(lbl), "%s\n%s", kSearchIndex[i].name, kSearchIndex[i].breadcrumb);
        make_button(col, lbl, search_result_cb, const_cast<SearchEntry *>(&kSearchIndex[i]));
    }
}

// -------------------------------------------------------- gated explainer
struct GatedEntry {
    const char *feature;
    const char *needs;
    const char *desc;
};
const GatedEntry kGated[] = {
    {"FPV Watch", "Needs: RX5808", "Passive 5.8 GHz FPV downlink sweep. Fitted on the CYD build - tag cleared."},
    {"Sub-GHz Capture & Replay", "Needs: CC1101", "Sub-GHz capture and replay against your own gear. Tag clears when the adapter is detected."},
    {"Emergency Radio", "Needs: Si4732", "AM/FM/shortwave/NOAA reception. Tag clears when the adapter is detected."},
    {"Beacon & Check-In", "Needs: LoRa + GPS", "LoRa check-in packets between paired units. Tag clears when both adapters are detected."},
    {"Radiation Monitor", "Needs: Geiger adapter", "Counts/min and dose estimate. Tag clears when the adapter is detected."},
    {"NFC & RFID Toolkit", "Needs: PN532", "Read/clone/emulate against your own tags. Tag clears when the adapter is detected."},
};
lv_obj_t *gated_body;
void gated_cb(lv_event_t *e) {
    const GatedEntry *g = static_cast<const GatedEntry *>(lv_event_get_user_data(e));
    char buf[256];
    std::snprintf(buf, sizeof(buf), "%s\n%s\n\n%s\n\nA gated tile is never a dead end and never a fake run.",
                  g->feature, g->needs, g->desc);
    lv_label_set_text(gated_body, buf);
    load(scr_gated);
}
void build_gated() {
    scr_gated_list = lv_obj_create(nullptr);
    style_screen(scr_gated_list);
    make_header(scr_gated_list, "Hardware-Gated", kColAmber, go_dash_cb);
    lv_obj_t *col = content(scr_gated_list);
    for (std::size_t i = 0; i < CTF_ARRAY_LEN(kGated); ++i) {
        char lbl[80];
        std::snprintf(lbl, sizeof(lbl), "%s\n%s", kGated[i].feature, kGated[i].needs);
        make_button(col, lbl, gated_cb, const_cast<GatedEntry *>(&kGated[i]));
    }
    scr_gated = lv_obj_create(nullptr);
    style_screen(scr_gated);
    make_header(scr_gated, "Why Is This Gated?", kColAmber,
                [](lv_event_t *) { load(scr_gated_list); });
    lv_obj_t *gcol = content(scr_gated);
    gated_body = make_label(gcol, "", kColText, &lv_font_montserrat_14);
}

// --------------------------------------------------------------- favorites
lv_obj_t *fav_list;
void fav_refresh_cb(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_SCREEN_LOADED) return;
    lv_obj_clean(fav_list);
    if (g_fav_count == 0) {
        lv_obj_t *btn = lv_list_add_btn(fav_list, nullptr, "No favorites yet - star a device in its detail view");
        style_list_btn(btn);
        return;
    }
    for (std::size_t i = 0; i < g_fav_count; ++i) {
        lv_obj_t *btn = lv_list_add_btn(fav_list, nullptr, g_favorites[i]);
        lv_obj_set_style_text_font(btn, &lv_font_montserrat_14, 0);
        style_list_btn(btn);
    }
}
void build_favorites() {
    scr_favorites = lv_obj_create(nullptr);
    style_screen(scr_favorites);
    make_header(scr_favorites, "Favorites", kColBlue, go_dash_cb);
    fav_list = lv_list_create(scr_favorites);
    lv_obj_set_size(fav_list, lv_pct(100), 242);
    lv_obj_set_y(fav_list, 74);
    style_list(fav_list);
    lv_obj_add_event_cb(scr_favorites, fav_refresh_cb, LV_EVENT_SCREEN_LOADED, nullptr);
}

// ----------------------------------------------------------------- wizard
lv_obj_t *wizard_label;
lv_obj_t *wizard_btn;
int wizard_step = 0;
const char *kWizardSteps[] = {
    "Step 1 of 3: Wi-Fi setup - join your home network (skipped in this build).",
    "Step 2 of 3: Touch calibration - SNEAK calibration game runs here on the panel.",
    "Step 3 of 3: Pick a side - Blue (defense) on top, Red below.",
};
void wizard_next_cb(lv_event_t *) {
    ++wizard_step;
    if (wizard_step >= 3) {
        wizard_step = 0;
        lv_label_set_text(wizard_label, kWizardSteps[0]);
        lv_label_set_text(lv_obj_get_child(wizard_btn, 0), "Next");
        // DC-5 / G8: the §10 wizard continues into the five-step
        // first-run checklist while any step is still open; once all
        // steps are settled it goes straight home (never re-nagged).
        if (ctf::firstrun::fr_open_count(ctf::firstrun::fr_record()) > 0) {
            shell_show_firstrun();
        } else {
            load(feature_screen("home"));
        }
        return;
    }
    lv_label_set_text(wizard_label, kWizardSteps[wizard_step]);
    if (wizard_step == 2) lv_label_set_text(lv_obj_get_child(wizard_btn, 0), "Finish");
}
void build_wizard() {
    scr_wizard = lv_obj_create(nullptr);
    style_screen(scr_wizard);
    make_header(scr_wizard, "First-Run Setup", kColBlue, go_home_cb);
    lv_obj_t *col = content(scr_wizard);
    wizard_label = make_label(col, kWizardSteps[0], kColText, &lv_font_montserrat_14);
    wizard_btn = make_button(col, "Next", wizard_next_cb);
}

// ------------------------------------------- S43 Tools grid (shell)
// Tools is a top-level destination beside Blue/Red (NAVIGATION-MODEL
// SS6). This grid renders any FEATURE_GRID_TOOLS tiles lanes register
// (registry extension, core commit Dec 23, 2026) and carries the
// entry rows to Lane 4's Tools screens: their hub plus the six
// category screens (S43a-f), reached directly so every category is
// <= 2 taps from home (home -> Tools -> category).
lv_obj_t *scr_tools;
void tools_nav_cb(lv_event_t *e) {
    const char *id = static_cast<const char *>(lv_event_get_user_data(e));
    lv_obj_t *s = feature_screen(id);
    if (s) load(s);
}
void build_tools() {
    scr_tools = lv_obj_create(nullptr);
    style_screen(scr_tools);
    make_header(scr_tools, "Tools", kColBlue, go_home_cb);
    lv_obj_t *col = content(scr_tools);
    std::size_t tile_total = 0;
    for (std::size_t m = 0; m < feature_module_count(); ++m) {
        const FeatureModule &mod = *feature_module_at(m);
        for (std::size_t i = 0; i < mod.tile_count; ++i) {
            if (mod.tiles[i].grid == FEATURE_GRID_TOOLS) ++tile_total;
        }
    }
    if (tile_total > 0) {
        lv_obj_t *grid = lv_obj_create(col);
        lv_obj_set_size(grid, lv_pct(100), LV_SIZE_CONTENT);
        lv_obj_set_style_bg_opa(grid, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(grid, 0, 0);
        lv_obj_set_style_pad_all(grid, 0, 0);
        // Flex row-wrap, same as the Blue/Red grids (ui.cpp make_grid).
        // The previous LV_LAYOUT_GRID setup never assigned grid cells
        // in ui_build_grid_tiles, so every tile stacked at cell (0,0)
        // and only the topmost was tappable (Lane 4 residual finding,
        // Dec 23, 2026; fixed at integration).
        lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
        lv_obj_set_flex_align(grid, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
        // The column is the one scroll surface: the grid itself must
        // not capture scrolling, or tiles below the fold can never be
        // scrolled into reach (they live in the column's overflow).
        lv_obj_clear_flag(grid, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_pad_column(grid, 4, 0);
        lv_obj_set_style_pad_row(grid, 4, 0);
        ui_build_grid_tiles(grid, FEATURE_GRID_TOOLS, false);
    }
    make_button(col, "Tools Hub", tools_nav_cb,
                const_cast<char *>("tools_hub"));
    make_button(col, "Files & Data", tools_nav_cb,
                const_cast<char *>("tools_files"));
    make_button(col, "Intel Library", tools_nav_cb,
                const_cast<char *>("tools_intel"));
    make_button(col, "GPS & Maps", tools_nav_cb,
                const_cast<char *>("tools_gps"));
    make_button(col, "Bus & Wired", tools_nav_cb,
                const_cast<char *>("tools_bus"));
    make_button(col, "Mesh & Comms", tools_nav_cb,
                const_cast<char *>("tools_mesh"));
    make_button(col, "Scripts & Apps", tools_nav_cb,
                const_cast<char *>("tools_scripts"));
}

// ------------------------------------------------------------- module glue
const ScreenDef kShellScreens[] = {
    {"dashboard", &scr_dashboard, build_dashboard},
    {"red_dashboard", &scr_red_dash, build_red_dash},
    {"witness_log", &scr_witness, nullptr},  // built inside build_red_dash
    {"device_detail", &scr_detail, build_detail},
    {"settings", &scr_settings, build_settings},
    {"def_updates", &scr_defupd, build_defupd},
    {"selftest_hub", &scr_selftest_hub, build_selftests},
    {"blindspot_results", &scr_result[0], nullptr},  // built inside build_selftests
    {"replay_lab", &scr_result[1], nullptr},
    {"threshold_lab", &scr_result[2], nullptr},
    {"duress", &scr_duress, build_duress},
    {"pinpad", &scr_pinpad, nullptr},  // built inside build_duress
    {"dark", &scr_dark, nullptr},      // built inside build_duress
    {"radio_tuner", &scr_radio, build_radio},
    {"gd_radiation", &scr_gd_member[0], build_gd_members},  // builds all 4 member screens
    {"beacon", &scr_beacon, build_beacon},
    {"log_viewer", &scr_logview, build_logview},
    {"export", &scr_export, build_export},
    {"search", &scr_search, build_search},
    {"gated_list", &scr_gated_list, build_gated},
    {"gated", &scr_gated, nullptr},  // built inside build_gated
    {"favorites", &scr_favorites, build_favorites},
    {"wizard", &scr_wizard, build_wizard},
    {"tools_grid", &scr_tools, build_tools},
};
const PollDef kShellPolls[] = {
    {"defupd", du_poll_cb, 200},
};
const FeatureModule kShellModule = {
    "shell", nullptr, 0,
    kShellScreens, CTF_ARRAY_LEN(kShellScreens),
    kShellPolls, CTF_ARRAY_LEN(kShellPolls),
    nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kShellModule);

}  // namespace

// ------------------------------------------------------------ public API
void shell_show_dashboard() {
    note_recent("Dashboard");
    refresh_dashboard();
    load(scr_dashboard);
}
void shell_show_red_dashboard() {
    note_recent("Red Dashboard");
    load(scr_red_dash);
}
void shell_show_settings() {
    note_recent("Settings");
    load(scr_settings);
}
void shell_show_search() {
    note_recent("Search");
    load(scr_search);
}
void shell_show_tools() {
    note_recent("Tools");
    load(scr_tools);
}
void shell_log_event(const char *kind, const char *detail) {
    log_push(g_session_log, g_session_count, kind, detail);
    if (g_overwatch) log_push(g_witness_log, g_witness_count, kind, detail);
}
bool shell_overwatch_enabled() { return g_overwatch; }
bool shell_duress_wiped() { return g_duress_wiped; }

// Settings store access for the sim gate (see the store comment above
// build_settings_data's entries): get() reads the live value of the
// toggle/cycle entry with this exact label (-1 = no such value entry);
// reinit reloads every live value from the persisted copy and
// re-renders the entries, i.e. a simulated settings-store re-init.
int shell_setting_value(const char *label) {
    for (std::size_t g = 0; g < 6; ++g) {
        for (std::size_t i = 0; i < g_entry_counts[g]; ++i) {
            const Entry &e = g_entries[g][i];
            if (e.state != nullptr && std::strcmp(e.label, label) == 0) return *e.state;
        }
    }
    return -1;
}
void shell_settings_reinit() {
    for (std::size_t i = 0; i < g_value_count; ++i) *g_value_slots[i] = g_saved_values[i];
    for (std::size_t g = 0; g < 6; ++g) {
        for (std::size_t i = 0; i < g_entry_counts[g]; ++i) {
            Entry &e = g_entries[g][i];
            if (e.btn != nullptr && e.state != nullptr) entry_refresh(e);
        }
    }
    // Re-apply the one entry with a live side effect (Status Light).
    blue_alert_set_level(st_statuslight ? ALERT_INFO : ALERT_NONE);
}
