#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Swarm/Mesh Ops (M691, Part S) — Konan lane, Dec 24, 2026.
// CTF-to-CTF coordination over ESP-NOW (public Espressif protocol,
// DOC-PUBLIC): sitrep exchange, census merge, distributed decoy
// beacons, buddy-locator. Pure logic core (host-testable); the
// radio transport is the device lane's ESP-NOW task.
//
// CONTINUITY: feeds Mesh Sensing (M60) and any Mission step
// (kMeshShare). Honesty: peers count only from real received
// beacons; a lone device says "swarm of 1".

namespace swarm {

constexpr uint16_t kSwarmPort = 0xCF7F;   // CTF-swarm ether-type suffix
constexpr std::size_t kMaxPeers = 8;

enum class MsgKind : uint8_t {
    kHello = 0,      // presence: board nick + capability bits
    kSitrep,         // place summary blob (counts, banners seen)
    kDecoy,          // coordinated decoy SSID set (ethics-gated sends)
    kBuddyPing,      // locator rttreq
    kBuddyPong,
};

const char *msg_kind_name(MsgKind k);

struct Hello {
    char nick[17] = {};        // user-set board nickname
    uint32_t caps = 0;         // capability bitmask (same as matrix rows)
    uint8_t battery_pct = 0;
};

struct SitRep {
    char nick[17] = {};
    uint16_t wifi_seen = 0;
    uint16_t ble_seen = 0;
    uint16_t rf_signals = 0;
    char top_ssid[33] = {};
    char note[65] = {};        // short free-text ("south entrance busy")
};

// Serializer for ESP-NOW payloads (tiny binary; big-endian on wire).
std::vector<uint8_t> encode_hello(const Hello &h);
std::vector<uint8_t> encode_sitrep(const SitRep &s);
bool decode_hello(const uint8_t *d, std::size_t n, Hello &out);
bool decode_sitrep(const uint8_t *d, std::size_t n, SitRep &out);

// -------------------------------------------------- peer registry
struct Peer {
    char nick[17] = {};
    uint32_t caps = 0;
    uint8_t battery_pct = 0;
    uint32_t last_seen_ms = 0;
    bool responded_ping = false;
};

void peers_reset();
void peer_observe(const Hello &h, uint32_t now_ms);  // upsert
std::size_t peer_count(uint32_t now_ms, uint32_t stale_after_ms = 120000);
const Peer *peer_at(std::size_t i);

// Distributed-decoy planner: combines OWN beacon list with peers'
// suggestions into a rotated lineup (weight rule: capped list) —
// decoys fire only through the ethics gates the attacks modules own.
struct DecoyAssign {
    char ssid[33] = {};
    uint8_t claimed_by_slot = 0;  // 0 = us; else peer index (1-based)
};
std::vector<DecoyAssign> plan_decoy_split(const std::vector<std::string> &own_list,
                                          std::size_t active_peers);

std::string summary(uint32_t now_ms);   // "swarm of N: a, b, c..."

}  // namespace swarm
