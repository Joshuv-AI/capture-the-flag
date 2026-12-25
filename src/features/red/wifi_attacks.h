#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include <array>

// Red Wi-Fi Attacks — pure logic core (Konan lane, Dec 24, 2026).
// LVGL-free and radio-free: every frame builder, plan, parser and
// serializer in this file is host-testable
// (tests/host/wifi_attacks_logic.cpp, run via
// tests/host/run_wifi_tests.sh). The radio work lives behind
// redwifi_adapter (redwifi_module.cpp / device task, bench-owed); the
// screens live in redwifi_module.cpp.
//
// PORT-FIRST / PROVENANCE (docs/FEATURE-MODULE-INTERFACE.md §0,
// docs/PARITY-MATRIX.md; recorded in docs/PROVENANCE.md in the same
// commit): the deauth frame layout and the HCCAPX serializer are
// adapted from risinek/esp32-wifi-penetration-tool (MIT), components
// wsl_bypasser + hccapx_serializer — functions restructured for this
// repo's pure-logic/host-test pattern, upstream code NOT vendored.
// Beacon/probe/channel-switch/EAPOL frame layouts follow the public
// IEEE 802.11-2016 management-frame definitions as implemented by the
// matrix winners (ESP32Marauder MIT for beacon spam / channel switch
// clusters, Evil-M5Project MIT for Karma / WPS probing behavior).
// No upstream source file is copied wholesale; behavior per matrix.
//
// Matrix rows served (docs/PARITY-MATRIX.md):
//   M104 deauth (+M163/M164 targeting as data, M274 EAPOL logoff,
//   M583 DoS family primities)
//   M125 Beacon Spam (+M126 random mode, M127 Rick Roll pack,
//   M128 probe flood, M129 AP clone, M158/M159/M161 SSID tooling)
//   M81 Karma probe-response (+M278 auto-spawn data shape)
//   M132 Channel Switch (+M130 Bad Message, M131 Assoc Sleep,
//   M133 Quiet Time as modes)
//   M91/M581 PMKID-handshake capture serialization -> HCCAPX v4
//   (Hashcat mode 22000), M90 PCAP record helper for capture export
//
// Blue pair (CR-7): M20/M23 deauth & spam detection (Blue
// attack.cpp), M285 WPS detection. Every screen built on this core
// cross-links its Blue pair by name.
//
// Honesty rules carried from the Red BLE wave: builders refuse
// invalid input rather than emit malformed frames (SSID <= 32 octets
// per 802.11-2016 9.4.2.2, MAC addresses reject all-zero, reason
// codes validated against the 802.11 table subset we implement).
// All multi-byte protocol fields are written little-endian where the
// spec says little-endian (HCCAPX) and big-endian on-air (802.11
// frame control, durations, sequence numbers) exactly as on the wire.

namespace redwifi {

constexpr std::size_t kMaxSsidLen = 32;
constexpr std::size_t kMaxFrameCap = 256;  // mgmt frame builder cap

using MacAddr = std::array<uint8_t, 6>;

inline bool mac_valid(const MacAddr &m) {
    for (uint8_t b : m) if (b != 0) return true;
    return false;
}

inline bool ssid_valid(const std::string &ssid) {
    return !ssid.empty() && ssid.size() <= kMaxSsidLen;
}

// On-air helpers (big-endian fields per 802.11).
void put_u16_be(std::vector<uint8_t> &out, uint16_t v);
void put_u16_le(std::vector<uint8_t> &out, uint16_t v);
void put_u32_le(std::vector<uint8_t> &out, uint32_t v);

// ------------------------------------------------------- M104 deauth
// 802.11-2016 9.4.1.7 Table 9-45 reason codes (subset used).
enum class DeauthReason : uint16_t {
    kUnspecified = 1,
    kPrevAuthNotValid = 2,   // classic deauth reason (risinek default)
    kDeauthLeaving = 3,
    kDisassocLeaving = 8,    // used on disassociation frames
    kClass3FromNonAssoc = 7,
};

// Frame control subtype constants (protocol, not invented).
constexpr uint16_t kFcDeauth     = 0x00C0;
constexpr uint16_t kFcDisassoc   = 0x00A0;
constexpr uint16_t kFcBeacon     = 0x0080;
constexpr uint16_t kFcProbeReq   = 0x0040;
constexpr uint16_t kFcProbeResp  = 0x0050;
constexpr uint16_t kFcAssocResp  = 0x0010;
constexpr uint16_t kFcAction     = 0x00D0;

// Build one deauth frame. dst = victim station MAC (or broadcast
// ff:ff.. for the blanket variant), bssid = target AP.
// Layout per wsl_bypasser (MIT): FC | dur | dst | src | bssid | seq |
// reason(le). Returns empty vector on invalid input.
std::vector<uint8_t> build_deauth(const MacAddr &bssid, const MacAddr &dst,
                                  DeauthReason reason);
// Disassociation twin (subtype a0, same addressing).
std::vector<uint8_t> build_disassoc(const MacAddr &bssid, const MacAddr &dst,
                                    DeauthReason reason);

// Directed/broadcast deauth campaign plan as DATA (M583 shape): what
// to send, how often, on which channel. No side effects here.
struct DeauthPlan {
    MacAddr bssid{};
    MacAddr victim{};      // all-zero = broadcast only
    uint8_t channel = 1;
    uint16_t per_round = 10;     // frames per target per round
    uint32_t round_interval_ms = 1000;
    DeauthReason reason = DeauthReason::kPrevAuthNotValid;
};

// Validate + expand one round of a plan into concrete frames.
// Returned frames alternate broadcast/directed when victim set.
std::vector<std::vector<uint8_t>> deauth_round_frames(const DeauthPlan &plan);

// ----------------------------------------------------- M125 beacon spam
// One SSID entry (M158 add / M161 save-load as text lines).
struct ApEntry {
    std::string ssid;
    uint8_t channel = 1;
};

// Beacon frame: FC | dur | dst=bcast | src=bssid | bssid | seq |
// timestamp(8) | interval(2) | cap(2) | IEs (SSID, DS param, supported
// rates, DTIM). Truncates/refuses oversized SSIDs.
std::vector<uint8_t> build_beacon(const MacAddr &bssid,
                                  const std::string &ssid, uint8_t channel,
                                  uint16_t beacon_interval_tu);

// Probe-response builder (Karma M81): answers a client's probe for
// `ssid` as if we were that AP. Same IE shape as beacon plus the
// listened SSID echoed verbatim.
std::vector<uint8_t> build_probe_response(const MacAddr &bssid,
                                          const std::string &ssid,
                                          uint8_t channel);

// Probe-request flood builder (M128): advertised SSID may be empty
// (wildcard broadcast probe) — that is the flood primitive.
std::vector<uint8_t> build_probe_request(const MacAddr &client,
                                         const std::string &ssid_wildcard_ok,
                                         uint8_t channel);

// SSID-list generation (M159): deterministic pseudo-random SSID
// generator (seeded; same seed -> same list, host-testable).
std::vector<std::string> generate_ssids(uint32_t seed, std::size_t count);

// Themed pack (M127 requirement from the beacon-spam cluster): a
// fixed novelty SSID list (Rick Roll themed per the matrix note).
const std::vector<std::string> &rickroll_pack();

// SSID list container with save/load (M161) as newline text.
struct SsidList {
    std::vector<ApEntry> entries;
    bool add(const std::string &ssid, uint8_t channel);
    bool remove(std::size_t index);
    std::string serialize() const;               // one "ssid|channel" per line
    static SsidList parse(const std::string &text);
    std::size_t size() const { return entries.size(); }
};

// Campaign plan: rotate beacons across the list (M125 list mode).
struct BeaconPlan {
    SsidList list;
    bool randomize_order = false;   // M126 random-generation flavor
    uint32_t seed = 1;
    uint16_t beacon_interval_tu = 100;
};

// Expand one rotation pass into beacon frames in list order (or
// seeded shuffled order when randomize_order).
std::vector<std::vector<uint8_t>> beacon_pass_frames(const BeaconPlan &plan);

// ------------------------------------------------- M132 more attacks
// Channel-switch announcement (M132): Action frame w/ Spectrum
// Management element telling clients to hop — disruptive but legal
// management traffic on OUR network.
std::vector<uint8_t> build_channel_switch(const MacAddr &bssid,
                                          const MacAddr &dst,
                                          uint8_t new_channel,
                                          uint8_t countdown_tbtt);

// M130 Bad Message: minimal EAPOL-Key frame with self-inconsistent
// key-data lengths (descriptor body claims more than the frame
// carries) — parser-abuse probe, sent sparingly.
std::vector<uint8_t> build_eapol_bad_message(const MacAddr &bssid,
                                             const MacAddr &sta);

// M131 Assoc Sleep: association response granting a maximal listen
// interval so the client dozes longer than it should.
std::vector<uint8_t> build_assoc_sleep(const MacAddr &bssid,
                                       const MacAddr &sta,
                                       uint16_t listen_interval);

// M133 Quiet Time: action frame carrying a Quiet IE (aggressive
// quiet-period shaping, Marauder-modeled).
std::vector<uint8_t> build_quiet_time(const MacAddr &bssid,
                                      const MacAddr &dst,
                                      uint8_t quiet_count,
                                      uint16_t quiet_period_tu,
                                      uint16_t quiet_duration_tu);

// -------------------------------------------- M91/M581 HCCAPX export
// HCCAPX v4 structure (hashcat.net wiki; serializer adapted from
// risinek MIT, host-endian-safe here: written little-endian on
// serialize()). Message pair semantics per wiki; message_pair 255 =
// no complete pair yet (honest "nothing captured" sentinel).
struct Hccapx {
    uint32_t signature = 0x58504348;  // "HCPX"
    uint32_t version = 4;
    uint8_t message_pair = 255;
    uint8_t essid_len = 0;
    uint8_t essid[kMaxSsidLen] = {0};
    uint8_t keyver = 2;
    uint8_t ap_mac[6] = {0};
    uint8_t nonce_ap[32] = {0};
    uint8_t sta_mac[6] = {0};
    uint8_t nonce_sta[32] = {0};
    uint16_t eapol_len = 0;
    uint8_t eapol[256] = {0};
    uint8_t mic[16] = {0};

    bool complete() const { return message_pair != 255; }
};

// Serialize to the on-disk 392+-byte HCCAPX v4 image (little-endian
// integers, exactly as Hashcat expects).
std::vector<uint8_t> hccapx_serialize(const Hccapx &h);

// --- EAPOL capture plumbing fed by the (bench-owed) frame analyzer --
// Minimal EAPOL-Key interest test: does this L2 frame body carry an
// EAPOL-Key message we care about (ethertype 0x888e, type 3=key)?
bool frame_is_eapol_key(const uint8_t *body, std::size_t len);

// Identify handshake message role of an EAPOL-Key body: 1 = AP->STA
// (ANonce present), 2 = STA->AP (SNonce + MIC). Uses the key-info
// field bits (install/ack) per the 802.11 4-way dance: ack set =>
// message 1, mic set + ack clear => message 2.
// Returns 0 when undeterminable (caller skips the frame).
unsigned eapol_handshake_role(const uint8_t *key_body, std::size_t len);

// Record a parsed handshake half into the accumulator; once an M1 and
// an M2 for the same AP/STA pair are seen, accumulator completes and
// message_pair is set (M2E2 per wiki when both live-captured).
struct HandshakeAccumulator {
    bool have_m1 = false;
    bool have_m2 = false;
    Hccapx out{};

    void begin(const std::string &essid);
    // Feed the full 802.11 data frame BODY after the LLC/SNAP header
    // is stripped by the analyzer; key_body points at the EAPOL
    // structure itself.
    void feed_message1(const uint8_t *key_body, std::size_t len,
                       const MacAddr &ap, const MacAddr &sta);
    void feed_message2(const uint8_t *key_body, std::size_t len,
                       const MacAddr &ap, const MacAddr &sta);
    const Hccapx *result() const { return out.complete() ? &out : nullptr; }
};

// ------------------------------------------- M90 PCAP record helper
// One minimal pcap global header + per-record writer: capture export
// reuses LogStore's bigger writers on device; this builds the classic
// libpcap image in-memory for a handshake capture bundle (LINKTYPE
// 105 = 802.11). Host-testable round trip.
std::vector<uint8_t> pcap_global_header_80211();
std::vector<uint8_t> pcap_record(const uint8_t *frame, std::size_t len,
                                 uint32_t ts_sec, uint32_t ts_usec);

}  // namespace redwifi
