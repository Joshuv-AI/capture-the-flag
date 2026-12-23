#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Red BLE Attacks — pure logic core (Lane 3, Red "Bluetooth Attacks"
// family). LVGL-free and radio-free: every payload builder, plan,
// parser and verdict in this file is host-testable
// (tests/host/ble_attacks_logic.cpp). The radio work lives behind
// ble_radio.h (device task / sim stubs); the screens live in
// redble_module.cpp.
//
// PORT-FIRST / PROVENANCE (docs/FEATURE-MODULE-INTERFACE.md §0,
// docs/PARITY-MATRIX.md, recorded in docs/PROVENANCE.md in the same
// commits): upstream sources are NOT vendored in this repo, so —
// exactly as Lane 4 recorded for its Marauder/Bruce winners — the
// ports below are behavior reimplementations from the winners'
// published formats and the public Bluetooth / vendor protocol
// descriptions, never copies of upstream code. Winners per row:
//   M143 Apple spam      ESP32Marauder (MIT)   — Apple BLE spam winner
//   M144 Swift Pair spam ESP32Marauder (MIT)   — Windows spam winner
//   M145 Samsung spam    ESP32Marauder (MIT)   — Samsung spam winner
//   M146 Flipper spam    ESP32Marauder (MIT)
//   M217 Android spam    Bruce (AGPL-3.0)      — FastPair spam winner
//   M219 Custom spam     Bruce (AGPL-3.0)
//   M416 PwnGrid spam    Evil-M5Project (MIT)
//   M519 CatDoS          Minino (AGPL-3.0)
//   M524 BLE Saturate    Minino (AGPL-3.0)     — saturation winner
//   M547 SourApple Crash original build (NEMO was inspiration-only;
//                        CVE-2023-42941 payload is a requirement)
//   M599 nRF24 spam      original build (POSEIDON inspiration-only)
//   M213 BLE Keyboard    Bruce (AGPL-3.0)      — BLE HID winner
//                        (+ M220 media control, M526 mouse/media
//                        requirements deduped into M213)
//   M221 BLE Suite       Bruce (AGPL-3.0) (+ M462 BitchatPoison,
//                        Evil-M5Project MIT, as a suite flow-step)
//   M454 GATT Explorer   Evil-M5Project (MIT)  — GATT explorer winner
//                        (+ M450 WhisperPair, M463 Lockpicker,
//                        Evil-M5Project MIT; M70 honeypot clone and
//                        M71 SkeletonKey fuzzing are HaleHound
//                        PROPRIETARY uniques — inspiration only, our
//                        own design, per the matrix)
//   M495 BLE Spoofer     ESP32-DIV (MIT)       — generic spoof winner
//                        (+ M87 FindMy, Evil-M5Project MIT; M522 Flock
//                        Simulator + M525 Matter Spoof, Minino
//                        AGPL-3.0; M577 pwnagotchi frames + M588
//                        clone/iBeacon are original builds —
//                        Minigotchi/POSEIDON inspiration only)
//   M497 BLE Jammer      ESP32-DIV (MIT) — needs the 3x nRF24 shield
//                        adapter; no transmit path exists on the CYD
//                        (see ble_radio.h: ble_radio_jammer_available)
// Blue pair (CR-7): M73 BLE spam-flood Hunter already lives on Blue
// (src/features/blue/attack.cpp, Attack-Against-You family); the Red
// execution screens cross-link to it by name.
//
// All multi-byte protocol fields below are written little-endian, as
// on the wire. Legacy advertising payloads are capped at 31 bytes;
// builders truncate-or-refuse rather than emit a malformed packet.

namespace redble {

constexpr std::size_t kMaxLegacyAdv = 31;

// One AD structure: [len][type][payload...], len counts type+payload.
bool ad_append(std::vector<uint8_t> &out, uint8_t type,
               const uint8_t *payload, std::size_t n);
bool ad_append_u16_payload(std::vector<uint8_t> &out, uint8_t type,
                           uint16_t first, const uint8_t *payload,
                           std::size_t n);
// Manufacturer-specific AD (type 0xFF) with a 16-bit company ID.
bool ad_manufacturer(std::vector<uint8_t> &out, uint16_t company,
                     const uint8_t *payload, std::size_t n);
// Flags AD (LE general discoverable, BR/EDR not supported).
void ad_flags(std::vector<uint8_t> &out);
// Complete local name AD (type 0x09); truncates the name to fit.
void ad_complete_name(std::vector<uint8_t> &out, const std::string &name);

// ------------------------------------------------------------ BLE Spam
// M143 anchor flow. One mode per deduped winner row; the flow-steps
// are modes of this one screen, per NAVIGATION-ASSIGNMENTS.md.
enum class SpamMode : uint8_t {
    kApple,          // M143 Sour Apple (ESP32Marauder)
    kSwiftPair,      // M144 Windows Swift Pair (ESP32Marauder)
    kSamsung,        // M145 Samsung (ESP32Marauder)
    kFlipper,        // M146 Flipper mix (ESP32Marauder)
    kAndroid,        // M217 Android FastPair (Bruce)
    kCustom,         // M219 user payload (Bruce)
    kPwnGrid,        // M416 PwnGrid spam (Evil-M5Project)
    kCatDos,         // M519 DOS / CatDoS (Minino)
    kSaturate,       // M524 BLE Saturate (Minino)
    kSourAppleCrash, // M547 crash variant (original build)
    kNrf24,          // M599 spam via nRF24 (original build)
    kCount,
};

const char *spam_mode_name(SpamMode m);
const char *spam_mode_row(SpamMode m);  // "M143" etc.

// Transmission plan for a mode: advertising interval, whether the
// source MAC rotates per packet (M524), and whether the flow is a
// connection-request flood rather than adverts (M519 CatDoS).
struct SpamPlan {
    uint16_t interval_ms;
    bool rotate_mac;
    bool connect_flood;
};
SpamPlan spam_plan(SpamMode m);

// Payload builders. `seed` drives the deterministic per-packet
// variation (device type / random fields) so host tests are stable
// and the device task can vary packets by reseeding. All return the
// full legacy advertising payload (AD structures, <= 31 bytes);
// empty vector = refused (bad input).
std::vector<uint8_t> build_spam_payload(SpamMode m, uint32_t seed,
                                        const std::string &name = "");

// Apple continuity proximity-pairing packet (M143). Device types are
// the AppleJuice set the matrix makes a requirement on M143
// (selectable device types from the deduped sibling rows).
std::size_t apple_device_type_count();
const char *apple_device_type_name(std::size_t idx);
std::vector<uint8_t> build_apple_spam(std::size_t device_type_idx,
                                      uint32_t seed);
// Swift Pair (M144): Microsoft company ID, custom device name is the
// requirement inherited from deduped M215.
std::vector<uint8_t> build_swiftpair_spam(const std::string &name);
// Samsung watch-pairing packet (M145).
std::vector<uint8_t> build_samsung_spam(uint8_t model, uint32_t seed);
// Android FastPair (M217): service data for UUID 0xFE2C + 3-byte
// model ID + TX power byte, the published FastPair advert shape.
std::vector<uint8_t> build_android_spam(uint32_t model_id);
// Custom spam (M219): caller-supplied manufacturer payload under the
// HID-service company placeholder the upstream uses; refused when it
// cannot fit a legacy advert.
std::vector<uint8_t> build_custom_spam(const uint8_t *payload,
                                       std::size_t n);
// PwnGrid spam (M416): pwnagotchi-style peer advert.
std::vector<uint8_t> build_pwngrid_spam(const std::string &name,
                                        uint32_t pwnd_tot);
// SourApple crash variant (M547, original build): continuity packet
// with the oversized/random-length fields of the CVE-2023-42941
// class. Deterministic in `seed`.
std::vector<uint8_t> build_sourapple_crash(uint32_t seed);

// nRF24 transport (M599, original build): a complete on-air BLE
// advertising-channel packet synthesized for an nRF24L01+ — preamble,
// the fixed BLE access address (0x8E89BED6, LSB-first on air), PDU,
// advertiser MAC (reversed), payload, CRC-24/BLE, then data
// whitening for the advertising channel index. Returns the byte
// stream to clock out of the radio; empty = payload too long.
// ble_crc24 / ble_whiten / ble_dewhiten are exposed for the host
// round-trip test.
uint32_t ble_crc24(const uint8_t *data, std::size_t n,
                   uint32_t init = 0x555555);
void ble_whiten(uint8_t *data, std::size_t n, uint8_t channel);
inline void ble_dewhiten(uint8_t *data, std::size_t n, uint8_t channel) {
    ble_whiten(data, n, channel);  // whitening is its own inverse
}
std::vector<uint8_t> nrf24_encode_advert(const uint8_t mac[6],
                                         const uint8_t *payload,
                                         std::size_t n, uint8_t channel);

// ------------------------------------------------------- Spoof & Clone
// M495 anchor flow; flow-steps are modes of the one screen.
enum class SpoofMode : uint8_t {
    kCloneIBeacon,  // M588 clone + emit / iBeacon (original build)
    kFindMy,        // M87 FindMy advertiser (Evil-M5Project)
    kFlockSim,      // M522 Flock Simulator (Minino)
    kMatter,        // M525 BLE Matter Spoof (Minino)
    kPwnagotchi,    // M577 befriending frames (original build)
    kGenericClone,  // M495 generic clone of a captured advert (ESP32-DIV)
    kCount,
};
const char *spoof_mode_name(SpoofMode m);
const char *spoof_mode_row(SpoofMode m);

// A captured advert, the clone source for M495/M588.
struct CapturedAdvert {
    uint8_t mac[6] = {0, 0, 0, 0, 0, 0};
    std::string name;
    std::vector<uint8_t> payload;  // AD structures
    int8_t rssi = 0;
};
// Clone = re-emit the captured payload verbatim (M495). Refused when
// the capture cannot fit a legacy advert.
std::vector<uint8_t> build_clone_advert(const CapturedAdvert &cap);
// iBeacon (M588 emit half): Apple company ID, type 0x02, len 0x15.
std::vector<uint8_t> build_ibeacon(const uint8_t uuid[16],
                                   uint16_t major, uint16_t minor,
                                   int8_t tx_power);
// FindMy offline-finding advert (M87): Apple company ID, type 0x12,
// the published 25-byte key/status payload shape; `key_fragment`
// supplies the rolling public-key bytes (first 22 used).
std::vector<uint8_t> build_findmy_advert(const uint8_t *key_fragment,
                                         std::size_t n, uint8_t status);
// Flock Safety simulator (M522): the detector-auditing test emitter —
// company ID 0x09C8, the same signature Lane 1's fingerprint pack
// flags (src/features/scan/fingerprints.cpp), so Blue can verify its
// own detection against a known emitter.
std::vector<uint8_t> build_flock_sim();
// Matter commissioning advert (M525): service data for UUID 0xFFF6 —
// discriminator (12-bit), vendor, product, commissioning flags, per
// the published Matter-over-BLE advert layout.
std::vector<uint8_t> build_matter_spoof(uint16_t discriminator,
                                        uint16_t vendor_id,
                                        uint16_t product_id);
// Pwnagotchi befriending frame (M577): manufacturer payload carrying
// the peer name / pwnd count fields the pwnagotchi peer protocol
// announces; the offensive twin of Blue's M100 detection.
std::vector<uint8_t> build_pwnagotchi_frame(const std::string &name,
                                            uint32_t pwnd_tot,
                                            uint32_t uptime_s);
// BitChat poison frame (M462, flow-step of the M221 BLE Suite): a
// complete-name advert whose announce payload carries an oversized,
// TLV-overlapping nickname field — the malformed-announce class the
// upstream targets. Deterministic in `seed`.
std::vector<uint8_t> build_bitchat_poison(uint32_t seed);

// ------------------------------------------------------------ GATT flow
// M454 anchor flow (GATT Attacks): explorer + WhisperPair (M450),
// honeypot clone (M70), SkeletonKey fuzzing (M71), Lockpicker (M463).
struct GattChar {
    std::string uuid;      // "0x2A00" short form or full 128-bit
    uint16_t handle = 0;
    uint8_t props = 0;     // ATT property bits (read 0x02, write 0x08,
                           // write-no-resp 0x04, notify 0x10, ...)
    bool props_known = false;
};
struct GattService {
    std::string uuid;
    uint16_t start = 0;
    uint16_t end = 0;
    std::vector<GattChar> chars;
};
struct GattProfile {
    std::string name;
    std::string mac;
    std::vector<GattService> services;
    bool has_service(const char *uuid16) const;  // "0xFE2C" style
    const GattChar *find_char(const char *uuid16) const;
};

// Parse a GATT dump in the explorer's line format (also the format
// the sim's scripted targets use):
//   SVC 0x1800 0x0001 0x0005
//   CHR 0x2A00 0x0003 0x02
// Unknown lines are skipped; returns false only when no SVC parsed.
bool parse_gatt_dump(const std::string &text, GattProfile &out);
std::string dump_gatt_profile(const GattProfile &p);

// One explorer / suite finding. `row` is the parity row the check
// belongs to so the screen can name it.
struct GattFinding {
    const char *row;
    std::string text;
    bool actionable;  // an executing follow-up exists (write/fuzz/pair)
};
// Explorer analysis shared by M454 and the M221 suite scan:
// writable-without-auth characteristics, FastPair presence,
// HFP presence (CVE-2025-36911 check surface), known lock services.
std::vector<GattFinding> gatt_findings(const GattProfile &p);

// WhisperPair verdict (M450): FastPair service present + an
// unencrypted / unauthenticated model-ID or anti-spoofing-key
// characteristic is the published vulnerability shape.
enum class WhisperVerdict : uint8_t {
    kNotFastPair,     // no FastPair service — nothing to attempt
    kLooksProtected,  // FastPair present, key char not writable-open
    kVulnerableShape, // FastPair present + open key/model char
};
WhisperVerdict whisperpair_verdict(const GattProfile &p);
const char *whisper_verdict_name(WhisperVerdict v);

// Honeypot clone (M70, our own design from the one-line spec): the
// clone profile is the captured profile re-homed under a new name —
// services/chars copied verbatim so a connecting peer sees the same
// shape. Pure copy here; advertising it is the radio layer's job.
GattProfile honeypot_clone(const GattProfile &src,
                           const std::string &clone_name);

// SkeletonKey fuzz payloads (M71, our own design): the deterministic
// mutation set tried against one writable characteristic — empty,
// zero, all-ones, boundary lengths, oversized. Never random: a fuzz
// run must be reproducible from its index.
std::vector<std::vector<uint8_t>> skeletonkey_payloads();

// Lockpicker (M463): known BLE smart-lock service table (subset of
// the published lock-service UUIDs; names from this repo's
// DOOR-SIGNATURES curation practice). "" = not a known lock service.
const char *lock_service_name(const char *uuid16);

// ------------------------------------------------------------ BLE HID
// M213 anchor (BLE Keyboard) + M220 media control + M526 mouse/media
// requirements. Report builders are the standard USB HID report
// shapes the BLE HID service carries.
struct HidKeyboardReport {
    uint8_t modifier = 0;
    uint8_t key = 0;  // single-key reports; rollover is a bench item
};
std::vector<uint8_t> keyboard_report_bytes(const HidKeyboardReport &r);
// USB HID keycode for a character (letters, digits, space, enter,
// punctuation subset); 0 = unmapped. Shift folds into `modifier`.
bool hid_key_for_char(char c, HidKeyboardReport &out);
// Type-a-string plan (BadKB-over-BLE requirement from deduped M590):
// one report per character, release report between keys.
std::vector<HidKeyboardReport> hid_type_plan(const std::string &text);
// Consumer-control (media) report, M220: 16-bit usage, little-endian.
std::vector<uint8_t> consumer_report_bytes(uint16_t usage);
uint16_t consumer_usage_for(const char *name);  // "play_pause", ...
// Mouse report (M526 requirement): buttons + signed deltas + wheel.
std::vector<uint8_t> mouse_report_bytes(uint8_t buttons, int8_t dx,
                                        int8_t dy, int8_t wheel);

// ------------------------------------------------------------ BLE Suite
// M221 anchor: the named suite — Quick Vuln Scan, Deep Profiling,
// FastPair / HFP / Audio / HID attack suites, Universal Attack Chain,
// plus BitchatPoison (M462). The scan half is pure: findings over a
// profile; the executing halves route through the GATT/spam flows.
struct SuiteFinding {
    const char *suite;  // "Quick Vuln Scan", "FastPair", ...
    std::string text;
};
std::vector<SuiteFinding> suite_scan(const GattProfile &p);



// ------------------------------------------------------------ Jammer
// M497 BLE Jammer (ESP32-DIV): no transmit path on the CYD — it needs
// the 3x nRF24 shield adapter (docs/ADAPTERS.md). This plan is data
// only: the advertising channels it would hop, and the gate state.
struct JammerPlan { uint8_t channels[3]; bool shield_required; };
JammerPlan jammer_plan();
// GATT write gate (M454/M71): true only when the profile names the
// char and it is known-writable — the executing flows refuse any
// other target instead of guessing at handles.
bool gatt_char_writable(const GattProfile &p, const char *uuid16);

}  // namespace redble
