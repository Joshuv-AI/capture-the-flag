#pragma once
// Lane 5 Part M - LF RFID family: M671 + M643 + M644 + M645.
//
// M671 is the anchor: the full 25-protocol LF checklist from the
// Flipper lfrfid protocol library (GPL-3.0, in pool at
// sources/flipperzero-firmware) with add-manually encode + decode.
// Protocols with a public, checksummed frame layout (EM4100, H10301,
// AWID 26, Pyramid 26, FDX-A, FDX-B) get real encode/decode with
// parity/CRC validation. Protocols whose frame layout is proprietary
// or undocumented in the pool sources are carried as named raw-bit
// entries (add-manually takes the raw bit string; decode returns the
// raw bits) - named in kLfRawOnly below, never faked as parsed.
//
// M643: LF RAW waveform capture (.raw record / replay / convert).
// M644: T5577 deep tool (block editor, password set/sniff/wipe).
// M645: LF RFID fuzzer (dictionary / sequential / random / UID-search).
//
// Everything here is the data/logic layer. The 125 kHz front-end
// (reader field, ASK/FSK/PSK demod, tag write) is adapter hardware:
// screens gate on AdapterKind::kLfRfid and bench verification of the
// radio half is owed. Provenance: docs/PROVENANCE.md (Part M rows).
#include <cstdint>
#include <string>
#include <vector>

namespace ctf {

// ---------------------------------------------------------------- M671
struct LfProtocol {
    const char *name;
    uint16_t bits;        // full frame length in bits
    bool parsed;          // true = real encode/decode; false = raw-only
    bool has_facility;    // facility/site code field exists
};

int lf_protocol_count();
const LfProtocol &lf_protocol_at(int idx);
int lf_protocol_find(const char *name); // -1 when unknown

struct LfTag {
    int proto = -1;
    uint32_t facility = 0;
    uint64_t card = 0; // 64-bit: EM4100/FDX IDs exceed 32 bits
    std::string raw_hex; // raw-only protocols: the frame as hex
};

// Encode a tag to its on-air bit frame (one byte per bit, 0/1).
// Raw-only protocols take raw_hex in right-aligned numeric form:
// frames whose length is not a multiple of 4 (26/37-bit) are entered
// padded to a whole nibble with leading zeros.
bool lf_encode(const LfTag &tag, std::vector<uint8_t> &bits_out, std::string &err);
// Decode: tries every parsed protocol whose length matches and whose
// parity/CRC validates; raw-only protocols match on exact length.
// Two honest ambiguities at this layer: (1) the 26-bit Wiegand family
// (H10301/AWID/Pyramid) shares one frame + parity scheme, so decode
// resolves to the canonical H10301 entry - AWID/Pyramid remain
// distinct encode/add-manually entries; (2) FDX-A is not a decode
// candidate - its frame is bit-identical to FDX-B here and only the
// front-end's on-air coding can tell them apart, so decode reports
// FDX-B. The first raw-only protocol at a given length is the raw
// fallback for frames no parsed protocol validates.
bool lf_decode(const std::vector<uint8_t> &bits, LfTag &out);
// Human one-liner, e.g. "EM4100 ID: 0102030405".
std::string lf_describe(const LfTag &tag);

// ---------------------------------------------------------------- M643
// A raw capture is a run-length waveform: signed microsecond
// durations, positive = field high, negative = field low (the shape
// Flipper's LFRFIDRaw.md documents for .raw files).
struct LfRaw {
    std::vector<int32_t> dur_us;
    uint32_t total_us() const;
};
std::string lfraw_write(const LfRaw &raw); // .raw file text
bool lfraw_parse(const std::string &text, LfRaw &out, std::string &err);
// Convert: manchester-decode a captured ASK waveform at the given
// half-bit period into a bit frame (the .raw -> protocol path).
bool lfraw_manchester_decode(const LfRaw &raw, int half_bit_us,
                             std::vector<uint8_t> &bits_out);
// Synthesize the waveform for a bit frame (replay/test path).
LfRaw lfraw_from_manchester(const std::vector<uint8_t> &bits, int half_bit_us);

// ---------------------------------------------------------------- M644
// ATA5577 (T5577) memory image: page 0 = config block 0 + user blocks
// 1-7, page 1 = config + traceability. Block-level editor model with
// the datasheet operations the Flipper/Unleashed T5577 app exposes.
struct T5577 {
    uint32_t page[2][8] = {};
    bool locked(int pg, int blk) const; // per-block lock bit lives in config
};
struct T5577Config {
    uint8_t master_key = 0;   // bits 1-4 of block 0 page 0
    uint8_t bitrate = 0;      // RF divisor code
    uint8_t modulation = 0;   // 0 direct,1 manchester,2 PSK1,3 PSK2,4 PSK3,5 FSK1,6 FSK2,7 NRZ
    bool pwd_enabled = false; // password mode
    bool aor = false;         // answer-on-request
    bool otp = false;
    uint8_t max_block = 0;    // blocks presented to a reader
};
uint32_t t5577_config_encode(const T5577Config &c);
T5577Config t5577_config_decode(uint32_t block0);
bool t5577_write_block(T5577 &t, int pg, int blk, uint32_t value, std::string &err);
void t5577_wipe(T5577 &t);                       // user blocks zeroed, config defaulted
void t5577_set_password(T5577 &t, uint32_t pwd); // password slot (page 0 block 7 per ATA5577 pwd mode)
// Sniff: find a password in a demodulated T5577 write-command stream
// (opcode 0b10 + 32-bit password + block address, ATA5577 write frame).
bool t5577_sniff_password(const std::vector<uint8_t> &bits, uint32_t &pwd_out, int &blk_out);
uint32_t t5577_test_mode_config(); // master key 6 = datasheet test mode

// ---------------------------------------------------------------- M645
enum class LfFuzzMode : uint8_t { kDictionary, kSequential, kRandom, kUidSearch };
struct LfFuzzer {
    LfFuzzMode mode = LfFuzzMode::kDictionary;
    int proto = -1;
    uint32_t seed = 1;
    uint32_t cursor = 0;      // dictionary/sequential position
    uint32_t range_lo = 0, range_hi = 0; // sequential/random card range
    bool next(LfTag &out);    // false when the run is exhausted
    uint32_t remaining() const;
};
// Well-known/default UIDs the dictionary mode walks (published test
// and default credentials, as in the Unleashed fuzzer dictionary).
int lf_fuzz_dictionary_count(int proto);

} // namespace ctf
