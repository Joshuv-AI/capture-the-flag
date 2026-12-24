#include <lvgl.h>

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "app/ui_style.h"
#include "features/fpv_watch.h"
#include "features/red/ir_tools.h"
#include "features/red/nfc_tools.h"
#include "features/red/redrf_adapter.h"
#include "features/red/rf_toolkit.h"

// Red RF/NFC/IR module — Lane: Red RF/NFC/IR (Dec 23, 2026).
// ONE registry adapter for the three Red families whose anchors live
// in RF Toolkit / NFC & RFID / IR & Remotes (NAVIGATION-ASSIGNMENTS):
//
//   RF Toolkit:    M105 Sub-GHz Capture (tile) + M328/M329/M456/
//                  M505/M531/M594/M600 flow-steps, M72 Remote-ID TX
//                  (flow-step beside M37, own screen reached from
//                  the Sub-GHz hub), M556 FPV alert tiers (detail
//                  element of M37, own screen reached the same way)
//                  M222 Jammer Full (tile) + M244/M499/M532
//                  M239 FM Broadcast (tile) + M240/M242/M243
//                  M500 ESB & MouseJack (tile) + M89/M245/M446/M501/M502
//   NFC & RFID:    M318 NFC Toolkit (tile) + M225-M232/M235/M268/
//                  M269/M319/M321/M323/M324/M512/M514-M516
//                  M326 Chameleon Ultra (tile) + M327
//   IR & Remotes:  M236 TV-B-Gone (tile) + M317
//                  M315 Universal Remote (tile) + M237/M238/M311
//
// Port-first: the pure logic is in rf_toolkit / nfc_tools / ir_tools
// (provenance rows in docs/PROVENANCE.md, same commits). This file is
// registry glue + screens only.
//
// Adapter policy (NAVIGATION-MODEL shown-with-requirement): every
// gated tile is VISIBLE; the requirement is in the screen body; with
// the adapter absent, a confirmed hold shows the explainer and
// transmits NOTHING. Transmit actions push onto the TxQueue producer
// queue (never radio work on the UI core); adapter-present radio
// paths are BENCH-OWED for every family (redrf_adapter.h).
//
// CR-7: M243 Hijack Traffic Announcements was adopted with NO Blue
// pair. The FM screen renders fm_ta_note() verbatim and TA hijack
// sits behind its OWN extra hold-to-confirm. No pair is invented.
//
// GPIO17 is RESERVED for the RGB LED and appears in no wiring text
// here; adapter wiring follows docs/ADAPTERS.md (CN1 primary, P3
// companion input-only).

using namespace ui_style;
using namespace redrf;

namespace redrf {

#ifdef CTF_HOST_TEST
bool g_sim_adapter_present[static_cast<std::size_t>(Adapter::kCount)] = {};
void sim_set_adapter(Adapter a, bool present) {
    g_sim_adapter_present[static_cast<std::size_t>(a)] = present;
}
#endif

bool adapter_detected(Adapter a) {
#ifdef CTF_HOST_TEST
    return g_sim_adapter_present[static_cast<std::size_t>(a)];
#else
    (void)a;
    return false;  // detection is bench-owed; never a fake positive
#endif
}

}  // namespace redrf

namespace {

TxQueue g_tx_queue;

// ------------------------------------------------------------ bodies --

std::string body_subghz() {
    static const char *kSample =
        "Filetype: Flipper SubGhz Key File\nVersion: 1\n"
        "Frequency: 433920000\nProtocol: Princeton\nBit: 24\n"
        "Key: 00 00 00 00 00 A1 B2 C3\nTE: 400\n";
    SubFile f = parse_sub(kSample);
    std::string s = "Sample .sub: ";
    s += f.valid ? sub_decode_summary(f) : f.error;
    s += "\nM328 64-ch scan, M329 ";
    s += std::to_string(kSubProtocolCount);
    s += " decoders, M505 De Bruijn, M456, M531, M600 LoRa "
         "(board-variant only).\n";
    s += adapter_requirement(Adapter::kCc1101);
    s += ".";
    return s;
}

std::string body_jammer() {
    std::string s = "Modes: ";
    for (std::size_t i = 0; i < static_cast<std::size_t>(JamMode::kCount); ++i) {
        if (i) s += ", ";
        s += jam_mode_name(static_cast<JamMode>(i));
    }
    s += ".\nBlue pair: M21 Jam Detect.\n";
    s += adapter_requirement(Adapter::kCc1101);
    s += ".";
    return s;
}

std::string body_fm() {
    std::string s =
        "M239 broadcast 87.5-108.0 MHz. M240 reserved 87.5-87.9. "
        "M242 spectrum.\nM243: ";
    s += fm_ta_note();
    s += "\n";
    s += adapter_requirement(Adapter::kFmTx);
    s += ".";
    return s;
}

std::string body_esb() {
    std::string s =
        "M500 ESB sniffer, M89 128-ch spectrum, M502 MouseJack scan, "
        "M501 replay, M245 MouseJack, M446 TagTinker ESL.\n";
    s += adapter_requirement(Adapter::kNrf24);
    s += ".";
    return s;
}

std::string body_nfc() {
    std::string s =
        "M318: M225 read HF, M226 125 kHz, M227 clone, M228 NDEF, "
        "M229 AmiiboLink, M230 emulate support, M231 write, M232 "
        "erase, M235 emulate, M319 ST25, M321 dictionary (";
    s += std::to_string(rednfc::kMifareDictKeyCount);
    s += " keys), M323 hardnested, M324 parsers (";
    s += std::to_string(rednfc::kNfcParserCount);
    s += "), M512/M514/M515/M516.\n";
    s += adapter_requirement(Adapter::kPn532);
    s += ".";
    return s;
}

std::string body_chameleon() {
    std::string s = "M326 Chameleon Ultra. M327 ops: ";
    for (std::size_t i = 0; i < rednfc::kChameleonOpCount; ++i) {
        if (i) s += ", ";
        s += rednfc::kChameleonOps[i];
    }
    s += ".\n";
    s += adapter_requirement(Adapter::kChameleon);
    s += ".";
    return s;
}

std::string body_tvbgone() {
    std::string s = "M236 power codes, ";
    s += std::to_string(redir::kTvPowerCodeCount);
    s += " brands, encoded live from the protocol tables.\nM317 "
         "dazzler: 38 kHz high-duty (second hold).\n";
    s += adapter_requirement(Adapter::kIr);
    s += ".";
    return s;
}

std::string body_remote() {
    std::string s = "M315 library (SD /ir): ";
    for (std::size_t i = 0; i < redir::kIrCategoryCount; ++i) {
        if (i) s += ", ";
        s += redir::kIrCategories[i].name;
    }
    s += ".\nFlipper .ir files parsed on-device (signals + library "
         "forms, 512 KiB cap, parsed + raw signals).\nM237 receiver, "
         "M238 custom IR, M311 learn mode.\n";
    s += adapter_requirement(Adapter::kIr);
    s += ".";
    return s;
}

std::string body_remote_id() {
    return "M72 Remote-ID TX, flow-step beside M37 FPV Watch. Blue "
           "pair: M109 detection. Own design (upstream proprietary, "
           "inspiration only). Transmit path bench-owed: a confirmed "
           "hold reports that, transmits nothing.";
}

std::string body_fpv_tiers() {
    return "M556, detail element of M37 FPV Watch: per-tier distinct "
           "audio + heartbeat by the strongest lock. Live tier from "
           "the sweep snapshot:";
}

// ------------------------------------------------------------- hubs --

struct HubDef {
    const char *id;
    const char *title;
    Adapter adapter;
    bool bench_only;  // remote_id / fpv_tiers: no adapter TX path
    const char *hold_label;
    const char *hold2_label;
    const char *tx_kind;
    std::string (*body)();
    lv_obj_t *scr = nullptr;
    lv_obj_t *status = nullptr;
    lv_obj_t *extra = nullptr;  // fpv_tiers live tier label
};

HubDef g_hubs[] = {
    {"subghz", "Sub-GHz Capture", Adapter::kCc1101, false,
     "HOLD: Replay last capture", nullptr, "subghz_replay", body_subghz},
    {"jammer", "Jammer Full", Adapter::kCc1101, false,
     "HOLD: Start jammer", nullptr, "jam", body_jammer},
    {"fm_broadcast", "FM Broadcast", Adapter::kFmTx, false,
     "HOLD: Broadcast FM", "HOLD: Hijack Traffic Announcements",
     "fm_tx", body_fm},
    {"esb_mousejack", "ESB & MouseJack", Adapter::kNrf24, false,
     "HOLD: ESB Replay", nullptr, "esb_replay", body_esb},
    {"nfc_toolkit", "NFC Toolkit", Adapter::kPn532, false,
     "HOLD: Emulate tag", nullptr, "nfc_emulate", body_nfc},
    {"chameleon", "Chameleon Ultra", Adapter::kChameleon, false,
     "HOLD: HF/LF scan", nullptr, "chameleon_scan", body_chameleon},
    {"tvbgone", "TV-B-Gone", Adapter::kIr, false,
     "HOLD: TV-B-Gone sweep", "HOLD: IR Dazzler 38kHz",
     "ir_tvbgone", body_tvbgone},
    {"ir_remote", "Universal Remote", Adapter::kIr, false,
     "HOLD: Transmit IR code", nullptr, "ir_tx", body_remote},
    {"remote_id", "Remote-ID TX", Adapter::kCc1101, true,
     "HOLD: Transmit Remote-ID", nullptr, "remote_id_tx", body_remote_id},
    {"fpv_tiers", "FPV Alert Tiers", Adapter::kCc1101, true,
     nullptr, nullptr, "", body_fpv_tiers},
};
constexpr std::size_t kHubCount = sizeof(g_hubs) / sizeof(g_hubs[0]);

void on_tx_confirmed(std::size_t idx, bool second_hold) {
    HubDef &h = g_hubs[idx];
    if (h.status == nullptr) return;
    if (h.bench_only) {
        lv_label_set_text(h.status,
                          "Bench-owed: transmit path not built on this "
                          "board yet - nothing transmitted.");
        return;
    }
    if (action_outcome(adapter_detected(h.adapter)) ==
        ActionOutcome::kQueued) {
        TxRequest req;
        std::snprintf(req.kind, sizeof(req.kind), "%s%s", h.tx_kind,
                      second_hold ? "_alt" : "");
        g_tx_queue.push(req);
        lv_label_set_text(h.status,
                          "Queued for the radio task. Adapter-present "
                          "radio path is bench-owed.");
    } else {
        std::string s = adapter_requirement(h.adapter);
        s += ". Adapter not detected - nothing transmitted.";
        lv_label_set_text(h.status, s.c_str());
    }
}

template <std::size_t N>
void hold_cb() { on_tx_confirmed(N, false); }
template <std::size_t N>
void hold2_cb() { on_tx_confirmed(N, true); }

void back_cb(lv_event_t *) {
    lv_obj_t *red = feature_screen("red");
    if (red != nullptr) lv_scr_load(red);
}
void back_to_subghz_cb(lv_event_t *) {
    lv_obj_t *s = feature_screen("subghz");
    if (s != nullptr) lv_scr_load(s);
}
void goto_remote_id_cb(lv_event_t *) {
    lv_obj_t *s = feature_screen("remote_id");
    if (s != nullptr) lv_scr_load(s);
}
void goto_fpv_tiers_cb(lv_event_t *) {
    lv_obj_t *s = feature_screen("fpv_tiers");
    if (s != nullptr) lv_scr_load(s);
}

template <std::size_t N>
void tile_cb(lv_event_t *) {
    if (g_hubs[N].scr != nullptr) lv_scr_load(g_hubs[N].scr);
}

template <std::size_t N>
void build_hub() {
    HubDef &h = g_hubs[N];
    h.scr = lv_obj_create(nullptr);
    style_screen(h.scr);
    const bool detail = std::strcmp(h.id, "remote_id") == 0 ||
                        std::strcmp(h.id, "fpv_tiers") == 0;
    make_header(h.scr, h.title, kColRed,
                detail ? back_to_subghz_cb : back_cb);

    lv_obj_t *body = lv_label_create(h.scr);
    lv_label_set_text(body, h.body().c_str());
    lv_obj_set_style_text_font(body, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(body, C(kColText), 0);
    lv_obj_set_pos(body, 10, 48);
    lv_obj_set_width(body, 220);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);

    if (std::strcmp(h.id, "subghz") == 0) {
        lv_obj_t *b1 = make_button(h.scr, "Remote-ID TX (M72)",
                                   goto_remote_id_cb);
        lv_obj_set_pos(b1, 10, 178);
        lv_obj_set_size(b1, 220, 30);
        lv_obj_t *b2 = make_button(h.scr, "FPV alert tiers (M556)",
                                   goto_fpv_tiers_cb);
        lv_obj_set_pos(b2, 10, 212);
        lv_obj_set_size(b2, 220, 30);
    }
    if (std::strcmp(h.id, "fpv_tiers") == 0) {
        h.extra = lv_label_create(h.scr);
        lv_label_set_text(h.extra, "tier: none (no sweep yet)");
        lv_obj_set_style_text_font(h.extra, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(h.extra, C(kColAmber), 0);
        lv_obj_set_pos(h.extra, 10, 150);
        lv_obj_set_width(h.extra, 220);
        lv_label_set_long_mode(h.extra, LV_LABEL_LONG_WRAP);
        return;
    }
    h.status = lv_label_create(h.scr);
    lv_label_set_text(h.status, "hold to confirm - a tap does nothing");
    lv_obj_set_style_text_font(h.status, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(h.status, C(kColMuted), 0);
    lv_obj_set_width(h.status, 220);
    lv_label_set_long_mode(h.status, LV_LABEL_LONG_WRAP);

    const bool two = h.hold2_label != nullptr;
    if (std::strcmp(h.id, "subghz") == 0) {
        lv_obj_set_pos(h.status, 10, 246);
        lv_obj_t *hold = hold_confirm_create(h.scr, h.hold_label, 1200,
                                             hold_cb<N>);
        lv_obj_set_size(hold, 220, 40);
        lv_obj_set_pos(hold, 10, 276);
        return;
    }
    lv_obj_set_pos(h.status, 10, two ? 158 : 208);
    lv_obj_t *hold = hold_confirm_create(h.scr, h.hold_label, 1200,
                                         hold_cb<N>);
    lv_obj_set_size(hold, 220, 44);
    lv_obj_set_pos(hold, 10, two ? 208 : 260);
    if (two) {
        lv_obj_t *hold2 = hold_confirm_create(h.scr, h.hold2_label, 1200,
                                              hold2_cb<N>);
        lv_obj_set_size(hold2, 220, 44);
        lv_obj_set_pos(hold2, 10, 262);
    }
}

// Poll: refresh the M556 live tier from the FPV producer snapshot
// (consume-only; fpv_watch is another lane's landed code).
void redrf_poll_cb(lv_timer_t *) {
    HubDef &h = g_hubs[9];  // fpv_tiers
    if (h.scr == nullptr || h.extra == nullptr || lv_scr_act() != h.scr)
        return;
    if (!fpv_watch_sweep_done()) {
        lv_label_set_text(h.extra, "tier: sweeping...");
        return;
    }
    FpvLock locks[8];
    const std::size_t n = fpv_watch_snapshot(locks, 8);
    if (n == 0) {
        lv_label_set_text(h.extra, "tier: none (no locks)");
        return;
    }
    uint8_t strongest = 0;
    for (std::size_t i = 0; i < n; ++i)
        if (locks[i].rssi_pct > strongest) strongest = locks[i].rssi_pct;
    TierAlert t = fpv_tier_for_rssi(strongest);
    char buf[128];
    std::snprintf(buf, sizeof(buf),
                  "tier %d (%s): beep %u Hz %u ms, heartbeat %u ms",
                  t.tier, t.name, t.beep_hz, t.beep_ms, t.heartbeat_ms);
    lv_label_set_text(h.extra, buf);
}

// Tiles: assignment order = NAVIGATION-ASSIGNMENTS sequence x10
// slots continuing the Red grid (ATM 10, Camera 20, FPV 30,
// Overwatch 40, Replay Lab 60): M105 70, M222 80, M236 90,
// M239 100, M315 110, M318 120, M326 130, M500 140.
const FeatureTile kTiles[] = {
    {"Sub-GHz Capture", "working", tile_cb<0>, false, FEATURE_GRID_RED, 70},
    {"Jammer Full", "working", tile_cb<1>, false, FEATURE_GRID_RED, 80},
    {"TV-B-Gone", "working", tile_cb<6>, false, FEATURE_GRID_RED, 90},
    {"FM Broadcast", "working", tile_cb<2>, false, FEATURE_GRID_RED, 100},
    {"Universal Remote", "working", tile_cb<7>, false, FEATURE_GRID_RED, 110},
    {"NFC Toolkit", "working", tile_cb<4>, false, FEATURE_GRID_RED, 120},
    {"Chameleon Ultra", "working", tile_cb<5>, false, FEATURE_GRID_RED, 130},
    {"ESB & MouseJack", "working", tile_cb<3>, false, FEATURE_GRID_RED, 140},
};
const ScreenDef kScreens[] = {
    {"subghz", &g_hubs[0].scr, build_hub<0>},
    {"jammer", &g_hubs[1].scr, build_hub<1>},
    {"fm_broadcast", &g_hubs[2].scr, build_hub<2>},
    {"esb_mousejack", &g_hubs[3].scr, build_hub<3>},
    {"nfc_toolkit", &g_hubs[4].scr, build_hub<4>},
    {"chameleon", &g_hubs[5].scr, build_hub<5>},
    {"tvbgone", &g_hubs[6].scr, build_hub<6>},
    {"ir_remote", &g_hubs[7].scr, build_hub<7>},
    {"remote_id", &g_hubs[8].scr, build_hub<8>},
    {"fpv_tiers", &g_hubs[9].scr, build_hub<9>},
};
const PollDef kPolls[] = {
    {"redrf", redrf_poll_cb, 500},
};
const FeatureModule kRedRfModule = {
    "redrf", kTiles, CTF_ARRAY_LEN(kTiles),
    kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls),
    nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kRedRfModule);

}  // namespace
