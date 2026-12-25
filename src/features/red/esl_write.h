#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// ESL (Electronic Shelf Label) write-engine — Konan lane, Dec 24,
// 2026, M685 (Part Q). PROTOCOL-AGNOSTIC by design: the Confidence
// Rule gates the per-vendor RADIO codecs (SoluM BLE / Hanshow /
// Pricer IR / SES 868) behind captured-session grounding —
// POS-FORECOURT-RESEARCH.md C1. What is buildable TODAY without
// inventing a byte of radio protocol:
//   1. the TAG STORE: discovered tags, desired price/product state,
//      pending-written audit trail (who changed what, when);
//   2. the PACK-DATA schema: vendor codecs arrive as definition-pack
//      lines (SPACK pipe, Ed25519-verified) so the community grounds
//      vendors without firmware changes;
//   3. the QUEUER: desired-state -> ordered update ops, each op
//      carrying (vendor, tag-id, payload-ref) for the radio lane to
//      encode once its codec is bound; UNBOUND CODEC = op stays
//      queued with an honest "codec not loaded" state, never a fake
//      transmit.
// Detection half (tag presence via BLE/IR sweeps) rides the existing
// scan/census engines; this file is the WRITE side's brain.

namespace esl {

enum class Vendor : uint8_t {
    kUnknown = 0,
    kSolum,     // BLE-based
    kHanshow,   // 2.4G + BLE variants
    kPricer,    // IR-optical (+2.4G lines)
    kSes,       // 868 MHz proprietary
};

const char *vendor_name(Vendor v);

struct TagRecord {
    char tag_id[24] = {};      // vendor-space tag address/name
    Vendor vendor = Vendor::kUnknown;
    char product[33] = {};     // shelf product label text
    double price = 0.0;        // desired price
    bool price_set = false;    // desired-state marker
    bool on_shelf = false;     // seen in recent sweeps
    uint32_t last_seen_s = 0;
};

constexpr std::size_t kMaxTags = 256;

// Store ops (host-testable; device lane mirrors into LogStore).
void store_reset();
bool tag_add(const TagRecord &t);              // false on dup/full
bool tag_update_price(const char *tag_id, double price);   // queues op
bool tag_remove(const char *tag_id);
std::size_t tag_count();
const TagRecord *tag_at(std::size_t i);

// --- Pending update queue (the write-engine core) ---------------
struct UpdateOp {
    char tag_id[24] = {};
    Vendor vendor = Vendor::kUnknown;
    double new_price = 0.0;
    char product[33] = {};
    uint32_t queued_s = 0;
    enum class State : uint8_t { kPendingCodec = 0, kEncoded, kSent, kFailed } state = State::kPendingCodec;
    // Encoded bytes land here ONLY via bind_codec()+encode below;
    // kPendingCodec ops carry payload_ref for the later encoding.
    std::vector<uint8_t> encoded;
};

std::size_t pending_count();
const UpdateOp *pending_at(std::size_t i);

// Codec binding: a definition-pack or built-in codec registers the
// encoder for one vendor. Until bound, ops for that vendor stay
// kPendingCodec (honest: nothing encodes, nothing transmits).
using EncodeFn = bool (*)(const TagRecord &desired, double price,
                          std::vector<uint8_t> &out);
bool bind_codec(Vendor v, EncodeFn fn);
bool codec_bound(Vendor v);

// Drain: encode+mark ops for vendors whose codec is bound. Returns
// the number of ops advanced to kEncoded. Radios TX from kEncoded
// only (device lane owns transmission; kSent marks its callback).
std::size_t drain_encodable(uint32_t now_s);

// Pack-line schema for community codecs (text, one op per line):
//   "esl|<vendor>|<tag_id>|<price>|<product>"
bool parse_pack_line(const std::string &line, char *tag_out,
                     std::size_t tag_out_n, Vendor &v, double &price,
                     char *product_out, std::size_t product_out_n);
std::string emit_pack_line(const TagRecord &t);

// Summary for the UI / LogStore (counts per state, no fabrication).
void summary(char *buf, std::size_t n);

}  // namespace esl
