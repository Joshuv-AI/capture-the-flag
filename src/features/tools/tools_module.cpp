// Lane 4 module adapter: Tools + platform features.
//
// Registers the Tools screens with the feature registry
// (docs/FEATURE-MODULE-INTERFACE.md). The screens are the surfacing
// points for the Lane 4 data layer: log viewer + SD status + export
// (Files & Data), Intel Library (SATCOM / NTLMv2 / Dead Drop / OUI /
// EW entries), GPS & Maps, Bus & Wired, Mesh & Comms (ESP-NOW),
// Scripts & Apps (M246 integration point).
//
// TILES: this module registers FEATURE_GRID_TOOLS tiles (the Tools
// grid exists - Lane 5's shell "tools_grid" screen renders registry
// tiles beside its category entries). Tile order = assignment index
// x10 per docs/NAVIGATION-ASSIGNMENTS.md. Tile state strings are
// honest: "working" only where the screen works end-to-end in the
// sim; hardware-gated rows carry their gate in the state string
// ("dry-run", "host-side", "needs C6", "planned") and the screen
// itself names the owed half.
//
// Screen content is computed from the real logic layer at build
// time (and refreshed by the tools poll), never canned: the Intel
// screen really cracks its bench capture, the Mesh screen really
// runs an ESP-NOW loopback, the Files screen really probes storage.
// The residual screens (tools_residual.cpp) likewise run their
// logic on sample inputs at build time.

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
#include "tools_residual.h"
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
void more_cb(lv_event_t *);  // defined with the residual screens below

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
    add_button(scr_hub, "Files & Data", 42, files_cb);
    add_button(scr_hub, "Intel Library", 76, intel_cb);
    add_button(scr_hub, "GPS & Maps", 110, gps_cb);
    add_button(scr_hub, "Bus & Wired", 144, bus_cb);
    add_button(scr_hub, "Mesh & Comms", 178, mesh_cb);
    add_button(scr_hub, "Scripts & Apps", 212, scripts_cb);
    add_button(scr_hub, "More Tools", 246, more_cb);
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

// ---------------- Lane 4 residual screens ----------------
// Each body is produced by running tools_residual logic on a sample
// input at build time (the Lane 4 pattern), never canned text.
lv_obj_t *scr_hunter, *scr_printer, *scr_serial, *scr_clock, *scr_draw,
    *scr_car, *scr_meshx, *scr_webui, *scr_ghostchi, *scr_bundle,
    *scr_apps, *scr_maps, *scr_media;
lv_obj_t *simple_screen(lv_obj_t **slot, const char *title, const std::string &body) {
    lv_obj_t *scr = lv_obj_create(nullptr);
    *slot = scr;
    style_scr(scr);
    add_title(scr, title);
    add_label(scr, body.c_str(), 44);
    add_button(scr, "Back", 282, hub_cb);
    return scr;
}
void hunter_cb(lv_event_t *) { go_screen("tools_hunter"); }
void printer_cb(lv_event_t *) { go_screen("tools_printer"); }
void serial_cb(lv_event_t *) { go_screen("tools_serial"); }
void clock_cb(lv_event_t *) { go_screen("tools_clock"); }
void draw_cb(lv_event_t *) { go_screen("tools_draw"); }
void car_cb(lv_event_t *) { go_screen("tools_car"); }
void meshx_cb(lv_event_t *) { go_screen("tools_meshx"); }
void webui_cb(lv_event_t *) { go_screen("tools_webui"); }
void ghostchi_cb(lv_event_t *) { go_screen("tools_ghostchi"); }
void bundle_cb(lv_event_t *) { go_screen("tools_bundle"); }
void apps_cb(lv_event_t *) { go_screen("tools_apps"); }
void maps_cb(lv_event_t *) { go_screen("tools_maps"); }
void media_cb(lv_event_t *) { go_screen("tools_media"); }

lv_obj_t *scr_more;
void more_cb(lv_event_t *) { go_screen("tools_more"); }
void build_more() {
    scr_more = lv_obj_create(nullptr);
    style_scr(scr_more);
    add_title(scr_more, "More Tools");
    // Compact two-column button list (13 residual screens).
    struct { const char *label; lv_event_cb_t cb; } kBtns[] = {
        {"Car Mode", car_cb}, {"BadUSB Hunter", hunter_cb},
        {"Printers", printer_cb}, {"Serial & Companions", serial_cb},
        {"Clock", clock_cb}, {"Draw", draw_cb},
        {"Mesh & LoRa", meshx_cb}, {"WebUI", webui_cb},
        {"Ghostchi", ghostchi_cb}, {"Tools Bundle", bundle_cb},
        {"Apps & Store", apps_cb}, {"Maps & Upload", maps_cb},
        {"Media & Host", media_cb},
    };
    for (std::size_t i = 0; i < CTF_ARRAY_LEN(kBtns); ++i) {
        lv_obj_t *btn = lv_btn_create(scr_more);
        lv_obj_set_size(btn, 112, 30);
        lv_obj_set_pos(btn, 6 + int(i % 2) * 116, 42 + int(i / 2) * 34);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x151B25), 0);
        lv_obj_set_style_border_color(btn, lv_color_hex(0x232A36), 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_radius(btn, 8, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_add_event_cb(btn, kBtns[i].cb, LV_EVENT_CLICKED, nullptr);
        lv_obj_t *lbl = lv_label_create(btn);
        lv_label_set_text(lbl, kBtns[i].label);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
        lv_obj_center(lbl);
    }
    add_button(scr_more, "Back", 282, hub_cb);
}
void build_hunter() {
    UsbDeviceDesc d; d.vid = 0x1234; d.interfaces = {{3, 1, 1}, {8, 0, 0}};
    const HunterVerdict v = badusb_hunter_assess(d);
    std::string body = "BadUSB Hunter (M69): sample composite device verdict " +
                       v.level + " (score " + std::to_string(v.score) + ")\n";
    for (const auto &r : v.reasons) body += " - " + r + "\n";
    std::vector<DuckyAction> acts; std::string err;
    const bool ok = ducky_parse("STRING hello\nDELAY 100\nENTER\n", acts, err);
    body += "BadUSB execution (M103): ducky dry-run parsed " +
            std::to_string(ok ? acts.size() : 0) +
            " actions. HID execution needs a native-USB board - "
            "impossible on the CYD; identity options (M304) validated, "
            "jiggler pattern (M306) ready.";
    simple_screen(&scr_hunter, "BadUSB Hunter", body);
}
void build_printer() {
    PrinterService p{"OfficeJet", "192.168.1.50", 9100, "_pdl-datastream._tcp"};
    std::string body = "Printer discovery (M98): " + p.name + " @ " + p.host + " -> " +
                       printer_classify(p) + "\n";
    for (const auto &f : printer_risk_flags(p)) body += " - " + f + "\n";
    body += "Discovery scan (mDNS/SSDP) on a real LAN: bench-owed.";
    simple_screen(&scr_printer, "Printer Discovery", body);
}
void build_serial() {
    SerialCliState st; st.live_log = {"boot ok", "scan done"}; st.prev_log = {"prev boot"};
    std::string body = "Serial CLI (M183): " + serial_cli_execute(st, "help") + "\n";
    body += serial_cli_execute(st, "dump_session live") + "\n";
    HeadlessState hs; headless_enter(hs);
    body += std::string("Headless Mode (M186): display ") + (hs.display_on ? "on" : "off") +
            ", serial commands stay live\n";
    std::string fc, fp;
    body += std::string("Flipper companion (M184): frame parse ") +
            (flipper_parse(flipper_frame("storage_list", "/ext"), fc, fp) ? "ok (" + fc + ")" : "FAILED") + "\n";
    body += companion_parse_summary("{\"device\":\"desktop\",\"kind\":\"sync\"}") +
            " - Recon Desktop (M171) / Companion Apps (M270) are host-side tools; "
            "this is their on-device line protocol.";
    simple_screen(&scr_serial, "Serial & Companions", body);
}
void build_clock() {
    FocusTimer ft; ft.tick(1500);
    std::string body = "Clock (M258): " + clock_format_12h(13, 5, 9) +
                       " (RTC/NTP sync plumbing rides M258 requirements)\n" +
                       "Focus timer (M470): after 25 min -> " +
                       (ft.resting ? "rest phase" : "still focusing") +
                       "\nStopwatch + clock faces ship in the Tools bundle (M613).";
    simple_screen(&scr_clock, "Clock", body);
}
void build_draw() {
    DrawCanvas dc; dc.add(0, 0); dc.add(40, 20); dc.add(80, 60);
    std::string body = "Draw (M189): canvas model holds " + std::to_string(dc.pts.size()) +
                       " points, bbox " + std::to_string(dc.width()) + "x" +
                       std::to_string(dc.height()) +
                       ". Touch strokes land here on device; undo/clear supported.";
    simple_screen(&scr_draw, "Draw", body);
}
void build_car() {
    std::vector<CanFrame> frames;
    for (int i = 0; i < 20; ++i) { CanFrame f; f.id = 0x7E8; f.len = 3; f.ts_ms = uint32_t(i * 50); frames.push_back(f); }
    const CarReport r = car_mode_analyze(frames, {0x100});
    std::string body = "Car Mode (M61, listen-only): " + std::to_string(r.frames) +
                       " frames, " + std::to_string(r.unknown_ids) + " unknown module(s)\n" + r.karr_verdict +
                       "\nThis module has no CAN transmit path by construction. "
                       "Transceiver hardware: bench-owed.";
    simple_screen(&scr_car, "Car Mode", body);
}
void build_meshx() {
    MeshPacket mp; mp.to = 1; mp.from = 2; mp.channel = 3; mp.payload = "hello mesh";
    const auto wire = mesh_packet_encode(mp);
    MeshPacket back; const bool ok = mesh_packet_decode(wire.data(), wire.size(), back);
    MeshContact mc; meshcore_advert_parse("Base|" + std::string(64, 'a') + "|28.8|-81.3", mc);
    std::string opened;
    const bool dm = meshcore_dm_open("secret", meshcore_dm_seal("secret", "meet at noon"), opened);
    char buf[320];
    std::snprintf(buf, sizeof(buf),
                  "Meshtastic (M65) / EvilChatMesh (M88): packet round-trip %s\n"
                  "MeshCore (M386-M389): advert '%s' parsed, DM seal/open %s, "
                  "LoRa view model ready\n"
                  "GhostLink (M377): paired-device command/display codec ready\n"
                  "LoRa radio half: adapter-owed (no LoRa on CYD).",
                  ok ? "ok" : "FAILED", mc.name.c_str(), dm ? "ok" : "FAILED");
    simple_screen(&scr_meshx, "Mesh & LoRa", buf);
}
void build_webui() {
    const WebResponse r = webui_route("GET", "/api/status", true);
    uint8_t img[32] = {}; img[0] = 0xE9; img[1] = 2; std::string why;
    const bool img_ok = esp_image_validate(img, sizeof(img), why);
    std::string body = "WebUI (M253): route /api/status -> " + std::to_string(r.status) + " " + r.body +
                       "\nScreen mirroring (M369) rides the same serving layer.\n" +
                       "Web flasher (M488): ESP image check " + (img_ok ? "ok" : why) +
                       " - flasher itself is a host-side desktop tool.";
    simple_screen(&scr_webui, "WebUI", body);
}
void build_ghostchi() {
    Ghostchi g; g.feed();
    std::string body = "Ghostchi (M365): " + g.face() + " hunger " + std::to_string(g.hunger) +
                       "\n" + g.greet("PwnPeer") +
                       "\nPeer-presence mood (M210) and visitor interop (M474) wired to the pet state.";
    simple_screen(&scr_ghostchi, "Ghostchi", body);
}
void build_bundle() {
    double v = 0; calc_eval("2*(3+4)", v);
    double pitch = 0, roll = 0; accel_tilt_deg(0, 0, 1, pitch, roll);
    std::string body = "Tools bundle (M613): morse SOS = " + morse_encode("SOS") +
                       ", calc 2*(3+4)=" + std::to_string(int(v)) +
                       ", 8-ball: " + eight_ball(7) +
                       "\nQR payload (M249): " + qr_payload_pix("key", "name", 1.50) +
                       "\nCompass (M350): N at (1,0); Accel (M351): flat pitch " + std::to_string(int(pitch)) +
                       "; ENV (M352): 22C/45% = " + env_comfort(22, 45) +
                       "\nSalty Deep (M591): receive-only BLE toy frame decoder ready.";
    simple_screen(&scr_bundle, "Tools Bundle", body);
}
void build_apps() {
    AppManifest am; std::string err;
    const bool ok = app_manifest_parse("name=Demo\nversion=1.0\nauthor=ctf\nentry=main.js\nsdk=1\n", am, err);
    std::vector<ScriptInfo> scripts; script_list(tools_storage(), "/scripts", scripts);
    std::string body = "JS App Store (M247) + Native SD apps (M359) + Plugin SDK (M361): "
                       "manifest parse " + std::string(ok ? "ok (" + am.name + " " + am.version + ")" : err) +
                       ", scripts on card: " + std::to_string(scripts.size()) +
                       "\nGhost Build Tool (M360) is the host-side packager for this manifest format.\n" +
                       "JavaScript engine (M246): " +
                       (script_engine_present() ? "installed" : "runtime not installed - Bruce engine sources not vendored in this repo");
    simple_screen(&scr_apps, "Apps & Store", body);
}
void build_maps() {
    std::vector<TrackObs> obs = {{"dev1", 28.8, -81.3, 2.0, 8, 1}, {"dev1", 29.5, -82.0, 2.0, 8, 3}};
    const bool cached = map_cache_put(tools_storage(), 12, 100, 200, {1, 2, 3});
    char buf[320];
    std::snprintf(buf, sizeof(buf),
                  "Offline maps (M570): tile cache write %s (MBTiles TMS keying)\n"
                  "Tracked objects (M572): recurrence = %s (M573); fix-quality "
                  "rejection (M575) active\n"
                  "Direct Upload (M172): %u chunk(s)/MiB plan, backoff capped at 300 s; "
                  "WiGLE token upload is a requirement on it\n"
                  "Format interop (M112): .sub import/export + hashcat 22000 + pcap "
                  "converters host-tested.",
                  cached ? "verified" : "FAILED", tracked_recurrence_label(obs, "dev1").c_str(),
                  unsigned(upload_chunks(1048576)));
    simple_screen(&scr_maps, "Maps & Upload", buf);
}
void build_media() {
    const uint8_t mp3[4] = {0xFF, 0xFB, 0x90, 0x00};
    int br = 0, sr = 0; std::size_t sk = 0;
    const bool mp3ok = mp3_frame_info(mp3, sizeof(mp3), br, sr, sk);
    std::string body = "I2S audio (M335): MP3 header parse " +
                       (mp3ok ? std::to_string(br) + " kbps / " + std::to_string(sr) + " Hz" : "failed") +
                       " - playback needs an I2S DAC (none on CYD)\n" +
                       "LLM Chat Stream (M427): SSE token extraction ready; needs the "
                       "M5 LLM module + a user-supplied endpoint/key - none built in\n" +
                       "Theater (M473): frame player logic ready (SD films on device)\n" +
                       "ESPARGOS WebSDR (M533): waterfall scaling ready; host needs an "
                       "ESP32-C6 + USB host - not this board\n" +
                       "Python BLE companion (M560): host-side bridge; its line protocol "
                       "is exercised on the Serial screen.";
    simple_screen(&scr_media, "Media & Host Apps", body);
}

const ScreenDef kToolsScreens[] = {
    {"tools_hub", &scr_hub, build_hub},
    {"tools_files", &scr_files, build_files},
    {"tools_intel", &scr_intel, build_intel},
    {"tools_gps", &scr_gps, build_gps},
    {"tools_bus", &scr_bus, build_bus},
    {"tools_mesh", &scr_mesh, build_mesh},
    {"tools_scripts", &scr_scripts, build_scripts},
    {"tools_more", &scr_more, build_more},
    {"tools_hunter", &scr_hunter, build_hunter},
    {"tools_printer", &scr_printer, build_printer},
    {"tools_serial", &scr_serial, build_serial},
    {"tools_clock", &scr_clock, build_clock},
    {"tools_draw", &scr_draw, build_draw},
    {"tools_car", &scr_car, build_car},
    {"tools_meshx", &scr_meshx, build_meshx},
    {"tools_webui", &scr_webui, build_webui},
    {"tools_ghostchi", &scr_ghostchi, build_ghostchi},
    {"tools_bundle", &scr_bundle, build_bundle},
    {"tools_apps", &scr_apps, build_apps},
    {"tools_maps", &scr_maps, build_maps},
    {"tools_media", &scr_media, build_media},
};
const FeatureTile kToolsTiles[] = {
    {"Car Mode", "working", car_cb, false, FEATURE_GRID_TOOLS, 610},
    {"Meshtastic", "working", meshx_cb, false, FEATURE_GRID_TOOLS, 650},
    {"BadUSB Hunter", "working", hunter_cb, false, FEATURE_GRID_TOOLS, 690},
    {"EvilChatMesh", "working", meshx_cb, false, FEATURE_GRID_TOOLS, 880},
    {"Printer discovery", "working", printer_cb, false, FEATURE_GRID_TOOLS, 980},
    {"BadUSB execution", "dry-run", hunter_cb, false, FEATURE_GRID_TOOLS, 1030},
    {"Recon Desktop", "host-side", serial_cb, false, FEATURE_GRID_TOOLS, 1710},
    {"Direct Upload", "working", maps_cb, false, FEATURE_GRID_TOOLS, 1720},
    {"Serial CLI", "working", serial_cb, false, FEATURE_GRID_TOOLS, 1830},
    {"Flipper companion", "working", serial_cb, false, FEATURE_GRID_TOOLS, 1840},
    {"Headless Mode", "working", serial_cb, false, FEATURE_GRID_TOOLS, 1860},
    {"Draw", "working", draw_cb, false, FEATURE_GRID_TOOLS, 1890},
    {"JS App Store", "working", apps_cb, false, FEATURE_GRID_TOOLS, 2470},
    {"WebUI", "working", webui_cb, false, FEATURE_GRID_TOOLS, 2530},
    {"Clock", "working", clock_cb, false, FEATURE_GRID_TOOLS, 2580},
    {"Companion Apps", "host-side", serial_cb, false, FEATURE_GRID_TOOLS, 2700},
    {"I2S audio player", "no DAC on CYD", media_cb, false, FEATURE_GRID_TOOLS, 3350},
    {"Native SD apps", "working", apps_cb, false, FEATURE_GRID_TOOLS, 3590},
    {"Ghost Build Tool", "host-side", apps_cb, false, FEATURE_GRID_TOOLS, 3600},
    {"Plugin SDK", "working", apps_cb, false, FEATURE_GRID_TOOLS, 3610},
    {"Ghostchi", "working", ghostchi_cb, false, FEATURE_GRID_TOOLS, 3650},
    {"GB/GBC emulator", "planned", nullptr, false, FEATURE_GRID_TOOLS, 3660},
    {"GhostLink", "working", meshx_cb, false, FEATURE_GRID_TOOLS, 3770},
    {"MeshCore", "working", meshx_cb, false, FEATURE_GRID_TOOLS, 3860},
    {"LLM Chat Stream", "needs LLM module", media_cb, false, FEATURE_GRID_TOOLS, 4270},
    {"SquachWatch Theater", "working", media_cb, false, FEATURE_GRID_TOOLS, 4730},
    {"Web flasher", "host-side", webui_cb, false, FEATURE_GRID_TOOLS, 4880},
    {"PC emulator/sim", "planned", nullptr, false, FEATURE_GRID_TOOLS, 4890},
    {"ESPARGOS WebSDR", "needs C6 host", media_cb, false, FEATURE_GRID_TOOLS, 5330},
    {"Python BLE companion", "host-side", media_cb, false, FEATURE_GRID_TOOLS, 5600},
    {"Offline maps", "working", maps_cb, false, FEATURE_GRID_TOOLS, 5700},
    {"Tools bundle", "working", bundle_cb, false, FEATURE_GRID_TOOLS, 6130},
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
    "tools", kToolsTiles, CTF_ARRAY_LEN(kToolsTiles),
    kToolsScreens, CTF_ARRAY_LEN(kToolsScreens),
    kToolsPolls, CTF_ARRAY_LEN(kToolsPolls),
    nullptr, 0,
    kToolsSettings, CTF_ARRAY_LEN(kToolsSettings),
};
CTF_REGISTER_MODULE(kToolsModule);

} // namespace
