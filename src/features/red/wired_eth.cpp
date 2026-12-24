#include "features/red/wired_eth.h"

#include <cstdio>
#include <cstring>

namespace {
bool g_adapter = false;
bool g_link = false;
uint32_t g_ip = 0, g_mask = 0;
constexpr std::size_t kMaxHosts = 48;
WethHost g_hosts[kMaxHosts];
std::size_t g_host_n = 0;
}  // namespace

bool weth_adapter_present() { return g_adapter; }
void weth_set_adapter_present(bool present) {
    g_adapter = present;
    if (!present) g_link = false;
}
bool weth_link_up() { return g_adapter && g_link; }
void weth_set_link(bool up, uint32_t ip, uint32_t mask) {
    g_link = up;
    g_ip = ip;
    g_mask = mask;
}

std::size_t weth_sweep_targets(uint32_t ip, uint32_t mask) {
    (void)ip;
    const uint32_t host_bits = ~mask;
    if (host_bits < 2) return 0;
    return host_bits - 1;  // exclude network + broadcast
}

bool weth_can_scan() { return weth_link_up(); }

void weth_reset() { g_host_n = 0; }

bool weth_host_seen(const WethHost &h) {
    if (!weth_can_scan()) return false;  // grayed-out row refuses, never fakes
    for (std::size_t i = 0; i < g_host_n; ++i) {
        if (g_hosts[i].ip == h.ip) {
            g_hosts[i] = h;
            return true;
        }
    }
    if (g_host_n >= kMaxHosts) return false;
    g_hosts[g_host_n++] = h;
    return true;
}

const WethHost *weth_host_at(std::size_t i) { return i < g_host_n ? &g_hosts[i] : nullptr; }
std::size_t weth_host_count() { return g_host_n; }

const char *weth_service_name(uint16_t port) {
    switch (port) {
        case 21: return "FTP";
        case 22: return "SSH";
        case 23: return "Telnet";
        case 53: return "DNS";
        case 80: return "HTTP";
        case 443: return "HTTPS";
        case 445: return "SMB";
        case 554: return "RTSP (camera)";
        case 631: return "printing";
        case 3389: return "remote desktop";
        case 8080: return "HTTP (alt)";
        case 9100: return "printer raw";
        default: return "";
    }
}

void weth_summary(char *buf, std::size_t n) {
    if (!g_adapter)
        std::snprintf(buf, n, "M634: needs a wired network adapter");
    else if (!g_link)
        std::snprintf(buf, n, "M634: adapter fitted, no link");
    else
        std::snprintf(buf, n, "M634: link up, %u hosts mapped",
                      static_cast<unsigned>(g_host_n));
}
