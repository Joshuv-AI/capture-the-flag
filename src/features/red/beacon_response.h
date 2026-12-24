#pragma once

#include <cstddef>
#include <cstdint>

// M632 — Targeted unicast Beacon Response (clean-room brief CR-3;
// evidence basis: code-read of the open hostapd-mana MANA lineage, as
// recorded in the brief — subsystem decomposition mirrors its
// functional architecture: probe handling, per-station state, ACL,
// credential-output; every module here is CTF-original code).
//
// Unlike the pool's broadcast SSID-pool beacons, this answers ONE
// station at a time: per-station preferred-network lists (PNL) built
// from that station's own probes, directed probe responses / beacons
// addressed to its MAC only. Loud mode answers any filtered-in probe;
// stealth answers only explicit allows. Deny always outranks allow.
// Randomised MACs are re-linked by signature scoring, and a merge is
// recorded as an ESTIMATE, never as certain identity.

enum BrMode : uint8_t { BR_LOUD = 0, BR_STEALTH };
enum BrDecision : uint8_t {
    BR_SILENT_DENY = 0,     // deny-listed SSID or station: never answered
    BR_SILENT_STEALTH,      // stealth mode, not on the allow config
    BR_SILENT_WILDCARD,     // empty probe: logged, nothing to answer with
    BR_SILENT_RATELIMIT,    // per-station rate limit reached
    BR_ANSWER,              // directed response transmitted
};

struct BrStation {
    char mac[18] = {};
    char ssids[8][33] = {};
    uint8_t ssid_count = 0;
    uint32_t ie_fingerprint = 0;  // hash of probe information elements
    uint32_t rate_signature = 0;  // supported-rate set bitmap hash
    uint32_t first_seen_s = 0;
    uint32_t last_seen_s = 0;
    uint32_t responses = 0;
    bool merged_estimate = false;  // re-linked from a randomised MAC
};

void br_reset();
void br_set_mode(BrMode mode);
void br_set_rate_limit(uint32_t max_per_window, uint32_t window_s);
void br_ssid_allow(const char *ssid);
void br_ssid_deny(const char *ssid);
void br_mac_allow(const char *mac);
void br_mac_deny(const char *mac);

// probe_ingest + acl_engine + directed_responder decision, in that
// order. ssid "" = wildcard probe. The decision is logged either way
// (mana_logger): silence is as auditable as a response.
BrDecision br_probe(const char *mac, const char *ssid, uint32_t ie_fingerprint,
                    uint32_t rate_signature, uint32_t now_s);

const BrStation *br_station_at(std::size_t i);
std::size_t br_station_count();
// taxonomy_linker: sameness score 0..100 between a fresh observation
// and a stored station; >= threshold merges (as an estimate).
uint8_t br_link_score(const BrStation &stored, uint32_t ie_fingerprint,
                      uint32_t rate_signature, const char *const *ssids, uint8_t ssid_count);
constexpr uint8_t kBrLinkThreshold = 70;

// Response log (decisions, answered or not).
struct BrLogEntry {
    uint32_t at_s = 0;
    char mac[18] = {};
    char ssid[33] = {};
    BrDecision decision = BR_SILENT_DENY;
};
const BrLogEntry *br_log_at(std::size_t i);
std::size_t br_log_count();
void br_summary(char *buf, std::size_t n);
