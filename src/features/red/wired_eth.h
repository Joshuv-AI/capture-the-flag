#pragma once

#include <cstddef>
#include <cstdint>

// M634 — Wired Ethernet assessment (Glytch Ethernet Mod pattern).
// Adopted as an original build (Joshua, Dec 24, 2026 — Confidence Rule
// borderline decided KEPT, his effort rating 6/10): no pool project is
// a wired scanner, so the tooling is CTF-original on the LAN rows'
// patterns. The Ethernet add-on (W5500 class, already the CN1
// companion standard) is adapter-gated per the Adapter Detection &
// Gray-Out Rule: absent adapter -> the whole row stays visible,
// grayed out ("needs a wired network adapter"), and every scan entry
// point refuses rather than pretending to scan.

bool weth_adapter_present();
void weth_set_adapter_present(bool present);
bool weth_link_up();
void weth_set_link(bool up, uint32_t ip, uint32_t mask);

// Discovery plan: ARP sweep over the local subnet. Hosts answer into
// the table below via weth_host_seen (the adapter lane feeds it).
std::size_t weth_sweep_targets(uint32_t ip, uint32_t mask);  // usable host count
bool weth_can_scan();  // adapter present AND link up

struct WethHost {
    uint32_t ip = 0;
    char mac[18] = {};
    uint16_t open_ports[8] = {};
    uint8_t port_count = 0;
    uint32_t last_seen_s = 0;
};
void weth_reset();
bool weth_host_seen(const WethHost &h);  // false when refused (no adapter/link)
const WethHost *weth_host_at(std::size_t i);
std::size_t weth_host_count();
// Common-service name for a port ("" when unknown) — the assessment
// view's plain-language service labels.
const char *weth_service_name(uint16_t port);
void weth_summary(char *buf, std::size_t n);
