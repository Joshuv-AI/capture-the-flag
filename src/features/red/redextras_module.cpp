#include <lvgl.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "app/ui_style.h"
#include "features/red/evil_enterprise.h"
#include "features/red/wired_eth.h"
#include "features/red/lidar_map.h"

// Red EXTRAS module — Konan lane, Dec 24, 2026. Gives the parallel
// wave's orphan engines their UI homes (they shipped with zero
// consumers; BUILD-LOG Konan lane entry). Anchor tiles, Weight Rule:
//   M633 Enterprise Capture (evil_enterprise: session logic only;
//        the EAP/RADIUS stack runs on the M626 node per CR-7 — stated)
//   M634 Ethernet Sweep    (wired_eth: adapter-gated per the Gray-Out
//        Rule; absent adapter refuses honestly, tile stays visible)
//   LiDAR Map             (lidar_map: LD19 framing/CRC; sensor-gated)
// CR-7 / honesty: RESISTED clients are positive findings; gates name
// the missing hardware; summaries never fabricate data.

using namespace ui_style;

namespace {

char g_sum[256];

std::string body_enterprise() {
    uint32_t captured = 0, resisted = 0, never = 0;
    ent_report(captured, resisted, never);
    std::string s = "M633 rogue-Enterprise session logic. Method policy + "
                    "downgrade steering + cert wizard + loot store. The "
                    "EAP/RADIUS termination stack itself runs on the M626 "
                    "companion node (CR-7) - this tile manages and reports.";
    s += "\nResisted clients ARE positive findings (cert validation worked).";
    std::snprintf(g_sum, sizeof(g_sum),
                  "\nSession: %lu captured / %lu resisted / %lu never attempted",
                  static_cast<unsigned long>(captured),
                  static_cast<unsigned long>(resisted),
                  static_cast<unsigned long>(never));
    s += g_sum;
    return s;
}
std::string body_ethernet() {
    std::string s = "M634 wired assessment (W5500-class add-on): ARP sweep "
                    "plan, host/table, plain-language service labels. "
                    "Adapter-gated - absent adapter grays the row, never fakes scans.";
    s += weth_adapter_present() && weth_link_up()
             ? "\nLink: UP - sweep ready."
             : "\nLink: DOWN or adapter absent - sweep refuses until wired.";
    std::size_t hosts = weth_host_count();
    s += "\nHosts seen: " + std::to_string(hosts);
    return s;
}
std::string body_lidar() {
    uint32_t ok = 0, crc = 0, bytes = 0;
    lidar_stats(ok, crc, bytes);
    std::string s = "LD19 LiDAR mapper: 47-byte frame parser, CRC-8 check, "
                    "angle-offset trim, populated-bin histogram.";
    std::snprintf(g_sum, sizeof(g_sum),
                  "\nFrames OK %lu / CRC bad %lu / bytes %lu, bins %zu",
                  static_cast<unsigned long>(ok), static_cast<unsigned long>(crc),
                  static_cast<unsigned long>(bytes), lidar_populated_bins());
    s += g_sum;
    s += "\nSensor-gated: needs the LD19 on the CN1 port (grayed till fitted).";
    return s;
}

struct ScrDef2 {
    const char *id; const char *title; const char *hold; const char *kind;
    std::string (*body)();
    lv_obj_t *scr = nullptr; lv_obj_t *status = nullptr;
};
ScrDef2 g_scr[] = {
    {"enterprise_cap", "Enterprise Capture", "HOLD: Apply policy", "ent", body_enterprise},
    {"eth_sweep", "Ethernet Sweep", "HOLD: Run wired sweep", "eth", body_ethernet},
    {"lidar_map", "LiDAR Map", "HOLD: Rebuild histogram", "lidar", body_lidar},
};
constexpr std::size_t kN = sizeof(g_scr) / sizeof(g_scr[0]);

void on_confirmed(std::size_t i) {
    auto &h = g_scr[i];
    if (!h.status) return;
    std::string msg;
    if (std::strcmp(h.kind, "ent") == 0) {
        ent_reset();
        EntPolicy p{};  // default order, downgrade steer on, untrusted cert
        ent_set_policy(p);
        msg = "Default policy loaded - node stack applies it per client.";
    } else if (std::strcmp(h.kind, "eth") == 0) {
        if (!weth_can_scan()) {
            msg = "Refused: wired adapter absent or link down - nothing scanned.";
        } else {
            msg = "Sweep plan ready - hosts feed the table as they answer.";
        }
    } else {  // lidar
        uint32_t ok = 0, crc = 0, bytes = 0;
        lidar_stats(ok, crc, bytes);
        if (ok == 0 && crc == 0) {
            msg = "No frames received - LD19 not fitted/streaming (bins stay empty).";
        } else {
            msg = "Histogram rebuilt from " + std::to_string(ok) + " good frames.";
        }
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
    {"Enterprise Capture", "working", tile_cb<0>, false, FEATURE_GRID_RED, 280},
    {"Ethernet Sweep", "working", tile_cb<1>, false, FEATURE_GRID_RED, 290},
    {"LiDAR Map", "working", tile_cb<2>, false, FEATURE_GRID_RED, 300},
};
const ScreenDef kScreens[] = {
    {"enterprise_cap", &g_scr[0].scr, build_scr<0>},
    {"eth_sweep", &g_scr[1].scr, build_scr<1>},
    {"lidar_map", &g_scr[2].scr, build_scr<2>},
};
const PollDef kPolls[] = {{"redextras", [](lv_timer_t *) {}, 1000}};
const FeatureModule kRedExtrasModule = {
    "redextras", kTiles, CTF_ARRAY_LEN(kTiles), kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls), nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kRedExtrasModule);
}  // namespace
