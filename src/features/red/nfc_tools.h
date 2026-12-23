#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Red NFC & RFID pure logic — Lane: Red RF/NFC/IR (Dec 23, 2026).
// LVGL-free, host-tested in tests/host/redrf_logic.cpp.
//
// Port-first provenance (docs/PARITY-MATRIX.md; rows in
// docs/PROVENANCE.md, same commits):
// - M318 anchor + M225/M227/M228/M229/M230/M231/M232/M235: Bruce
//   (AGPL-3.0) read/clone/NDEF/emulate winners; M318 backend +
//   M319/M321/M323/M324/M326/M327: GhostESP Revival (GPL-3.0)
//   winners; M226 LF read: Bruce (AGPL-3.0). The PN532 radio work is
//   adapter-present bench-owed; the record/frame logic below is the
//   portable core those winners share (NDEF per NFC Forum spec,
//   EM4100 per its public frame format, MIFARE Classic per the public
//   sector layout + the well-known published default-key dictionary).
// - M512/M514/M515/M516 (Decode Access / Jam Reader / Tag Disrupt /
//   Disrupt Emulate): ESP32-DIV (MIT) winners — descriptor rows in
//   the toolkit screen; all are hold-to-confirm at the UI layer.
//
// Hardware truth (docs/ADAPTERS.md): PN532 fits board #1 in I2C mode
// on CN1 — 22=SCL, 27=SDA, IRQ=GPIO35 on P3 companion; RST unwired.
// GPIO17 is RESERVED for the LED and is never used here. M268/M269
// are the PN532 BLE / UART transport modes of the same toolkit.

namespace rednfc {

// ------------------------------------------------------------- NDEF --
// NFC Forum NDEF record layer (M228 write / M225 read surface).
struct NdefRecord {
    uint8_t tnf = 0;             // type name format
    std::string type;            // e.g. "T" (text), "U" (URI)
    std::vector<uint8_t> payload;
    bool message_begin = false;
    bool message_end = false;
    // Decoded convenience views (filled for Text / URI records).
    std::string decoded;         // text body or full URI
};

// Parse a raw NDEF message. Handles short records, the IL flag and
// 32-bit payload lengths; chunked records (CF) are rejected with an
// error rather than half-parsed. Returns false + err on malformed
// input.
bool ndef_parse(const uint8_t *data, std::size_t len,
                std::vector<NdefRecord> &out, std::string &err);
// Build a one-record NDEF Text message (M228).
std::vector<uint8_t> ndef_build_text(const std::string &text,
                                     const char *lang = "en");
// Build a one-record NDEF URI message with prefix compression.
std::vector<uint8_t> ndef_build_uri(const std::string &uri);
// URI prefix table lookup (NFC Forum RTD URI): code -> prefix.
const char *ndef_uri_prefix(uint8_t code);

// ------------------------------------------------------- tag typing --
// M318/M319: classify a polled tag from ATQA/SAK (ISO14443-A).
const char *tag_type_name(uint16_t atqa, uint8_t sak);

// M324 — Flipper NFC parser set: the named card-format parsers the
// toolkit advertises (25+ per the matrix row). Names only — each
// parser runs against a real tag read on the bench path.
extern const char *const kNfcParserNames[];
extern const std::size_t kNfcParserCount;

// ---------------------------------------------------- MIFARE Classic --
// M321 dictionary attack: the published well-known key dictionary
// (transport / default / commonly-published keys). 6-byte keys.
extern const uint8_t kMifareDictKeys[][6];
extern const std::size_t kMifareDictKeyCount;
// M323 hardnested: state descriptor — the recovery needs a real tag
// exchange, so the pure logic is just the prerequisite check: a
// dictionary hit on ANY sector is required before hardnested is a
// meaningful next step.
bool hardnested_applicable(bool any_sector_key_found);
// Sector trailer access-bit sanity: the three access bytes must
// carry each bit and its complement (public sector layout rule).
bool mifare_access_bits_valid(uint8_t b6, uint8_t b7, uint8_t b8);

// ------------------------------------------------------------ LF 125k --
// M226 Read 125 kHz — EM4100 64-bit frame: 9 header ones, 10 rows of
// (4 data bits + even row parity), 4 column parity bits, stop 0.
// Frame is carried MSB-first in a uint64_t.
bool em4100_parity_ok(uint64_t frame);
// 40-bit tag ID extracted from a parity-valid frame (0 if invalid).
uint64_t em4100_id(uint64_t frame);

// ------------------------------------------------------- Chameleon --
// M326/M327 — Chameleon Ultra companion control surface: the named
// operations the toolkit screen lists (HF/LF scan + reader controls
// are M327 flow-steps). Transport (BLE/UART) is bench-owed.
extern const char *const kChameleonOps[];
extern const std::size_t kChameleonOpCount;

// M268/M269 — PN532 transport modes of the M318 toolkit.
enum class Pn532Mode : uint8_t { kI2c = 0, kUart, kBle, kCount };
const char *pn532_mode_name(Pn532Mode m);
// Board #1 truth: only I2C is wired on CN1 (UART would need the same
// 22/27 pair re-purposed; BLE is the PN532Killer variant). The screen
// states this rather than offering dead modes.
bool pn532_mode_fits_board1(Pn532Mode m);

}  // namespace rednfc
