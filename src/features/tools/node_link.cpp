#include "features/tools/node_link.h"

#include <cstdio>
#include <cstring>

namespace {
NodeStage g_stage = NODE_IDLE;
char g_refusal[96] = "";
CalStore g_cal{};
NodeTelemetry g_tel{};
uint32_t g_blocklist = 0;
uint32_t g_q_total = 0;
uint32_t g_q_blocked = 0;

bool refuse(const char *why) {
    g_stage = NODE_REFUSED;
    std::snprintf(g_refusal, sizeof(g_refusal), "%s", why);
    return false;
}
}  // namespace

bool cal_store_complete(const CalStore &c) {
    return c.modemst1 && c.modemst2 && c.fsg && c.fsc && c.persist && c.sec;
}

void node_prov_reset() {
    g_stage = NODE_IDLE;
    g_refusal[0] = '\0';
    g_cal = CalStore{};
}

NodeStage node_prov_stage() { return g_stage; }

bool node_prov_identify(const char *soc, const char *board_rev) {
    (void)board_rev;
    if (g_stage != NODE_IDLE) return false;
    // Look-alike sticks on other chipsets cannot run this stack at
    // all — identify the SoC before backup and refuse cleanly.
    if (!soc || std::strcmp(soc, "MSM8916") != 0)
        return refuse("unsupported stick chipset (needs an MSM8916 node)");
    g_stage = NODE_IDENTIFIED;
    return true;
}

bool node_prov_backup_done(bool full_emmc_ok) {
    if (g_stage != NODE_IDENTIFIED) return false;
    if (!full_emmc_ok) return refuse("full backup failed; flash will not be offered");
    g_stage = NODE_BACKED_UP;
    return true;
}

bool node_prov_cal_sliced(const CalStore &c) {
    if (g_stage != NODE_BACKED_UP) return false;
    g_cal = c;
    // modemst1/modemst2 (+ fsg/fsc/persist/sec) hold the stick's unique
    // IMEI and radio calibration. Incomplete store = no flash, ever.
    if (!cal_store_complete(c))
        return refuse("calibration backup incomplete; flash will not be offered");
    g_stage = NODE_CAL_VERIFIED;
    return true;
}

bool node_prov_flash() {
    if (g_stage != NODE_CAL_VERIFIED) return false;  // the hard gate
    g_stage = NODE_FLASHED;
    return true;
}

bool node_prov_reinject() {
    if (g_stage != NODE_FLASHED) return false;
    g_stage = NODE_CAL_REINJECTED;
    return true;
}

bool node_prov_configure() {
    if (g_stage != NODE_CAL_REINJECTED) return false;
    g_stage = NODE_CONFIGURED;
    return true;
}

bool node_prov_health_ok() {
    if (g_stage != NODE_CONFIGURED) return false;
    g_stage = NODE_READY;
    return true;
}

const char *node_prov_refusal() { return g_refusal; }

bool node_shutdown_uses_halt() { return true; }  // bus-powered: halt, never poweroff

void node_feed_telemetry(const NodeTelemetry &t) { g_tel = t; }
const NodeTelemetry &node_telemetry() { return g_tel; }

NodeRoute node_alert_route() {
    if (!g_tel.link_up) return ROUTE_NONE;
    if (g_tel.lan_up) return ROUTE_LAN;
    return g_tel.modem_registered ? ROUTE_CELLULAR : ROUTE_NONE;
}

bool node_present() { return g_tel.link_up; }

// --- M627 ---
void dns_reset() {
    g_blocklist = 0;
    g_q_total = 0;
    g_q_blocked = 0;
}

bool dns_set_blocklist(uint32_t entries) {
    if (entries > kDnsBlocklistCeiling) return false;  // stated ceiling, refused up front
    g_blocklist = entries;
    return true;
}

uint32_t dns_blocklist_entries() { return g_blocklist; }

DnsVerdict dns_query(const char *client, const char *domain, bool on_blocklist,
                     uint8_t category, bool client_denied) {
    (void)client;
    (void)domain;
    ++g_q_total;
    DnsVerdict v = DNS_ALLOWED;
    if (client_denied) v = DNS_BLOCKED_POLICY;
    else if (on_blocklist) {
        switch (category) {
            case 2: v = DNS_BLOCKED_MALWARE; break;
            case 3: v = DNS_BLOCKED_PHISHING; break;
            default: v = DNS_BLOCKED_TRACKER; break;
        }
    }
    if (v != DNS_ALLOWED) ++g_q_blocked;
    return v;
}

void dns_counts(uint32_t &total, uint32_t &blocked) {
    total = g_q_total;
    blocked = g_q_blocked;
}

void dns_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n, "M627: %u queries, %u blocked, list %u/%u entries",
                  static_cast<unsigned>(g_q_total), static_cast<unsigned>(g_q_blocked),
                  static_cast<unsigned>(g_blocklist),
                  static_cast<unsigned>(kDnsBlocklistCeiling));
}
