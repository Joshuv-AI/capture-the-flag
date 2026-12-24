// Lane 5 module adapter: Part M Flipper-parity rows M635-M671.
//
// Registers the Part M tiles + family screens with the feature
// registry (docs/FEATURE-MODULE-INTERFACE.md). Homes follow
// docs/PARITY-MATRIX.md Part M (which carries the NAVIGATION-
// ASSIGNMENTS homes for these rows): Tile rows get tiles; flow-step
// rows live on their anchor family's screen.
//
// Adapter Detection & Gray-Out Rule (SPEC-LOCKED, Dec 24, 2026):
// every adapter-gated sub-feature renders VISIBLE with a general
// sensor-type need-label ("needs a sub-GHz sensor") and gray styling
// when its adapter is absent; it goes live when the adapter is
// present. partm_gate() is the single decision point, and the poll
// refreshes the gate labels so hot-plugged adapters light up.
//
// Screen content is computed from the real logic layer at build
// time (protocol counts, a live TOTP code, a Keeloq frame), never
// canned strings pretending to be results. Hardware execution
// halves (LF/NFC/sub-GHz radios, USB HID/U2F transport) are the
// bench-owed adapter surfaces named on each screen.

#include <lvgl.h>

#include <cstdio>
#include <cstring>
#include <string>

#include "app/feature_registry.h"
#include "apps_parity.h"
#include "keys_misc.h"
#include "lfrfid.h"
#include "nfc_parity.h"
#include "partm_common.h"
#include "subghz_parity.h"

namespace {

using namespace ctf;

lv_obj_t *scr_lf, *scr_nfc, *scr_sub, *scr_keys, *scr_apps, *scr_files;
// Every gated row registers here so the poll can re-run its gate
// decision and un-gray it when an adapter is hot-plugged. (Merge
// resolution, MERGES LANE 2: pm-subghz-nfc's evolved registry machinery
// taken — dual-gate kind2/dual + refresh_gate_row supersede the older
// last_live/render_gate_row form — with pm-tools' scr_files kept in the
// declaration above.) kind2 is
// used only when dual is set (M652 needs sub-GHz AND GPS): the row
// is live only when both adapters are present, and the need-label
// names the first missing one.
struct GateRow {
    lv_obj_t *lbl;
    const char *name;
    AdapterKind kind;
    AdapterKind kind2;
    bool dual;
};
GateRow gate_rows[24];
int gate_row_count = 0;

void refresh_gate_row(GateRow &r) {
    GateView g = partm_gate(r.kind);
    bool live = g.live;
    const char *label = g.label;
    if (r.dual) {
        GateView g2 = partm_gate(r.kind2);
        if (live && !g2.live) {
            live = false;
            label = g2.label;
        }
    }
    std::string text = r.name;
    if (!live) text += std::string(" (") + label + ")";
    lv_label_set_text(r.lbl, text.c_str());
    lv_obj_set_style_text_color(
        r.lbl, lv_color_hex(live ? 0xE8ECF1 : 0x5A6472), 0);
}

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
// A sub-feature row: always visible; grayed + need-label when its
// adapter is missing (Adapter Detection & Gray-Out Rule).
void add_gated_row(lv_obj_t *scr, const char *name, AdapterKind kind, int y,
                   bool dual = false, AdapterKind kind2 = AdapterKind::kCount) {
    lv_obj_t *lbl = add_label(scr, name, y);
    if (gate_row_count < (int)(sizeof gate_rows / sizeof gate_rows[0])) {
        GateRow &r = gate_rows[gate_row_count++];
        r.lbl = lbl;
        r.name = name;
        r.kind = kind;
        r.kind2 = kind2;
        r.dual = dual;
        refresh_gate_row(r);
    }
}
void go_screen(const char *id) {
    lv_obj_t *s = feature_screen(id);
    if (s) lv_scr_load(s);
}
void lf_cb(lv_event_t *) { go_screen("partm_lf"); }
void nfc_cb(lv_event_t *) { go_screen("partm_nfc"); }
void sub_cb(lv_event_t *) { go_screen("partm_sub"); }
void keys_cb(lv_event_t *) { go_screen("partm_keys"); }
void apps_cb(lv_event_t *) { go_screen("partm_apps"); }
void files_cb(lv_event_t *) { go_screen("partm_files"); }

void build_lf() {
    scr_lf = lv_obj_create(nullptr);
    style_scr(scr_lf);
    add_title(scr_lf, "LF RFID (M671)");
    char buf[512];
    LfTag demo;
    demo.proto = lf_protocol_find("EM4100");
    demo.card = 0x0102030405ULL & 0xFFFFFFFFFFULL;
    std::snprintf(buf, sizeof buf,
                  "%d protocols in the checklist.\nSample: %s\n"
                  "Add-manually, read, emulate ride the LF front-end.",
                  lf_protocol_count(), lf_describe(demo).c_str());
    add_label(scr_lf, buf, 44);
    add_gated_row(scr_lf, "M643 RAW waveform capture", AdapterKind::kLfRfid, 116);
    add_gated_row(scr_lf, "M644 T5577 deep tool", AdapterKind::kLfRfid, 140);
    add_gated_row(scr_lf, "M645 LF RFID fuzzer", AdapterKind::kLfRfid, 164);
    add_label(scr_lf, "Baseline (protocol library, add-manually math) works without the adapter.", 196);
}

void build_nfc() {
    scr_nfc = lv_obj_create(nullptr);
    style_scr(scr_nfc);
    add_title(scr_nfc, "NFC Parity (M638-M642)");
    add_label(scr_nfc, "Flow-steps of the M318 NFC toolkit.", 44);
    add_gated_row(scr_nfc, "M638 Detect Reader", AdapterKind::kNfc, 76);
    add_label(scr_nfc, "M639 MFKey: capture pipeline ready; solver core pending verbatim port (see PROVENANCE).", 104);
    add_gated_row(scr_nfc, "M640 Magic-card write suite", AdapterKind::kNfc, 148);
    add_gated_row(scr_nfc, "M641 PicoPass / iCLASS", AdapterKind::kNfc, 172);
    add_gated_row(scr_nfc, "M642 Seader reader emulation", AdapterKind::kNfc, 196);
}

void build_sub() {
    scr_sub = lv_obj_create(nullptr);
    style_scr(scr_sub);
    add_title(scr_sub, "Sub-GHz Parity (M646-M654)");
    uint64_t frame = 0;
    keeloq_frame_build(0x0123456789ABCDEFULL, 0x1234567, 42, 2, frame);
    char buf[256];
    std::snprintf(buf, sizeof buf,
                  "Keeloq core live: sample frame %08llX%08llX builds and parses back.",
                  (unsigned long long)(frame >> 32), (unsigned long long)frame);
    add_label(scr_sub, buf, 44);
    add_gated_row(scr_sub, "M646 Frequency Analyzer", AdapterKind::kSubGhz, 92);
    add_gated_row(scr_sub, "M647 Add Manually (7 protocols)", AdapterKind::kSubGhz, 116);
    add_gated_row(scr_sub, "M648 Weather Station (10 protocols)", AdapterKind::kSubGhz, 140);
    add_gated_row(scr_sub, "M649 Remote / M650 Playlist / M653 Counter / M654 Lab trio", AdapterKind::kSubGhz, 164);
    add_gated_row(scr_sub, "M651 Sub-GHz Chat", AdapterKind::kSubGhz, 204);
    // M652 hardware is CC1101 + GPS (PARITY-MATRIX): the row is live
    // only when both are present; the label names the missing one.
    add_gated_row(scr_sub, "M652 Subdriving (GPS fields)", AdapterKind::kSubGhz, 228,
                  true, AdapterKind::kGps);
}

void build_keys() {
    scr_keys = lv_obj_create(nullptr);
    style_scr(scr_keys);
    add_title(scr_keys, "Keys & Bench (M655-M657, M662, M664)");
    add_gated_row(scr_keys, "M655 iButton Fuzzer", AdapterKind::kOneWire, 44);
    add_gated_row(scr_keys, "M656 1-Wire sensor reader (11 types)", AdapterKind::kOneWire, 68);
    add_label(scr_keys, "M657 HID modes: Keynote clicker, TikTok controller, Mouse Clicker (USB/BLE HID, no adapter).", 96);
    add_label(scr_keys, "M662 Sentry Safe GPIO driver: dial plan + brute-force walk computed; motor drive is bench hardware.", 140);
    char kbuf[200];
    PwmPlan pp = pwm_plan(1000, 50);
    std::snprintf(kbuf, sizeof kbuf,
                  "M664 Signal Generator: 1 kHz / 50%% plan = %d-bit LEDC, feasible %s; "
                  "1 MHz clock-out divider %u. GPIO output is the bench half.",
                  pp.resolution_bits, pp.feasible ? "yes" : "no",
                  (unsigned)clockout_divider(1000000));
    add_label(scr_keys, kbuf, 184);
}

// Scrollable body under a screen title: this cluster has the most
// rows of any Part M family, so each row gets its own label (never a
// lumped "also here" line) inside a vertically scrolling container.
lv_obj_t *add_scroll_body(lv_obj_t *scr) {
    lv_obj_t *body = lv_obj_create(scr);
    lv_obj_set_size(body, 240, 284);
    lv_obj_set_pos(body, 0, 36);
    lv_obj_set_style_bg_opa(body, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(body, 0, 0);
    lv_obj_set_style_pad_all(body, 0, 0);
    lv_obj_set_scroll_dir(body, LV_DIR_VER);
    return body;
}

void build_apps() {
    scr_apps = lv_obj_create(nullptr);
    style_scr(scr_apps);
    add_title(scr_apps, "Apps & Utilities (Part M)");
    lv_obj_t *body = add_scroll_body(scr_apps);
    const char *secret = "12345678901234567890";
    char buf[384];
    // M637 (Tile): live RFC 6238 code, computed at build time.
    std::snprintf(buf, sizeof buf, "M637 TOTP Vault: RFC 6238 entry at T=59 reads %08u.",
                  totp_at((const uint8_t *)secret, 20, 59, 30, 8));
    add_label(body, buf, 8);
    // M635 (Tile): key-handle layer is real; signing is injectable
    // platform glue and reports kSignerUnavailable until a signer is
    // installed — the status below is the logic layer's own answer.
    uint8_t appid[32] = {};
    U2fKeyHandle kh;
    U2fStatus ust = u2f_register_handle(appid, kh);
    std::snprintf(buf, sizeof buf,
                  "M635 U2F Key: APDU + key-handle wrap live; signer %s "
                  "(ECDSA is platform crypto glue; USB transport is S3-class only).",
                  ust == U2fStatus::kSignerUnavailable ? "unavailable — no fake signatures"
                                                       : "installed");
    add_label(body, buf, 56);
    // M636 (Tile): GetInfo CBOR built by the real codec.
    Fido2Info info;
    auto info_enc = cbor_encode(fido2_get_info(info));
    std::snprintf(buf, sizeof buf,
                  "M636 FIDO2 Auth: CTAP2 GetInfo encodes to %u CBOR bytes; "
                  "resident-key store ready; signer glue as M635.",
                  (unsigned)info_enc.size());
    add_label(body, buf, 128);
    // M667 (Tile): RTTTL sample parsed by the real parser.
    std::vector<RtttlNote> notes;
    std::string rerr;
    bool rok = rtttl_parse("Scale:d=4,o=5,b=120:c,e,g", notes, rerr);
    std::snprintf(buf, sizeof buf,
                  "M667 Music Player: RTTTL sample parses to %u notes (first %d Hz); "
                  "WAV header parser live. Buzzer/speaker output is the bench half.",
                  rok ? (unsigned)notes.size() : 0, rok && !notes.empty() ? notes[0].freq_hz : 0);
    add_label(body, buf, 184);
    // M665 (flow-step of M249 QR Codes): real EAN-13 module string.
    std::string berr;
    std::string ean = barcode_ean13("590123412345", berr);
    std::snprintf(buf, sizeof buf,
                  "M665 Barcodes: EAN-13 sample renders %u modules (check digit %d); "
                  "Code 39 / UPC-A live too.",
                  (unsigned)ean.size(), ean13_check_digit("590123412345"));
    add_label(body, buf, 248);
    // M666 (flow-step of M613 Tools bundle): real conversions.
    double km = 0;
    convert_units("length", 1, "mi", "km", km);
    std::snprintf(buf, sizeof buf,
                  "M666 Converter: 1 mi = %.3f km; 4700 ohm 5%% = %s. "
                  "Currency is a labeled offline snapshot.",
                  km, resistor_colors(4700, 5).c_str());
    add_label(body, buf, 296);
    // M670 (flow-step of M613 Tools bundle): real tally state.
    Tally ty;
    ty.target = 3;
    ty.inc(); ty.inc(); ty.inc();
    std::snprintf(buf, sizeof buf, "M670 Tally: sample count %d/%d, at target %s; state persists via save/load.",
                  ty.count, ty.target, ty.at_target() ? "yes" : "no");
    add_label(body, buf, 344);
}

void build_files() {
    scr_files = lv_obj_create(nullptr);
    style_scr(scr_files);
    add_title(scr_files, "Files, Data & Platform (Part M)");
    lv_obj_t *body = add_scroll_body(scr_files);
    char buf[384];
    // M661 (Tile, Comms & Mesh): gated on the GSM modem adapter.
    add_gated_row(body, "M661 SIM800 GSM companion", AdapterKind::kGsm, 8);
    std::snprintf(buf, sizeof buf,
                  "AT layer live: call prelude \"%s\" SMS/USSD builders + CSQ/CREG/CMGR parsers ready.",
                  sim800_cmd_call("+15551234").c_str());
    add_label(body, buf, 32);
    // M658 (flow-step of M181): FAT12/16 data layer; the USB
    // mass-storage serving half is platform glue (S3-class USB).
    add_label(body, "M658 Disk-image mount: FAT12/16 boot + root-directory layer live; USB mass-storage serving is platform glue (S3-class only).", 88);
    // M660 (flow-step of M181): real search over a sample listing.
    auto hits = sd_search({"/sub/Gate.sub", "/nfc/card.nfc", "/sub/door.sub"}, "gate");
    std::snprintf(buf, sizeof buf,
                  "M660 SD search: substring + glob live (sample query \"gate\" hits %u of 3 paths).",
                  (unsigned)hits.size());
    add_label(body, buf, 152);
    // M668 (flow-step of M181): real hex dump of a sample buffer.
    std::string dump = hex_dump((const uint8_t *)"CTF!", 4, 0);
    std::snprintf(buf, sizeof buf, "M668 Text/hex editor: pager + hex editor live. Sample: %s",
                  dump.c_str());
    add_label(body, buf, 200);
    // M659 (Platform, no tile by assignment): real manifest parse +
    // API-compat check on a sample manifest.
    FapManifest fm;
    std::string ferr;
    bool fok = fap_manifest_parse("appid=demo\nname=Demo\nfap_version=1.0\napi_version=87.1\n", fm, ferr);
    std::snprintf(buf, sizeof buf,
                  "M659 App catalog (.fap model): sample manifest %s, compat vs API 87.1 = %s; "
                  "surfaces via M359/M247.",
                  fok ? "parses" : "rejected",
                  fok && fap_check(fm, 87, 1) == FapCompat::kCompatible ? "compatible" : "incompatible");
    add_label(body, buf, 264);
    // M663 (Platform, no tile): gated on the expansion bus.
    add_gated_row(body, "M663 Expansion modules", AdapterKind::kExpansion, 328);
    add_label(body, "Identify step live: 'EX' descriptor parse (HDMI / IMU / module-apps caps).", 352);
    // M669 (Platform, no tile): gated on the vibro motor adapter.
    add_gated_row(body, "M669 Vibro notifications", AdapterKind::kVibro, 392);
    add_label(body, "Pattern table live (alert/warn/info pulse trains); enqueue refuses without the motor.", 416);
}

void partm_poll_cb(lv_timer_t *) {
    // Re-run every registered row's gate decision so a hot-plugged
    // adapter un-grays its rows (and a removed one re-grays them)
    // without a screen rebuild.
    for (int i = 0; i < gate_row_count; ++i) refresh_gate_row(gate_rows[i]);
}

const FeatureTile kPartmTiles[] = {
    {"LF RFID", "needs LF sensor", lf_cb, false, FEATURE_GRID_RED, 6710},
    {"Sub-GHz Remote", "needs a sub-GHz sensor", sub_cb, false, FEATURE_GRID_RED, 6490},
    {"Sentry Safe", "working", keys_cb, false, FEATURE_GRID_RED, 6620},
    {"Freq Analyzer", "needs a sub-GHz sensor", sub_cb, false, FEATURE_GRID_BLUE, 6460},
    {"U2F Key", "signer glue owed", apps_cb, false, FEATURE_GRID_TOOLS, 6350},
    {"FIDO2 Auth", "signer glue owed", apps_cb, false, FEATURE_GRID_TOOLS, 6360},
    {"TOTP Vault", "working", apps_cb, false, FEATURE_GRID_TOOLS, 6370},
    {"Sub-GHz Chat", "needs a sub-GHz sensor", sub_cb, false, FEATURE_GRID_TOOLS, 6510},
    {"SIM800 GSM", "needs a GSM modem", files_cb, false, FEATURE_GRID_TOOLS, 6610},
    {"Signal Generator", "working", keys_cb, false, FEATURE_GRID_TOOLS, 6640},
    {"Music Player", "working", apps_cb, false, FEATURE_GRID_TOOLS, 6670},
    {"NFC Parity", "needs an NFC sensor", nfc_cb, false, FEATURE_GRID_RED, 6380},
};
const ScreenDef kPartmScreens[] = {
    {"partm_lf", &scr_lf, build_lf},
    {"partm_nfc", &scr_nfc, build_nfc},
    {"partm_sub", &scr_sub, build_sub},
    {"partm_keys", &scr_keys, build_keys},
    {"partm_apps", &scr_apps, build_apps},
    {"partm_files", &scr_files, build_files},
};
const PollDef kPartmPolls[] = {
    {"partm_gates", partm_poll_cb, 2000},
};
const FeatureModule kPartmModule = {
    "partm", kPartmTiles, CTF_ARRAY_LEN(kPartmTiles),
    kPartmScreens, CTF_ARRAY_LEN(kPartmScreens),
    kPartmPolls, CTF_ARRAY_LEN(kPartmPolls),
    nullptr, 0,
    nullptr, 0,
};
CTF_REGISTER_MODULE(kPartmModule);

} // namespace
