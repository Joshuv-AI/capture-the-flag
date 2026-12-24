#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/red/ir_tools.h"

// Flipper `.ir` file parser / writer / encoder dispatch — IR & Remotes
// integration (M237 receiver saves, M238 custom IR, M315 universal
// library, M507 saved profiles, M508 universal controller all consume
// this format). Built to the clone-verified Flipper spec in
// sources/flipperzero-firmware/documentation/file_formats/
// InfraredFileFormats.md (GPL-3.0 firmware, in pool; this is an
// original implementation from that documented format, no code copied).
//
// Format (Version 1):
//   Filetype: IR signals file        (or "IR library file")
//   Version: 1
//   #
//   name: Power
//   type: parsed                     (or raw)
//   protocol: NEC                    (parsed only; 13 named protocols)
//   address: 08 00 00 00             (parsed only; exactly 4 hex bytes)
//   command: 05 00 00 00             (parsed only; exactly 4 hex bytes)
//   frequency: 38000                 (raw only)
//   duty_cycle: 0.330000             (raw only)
//   data: 504 3432 ...               (raw only; 1..1024 timings, us)
//
// Size cap: 512 KiB (Lane 11 format-survey target for `.ir`; in-pool
// universal libraries reach 321,081 B for ac.ir, so 512 KiB covers the
// whole pooled corpus with headroom). Oversize input is rejected, never
// truncated-and-parsed.

namespace redir {

inline constexpr std::size_t kIrFileMaxBytes = 512 * 1024;
inline constexpr std::size_t kIrRawMaxTimings = 1024;

struct IrSignal {
    std::string name;
    bool raw = false;
    // parsed form
    std::string protocol;  // one of ir_protocol_names()
    uint32_t address = 0;  // 4 bytes, first byte in the file = LSB
    uint32_t command = 0;
    // raw form
    uint32_t frequency = 38000;
    float duty_cycle = 0.33f;
    Timings data;
};

struct IrFile {
    bool library = false;  // "IR library file" vs "IR signals file"
    std::vector<IrSignal> signals;
};

// The 13 parsed protocols named by the Flipper spec.
const std::vector<std::string> &ir_protocol_names();
bool ir_protocol_known(const std::string &name);

// Parse a whole `.ir` file. Strict: wrong filetype, version != 1,
// missing/duplicate fields, unknown protocol, non-4-byte hex, empty or
// >1024-entry raw data, and input over kIrFileMaxBytes all fail with a
// human-readable `err`. On failure `out` is untouched.
bool ir_file_parse(const std::string &text, IrFile &out, std::string &err);

// Serialize back to canonical Flipper form (round-trips through
// ir_file_parse to an equal structure).
std::string ir_file_write(const IrFile &f);

// True when this tree has a real encoder for the signal. Raw signals
// always encode (their timings are the payload). Parsed protocols with
// encoders: NEC, NECext, Samsung32, SIRC, SIRC15, SIRC20, RC5, RC5X,
// RC6. Parsed NEC42 / NEC42ext / Kaseikyo / RCA parse and store but
// report false here — never silently mangled into another protocol.
bool ir_signal_encodable(const IrSignal &s);

// Encode to a mark/space timing train (see ir_tools). Raw signals copy
// their stored data. Returns false (empty out) when !ir_signal_encodable.
bool ir_signal_encode(const IrSignal &s, Timings &out);

}  // namespace redir
