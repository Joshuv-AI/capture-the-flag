#include <lvgl.h>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include "app/feature_registry.h"
#include "app/hold_confirm.h"
#include "app/ui_style.h"
#include "features/red/lan_attacks.h"
#include "features/red/redlan_adapter.h"

// Red LAN module — LAN & Network family (37 rows incl. M34).
// Anchor tiles only (Weight Rule): M35 Pocket Shodan, M82 Responder &
// Poison, M83 SMB Explorer, M149 LAN Recon, M199 Hijack Chain, M202
// Tunnels & Clients, M426 HoneyPot, M433 SIP Toolkit, M459 MITM Proxy.
// Flow-steps live inside the anchor screens (see lan_attacks.h).
// M34 NVR/DVR Audit is a flow-step of the M31 Camera Census home per
// NAVIGATION-ASSIGNMENTS; it is surfaced inside the Pocket Shodan
// census screen here because the completion addendum counts it in
// this family's 37. Every executing flow is hold-to-confirm and queues
// onto LanQueue for the (bench-owed) LAN task; with no LAN path a
// confirmed hold sends nothing and says so. Blue pair (CR-7): M20/M23
// network detection family, named on every screen.

using namespace ui_style;
using namespace redlan;

namespace redlan_adapter {
bool LanQueue::push(const LanRequest &req) {
    if (count_ >= kCapacity) { ++dropped_; return false; }
    buf_[(head_ + count_) % kCapacity] = req; ++count_; return true;
}
bool LanQueue::pop(LanRequest &out) {
    if (count_ == 0) return false;
    out = buf_[head_]; head_ = (head_ + 1) % kCapacity; --count_; return true;
}
#ifdef CTF_HOST_TEST
static bool g_sim_lan = false;
static std::string g_sim_dump;
void sim_set_lan_available(bool p) { g_sim_lan = p; }
void sim_set_peer_host(const char *t) { g_sim_dump = t ? t : ""; }
bool lan_available() { return g_sim_lan; }
bool peer_host_present() { return !g_sim_dump.empty(); }
std::string peer_host_dump() { return g_sim_dump; }
#else
bool lan_available() { return false; }  // bench-owed; never a fake positive
bool peer_host_present() { return false; }
std::string peer_host_dump() { return ""; }
#endif
}  // namespace redlan_adapter

namespace {
redlan_adapter::LanQueue g_queue;

std::string body_shodan() {
    HostRecord h;
    parse_ipv4("192.168.1.20", h.ip);
    h.open_ports = {23, 554};
    h.banner = "DVR httpd";
    std::string out = "M35 Pocket Shodan: LAN census with per-host findings. Sample host:";
    for (auto &f : census_findings(h)) { out += "\n"; out += f; }
    out += "\nM415 web crawler follows same-host links from host web UIs. "
           "M34 NVR/DVR audit: ";
    out += std::to_string(dvr_audit_table().size());
    out += " vendor rows with default-cred checks + ONVIF probe (SOAP ";
    out += std::to_string(onvif_probe().size());
    out += "B).\nBlue pair: M20 LAN scan detection. Own LAN only.";
    return out;
}
std::string body_responder() {
    std::string out = "M82 Responder: poison protocols:";
    for (int i = 0; i < 5; ++i) {
        if (i) out += ",";
        out += " ";
        out += poison_proto_name(static_cast<PoisonProto>(i));
    }
    out += ". Reqs: M429 WPAD (wpad.dat served), M444 Autodiscover, M287 DNS sinkhole "
           "(blocklist answers 0.0.0.0-class), M370 cred capture (SNI / HTTP Basic / FTP parsers), "
           "M435 SSDP poisoner plan: ";
    out += std::to_string(ssdp_poison_plan().size());
    out += " steps. Captured NTLMv2 exports in hashcat format.\nBlue pair: M20 poison/Responder detection.";
    return out;
}
std::string body_smb() {
    auto neg = build_smb2_negotiate();
    std::string out = "M83 SMB explorer: SMB2 NEGOTIATE request ";
    out += std::to_string(neg.size());
    out += "B (dialects 2.0.2/2.1/3.0). Findings engine flags null sessions, SMBv1 and "
           "unsigned relay surface. Req M289: SNMP MIB walk rides the M282 probe core (next-OID stepper).\n"
           "Blue pair: M20 SMB enumeration detection. Own LAN only.";
    return out;
}
std::string body_recon() {
    const uint8_t my_mac[6] = {0x02, 0x11, 0x22, 0x33, 0x44, 0x55};
    const uint8_t my_ip[4] = {192, 168, 1, 50};
    const uint8_t tgt[4] = {192, 168, 1, 1};
    std::string out = "M149 ARP scan: request frame ";
    out += std::to_string(build_arp_request(my_mac, my_ip, tgt).size());
    out += "B per host. M148 ping (ICMP echo with checksum), M150 port scan over ";
    out += std::to_string(common_ports().size());
    out += " common ports. M282 service suite: mDNS/NBNS/SNMP/banner probes; M283 passive name sniffer; "
           "M371 DIAL, M439/M440 UPnP mappings, M441 LDAPDump, M602 SSDP scan in-flow.\n"
           "Blue pair: M20 scan detection.";
    if (redlan_adapter::peer_host_present()) {
        out += "\nInventoried host: ";
        out += redlan_adapter::peer_host_dump();
    } else out += "\nNo host inventoried yet - no invented results.";
    return out;
}
std::string body_hijack() {
    std::string out = "M199 Hijack Chain (ordered):";
    for (auto &s : hijack_chain_plan()) { out += "\n"; out += s.row; out += " "; out += s.what; }
    out += "\nM198 NetCut plan: ";
    out += std::to_string(netcut_plan().size());
    out += " steps (restore on stop). M200 MAC flooding rides the starvation MAC generator.\n"
           "Blue pair: M20 rogue-DHCP / ARP-anomaly detection.";
    return out;
}
std::string body_tunnels() {
    std::string out = "M202 SSH client ident: ";
    out += ssh_client_ident();
    out += ". Flow: M201 Telnet negotiation, M203 TCP client / M204 listener plans, "
           "M205 SOCKS4 connect builder, M206 WireGuard initiation layout (148B), "
           "M420 reverse tunnel plan, M521 Modbus TCP read builder.\n"
           "Blue pair: M20 tunnel/egress detection. Own hosts only.";
    return out;
}
std::string body_honeypot() {
    std::string out = "M426 HoneyPot services:";
    for (auto &s : honeypot_services()) {
        out += "\n";
        out += std::to_string(s.port); out += " "; out += s.name; out += " - "; out += s.banner;
    }
    out += "\nReq M607: fake Telnet service is the port-23 row. Attempts log capped at 32.\n"
           "Blue pair: M20 honeypot-hit alerting rides Sentry.";
    return out;
}
std::string body_sip() {
    auto msg = sip_message("OPTIONS", "sip:100@192.168.1.30", "ctf1", "call-1", 1);
    std::string out = "M433 SIP Toolkit: OPTIONS probe ";
    out += std::to_string(msg.size());
    out += "B; REGISTER/INVITE builders share the core. Digest auth: MD5 (RFC 1321) "
           "response computed locally, self-test vector in host suite.\n"
           "Blue pair: M20 SIP scan detection.";
    return out;
}
std::string body_proxy() {
    auto r = parse_http_request("GET http://example.local/ HTTP/1.1\r\nHost: example.local\r\n\r\n");
    std::string out = "M459 MITM Proxy: request parser live (sample host: ";
    out += r.ok ? r.host : "?";
    out += "). Chains after the M199 ARP hold: intercept, log, host-rewrite for own test rigs. "
           "CONNECT tunnels are logged, never silently decrypted.\n"
           "Blue pair: M20 proxy / ARP-anomaly detection.";
    return out;
}

struct ScrDef { const char *id; const char *title; const char *hold; const char *kind; std::string (*body)(); lv_obj_t *scr = nullptr; lv_obj_t *status = nullptr; };
ScrDef g_scr[] = {
    {"pocket_shodan", "Pocket Shodan", "HOLD: Run LAN census", "census", body_shodan},
    {"responder", "Responder & Poison", "HOLD: Start Responder", "poison", body_responder},
    {"smb_explorer", "SMB Explorer", "HOLD: Enumerate SMB host", "smb", body_smb},
    {"lan_recon", "LAN Recon", "HOLD: Run ARP scan", "scan", body_recon},
    {"hijack_chain", "Hijack Chain", "HOLD: Start hijack chain", "hijack", body_hijack},
    {"tunnels_clients", "Tunnels & Clients", "HOLD: Open client session", "client", body_tunnels},
    {"honeypot", "HoneyPot", "HOLD: Arm honeypot", "honeypot", body_honeypot},
    {"sip_toolkit", "SIP Toolkit", "HOLD: Send SIP probe", "sip", body_sip},
    {"mitm_proxy", "MITM Proxy", "HOLD: Start MITM proxy", "proxy", body_proxy},
};
constexpr std::size_t kN = sizeof(g_scr) / sizeof(g_scr[0]);

void on_confirmed(std::size_t i) {
    auto &h = g_scr[i];
    if (!h.status) return;
    if (!redlan_adapter::lan_available()) {
        lv_label_set_text(h.status, "LAN path bench-owed / not available - nothing sent.");
        return;
    }
    redlan_adapter::LanRequest req{};
    std::snprintf(req.kind, sizeof(req.kind), "%s", h.kind);
    req.packets = 10;
    g_queue.push(req);
    lv_label_set_text(h.status, "Queued for the LAN task. On-device socket path is bench-owed.");
}
template <std::size_t N> void hold_cb() { on_confirmed(N); }
void back_cb(lv_event_t *) { lv_obj_t *r = feature_screen("red"); if (r) lv_scr_load(r); }
template <std::size_t N> void tile_cb(lv_event_t *) { if (g_scr[N].scr) lv_scr_load(g_scr[N].scr); }

template <std::size_t N> void build_scr() {
    auto &h = g_scr[N];
    h.scr = lv_obj_create(nullptr);
    style_screen(h.scr);
    make_header(h.scr, h.title, kColRed, back_cb);
    lv_obj_t *body = lv_label_create(h.scr);
    lv_label_set_text(body, h.body().c_str());
    lv_obj_set_style_text_font(body, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(body, C(kColText), 0);
    lv_obj_set_pos(body, 10, 48); lv_obj_set_width(body, 220);
    lv_label_set_long_mode(body, LV_LABEL_LONG_WRAP);
    h.status = lv_label_create(h.scr);
    lv_label_set_text(h.status, "hold to confirm - a tap does nothing");
    lv_obj_set_style_text_font(h.status, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(h.status, C(kColMuted), 0);
    lv_obj_set_width(h.status, 220); lv_label_set_long_mode(h.status, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(h.status, 10, 218);
    lv_obj_t *hold = hold_confirm_create(h.scr, h.hold, 1200, hold_cb<N>);
    lv_obj_set_size(hold, 220, 44); lv_obj_set_pos(hold, 10, 262);
}
void redlan_poll(lv_timer_t *) {}

const FeatureTile kTiles[] = {
    {"Pocket Shodan", "working", tile_cb<0>, false, FEATURE_GRID_RED, 310},
    {"Responder & Poison", "working", tile_cb<1>, false, FEATURE_GRID_RED, 320},
    {"SMB Explorer", "working", tile_cb<2>, false, FEATURE_GRID_RED, 330},
    {"LAN Recon", "working", tile_cb<3>, false, FEATURE_GRID_RED, 340},
    {"Hijack Chain", "working", tile_cb<4>, false, FEATURE_GRID_RED, 350},
    {"Tunnels & Clients", "working", tile_cb<5>, false, FEATURE_GRID_RED, 360},
    {"HoneyPot", "working", tile_cb<6>, false, FEATURE_GRID_RED, 370},
    {"SIP Toolkit", "working", tile_cb<7>, false, FEATURE_GRID_RED, 380},
    {"MITM Proxy", "working", tile_cb<8>, false, FEATURE_GRID_RED, 390},
};
const ScreenDef kScreens[] = {
    {"pocket_shodan", &g_scr[0].scr, build_scr<0>},
    {"responder", &g_scr[1].scr, build_scr<1>},
    {"smb_explorer", &g_scr[2].scr, build_scr<2>},
    {"lan_recon", &g_scr[3].scr, build_scr<3>},
    {"hijack_chain", &g_scr[4].scr, build_scr<4>},
    {"tunnels_clients", &g_scr[5].scr, build_scr<5>},
    {"honeypot", &g_scr[6].scr, build_scr<6>},
    {"sip_toolkit", &g_scr[7].scr, build_scr<7>},
    {"mitm_proxy", &g_scr[8].scr, build_scr<8>},
};
const PollDef kPolls[] = {{"redlan", redlan_poll, 500}};
const FeatureModule kRedLanModule = {
    "redlan", kTiles, CTF_ARRAY_LEN(kTiles), kScreens, CTF_ARRAY_LEN(kScreens),
    kPolls, CTF_ARRAY_LEN(kPolls), nullptr, 0, nullptr, 0,
};
CTF_REGISTER_MODULE(kRedLanModule);
}  // namespace
