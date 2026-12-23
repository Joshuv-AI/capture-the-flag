// Lane 4 module adapter: Tools + platform features.
//
// Registers the Tools screens with the feature registry
// (docs/FEATURE-MODULE-INTERFACE.md). The screens are the surfacing
// points for the Lane 4 data layer: log viewer + SD status + export
// (Files & Data), Intel Library (SATCOM / NTLMv2 / Dead Drop / OUI /
// EW entries), GPS & Maps, Bus & Wired, Mesh & Comms (ESP-NOW),
// Scripts & Apps (M246 integration point).
//
// TILES: none registered — deliberately. The registry's FeatureTile
// grid enum has only FEATURE_GRID_BLUE / FEATURE_GRID_RED, and the
// Tools grid + its home-screen entry do not exist yet (Lane 5 /
// UI-core surface, NAVIGATION-MODEL SS6: "screens for Tools and
// Settings categories do not exist yet and are owed"). Adding a
// FEATURE_GRID_TOOLS value is a registry-interface change, which the
// interface doc reserves to a dedicated core commit. Until it lands,
// these screens are reachable via feature_screen("tools_hub") — the
// sim exercises exactly that path — and NO tile is faked onto the
// Blue/Red grids (their sim tile counts are asserted).
//
// Screen content is computed from the real logic layer at build
// time (and refreshed by the tools poll), never canned: the Intel
// screen really cracks its bench capture, the Mesh screen really
// runs an ESP-NOW loopback, the Files screen really probes storage.

#include <lvgl.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "app/feature_registry.h"
#include "tools_files.h"
#include "tools_gps.h"
#include "tools_identity.h"
#include "tools_intel.h"
#include "tools_mesh_bus.h"
#include "tools_report.h"
#include "tools_scripts.h"
#include "tools_storage.h"

namespace {

using namespace ctf;

lv_obj_t *scr_hub, *scr_files, *scr_intel, *scr_gps, *scr_bus, *scr_mesh, *scr_scripts;
lv_obj_t *files_status_label, *files_list_label, *files_export_label;

void style_scr(lv_obj_t *scr) {
    lv_obj_set_style_bg_color(scr, lv_color_hex(0x10141B), 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(scr, lv_color_hex(0xE8ECF1), 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_set_style_pad_all(scr, 0, 0);
}
lv_obj_t *add_title(lv_obj_t *scr, const char *text) {
    lv_obj_t *bar = lv_obj_create(scr);
    lv_obj_set_size(bar, lv_pct(100), 36);
    lv_obj_set_style_bg_color(bar, lv_color_hex(0x0D1117), 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 6, 0);
    lv_obj_t *lbl = lv_label_create(bar);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_14, 0);
    return bar;
}
lv_obj_t *add_label(lv_obj_t *scr, const char *text, int y) {
    lv_obj_t *lbl = lv_label_create(scr);
    lv_label_set_text(lbl, text);
    lv_obj_set_width(lbl, 228);
    lv_label_set_long_mode(lbl, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(lbl, 6, y);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
    return lbl;
}
lv_obj_t *add_button(lv_obj_t *scr, const char *text, int y, lv_event_cb_t cb) {
    lv_obj_t *btn = lv_btn_create(scr);
    lv_obj_set_size(btn, 228, 34);
    lv_obj_set_pos(btn, 6, y);
    lv_obj_set_style_bg_color(btn, lv_color_hex(0x151B25), 0);
    lv_obj_set_style_border_color(btn, lv_color_hex(0x232A36), 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, nullptr);
    lv_obj_t *lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_center(lbl);
    return btn;
}
void go_screen(const char *id) {
    lv_obj_t *s = feature_screen(id);
    if (s) lv_scr_load(s);
}
void hub_cb(lv_event_t *) { go_screen("tools_hub"); }
void grid_cb(lv_event_t *) { go_screen("tools_grid"); }
void files_cb(lv_event_t *) { go_screen("tools_files"); }
void intel_cb(lv_event_t *) { go_screen("tools_intel"); }
void gps_cb(lv_event_t *) { go_screen("tools_gps"); }
void bus_cb(lv_event_t *) { go_screen("tools_bus"); }
void mesh_cb(lv_event_t *) { go_screen("tools_mesh"); }
void scripts_cb(lv_event_t *) { go_screen("tools_scripts"); }

// ---------------- Files & Data ----------------
std::string storage_status_line() {
    const StorageStatus s = tools_storage().probe();
    char buf[160];
    if (!s.present) {
        std::snprintf(buf, sizeof(buf), "Storage: %s", s.problem_text);
    } else {
        std::snprintf(buf, sizeof(buf), "SD: %s %s total, %s free - %s",
                      s.fs_name, file_size_human(s.total_bytes).c_str(),
                      file_size_human(s.free_bytes).c_str(), s.problem_text);
    }
    return buf;
}
std::string files_listing_line() {
    FileListing listing;
    std::string out = "Files on card:\n";
    if (!file_list(tools_storage(), "/", listing) || listing.entries.empty()) {
        out += "(none yet)";
        return out;
    }
    int shown = 0;
    for (const auto &e : listing.entries) {
        if (shown++ >= 6) { out += "\n..."; break; }
        out += e.is_dir ? "  " + e.name + "/\n"
                        : "  " + e.name + " " + file_size_human(e.size) + "\n";
    }
    return out;
}
void refresh_files_labels() {
    if (files_status_label) {
        const std::string line = storage_status_line() +
            "\nFindings logged: " + std::to_string(log_count(tools_storage())) +
            "\nDevice: " + identity_device_id();
        lv_label_set_text(files_status_label, line.c_str());
    }
    if (files_list_label) lv_label_set_text(files_list_label, files_listing_line().c_str());
}
void export_cb(lv_event_t *) {
    std::vector<Finding> findings;
    log_read_all(tools_storage(), findings);
    ReportMeta meta;
    meta.generated_ts = 1766505600;  // replaced by RTC time on device flow
    meta.report_id = make_report_id(meta.generated_ts, findings.size());
    meta.packs = {{"oui-spy", "2026.12"}, {"ew-intel", "2026.12"}};
    uint8_t seed[32];
    identity_seed(seed);
    const ExportResult r = export_bundle(tools_storage(), meta, findings, seed);
    std::string text = "Export " + meta.report_id + ":\n";
    for (const auto &f : r.files) {
        text += "  " + f.name + ": " +
                (f.ok() ? "saved + verified" : storage_problem_text(f.problem)) + "\n";
    }
    if (files_export_label) lv_label_set_text(files_export_label, text.c_str());
}
void build_files() {
    scr_files = lv_obj_create(nullptr);
    style_scr(scr_files);
    add_title(scr_files, "Files & Data");
    files_status_label = add_label(scr_files, "", 44);
    files_list_label = add_label(scr_files, "", 108);
    add_button(scr_files, "Export signed report", 208, export_cb);
    files_export_label = add_label(scr_files, "", 248);
    add_button(scr_files, "Back", 282, hub_cb);
    refresh_files_labels();
}

// ---------------- Intel Library ----------------
const char *kIssTle =
    "ISS (ZARYA)\n"
    "1 25544U 98067A   24001.50000000  .00016717  00000-0  10270-3 0  9000\n"
    "2 25544  51.6400 208.9163 0006703  69.9862  25.2906 15.72147104    10";
void build_intel() {
    scr_intel = lv_obj_create(nullptr);
    style_scr(scr_intel);
    add_title(scr_intel, "Intel Library");
    std::string text;
    TleSat sat;
    if (tle_parse(kIssTle, sat)) {
        const SatPosition p = sat_position_at(sat, 1766505600);
        char buf[160];
        std::snprintf(buf, sizeof(buf),
                      "SATCOM Tracker: %s period %.1f min, alt %.0f km "
                      "(simplified two-body model)",
                      sat.name.c_str(), 1440.0 / sat.mean_motion_rev_day, p.alt_km);
        text += buf;
    } else {
        text += "SATCOM Tracker: built-in TLE failed to parse";
    }
    // NTLMv2 bench: build a capture for password "Password" from the
    // MS-NLMP worked-example inputs and really crack it back.
    Ntlmv2Capture cap;
    cap.user = "User";
    cap.domain = "Domain";
    const uint8_t sc[8] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef};
    std::memcpy(cap.server_challenge, sc, 8);
    const uint8_t blob[] = {0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                            0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa,
                            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    cap.blob.assign(blob, blob + sizeof(blob));
    ntlmv2_proof("Password", cap, cap.nt_proof_str);
    std::size_t tried = 0;
    const std::string cracked =
        ntlmv2_crack(cap, {"letmein", "admin", "Password", "hunter2"}, &tried);
    text += "\nNTLMv2 cracker (own-hash bench): ";
    text += cracked.empty() ? "no match" : "cracked '" + cracked + "'";
    text += " in " + std::to_string(tried) + " tries";
    std::vector<DeadDropMessage> drops;
    dead_drop_list(tools_storage(), 1766505600, false, drops);
    text += "\nWiFi Dead Drop: " + std::to_string(drops.size()) + " message(s) waiting";
    text += "\nOUI lookup 2C:33:61:... -> " + oui_lookup("2C:33:61:00:00:00");
    add_label(scr_intel, text.c_str(), 44);
    add_button(scr_intel, "Back", 282, hub_cb);
}

// ---------------- GPS & Maps ----------------
void build_gps() {
    scr_gps = lv_obj_create(nullptr);
    style_scr(scr_gps);
    add_title(scr_gps, "GPS & Maps");
    const std::string gga =
        "$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47";
    GpsFix fix;
    std::string text = "GPS Data (NMEA):\n";
    if (nmea_parse(gga, fix) && fix.valid) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "fix %.6f, %.6f alt %.1f m, %d sats",
                      fix.lat, fix.lon, fix.alt_m, fix.satellites);
        text += buf;
        Geofence fence{"test site", 48.1173, 11.5167, 500};
        text += std::string("\nGeofence 'test site': ") +
                (geofence_inside(fence, fix.lat, fix.lon) ? "inside" : "outside");
        const MapTile t = map_tile_for(fix.lat, fix.lon, 12);
        char tbuf[64];
        std::snprintf(tbuf, sizeof(tbuf), "\nMap tile z12: %u,%u", t.x, t.y);
        text += tbuf;
    } else {
        text += "sample sentence rejected (checksum or format)";
    }
    add_label(scr_gps, text.c_str(), 44);
    add_button(scr_gps, "Back", 282, hub_cb);
}

// ---------------- Bus & Wired ----------------
void build_bus() {
    scr_bus = lv_obj_create(nullptr);
    style_scr(scr_bus);
    add_title(scr_bus, "Bus & Wired");
    std::vector<BusOp> ops;
    std::string err;
    std::string text = "Wired bus tools (UART/I2C/SPI/JTAG):\n";
    if (bus_parse_script("[ 0x9F r:3 ]", ops, err)) {
        text += "sample script '[ 0x9F r:3 ]' -> " + std::to_string(ops.size()) +
                " ops (JEDEC ID read shape)";
    } else {
        text += "sample script failed: " + err;
    }
    uint8_t rom[8] = {0x01, 0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0x00};
    rom[7] = dallas_crc8(rom, 7);
    text += "\niButton ROM " + ibutton_rom_string(rom) + ": " +
            (ibutton_rom_valid(rom) ? "CRC ok" : "CRC bad");
    text += "\nBus execution on real hardware: bench-owed";
    add_label(scr_bus, text.c_str(), 44);
    add_button(scr_bus, "Back", 282, hub_cb);
}

// ---------------- Mesh & Comms ----------------
void build_mesh() {
    scr_mesh = lv_obj_create(nullptr);
    style_scr(scr_mesh);
    add_title(scr_mesh, "Mesh & Comms");
    // Real loopback: sender chunks a payload, receiver reassembles.
    std::vector<uint8_t> payload(1000);
    for (std::size_t i = 0; i < payload.size(); ++i) payload[i] = uint8_t(i * 7 + 3);
    EspNowSender sender;
    sender.begin(42, payload, 200);
    EspNowReceiver receiver;
    receiver.on_frame(sender.begin_frame());
    for (uint32_t i = 0; i < sender.chunk_count(); ++i) {
        EspNowFrame f;
        if (sender.chunk_frame(i, f)) {
            const std::vector<uint8_t> wire = espnow_frame_encode(f);
            EspNowFrame decoded;
            if (espnow_frame_decode(wire.data(), wire.size(), decoded))
                receiver.on_frame(decoded);
        }
    }
    sender.on_ack(receiver.ack_frame());
    const bool end_ok = receiver.on_frame(sender.end_frame());
    std::vector<uint8_t> back;
    const bool same = receiver.assemble(back) && back == payload;
    char buf[200];
    std::snprintf(buf, sizeof(buf),
                  "ESP-NOW transfer: %u chunks x <=240 B, loopback %s, "
                  "end-frame CRC %s\nMeshtastic / MeshCore: Phase 2",
                  unsigned(sender.chunk_count()),
                  same && sender.complete() ? "complete" : "INCOMPLETE",
                  end_ok ? "ok" : "FAILED");
    add_label(scr_mesh, buf, 44);
    add_button(scr_mesh, "Back", 282, hub_cb);
}

// ---------------- Scripts & Apps ----------------
void build_scripts() {
    scr_scripts = lv_obj_create(nullptr);
    style_scr(scr_scripts);
    add_title(scr_scripts, "Scripts & Apps");
    std::string text = "JavaScript Interpreter (M246):\n";
    text += script_engine_present()
                ? "engine installed"
                : "runtime not installed yet - integration point ready "
                  "(winner: Bruce JavaScript; engine sources not vendored)";
    std::vector<ScriptInfo> scripts;
    script_list(tools_storage(), "/scripts", scripts);
    text += "\nScripts on card: " + std::to_string(scripts.size());
    add_label(scr_scripts, text.c_str(), 44);
    add_button(scr_scripts, "Back", 282, hub_cb);
}

// ---------------- Hub ----------------
void build_hub() {
    scr_hub = lv_obj_create(nullptr);
    style_scr(scr_hub);
    add_title(scr_hub, "Tools");
    add_button(scr_hub, "Files & Data", 44, files_cb);
    add_button(scr_hub, "Intel Library", 84, intel_cb);
    add_button(scr_hub, "GPS & Maps", 124, gps_cb);
    add_button(scr_hub, "Bus & Wired", 164, bus_cb);
    add_button(scr_hub, "Mesh & Comms", 204, mesh_cb);
    add_button(scr_hub, "Scripts & Apps", 244, scripts_cb);
    add_button(scr_hub, "Back", 282, grid_cb);
}

void tools_poll_cb(lv_timer_t *) { refresh_files_labels(); }

// ---------------- settings ----------------
int32_t g_deaddrop_ttl_h = 24;
int32_t setting_ttl_get() { return g_deaddrop_ttl_h; }
void setting_ttl_set(int32_t v) { g_deaddrop_ttl_h = v < 0 ? 0 : v; }
int32_t g_export_kml = 1;
int32_t setting_kml_get() { return g_export_kml; }
void setting_kml_set(int32_t v) { g_export_kml = v ? 1 : 0; }

const ScreenDef kToolsScreens[] = {
    {"tools_hub", &scr_hub, build_hub},
    {"tools_files", &scr_files, build_files},
    {"tools_intel", &scr_intel, build_intel},
    {"tools_gps", &scr_gps, build_gps},
    {"tools_bus", &scr_bus, build_bus},
    {"tools_mesh", &scr_mesh, build_mesh},
    {"tools_scripts", &scr_scripts, build_scripts},
};
const PollDef kToolsPolls[] = {
    {"tools_files_refresh", tools_poll_cb, 2000},
};
const SettingDef kToolsSettings[] = {
    {"tools.deaddrop_ttl_h", "Dead Drop message lifetime (hours)",
     setting_ttl_get, setting_ttl_set},
    {"tools.export_kml", "Include KML in exports (0/1)",
     setting_kml_get, setting_kml_set},
};
const FeatureModule kToolsModule = {
    "tools", nullptr, 0,
    kToolsScreens, CTF_ARRAY_LEN(kToolsScreens),
    kToolsPolls, CTF_ARRAY_LEN(kToolsPolls),
    nullptr, 0,
    kToolsSettings, CTF_ARRAY_LEN(kToolsSettings),
};
CTF_REGISTER_MODULE(kToolsModule);

} // namespace
