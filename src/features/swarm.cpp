// Swarm/Mesh Ops — implementation (see swarm.h).
#include "features/swarm.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <sstream>

namespace swarm {

const char *msg_kind_name(MsgKind k) {
    switch (k) {
        case MsgKind::kHello: return "hello";
        case MsgKind::kSitrep: return "sitrep";
        case MsgKind::kDecoy: return "decoy";
        case MsgKind::kBuddyPing: return "ping";
        case MsgKind::kBuddyPong: return "pong";
    }
    return "?";
}

namespace {
void put_u16(std::vector<uint8_t> &o, uint16_t v) {
    o.push_back(v >> 8);
    o.push_back(v & 0xFF);
}
void put_u32(std::vector<uint8_t> &o, uint32_t v) {
    o.push_back(v >> 24);
    o.push_back((v >> 16) & 0xFF);
    o.push_back((v >> 8) & 0xFF);
    o.push_back(v & 0xFF);
}
uint16_t get_u16(const uint8_t *d) {
    return (uint16_t)((d[0] << 8) | d[1]);
}
uint32_t get_u32(const uint8_t *d) {
    return ((uint32_t)d[0] << 24) | ((uint32_t)d[1] << 16) |
           ((uint32_t)d[2] << 8) | d[3];
}
void put_str(std::vector<uint8_t> &o, const char *s, std::size_t cap) {
    const std::size_t n = std::strlen(s) < cap ? std::strlen(s) : cap;
    o.push_back(static_cast<uint8_t>(n));
    o.insert(o.end(), s, s + n);
}
bool get_str(const uint8_t *&d, const uint8_t *end, char *out,
             std::size_t cap) {
    if (d >= end) return false;
    const uint8_t n = *d++;
    if (d + n > end || n >= cap) return false;
    std::memcpy(out, d, n);
    out[n] = '\0';
    d += n;
    return true;
}
}  // namespace

std::vector<uint8_t> encode_hello(const Hello &h) {
    std::vector<uint8_t> o;
    o.push_back(static_cast<uint8_t>(MsgKind::kHello));
    put_str(o, h.nick, sizeof(h.nick) - 1);
    put_u32(o, h.caps);
    o.push_back(h.battery_pct);
    return o;
}

std::vector<uint8_t> encode_sitrep(const SitRep &s) {
    std::vector<uint8_t> o;
    o.push_back(static_cast<uint8_t>(MsgKind::kSitrep));
    put_str(o, s.nick, sizeof(s.nick) - 1);
    put_u16(o, s.wifi_seen);
    put_u16(o, s.ble_seen);
    put_u16(o, s.rf_signals);
    put_str(o, s.top_ssid, sizeof(s.top_ssid) - 1);
    put_str(o, s.note, sizeof(s.note) - 1);
    return o;
}

bool decode_hello(const uint8_t *d, std::size_t n, Hello &out) {
    if (d == nullptr || n < 2 || d[0] != static_cast<uint8_t>(MsgKind::kHello))
        return false;
    const uint8_t *p = d + 1;
    const uint8_t *end = d + n;
    if (!get_str(p, end, out.nick, sizeof(out.nick))) return false;
    if (p + 5 > end) return false;
    out.caps = get_u32(p);
    p += 4;
    out.battery_pct = *p++;
    return true;
}

bool decode_sitrep(const uint8_t *d, std::size_t n, SitRep &out) {
    if (d == nullptr || n < 2 || d[0] != static_cast<uint8_t>(MsgKind::kSitrep))
        return false;
    const uint8_t *p = d + 1;
    const uint8_t *end = d + n;
    if (!get_str(p, end, out.nick, sizeof(out.nick))) return false;
    if (p + 6 > end) return false;
    out.wifi_seen = get_u16(p);
    p += 2;
    out.ble_seen = get_u16(p);
    p += 2;
    out.rf_signals = get_u16(p);
    p += 2;
    if (!get_str(p, end, out.top_ssid, sizeof(out.top_ssid))) return false;
    if (!get_str(p, end, out.note, sizeof(out.note))) return false;
    return true;
}

// -------------------------------------------------- peer registry
namespace {
Peer g_peers[kMaxPeers];
std::size_t g_peer_n = 0;
}  // namespace

void peers_reset() { g_peer_n = 0; }

void peer_observe(const Hello &h, uint32_t now_ms) {
    if (h.nick[0] == '\0') return;
    for (std::size_t i = 0; i < g_peer_n; ++i) {
        if (std::strcmp(g_peers[i].nick, h.nick) == 0) {
            g_peers[i].battery_pct = h.battery_pct;
            g_peers[i].caps = h.caps;
            g_peers[i].last_seen_ms = now_ms;
            return;
        }
    }
    if (g_peer_n >= kMaxPeers) return;
    Peer &p = g_peers[g_peer_n++];
    std::snprintf(p.nick, sizeof(p.nick), "%s", h.nick);
    p.caps = h.caps;
    p.battery_pct = h.battery_pct;
    p.last_seen_ms = now_ms;
}

std::size_t peer_count(uint32_t now_ms, uint32_t stale_after_ms) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < g_peer_n; ++i)
        if (now_ms - g_peers[i].last_seen_ms <= stale_after_ms) ++n;
    return n;
}

const Peer *peer_at(std::size_t i) {
    return i < g_peer_n ? &g_peers[i] : nullptr;
}

std::vector<DecoyAssign> plan_decoy_split(
    const std::vector<std::string> &own_list, std::size_t active_peers) {
    std::vector<DecoyAssign> out;
    if (own_list.empty()) return out;
    const std::size_t workers = active_peers + 1;  // us + peers
    const std::size_t total = std::min<std::size_t>(own_list.size(), 32);
    for (std::size_t i = 0; i < total; ++i) {
        DecoyAssign a;
        std::snprintf(a.ssid, sizeof(a.ssid), "%s", own_list[i].c_str());
        // Round-robin across the swarm slot order (deterministic, so
        // every device computes the SAME split without negotiating).
        a.claimed_by_slot = static_cast<uint8_t>(
            workers > 0 ? (i % workers) : 0);
        out.push_back(a);
    }
    return out;
}

std::string summary(uint32_t now_ms) {
    const std::size_t n = peer_count(now_ms);
    std::string s = "swarm of " + std::to_string(n + 1);
    if (n == 0) return s + " (solo)";
    s += ": ";
    bool first = true;
    for (std::size_t i = 0; i < g_peer_n; ++i) {
        if (now_ms - g_peers[i].last_seen_ms > 120000u) continue;
        if (!first) s += ", ";
        s += g_peers[i].nick;
        first = false;
    }
    return s;
}

}  // namespace swarm
