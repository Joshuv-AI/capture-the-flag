#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Red IR & Remotes pure logic — Lane: Red RF/NFC/IR (Dec 23, 2026).
// LVGL-free, host-tested in tests/host/redrf_logic.cpp.
//
// Port-first provenance (docs/PARITY-MATRIX.md; rows in
// docs/PROVENANCE.md, same commits):
// - M236 TV-B-Gone: Bruce (AGPL-3.0) winner. The protocol encode
//   tables below are the public IR protocol timings (NEC / SIRC /
//   Samsung32 / RC5 / RC6 are published protocol specs); the
//   TV-B-Gone power-code set is a compact brand table in that same
//   public-timing form, not a copy of Bruce's code database.
// - M315 Universal Remote + M317 IR Dazzler: GhostESP Revival
//   (GPL-3.0) winners. M237 IR Receiver + M238 Custom IR: Bruce
//   (AGPL-3.0) winners. M311 IR learn mode: GhostESP Revival
//   (GPL-3.0). The learn-mode decoder below identifies protocols
//   from captured mark/space timings — the shared portable core.
//
// Hardware truth (docs/ADAPTERS.md): IR TX on GPIO27 (CN1), IR RX on
// GPIO35 (P3 companion, input-only — correct direction for a
// receiver). Fits only when no SPI adapter is fitted. GPIO17 is
// RESERVED for the LED and is never used here.

namespace redir {

// A duration train: alternating mark/space lengths in microseconds,
// starting with a mark. This is the Flipper `.ir` / Bruce raw shape.
using Timings = std::vector<uint32_t>;

// ------------------------------------------------------------ encode --
// NEC (and NECext when ext=true: 16-bit address, no complement).
Timings ir_encode_nec(uint8_t address, uint8_t command, bool ext = false);
// Samsung32: address sent twice, then command + complement.
Timings ir_encode_samsung32(uint8_t address, uint8_t command);
// Sony SIRC: bits = 12, 15 or 20 (command 7 bits, rest address).
Timings ir_encode_sirc(uint32_t address, uint8_t command, int bits = 12);
// Philips RC5: Manchester, 14 bits (2 start, toggle, 5 addr, 6 cmd).
Timings ir_encode_rc5(uint8_t address, uint8_t command, bool toggle = false);
// NECext: 16-bit address (LSB first, no complement), command + complement.
// (The 8-bit ir_encode_nec ext flag cannot carry a 16-bit address; this
// is the encoder the `.ir` NECext form dispatches to.)
Timings ir_encode_nec_ext(uint16_t address, uint8_t command);
// Philips RC5X: like RC5, but command bit 6 rides inverted in the S2
// start-bit position (7-bit command total).
Timings ir_encode_rc5x(uint8_t address, uint8_t command, bool toggle = false);
// Philips RC6 mode 0: 2666/889 leader, Manchester half-bit 444 us,
// start + 3 mode bits (000) + double-width toggle + 8 addr + 8 cmd,
// MSB first. Timings per the Flipper in-pool RC6 protocol spec.
Timings ir_encode_rc6(uint8_t address, uint8_t command, bool toggle = false);

// ------------------------------------------------------------ decode --
// M237/M311 learn mode: identify a captured train and, for NEC /
// Samsung32, recover address + command.
struct IrDecode {
    std::string protocol = "unknown";
    uint32_t address = 0;
    uint32_t command = 0;
    bool valid = false;
};
IrDecode ir_identify(const Timings &t);

// -------------------------------------------------------- TV-B-Gone --
// M236: power-off codes by brand, in protocol form (encoded on the
// fly by the functions above — no waveform blobs are stored).
struct TvPowerCode {
    const char *brand;
    const char *protocol;  // "NEC" / "Samsung32" / "SIRC12" / "RC5"
    uint32_t address;
    uint32_t command;
};
extern const TvPowerCode kTvPowerCodes[];
extern const std::size_t kTvPowerCodeCount;
// Encode one table entry (empty train for an unknown protocol name).
Timings tv_power_encode(const TvPowerCode &code);

// ---------------------------------------------------- universal remote --
// M315: the universal library's device categories + code counts.
// The full code library ships as files on SD (Flipper `.ir` format);
// these are the categories the remote screen lists.
struct IrCategory {
    const char *name;
    const char *sd_dir;  // directory under /ir on SD
};
extern const IrCategory kIrCategories[];
extern const std::size_t kIrCategoryCount;

// M317 IR Dazzler: 38 kHz carrier at high duty — parameters only;
// driving the LED is the adapter-present bench path.
struct DazzlerParams {
    uint32_t carrier_hz = 38000;
    int duty_pct = 50;
};
DazzlerParams dazzler_params();

}  // namespace redir
