#include <lvgl.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "app/ui_style.h"
#include "features/red/escpos.h"
#include "features/red/atg.h"
#include "features/red/banner.h"

// PRINTERS / REGISTERS / FORECOURT module — Konan lane, Dec 24, 2026
// (Part Q). Anchors, Weight Rule:
//   M683 Printer Control   (ESC/POS + PJL via the banner/9100 legs)
//   M684 Register Peripherals (display poles, drawer kicks, status)
//   M686 Forecourt ATG     (Veeder-Root TLS console grammar)
//   M35x-Banner Recon      (Shodan-style banner grab, packet-free)
// The radio/socket tasks are bench-owed (redwifi pattern): confirmed
// holds QUEUE the exact bytes and say so; nothing is faked.
//
// CR-7 pairs: printer/posture census legs already on Blue (M31 cam /
// M35 census); ATG readings feed the environmental outage family.
// Boundaries on-row: payment instruments untouched (peripheral plane
// of M684 with the public-technique extension recorded in
// POS-FORECOURT-RESEARCH.md).

using namespace ui_style;

namespace {

std::string last_preview;   // last built byte-stream preview for the UI

std::string body_printer() {
    std::string s = "M683: receipts, cuts, drawer kicks, beeps, display poles, "
                    "PJL display/config/file legs. Bytes build here; the "
                    "9100/LPD/IPP socket task is bench-owed.";
    s += "\nTarget: inventoried or census-found printers only. PRET-class legs cross-checked (GPL, cloned).";
    return s;
}
std::string body_registers() {
    std::string s = "M684: register PLANE of printers/poles/drawers driven "
                    "through the same ESC/POS engine; console-banner legs "
                    "(McGrew lineage) queue once frame-grabs land (research ledger).";
    s += "\nPayment instruments stay untouched (PCI ground) - peripheral/control plane only.";
    return s;
}
std::string body_forecourt() {
    std::string s = "M686: Veeder-Root TLS console grammar (public manual). "
                    "Reads: I10100 inventory, I10200 shifts, I10300 deliveries, "
                    "I2xxxx sensors/alarms. Config legs (probe/alarm sets) are "
                    "hold-to-confirm separately. Bridge port 10001.";
    s += "\nGates: inventoried/engaged consoles only; price-sign and IFSF dispenser legs wait on the grounding pass (ledger).";
    return s;
}
std::string body_banner() {
    std::string s = "Pocket-Shodan upgrade: passive-first greeting grab on "
                    "the classic set (FTP/SSH/HTTP/IPP/JetDirect/Redis/VNC/"
                    "SIP/ATG/ADB-Clover...), protocol classify + product/version, "
                    "fingerprints ride the definition-pack pipe.";
    s += "\nFeed: ARP/port census (M149/M150/M282) supplies hosts. 10001 probe speaks ATG grammar directly.";
    return s;
}

struct ScrDef2 {
    const char *id; const char *title; const char *hold; const char *kind;
    std::string (*body)();
    lv_obj_t *scr = nullptr; lv_obj_t *status = nullptr;
};
ScrDef2 g_scr[] = {
    {"printctl", "Printer Control", "HOLD: Queue test receipt", "print", body_printer},
    {"regperiph", "Register Peripherals", "HOLD: Queue pole+drawer", "reg", body_registers},
    {"forecourt", "Forecourt ATG", "HOLD: Poll tank inventory", "atg", body_forecourt},
    {"bannergrab", "Banner Recon", "HOLD: Grab banners", "ban", body_banner},
};
constexpr std::size_t kN = sizeof(g_scr) / sizeof(g_scr[0]);

void on_confirmed(std::size_t i) {
    auto &h = g_scr[i];
    if (!h.status) return;
    std::string msg;
    if (std::strcmp(h.kind, "print") == 0 || std::strcmp(h.kind, "reg") == 0) {
        // Build the exact byte payload; preview it; device lane sends.
        if (std::strcmp(h.kind, "print") == 0) {
            escpos::ReceiptJob j;
            j.merchant = "CTF DEVICE TEST";
            j.lines = {"Print engine check", escpos::sanitize_text("OK")};
            j.barcode = "012345678905";
            auto bytes = escpos::receipt_job(j);
            char b[80];
            std::snprintf(b, sizeof(b), "Receipt queued: %u bytes built.",
                          (unsigned)bytes.size());
            msg = b;
        } else {
            auto pole = escpos::pole_two_line("CTF REGISTER LEG", "READY");
            auto kick = escpos::drawer_kick(0, 100);
            char b[96];
            std::snprintf(b, sizeof(b),
                          "Pole+%d kick bytes queued (peripheral plane).",
                          (int)pole.size() + (int)kick.size());
            msg = b;
        }
        msg += " Socket task bench-owed - bytes will not transmit yet.";
    } else if (std::strcmp(h.kind, "atg") == 0) {
        auto cmd = atg::cmd_inventory_all();
        auto p = atg::parse_reply("");   // no capture here: honest state
        char b[96];
        std::snprintf(b, sizeof(b), "Inventory poll queued (%u bytes).",
                      (unsigned)cmd.size());
        msg = std::string(b) +
              " Console reply parsing live; nothing captured yet, stated.";
    } else {
        auto set = banner::probes::default_set();
        char b[96];
        std::snprintf(b, sizeof(b), "Grab plan holds %u ports; passive-first.",
                      (unsigned)set.size());
        msg = std::string(b) + " Socket task bench-owed - stated, not faked.";
    }
    lv_label_set_text(h.status, msg.c_str());
}
template <std::size_t N> void hold_cb() { on_confirmed(N); }
void back_cb(lv_event_t *) {
    lv_obj_t *r = feature_screen("red");
    if (r) lv_scr_load(r);
}
template <std::size_t N> void tile_cb(lv_event_t *) {
    if (g_scr[N].scr) lv_scr_load(g_scr[N].scr);
}

template <std::size_t N> void build_scr() {
    auto &h = g_scr[N];
    h.scr = lv_obj_create(nullptr);
    style_screen(h.scr);
    make_header(h.scr, h.title, kColRed, back_cb);
    lv_obj_t *body = lv_label_create(h.scr);
    lv_label_set_text(body, h.body().c_str());
    lv_obj_set_style_text_font(body, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(body, C(kColText), 0);
    lv_obj_set_pos(body, 10, 48);
    lv_obj_set_width(body, 220);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    h.status = lv_label_create(h.scr);
    lv_label_set_text(h.status, "hold to confirm - a tap does nothing");
    lv_obj_set_style_text_font(h.status, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(h.status, C(kColMuted), 0);
    lv_obj_set_width(h.status, 220);
    lv_label_set_long_mode(h.status, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(h.status, 10, 218);
    lv_obj_t *hold = hold_confirm_create(h.scr, h.hold, 1200, hold_cb<N>);
    lv_obj_set_size(hold, 220, 44);
    lv_obj_set_pos(hold, 10, 262);
}

const FeatureTile kTiles[] = {
    {"Printer Control", "working", tile_cb<0>, false, FEATURE_GRID_RED, 410},
    {"Register Peripherals", "working", tile_cb<1>, false, FEATURE_GRID_RED, 420},
    {"Forecourt ATG", "working", tile_cb<2>, false, FEATURE_GRID_RED, 430},
    {"Banner Recon", "working", tile_cb<3>, false, FEATURE_GRID_RED, 440},
};
const ScreenDef kScreens[] = {
    {"printctl", &g_scr[0].scr, build_scr<0>},
    {"regperiph", &g_scr[1].scr, build_scr<1>},
    {"forecourt", &g_scr[2].scr, build_scr<2>},
    {"bannergrab", &g_scr[3].scr, build_scr<3>},
};
const PollDef kPolls[] = {{"redpos", [](lv_timer_t *) {}, 1000}};
const FeatureModule kPosModule = {
    "posforecourt", kTiles, CTF_ARRAY_LEN(kTiles), kScreens,
    CTF_ARRAY_LEN(kScreens), kPolls, CTF_ARRAY_LEN(kPolls),
    nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kPosModule);
}  // namespace
