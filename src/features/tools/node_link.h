#pragma once

#include <cstddef>
#include <cstdint>

// M626 — OpenStick companion node (clean-room build, brief CR-7) and
// M627 — network-wide DNS filtering on the node (AdGuard Home run
// unmodified as a separate GPL-3.0 service; this file models the
// device-side policy, provisioning gate and feed bridge only — no
// OpenStick images or code, no AdGuard code: both stay on the node).
//
// Device-side half: the CYD orchestrates and reports; the MSM8916
// stick is the node. This engine holds the parts that must be right
// even before hardware exists:
//  - the provisioning gate, IN ORDER: identify (SoC must be MSM8916,
//    look-alike sticks refuse cleanly) -> full backup -> calibration
//    partitions sliced out -> calibration VERIFIED complete before
//    any flash step is offered -> flash -> re-inject -> configure ->
//    health check. The gate is enforced here, not in documentation.
//  - halt-not-poweroff shutdown semantics (continuous USB power can
//    bounce a poweroff back into a boot on a live filesystem).
//  - telemetry + 4G failover state, reported honestly: a node whose
//    modem never registers still delivers every non-cellular function.
//  - M627: blocklist size is a stated ceiling on a ~512 MB node, and
//    tracker/malware/phishing query hits bridge into the Blue feed.

// --- Provisioning gate (M626) ---
enum NodeStage : uint8_t {
    NODE_IDLE = 0,
    NODE_IDENTIFIED,
    NODE_BACKED_UP,
    NODE_CAL_VERIFIED,  // flash may be offered only from here
    NODE_FLASHED,
    NODE_CAL_REINJECTED,
    NODE_CONFIGURED,
    NODE_READY,
    NODE_REFUSED,  // wrong SoC / unrecoverable gate failure
};

struct CalStore {
    bool modemst1 = false;
    bool modemst2 = false;
    bool fsg = false;
    bool fsc = false;
    bool persist = false;
    bool sec = false;
};
bool cal_store_complete(const CalStore &c);  // all six present

void node_prov_reset();
NodeStage node_prov_stage();
// Identify: soc must be exactly "MSM8916"; anything else refuses.
bool node_prov_identify(const char *soc, const char *board_rev);
bool node_prov_backup_done(bool full_emmc_ok);
bool node_prov_cal_sliced(const CalStore &c);   // stores + verifies
bool node_prov_flash();                          // gated: cal verified only
bool node_prov_reinject();
bool node_prov_configure();
bool node_prov_health_ok();
const char *node_prov_refusal();  // "" when not refused

// Shutdown semantics: returns true when the halt path must be used
// (always, on USB bus power) — callers must not issue poweroff.
bool node_shutdown_uses_halt();

// --- Runtime node state (M626) ---
struct NodeTelemetry {
    bool link_up = false;        // device<->node link alive
    uint8_t cpu_pct = 0;
    uint16_t mem_used_mb = 0;
    int8_t temp_c = -128;        // -128 = sensor unavailable, shown as such
    bool modem_registered = false;
    bool lan_up = true;
};
void node_feed_telemetry(const NodeTelemetry &t);
const NodeTelemetry &node_telemetry();
// Failover: alert traffic goes cellular only when LAN is down AND the
// modem is registered; otherwise it stays LAN / waits, honestly.
enum NodeRoute : uint8_t { ROUTE_LAN = 0, ROUTE_CELLULAR, ROUTE_NONE };
NodeRoute node_alert_route();
// Gray-out support (Adapter Detection & Gray-Out Rule): node-hosted
// sub-features gray out when the node link is down.
bool node_present();

// --- M627 DNS filtering service (on the node) ---
// Stock resolver on a ~512 MB node: the policy states its ceiling
// instead of discovering it by running out of memory (brief CR-7).
constexpr uint32_t kDnsBlocklistCeiling = 200000;
void dns_reset();
bool dns_set_blocklist(uint32_t entries);  // false (refused) above ceiling
uint32_t dns_blocklist_entries();

enum DnsVerdict : uint8_t {
    DNS_ALLOWED = 0,
    DNS_BLOCKED_TRACKER,
    DNS_BLOCKED_MALWARE,
    DNS_BLOCKED_PHISHING,
    DNS_BLOCKED_POLICY,  // per-client operator rule
};
// Feed one resolved query. Blocked tracker/malware/phishing verdicts
// are Blue detection inputs; per-client deny lists are operator rules.
DnsVerdict dns_query(const char *client, const char *domain, bool on_blocklist,
                     uint8_t category /*0 none,1 tracker,2 malware,3 phishing*/,
                     bool client_denied);
void dns_counts(uint32_t &total, uint32_t &blocked);
void dns_summary(char *buf, std::size_t n);
