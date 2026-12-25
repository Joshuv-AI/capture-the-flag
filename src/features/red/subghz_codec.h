#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Sub-GHz protocol decode + Flipper .sub interop (M689 foundation,
// Part S) — Konan lane, Dec 24, 2026.
//
// Grounding: Flipper's own SubGhzFileFormats.md (fetched today from
// flipperdevices/flipperzero-firmware dev documentation) — the .sub
// text format, presets, and Princeton example are transcribed from
// that spec. Protocol discriminators implement the PUBLIC timing
// geometries (Princeton/PT2262-class EV1527 timing soup is decades-
// documented; KeeLoq hopping recognised by preamble structure).
//
// Scope: STATIC codec family first (Princeton/EV1527/CAME-TWSM/
// Holtek HT12E) — these cover the >70% majority of cheap consumer
// remotes (gate openers, doorbells, outlets). KeeLoq HCS301-class
// hopping: recognize + record (serial+counter extraction) now;
// PREDICTION math lands with its own suite (bench-gated per matrix).
//
// RFC discipline: pure logic, timings-in/particles-out. The radio
// lane feeds µs pulses; this core emits .sub text + verdicts.

namespace subghz {

// One captured pulse train (µs), alternating high/low like RAW_Data.
struct PulseTrain {
    std::vector<int32_t> timings_us;   // sign alternates, per .sub RAW
    uint32_t frequency_hz = 433920000;
};

// ----------------------------------------------------- classification
enum class Codec : uint8_t {
    kUnknown = 0,
    kPrinceton,   // PT2262/Royal-class 24-bit, TE ~ 350-450us
    kEV1527,      // 20-bit tri-state preamble style, ~1-12us sync
    kCame,        // 12-bit, TE ~ 280-320us tombola
    kHoltek,      // HT12E 12-bit address + 4 data
    kKeeLoq,      // HCS301 66-bit hopping (recognized+recorded)
    kRaw,         // unclassified but storable
};

const char *codec_name(Codec c);

struct DecodeResult {
    Codec codec = Codec::kUnknown;
    uint32_t key = 0;          // payload bits value (right-aligned)
    uint8_t bit_count = 0;
    uint32_t te_us = 0;        // measured elementary quantum
    uint8_t confidence = 0;    // 0-100, timing-margin based
};

// Classify one pulse train (expects at least 2 repeats for confidence;
// single repeat halves the score honestly).
DecodeResult classify(const PulseTrain &t);

// ---- EV1527/Princeton shared timing model ----
// Sync: 1 TE high, 31 TE low (Princeton) or ~4/124 rows (EV1527
// variants normalise to TE multiples). Bits: 
//   0 = 1TE hi + 3TE lo /  1 = 3TE hi + 1TE lo  (Princeton),
//   EV1527: 0 = 1+3, 1 = 3+1 (ratio swapped labels, same geometry).
DecodeResult decode_princeton_family(const PulseTrain &t, bool is_1527);

// CAME 12-bit: pulse ratio 1:2 (TE~285), reed-sync 36 TE low.
DecodeResult decode_came(const PulseTrain &t);

// Holtek HT12E: 12 bits + pilot (12 TE low), same 1:3 bit cells.
DecodeResult decode_holtek(const PulseTrain &t);

// KeeLoq HCS301 recognizer: 66-bit PWM-encoded + header + guard.
// Extracts serial (bits 32..0 LSB) + rolling counter (bits 47..32),
// leaving hopping math to the prediction suite (matrix honesty).
struct KeeLoqRead {
    bool valid = false;
    uint32_t serial = 0;
    uint16_t counter = 0;
    uint32_t btn_code = 0;
    uint32_t te_us = 0;
};
KeeLoqRead recognize_keeloq(const PulseTrain &t);

// ------------------------------------------------------- .sub codec
// Emit a Flipper-compatible key file (verbatim format per the spec
// fetched today — header/preset/protocol fields, Ook650Async preset
// is our default match for Princeton-family captures).
std::string emit_sub_princeton(const DecodeResult &d, uint32_t freq_hz);
std::string emit_sub_ev1527(const DecodeResult &d, uint32_t freq_hz);
std::string emit_sub_came(const DecodeResult &d, uint32_t freq_hz);
std::string emit_sub_raw(const PulseTrain &t);

// Parse a .sub (key or RAW) back into a PulseTrain for re-play:
bool parse_sub(const std::string &text, PulseTrain &out, Codec &kind);

// ------------------------------------------------- prediction queue
// Rolling-code learner: successive presses from ONE remote build the
// counter trajectory; prediction available once >=3 samples trusted.
struct RollingSequence {
    Codec codec = Codec::kUnknown;
    uint32_t serial = 0;
    uint16_t counters[8] = {};
    uint8_t count = 0;
    uint32_t te_history[8] = {};
};
bool rolling_observe(RollingSequence &rs, const KeeLoqRead &kr);
// Next-counter forecast when the delta stabilizes (+1/-wrap or
// simple stride): returns false while unstable (honesty).
bool rolling_predict_next(const RollingSequence &rs, uint16_t &out);

}  // namespace subghz
