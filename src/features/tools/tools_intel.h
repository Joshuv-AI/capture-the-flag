#pragma once

// Intel Library (Tools T3) data/logic layer — Lane 4.
//
//   - SATCOM Tracker (M66; POSEIDON unique, "inspiration only —
//     license unperfected" per the parity matrix, so this is an
//     ORIGINAL implementation of the documented behavior: TLE
//     parsing + two-body propagation + pass prediction. No POSEIDON
//     code was ported; none exists in this repo.)
//   - NTLMv2 cracker (M67; same POSEIDON provenance note — original
//     implementation of the MS-NLMP algorithm for bench-checking the
//     user's OWN captured hashes; Evil-M5's clean duplicate M430
//     deduped into it). Dictionary iteration over caller-supplied
//     candidates; the on-device bench wordlist is small by design.
//   - WiFi Dead Drop (M68; POSEIDON unique, original implementation):
//     store-and-forward message envelopes left on the device for a
//     peer to pick up — drop/pickup queue with expiry, persisted via
//     verified writes.
//   - OUI Database (M563; winner OUI-Spy Unified Blue, MIT — a small
//     built-in starter table + definition-pack entries extend it)
//     and EW intel entries (M51): definition-pack content rendered
//     by the Intel Library; pack line format parsed here.

#include <cstdint>
#include <string>
#include <vector>

#include "tools_storage.h"

namespace ctf {

// ---------------- SATCOM Tracker (M66) ----------------
struct TleSat {
    std::string name;
    double inclination_deg = 0;
    double raan_deg = 0;
    double eccentricity = 0;
    double arg_perigee_deg = 0;
    double mean_anomaly_deg = 0;
    double mean_motion_rev_day = 0;  // revolutions per day
    double epoch_year = 0;           // e.g. 2026.0 (fractional)
    bool valid = false;
};
// Parse the standard two-line element set (name line optional).
bool tle_parse(const std::string &text, TleSat &out);

struct SatPosition {
    double lat_deg = 0, lon_deg = 0, alt_km = 0;
    bool valid = false;
};
// Two-body (Kepler) propagation to unix time ts. This is a
// simplified model — no SGP4 perturbation terms — and the UI labels
// it as such; good for pass windows, not for docking.
SatPosition sat_position_at(const TleSat &sat, uint32_t ts);

struct SatPass {
    uint32_t aos_ts = 0;   // rise above min elevation
    uint32_t los_ts = 0;   // set below min elevation
    double max_elev_deg = 0;
};
// Next pass over an observer within the search window, or none.
bool sat_next_pass(const TleSat &sat, double obs_lat, double obs_lon,
                   double obs_alt_m, uint32_t from_ts, uint32_t window_s,
                   double min_elev_deg, SatPass &out);

// ---------------- NTLMv2 cracker (M67) ----------------
// A captured NTLMv2 authentication exchange, in the pieces the
// cracker needs (MS-NLMP 3.3.2). The blob is the NTLMv2 blob WITHOUT
// the leading NTProofStr: caller supplies server challenge and the
// full temp buffer (blob) exactly as captured.
struct Ntlmv2Capture {
    std::string user;
    std::string domain;
    uint8_t server_challenge[8] = {0};
    std::vector<uint8_t> blob;       // temp buffer after NTProofStr
    uint8_t nt_proof_str[16] = {0};  // expected HMAC output
};
// NT hash = MD4(UTF-16LE(password)).
void nt_hash(const std::string &password, uint8_t out[16]);
// Compute the NTProofStr for a candidate password.
void ntlmv2_proof(const std::string &password, const Ntlmv2Capture &cap,
                  uint8_t out[16]);
bool ntlmv2_check(const std::string &password, const Ntlmv2Capture &cap);
// Dictionary bench: returns the matching candidate or "" (and the
// number tried via tried_out). Stops at first match.
std::string ntlmv2_crack(const Ntlmv2Capture &cap,
                         const std::vector<std::string> &candidates,
                         std::size_t *tried_out = nullptr);

// ---------------- WiFi Dead Drop (M68) ----------------
struct DeadDropMessage {
    uint32_t id = 0;
    uint32_t dropped_ts = 0;
    uint32_t expires_ts = 0;   // 0 = never
    std::string note;          // payload text
};
// Drop a message (persisted via verified write). Returns the new
// message id, or 0 on storage failure (surfaced, never silent).
uint32_t dead_drop_post(Storage &st, const std::string &note,
                        uint32_t now_ts, uint32_t ttl_s);
// List live (unexpired) messages; expired ones are pruned from the
// store as a side effect when prune=true.
bool dead_drop_list(Storage &st, uint32_t now_ts, bool prune,
                    std::vector<DeadDropMessage> &out);
bool dead_drop_take(Storage &st, uint32_t id);  // pickup = remove

// ---------------- OUI + EW intel entries (M563 / M51) ----------------
// Vendor lookup by MAC prefix; built-in starter table, extended by
// definition-pack entries in the "oui|AABBCC|Vendor" line format.
std::string oui_lookup(const std::string &mac);
// Parse one intel-pack text (lines: "oui|PREFIX|Vendor",
// "ew|KEY|Title|Body", '#' comments). Returns entries accepted.
struct IntelEntry {
    std::string kind;  // "oui" | "ew"
    std::string key;
    std::string title;
    std::string body;
};
std::size_t intel_pack_parse(const std::string &text,
                             std::vector<IntelEntry> &entries_out);

} // namespace ctf
