// Lane 4 (Part L) registry adapter — the ONLY LVGL file in this lane.
// Engines live LVGL-free beside it (cellular_detect / node_link /
// lidar_map / companion_radio / beacon_response / evil_enterprise /
// wired_eth); this file wires them to their navigation homes per
// docs/NAVIGATION-ASSIGNMENTS.md:
//   M442+M625 Blue Airwaves tile "Cellular Scan" (M625 is the detail
//     element inside this view; its alerts also surface via M20)
//   M626 Tools Comms & Mesh tile "Companion Node" (M627 is a section
//     of this screen — a flow-step of the node, per assignments)
//   M628 Red Cameras tile "LiDAR Mapper"
//   M630 Red Wi-Fi Attacks tile "Tri-Band Recon" (M631 is platform:
//     its role/degraded state renders inside this screen; M632 is a
//     flow-step of the M125 beacon flow and M633 of the M408 Evil
//     Twin flow — their engine state renders as sections here until
//     those flows' own screens claim them at merge)
//   M634 Red Routers & Networks tile "Wired Ethernet"
// Adapter-gated sub-features follow the Adapter Detection & Gray-Out
// Rule: visible, grayed, labeled in general sensor-type words only.

#include <lvgl.h>

#include <cstdio>
#include <cstring>

#include "app/feature_registry.h"
#include "app/ui_style.h"
#include "features/blue/cellular_detect.h"
#include "features/red/beacon_response.h"
#include "features/red/companion_radio.h"
#include "features/red/evil_enterprise.h"
#include "features/red/lidar_map.h"
#include "features/red/wired_eth.h"
#include "features/tools/node_link.h"

namespace {

lv_obj_t *g_return = nullptr;

struct PartLScreen {
    lv_obj_t *scr = nullptr;
    lv_obj_t *body = nullptr;
    lv_obj_t *sub[3] = {};
    void (*fmt)(char *, std::size_t) = nullptr;
    // Sub-feature rows: text + gate (true = adapter present / live).
    const char *sub_label[3] = {};
    bool (*sub_live[3])() = {};
    const char *sub_needs[3] = {};  // general-words label when grayed
};

void back_cb(lv_event_t *e) {
    (void)e;
    if (g_return) lv_scr_load(g_return);
}
void refresh(PartLScreen &s) {
    if (!s.scr) return;
    char buf[512];
    s.fmt(buf, sizeof(buf));
    if (s.body) lv_label_set_text(s.body, buf);
    for (int i = 0; i < 3; ++i) {
        if (!s.sub[i] || !s.sub_label[i]) continue;
        const bool live = s.sub_live[i] && s.sub_live[i]();
        char line[128];
        if (live)
            std::snprintf(line, sizeof(line), "%s", s.sub_label[i]);
        else
            std::snprintf(line, sizeof(line), "%s — %s", s.sub_label[i], s.sub_needs[i]);
        lv_label_set_text(s.sub[i], line);
        lv_obj_set_style_text_color(s.sub[i],
                                    ui_style::C(live ? ui_style::kColSub : ui_style::kColMuted), 0);
    }
}

void build_screen(PartLScreen &s, const char *title, uint32_t dot) {
    s.scr = lv_obj_create(nullptr);
    ui_style::style_screen(s.scr);
    ui_style::make_header(s.scr, title, dot, back_cb);
    s.body = ui_style::make_label(s.scr, "", ui_style::kColText);
    lv_obj_set_width(s.body, 300);
    lv_obj_align(s.body, LV_ALIGN_TOP_LEFT, 10, 56);
    int y = 150;
    for (int i = 0; i < 3; ++i) {
        if (!s.sub_label[i]) continue;
        s.sub[i] = ui_style::make_label(s.scr, "", ui_style::kColSub);
        lv_obj_set_width(s.sub[i], 300);
        lv_obj_align(s.sub[i], LV_ALIGN_TOP_LEFT, 10, y);
        y += 34;
    }
    refresh(s);
}

void go(PartLScreen &s, lv_event_t *) {
    g_return = lv_scr_act();
    refresh(s);
    lv_scr_load(s.scr);
}

// ---- formatters ----
void fmt_cellular(char *b, std::size_t n) {
    char det[128];
    cell_detect_summary(det, sizeof(det));
    std::snprintf(b, n,
                  "Cellular Scan (receive-only)\n%s\nPer-check status shows flagged / "
                  "clear / no data —\na check a lane cannot feed is never shown clear.",
                  det);
}
void fmt_node(char *b, std::size_t n) {
    char dns[128];
    dns_summary(dns, sizeof(dns));
    std::snprintf(b, n, "Companion Node\nProvisioning gate: identify -> backup ->\ncalibration verified -> flash.\n%s",
                  dns);
}
void fmt_lidar(char *b, std::size_t n) { lidar_summary(b, n); }
void fmt_triband(char *b, std::size_t n) {
    char head[160];
    radio_summary(head, sizeof(head));
    char cov[160];
    radio_coverage_summary(cov, sizeof(cov));
    char br[128];
    br_summary(br, sizeof(br));
    char ent[128];
    ent_summary(ent, sizeof(ent));
    std::snprintf(b, n, "%s\n%s\n%s\n%s", head, cov, br, ent);
}
void fmt_wired(char *b, std::size_t n) { weth_summary(b, n); }

// ---- gates (adapter detection) ----
bool gate_node() { return node_present(); }
bool gate_lidar() { return lidar_sensor_present(); }
bool gate_band5() { return radio_band_available(BAND_5); }
bool gate_band6() { return radio_band_available(BAND_6); }
bool gate_wired() { return weth_adapter_present(); }
bool gate_dns() { return node_present(); }
bool gate_cell_pair() { return cell_detect_tower_count() > 0; }

PartLScreen g_cellular{};
// M625 is a detail element, not a tile: it rides the M442 view.
PartLScreen g_node{};
PartLScreen g_lidar{};
PartLScreen g_triband{};
PartLScreen g_wired{};

void build_cellular() { build_screen(g_cellular, "Cellular Scan", ui_style::kColBlue); }
void build_node() { build_screen(g_node, "Companion Node", ui_style::kColBlue); }
void build_lidar() { build_screen(g_lidar, "LiDAR Mapper", ui_style::kColRed); }
void build_triband() { build_screen(g_triband, "Tri-Band Recon", ui_style::kColRed); }
void build_wired() { build_screen(g_wired, "Wired Ethernet", ui_style::kColRed); }

void go_cellular_cb(lv_event_t *e) { go(g_cellular, e); }
void go_node_cb(lv_event_t *e) { go(g_node, e); }
void go_lidar_cb(lv_event_t *e) { go(g_lidar, e); }
void go_triband_cb(lv_event_t *e) { go(g_triband, e); }
void go_wired_cb(lv_event_t *e) { go(g_wired, e); }

void poll_cb(lv_timer_t *) {
    refresh(g_cellular);
    refresh(g_node);
    refresh(g_lidar);
    refresh(g_triband);
    refresh(g_wired);
}

const FeatureTile kTiles[] = {
    {"Cellular Scan", "working", go_cellular_cb, false, FEATURE_GRID_BLUE, 6250},
    {"Companion Node", "working", go_node_cb, false, FEATURE_GRID_TOOLS, 6260},
    {"LiDAR Mapper", "working", go_lidar_cb, false, FEATURE_GRID_RED, 6280},
    {"Tri-Band Recon", "working", go_triband_cb, false, FEATURE_GRID_RED, 6300},
    {"Wired Ethernet", "working", go_wired_cb, false, FEATURE_GRID_RED, 6340},
};

const ScreenDef kScreens[] = {
    {"cellular", &g_cellular.scr, build_cellular},
    {"node", &g_node.scr, build_node},
    {"lidar", &g_lidar.scr, build_lidar},
    {"triband", &g_triband.scr, build_triband},
    {"wired_eth", &g_wired.scr, build_wired},
};

const PollDef kPolls[] = {
    {"partl_refresh", poll_cb, 1000},
};

const FeatureModule kPartLModule = {
    "partl", kTiles, CTF_ARRAY_LEN(kTiles),
    kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls),
    nullptr, 0, nullptr, 0,
};

struct PartLInit {
    PartLInit() {
        g_cellular.fmt = fmt_cellular;
        g_cellular.sub_label[0] = "IMSI-catcher checks (attached sensor lane)";
        g_cellular.sub_live[0] = gate_cell_pair;
        g_cellular.sub_needs[0] = "needs a cellular sensor feed";
        g_node.fmt = fmt_node;
        g_node.sub_label[0] = "DNS filtering service (on the node)";
        g_node.sub_live[0] = gate_dns;
        g_node.sub_needs[0] = "needs the companion node";
        g_node.sub_label[1] = "Cellular failover for alerts";
        g_node.sub_live[1] = gate_node;
        g_node.sub_needs[1] = "needs the companion node";
        g_lidar.fmt = fmt_lidar;
        g_lidar.sub_label[0] = "Point-cloud mapping";
        g_lidar.sub_live[0] = gate_lidar;
        g_lidar.sub_needs[0] = "needs a LiDAR sensor";
        g_lidar.sub_label[1] = "Proximity sonar";
        g_lidar.sub_live[1] = gate_lidar;
        g_lidar.sub_needs[1] = "needs a LiDAR sensor";
        g_triband.fmt = fmt_triband;
        g_triband.sub_label[0] = "5 GHz recon";
        g_triband.sub_live[0] = gate_band5;
        g_triband.sub_needs[0] = "needs a dual-band radio sensor";
        g_triband.sub_label[1] = "6 GHz recon";
        g_triband.sub_live[1] = gate_band6;
        g_triband.sub_needs[1] = "needs a tri-band radio sensor";
        g_wired.fmt = fmt_wired;
        g_wired.sub_label[0] = "Network mapping / host scan";
        g_wired.sub_live[0] = gate_wired;
        g_wired.sub_needs[0] = "needs a wired network adapter";
    }
};
PartLInit g_partl_init;

}  // namespace

CTF_REGISTER_MODULE(kPartLModule);
