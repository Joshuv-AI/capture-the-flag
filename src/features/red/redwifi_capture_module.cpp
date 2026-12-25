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
#include "features/red/redwifi_adapter.h"
#include "features/red/wifi_attacks.h"

// Red Wi-Fi CAPTURE module — Konan lane, Dec 24, 2026. Owns the
// Capture family anchors the parallel Red wave does not:
//   M90 Packet Monitor (PCAP-to-SD, 802.11 linktype)
//   M91 + M581 Handshake Capture (PMKID/M1+M2 accumulate ->
//        HCCAPX v4 -> Hashcat mode 22000 export)
// The M104/M125 attack tiles live in the parallel lane's module
// (wifi_frames builders); this module consumes their redwifi_adapter
// contract and IMPLEMENTS it here (WifiQueue + availability + sim
// hooks), so the two modules link as one unit instead of colliding.
//
// CR-7 Blue pairs: M20/M22 handshake-against-you detection, M285 WPS
// detection. Honest-state rules: nothing captured = export refuses
// with the reason stated; no radio path = arm holds queue nothing and
// says so; never a fake positive.

using namespace ui_style;
using namespace redwifi;
using redwifi_adapter::WifiQueue;
using redwifi_adapter::WifiRequest;

// ------------------------------------------------------------------
// redwifi_adapter IMPLEMENTATION (the contract their redwifi_adapter.h
// declares; exactly one TU defines these).
namespace redwifi_adapter {
bool WifiQueue::push(const WifiRequest &req) {
    if (count_ >= kCapacity) { ++dropped_; return false; }
    buf_[(head_ + count_) % kCapacity] = req; ++count_; return true;
}
bool WifiQueue::pop(WifiRequest &out) {
    if (count_ == 0) return false;
    out = buf_[head_]; head_ = (head_ + 1) % kCapacity; --count_; return true;
}
#ifdef CTF_HOST_TEST
static bool g_sim_wifi = false;
static bool g_sim_capture = false;
void sim_set_wifi_available(bool p) { g_sim_wifi = p; }
void sim_set_capture_running(bool p) { g_sim_capture = p; }
bool wifi_available() { return g_sim_wifi; }
bool capture_running() { return g_sim_capture; }
#else
bool wifi_available() { return false; }   // bench-owed; never fake positive
bool capture_running() { return false; }
#endif
}  // namespace redwifi_adapter

namespace redwifi_adapter {
// Shared TX queue accessor: redwifi_module (attacks) and this capture
// module submit through one queue. Definition lives HERE (exactly one
// TU owns the storage).
WifiQueue &shared_tx_queue() {
    static WifiQueue q;
    return q;
}
}  // namespace redwifi_adapter

namespace {

WifiQueue &g_wq = redwifi_adapter::shared_tx_queue();
HandshakeAccumulator g_acc;              // device lane binds the analyzer
std::vector<uint8_t> g_staged_hccapx;    // ready for verified-write export

std::string body_monitor() {
    std::string s = "M90 promiscuous capture to PCAP (linktype 105) on SD. "
                    "Records ride LogStore verified-write exports; ring capped.";
    s += "\nBlue pair: M22 capture-against-you detection. Nothing captured = empty export, stated.";
    return s;
}
std::string body_handshake() {
    std::string s = "M91 handshake capture + M581 HCCAPX v4 export (Hashcat 22000). "
                    "Pairs M1 (ANonce) + M2 (SNonce+MIC) - your own AP only. "
                    "Second hold exports once paired.";
    s += "\nBlue pair: M20/M22. WPS counterpart: Blue M285 detection.";
    return s;
}

struct ScrDef2 {
    const char *id; const char *title; const char *hold; const char *kind;
    std::string (*body)();
    lv_obj_t *scr = nullptr; lv_obj_t *status = nullptr;
};
ScrDef2 g_scr[] = {
    {"wifi_pcap", "Packet Monitor", "HOLD: Arm PCAP capture", "pcap", body_monitor},
    {"wifi_hs", "Handshake Capture", "HOLD: Arm / export", "hs", body_handshake},
};
constexpr std::size_t kN = sizeof(g_scr) / sizeof(g_scr[0]);

std::string hs_state_line() {
    const Hccapx *hx = g_acc.result();
    if (hx == nullptr) {
        return std::string(g_acc.have_m1
                               ? "M1 only - waiting on M2 of your own AP."
                               : "Nothing captured yet - arm and pair your own AP.");
    }
    return "Paired (M1+M2). EAPOL " + std::to_string(hx->eapol_len) +
           "B buffered - HOLD to export.";
}

void on_confirmed(std::size_t i) {
    auto &h = g_scr[i];
    if (!h.status) return;
    std::string msg;
    if (std::strcmp(h.kind, "hs") == 0 && g_acc.result() != nullptr) {
        // Paired: the hold exports.
        const Hccapx *hx = g_acc.result();
        g_staged_hccapx = hccapx_serialize(*hx);
        if (g_staged_hccapx.empty()) {
            msg = "Serialize refused - oversized capture data, nothing exported.";
        } else {
            WifiRequest req{};
            std::snprintf(req.kind, sizeof(req.kind), "hs_export");
            req.frames = static_cast<uint32_t>(g_staged_hccapx.size());
            g_wq.push(req);
            msg = "HCCAPX v4 staged (" + std::to_string(g_staged_hccapx.size()) +
                  "B) - export queued for verified write.";
        }
    } else if (!redwifi_adapter::wifi_available()) {
        msg = "Wi-Fi path bench-owed / not available - nothing armed, nothing captured.";
    } else {
        WifiRequest req{};
        std::snprintf(req.kind, sizeof(req.kind), "%s", h.kind);
        req.frames = 0;
        g_wq.push(req);
        msg = std::strcmp(h.kind, "pcap") == 0
                  ? "PCAP capture armed - analyzer feeds records."
                  : "Handshake capture armed - waiting on M1 of your own AP.";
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
    std::string init = std::strcmp(h.kind, "hs") == 0 ? hs_state_line()
                                                      : std::string("hold to confirm - a tap does nothing");
    lv_label_set_text(h.status, init.c_str());
    lv_obj_set_style_text_font(h.status, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(h.status, C(kColMuted), 0);
    lv_obj_set_width(h.status, 220);
    lv_label_set_long_mode(h.status, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(h.status, 10, 218);
    lv_obj_t *hold = hold_confirm_create(h.scr, h.hold, 1200, hold_cb<N>);
    lv_obj_set_size(hold, 220, 44);
    lv_obj_set_pos(hold, 10, 262);
}

void cap_poll(lv_timer_t *) {
    if (g_scr[1].scr && lv_scr_act() == g_scr[1].scr && g_scr[1].status) {
        std::string line = hs_state_line();
        lv_label_set_text(g_scr[1].status, line.c_str());
    }
}

const FeatureTile kTiles[] = {
    {"Packet Monitor", "working", tile_cb<0>, false, FEATURE_GRID_RED, 260},
    {"Handshake Capture", "working", tile_cb<1>, false, FEATURE_GRID_RED, 270},
};
const ScreenDef kScreens[] = {
    {"wifi_pcap", &g_scr[0].scr, build_scr<0>},
    {"wifi_hs", &g_scr[1].scr, build_scr<1>},
};
const PollDef kPolls[] = {{"redwificap", cap_poll, 500}};
const FeatureModule kWifiCaptureModule = {
    "wificapture", kTiles, CTF_ARRAY_LEN(kTiles), kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls), nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kWifiCaptureModule);
}  // namespace
