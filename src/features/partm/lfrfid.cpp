#include "lfrfid.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ctf {

namespace {

const LfProtocol kProtocols[] = {
    // name, bits, parsed, has_facility — the M671 25-protocol checklist
    {"EM4100", 64, true, false},
    {"HID Prox", 44, false, true},     // variable-length family; raw entry
    {"H10301", 26, true, true},
    {"Indala 26", 26, false, true},
    {"Indala 224", 224, false, true},
    {"AWID", 26, true, true},
    {"Pyramid", 26, true, true},
    {"Viking", 64, false, false},
    {"Keri", 37, false, true},
    {"PAC/Stanley", 37, false, false},
    {"Gallagher", 37, false, true},
    {"GProxII", 36, false, true},
    {"IoProx XSF", 40, false, true},
    {"IDTeck", 37, false, false},
    {"Jablotron", 64, false, false},
    {"NexWatch", 37, false, true},
    {"Noralsy", 64, false, false},
    {"Paradox", 48, false, true},
    {"SecuraKey", 32, false, true},
    {"Electra", 64, false, false},
    {"FDX-A", 128, true, false},
    {"FDX-B", 128, true, false},
    {"HID Generic", 32, false, false},
    {"HID Extended", 48, false, false},
    // The matrix calls this the "25-protocol checklist"; its own
    // enumeration names the 24 above (Flipper's library also counts
    // the generic RAW pseudo-protocol, which is M643 in this lane).
};

void put_bits(std::vector<uint8_t> &b, uint64_t v, int n) {
    for (int i = n - 1; i >= 0; --i) b.push_back((uint8_t)((v >> i) & 1u));
}
uint64_t get_bits(const std::vector<uint8_t> &b, size_t off, int n) {
    uint64_t v = 0;
    for (int i = 0; i < n; ++i) v = (v << 1) | (b[off + i] & 1u);
    return v;
}
int parity_even(uint32_t v, int n) {
    int p = 0;
    for (int i = 0; i < n; ++i) p ^= (v >> i) & 1u;
    return p;
}
// CRC-16 as used by FDX-B / ISO 11784-11785: poly 0x1021 reflected
// (0x8408), init 0x0000, reflected in/out.
uint16_t crc16_fdx(const uint8_t *d, size_t n) {
    uint16_t crc = 0;
    for (size_t i = 0; i < n; ++i) {
        crc ^= d[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc & 1) ? (uint16_t)((crc >> 1) ^ 0x8408) : (uint16_t)(crc >> 1);
    }
    return crc;
}
bool hex_to_bits(const std::string &hex, std::vector<uint8_t> &bits) {
    bits.clear();
    for (char c : hex) {
        int v;
        if (c >= '0' && c <= '9') v = c - '0';
        else if (c >= 'a' && c <= 'f') v = c - 'a' + 10;
        else if (c >= 'A' && c <= 'F') v = c - 'A' + 10;
        else if (c == ' ' || c == ':') continue;
        else return false;
        for (int i = 3; i >= 0; --i) bits.push_back((uint8_t)((v >> i) & 1));
    }
    return true;
}
std::string bits_to_hex(const std::vector<uint8_t> &bits) {
    // Right-aligned numeric form: pad with leading zero bits to a
    // whole nibble, so the hex reads as the frame's integer value and
    // lf_encode's raw path (which drops leading zero padding) round-
    // trips frames whose length is not a multiple of 4 (26/37-bit).
    std::string s;
    char buf[2];
    size_t lead = (4 - bits.size() % 4) % 4;
    std::vector<uint8_t> padded(lead, 0);
    padded.insert(padded.end(), bits.begin(), bits.end());
    for (size_t i = 0; i < padded.size(); i += 4) {
        int v = 0;
        for (int k = 0; k < 4; ++k) {
            v <<= 1;
            v |= padded[i + k] & 1;
        }
        std::snprintf(buf, sizeof buf, "%X", v);
        s += buf[0];
    }
    return s;
}

bool encode_em4100(const LfTag &t, std::vector<uint8_t> &b) {
    // 64-bit frame: 9 header ones, 10 groups of (4 data bits + even
    // row parity) over the 40-bit ID, 4 column parities, stop 0.
    uint64_t id = t.card;
    for (int i = 0; i < 9; ++i) b.push_back(1);
    int col[4] = {0, 0, 0, 0};
    for (int g = 0; g < 10; ++g) {
        int nib = (int)((id >> (36 - 4 * g)) & 0xF);
        put_bits(b, nib, 4);
        int p = parity_even(nib, 4);
        b.push_back((uint8_t)p);
        for (int k = 0; k < 4; ++k) col[k] ^= (nib >> (3 - k)) & 1;
    }
    for (int k = 0; k < 4; ++k) b.push_back((uint8_t)col[k]);
    b.push_back(0);
    return b.size() == 64;
}
bool decode_em4100(const std::vector<uint8_t> &b, LfTag &o) {
    if (b.size() != 64) return false;
    for (int i = 0; i < 9; ++i) if (!b[i]) return false;
    if (b[63]) return false;
    uint64_t id = 0;
    int col[4] = {0, 0, 0, 0};
    for (int g = 0; g < 10; ++g) {
        int nib = (int)get_bits(b, 9 + 5 * g, 4);
        if ((int)b[9 + 5 * g + 4] != parity_even(nib, 4)) return false;
        id = (id << 4) | (uint64_t)nib;
        for (int k = 0; k < 4; ++k) col[k] ^= (nib >> (3 - k)) & 1;
    }
    for (int k = 0; k < 4; ++k) if ((int)b[59 + k] != col[k]) return false;
    o.card = id;
    return true;
}
// 26-bit Wiegand family shared shape (H10301 / AWID / Pyramid differ
// in parity placement interpretation only at the margins; the frame
// is: leading even parity over bits 1-12, facility 8, card 16,
// trailing odd parity over bits 13-24).
bool encode_wiegand26(const LfTag &t, std::vector<uint8_t> &b) {
    uint32_t mid = ((t.facility & 0xFF) << 16) | (t.card & 0xFFFF);
    int pe = parity_even(mid >> 12, 12);
    int po = parity_even(mid & 0xFFF, 12) ^ 1;
    b.push_back((uint8_t)pe);
    put_bits(b, mid, 24);
    b.push_back((uint8_t)po);
    return b.size() == 26;
}
bool decode_wiegand26(const std::vector<uint8_t> &b, LfTag &o) {
    if (b.size() != 26) return false;
    uint32_t mid = (uint32_t)get_bits(b, 1, 24);
    if ((int)b[0] != parity_even(mid >> 12, 12)) return false;
    if ((int)b[25] != (parity_even(mid & 0xFFF, 12) ^ 1)) return false;
    o.facility = (mid >> 16) & 0xFF;
    o.card = mid & 0xFFFF;
    return true;
}
bool encode_fdxb(const LfTag &t, std::vector<uint8_t> &b) {
    // ISO 11784 FDX-B 128-bit frame: 11-bit header (10000000000? sent
    // LSB-first on air; we model the logical frame MSB-first as in
    // the Flipper protocol description), 38-bit national code,
    // 10-bit country code, data block flag, animal flag, 16-bit CRC
    // over the ID block, 24-bit application block, trailer.
    // Card field carries the 38-bit national code (low 32 bits here;
    // full range rides raw entry), facility carries the country code.
    uint8_t idb[8] = {};
    uint64_t national = t.card;
    uint16_t country = (uint16_t)(t.facility & 0x3FF);
    // Pack LSB-first per byte block as on air: national 38 bits then
    // country 10 bits into 6 bytes.
    uint64_t packed = (national & 0x3FFFFFFFFFULL) | ((uint64_t)country << 38);
    for (int i = 0; i < 6; ++i) idb[i] = (uint8_t)(packed >> (8 * i));
    uint16_t crc = crc16_fdx(idb, 6);
    put_bits(b, 0b10000000000, 11);       // header
    for (int i = 0; i < 6; ++i) put_bits(b, idb[i], 8);
    put_bits(b, crc & 0xFF, 8);
    put_bits(b, (crc >> 8) & 0xFF, 8);
    put_bits(b, 0, 1);                    // reserved
    put_bits(b, 0, 1);                    // data block present = 0
    put_bits(b, 1, 1);                    // animal application = 1
    put_bits(b, 0, 24);                   // application block
    put_bits(b, 0, 26);                   // trailer padding to 128
    return b.size() == 128;
}
bool decode_fdxb(const std::vector<uint8_t> &b, LfTag &o) {
    if (b.size() != 128) return false;
    if (get_bits(b, 0, 11) != 0b10000000000) return false;
    uint8_t idb[6];
    for (int i = 0; i < 6; ++i) idb[i] = (uint8_t)get_bits(b, 11 + 8 * i, 8);
    uint16_t crc = (uint16_t)(get_bits(b, 59, 8) | (get_bits(b, 67, 8) << 8));
    if (crc16_fdx(idb, 6) != crc) return false;
    uint64_t packed = 0;
    for (int i = 0; i < 6; ++i) packed |= (uint64_t)idb[i] << (8 * i);
    o.card = packed & 0x3FFFFFFFFFULL;
    o.facility = (uint32_t)((packed >> 38) & 0x3FF);
    return true;
}

} // namespace

int lf_protocol_count() { return (int)(sizeof(kProtocols) / sizeof(kProtocols[0])); }
const LfProtocol &lf_protocol_at(int idx) {
    if (idx < 0) idx = 0;
    if (idx >= lf_protocol_count()) idx = lf_protocol_count() - 1;
    return kProtocols[idx];
}
int lf_protocol_find(const char *name) {
    if (!name) return -1;
    for (int i = 0; i < lf_protocol_count(); ++i)
        if (std::strcmp(kProtocols[i].name, name) == 0) return i;
    return -1;
}

bool lf_encode(const LfTag &tag, std::vector<uint8_t> &bits_out, std::string &err) {
    bits_out.clear();
    if (tag.proto < 0 || tag.proto >= lf_protocol_count()) { err = "unknown protocol"; return false; }
    const LfProtocol &p = kProtocols[tag.proto];
    bool ok = false;
    if (std::strcmp(p.name, "EM4100") == 0) ok = encode_em4100(tag, bits_out);
    else if (std::strcmp(p.name, "FDX-B") == 0) ok = encode_fdxb(tag, bits_out);
    else if (std::strcmp(p.name, "FDX-A") == 0) {
        // FDX-A (Destron) rides the FDX-B frame shape at this layer;
        // the on-air coding differs (bench/front-end concern).
        ok = encode_fdxb(tag, bits_out);
    } else if (p.parsed) ok = encode_wiegand26(tag, bits_out);
    else {
        // Raw-only: add-manually raw bit string, sized to the frame.
        // Hex is right-aligned numeric form: frames whose length is
        // not a multiple of 4 (26/37-bit) are entered padded to a
        // whole nibble with leading zeros; non-zero leading bits
        // beyond the frame length are a real length mismatch.
        std::vector<uint8_t> raw;
        if (!hex_to_bits(tag.raw_hex, raw)) { err = "raw frame must be hex"; return false; }
        if ((int)raw.size() < p.bits) { err = "raw frame length mismatch"; return false; }
        size_t excess = raw.size() - (size_t)p.bits;
        for (size_t i = 0; i < excess; ++i)
            if (raw[i]) { err = "raw frame length mismatch"; return false; }
        bits_out.assign(raw.begin() + (long)excess, raw.end());
        ok = true;
    }
    if (!ok) err = "encode failed";
    return ok;
}

bool lf_decode(const std::vector<uint8_t> &bits, LfTag &out) {
    for (int i = 0; i < lf_protocol_count(); ++i) {
        const LfProtocol &p = kProtocols[i];
        if ((int)bits.size() != p.bits) continue;
        // FDX-A is NOT a decode candidate: at this bit layer its frame
        // is indistinguishable from FDX-B (the on-air coding differs,
        // a front-end concern), and it sorts before FDX-B in the
        // table, so accepting it here would mislabel every real
        // FDX-B frame as FDX-A. Decode identifies FDX-B; FDX-A stays
        // encode/add-manually only until the front-end can tell the
        // two apart on air.
        if (std::strcmp(p.name, "FDX-A") == 0) continue;
        LfTag t;
        t.proto = i;
        bool ok = false;
        if (std::strcmp(p.name, "EM4100") == 0) ok = decode_em4100(bits, t);
        else if (std::strcmp(p.name, "FDX-B") == 0) ok = decode_fdxb(bits, t);
        else if (p.parsed) ok = decode_wiegand26(bits, t);
        else { t.raw_hex = bits_to_hex(bits); ok = true; }
        if (ok) { out = t; return true; }
    }
    return false;
}

std::string lf_describe(const LfTag &tag) {
    if (tag.proto < 0 || tag.proto >= lf_protocol_count()) return "unknown tag";
    const LfProtocol &p = kProtocols[tag.proto];
    char buf[96];
    if (p.parsed && p.has_facility)
        std::snprintf(buf, sizeof buf, "%s FC: %u Card: %llu", p.name, tag.facility,
                      (unsigned long long)tag.card);
    else if (p.parsed)
        std::snprintf(buf, sizeof buf, "%s ID: %llu", p.name, (unsigned long long)tag.card);
    else
        std::snprintf(buf, sizeof buf, "%s RAW: %s", p.name, tag.raw_hex.c_str());
    return buf;
}

// ---------------------------------------------------------------- M643
uint32_t LfRaw::total_us() const {
    uint64_t s = 0;
    for (int32_t d : dur_us) s += (uint64_t)(d < 0 ? -d : d);
    return (uint32_t)s;
}
std::string lfraw_write(const LfRaw &raw) {
    std::string s = "Filetype: Flipper LFRFID Raw File\nVersion: 1\nProtocol: RAW\nData:";
    char buf[24];
    for (int32_t d : raw.dur_us) {
        std::snprintf(buf, sizeof buf, " %d", d);
        s += buf;
    }
    s += "\n";
    return s;
}
bool lfraw_parse(const std::string &text, LfRaw &out, std::string &err) {
    out.dur_us.clear();
    size_t pos = text.find("Data:");
    if (pos == std::string::npos) { err = "no Data line"; return false; }
    const char *p = text.c_str() + pos + 5;
    while (*p) {
        char *end = nullptr;
        long v = std::strtol(p, &end, 10);
        if (end == p) { ++p; continue; }
        out.dur_us.push_back((int32_t)v);
        p = end;
    }
    if (out.dur_us.empty()) { err = "empty waveform"; return false; }
    return true;
}
bool lfraw_manchester_decode(const LfRaw &raw, int half_bit_us, std::vector<uint8_t> &bits_out) {
    bits_out.clear();
    if (half_bit_us <= 0) return false;
    // Expand runs into half-bit cells (sign = level), then manchester:
    // high->low transition mid-bit = 1, low->high = 0 (EM4100 coding).
    std::vector<int> cells;
    for (int32_t d : raw.dur_us) {
        int level = d > 0 ? 1 : 0;
        int n = (int)((std::llabs((long long)d) + half_bit_us / 2) / half_bit_us);
        if (n <= 0) n = 1;
        for (int i = 0; i < n; ++i) cells.push_back(level);
    }
    if (cells.size() < 2) return false;
    for (size_t i = 0; i + 1 < cells.size(); i += 2) {
        int a = cells[i], b = cells[i + 1];
        if (a == b) return false; // no mid-bit transition: not manchester
        bits_out.push_back(a == 1 ? 1 : 0);
    }
    return !bits_out.empty();
}
LfRaw lfraw_from_manchester(const std::vector<uint8_t> &bits, int half_bit_us) {
    LfRaw r;
    int cur_level = -1;
    int32_t run = 0;
    auto push_cell = [&](int level) {
        if (level == cur_level) run += half_bit_us;
        else {
            if (cur_level >= 0) r.dur_us.push_back(cur_level == 1 ? run : -run);
            cur_level = level;
            run = half_bit_us;
        }
    };
    for (uint8_t bit : bits) {
        if (bit) { push_cell(1); push_cell(0); }
        else { push_cell(0); push_cell(1); }
    }
    if (cur_level >= 0) r.dur_us.push_back(cur_level == 1 ? run : -run);
    return r;
}

// ---------------------------------------------------------------- M644
bool T5577::locked(int pg, int blk) const {
    if (pg < 0 || pg > 1 || blk < 0 || blk > 7) return true;
    // Block lock bits ride the top byte of the page config block in
    // the editor model: bit (24+blk) of page-config locks block blk,
    // EXCEPT block 4: bit 28 is the config word's password-mode flag
    // (t5577_config_encode), so block 4's lock bit sits at bit 23
    // (the one spare bit above the max-block field). Without this,
    // t5577_set_password() would silently lock block 4.
    int bit = (blk == 4) ? 23 : 24 + blk;
    return (page[pg][0] >> bit) & 1u;
}
uint32_t t5577_config_encode(const T5577Config &c) {
    uint32_t v = 0;
    v |= ((uint32_t)(c.master_key & 0xF)) << 1;
    v |= ((uint32_t)(c.bitrate & 0x7)) << 12;
    v |= ((uint32_t)(c.modulation & 0x7)) << 15;
    if (c.aor) v |= (1u << 18);
    if (c.otp) v |= (1u << 19);
    v |= ((uint32_t)(c.max_block & 0x7)) << 20;
    if (c.pwd_enabled) v |= (1u << 28);
    return v;
}
T5577Config t5577_config_decode(uint32_t block0) {
    T5577Config c;
    c.master_key = (block0 >> 1) & 0xF;
    c.bitrate = (block0 >> 12) & 0x7;
    c.modulation = (block0 >> 15) & 0x7;
    c.aor = (block0 >> 18) & 1u;
    c.otp = (block0 >> 19) & 1u;
    c.max_block = (block0 >> 20) & 0x7;
    c.pwd_enabled = (block0 >> 28) & 1u;
    return c;
}
bool t5577_write_block(T5577 &t, int pg, int blk, uint32_t value, std::string &err) {
    if (pg < 0 || pg > 1 || blk < 0 || blk > 7) { err = "block out of range"; return false; }
    if (pg == 1 && blk > 3) { err = "page 1 has 4 blocks"; return false; }
    if (t.locked(pg, blk)) { err = "block is locked"; return false; }
    t.page[pg][blk] = value;
    return true;
}
void t5577_wipe(T5577 &t) {
    for (int pg = 0; pg < 2; ++pg)
        for (int b = 0; b < 8; ++b) t.page[pg][b] = 0;
    T5577Config d; // sane reader-visible default: manchester, RF/64
    d.modulation = 1;
    d.bitrate = 2;
    d.max_block = 7;
    t.page[0][0] = t5577_config_encode(d);
}
void t5577_set_password(T5577 &t, uint32_t pwd) {
    t.page[0][7] = pwd;
    T5577Config c = t5577_config_decode(t.page[0][0]);
    c.pwd_enabled = true;
    t.page[0][0] = t5577_config_encode(c);
}
bool t5577_sniff_password(const std::vector<uint8_t> &bits, uint32_t &pwd_out, int &blk_out) {
    // ATA5577 password write frame: opcode 0b10, 32-bit password,
    // 1 lock bit, 3-bit block address (38 bits total).
    for (size_t i = 0; i + 38 <= bits.size(); ++i) {
        if (!(bits[i] == 1 && bits[i + 1] == 0)) continue;
        uint32_t pwd = (uint32_t)get_bits(bits, i + 2, 32);
        int blk = (int)get_bits(bits, i + 35, 3);
        // Sanity: a sniffed frame repeats or is followed by a page
        // bit; accept the first well-formed candidate.
        pwd_out = pwd;
        blk_out = blk;
        return true;
    }
    return false;
}
uint32_t t5577_test_mode_config() {
    T5577Config c;
    c.master_key = 6; // datasheet: master key 0110b enters test mode
    return t5577_config_encode(c);
}

// ---------------------------------------------------------------- M645
namespace {
struct DictEntry { const char *proto; uint32_t facility; uint32_t card; };
const DictEntry kDict[] = {
    {"EM4100", 0, 0}, {"EM4100", 0, 1}, {"EM4100", 0, 12345},
    {"H10301", 1, 1}, {"H10301", 100, 100}, {"H10301", 255, 65535},
    {"AWID", 1, 1}, {"AWID", 50, 1234},
    {"Pyramid", 1, 1}, {"Pyramid", 123, 4567},
};
uint32_t lcg(uint32_t &s) { s = s * 1664525u + 1013904223u; return s >> 16; }
} // namespace

int lf_fuzz_dictionary_count(int proto) {
    int n = 0;
    for (const auto &e : kDict)
        if (proto < 0 || lf_protocol_find(e.proto) == proto) ++n;
    return n;
}

bool LfFuzzer::next(LfTag &out) {
    out = LfTag{};
    out.proto = proto;
    switch (mode) {
        case LfFuzzMode::kDictionary: {
            uint32_t seen = 0;
            for (const auto &e : kDict) {
                if (proto >= 0 && lf_protocol_find(e.proto) != proto) continue;
                if (seen++ == cursor) {
                    out.proto = lf_protocol_find(e.proto);
                    out.facility = e.facility;
                    out.card = e.card;
                    ++cursor;
                    return true;
                }
            }
            return false;
        }
        case LfFuzzMode::kSequential: {
            uint32_t v = range_lo + cursor;
            if (v > range_hi) return false;
            ++cursor;
            out.card = v;
            return true;
        }
        case LfFuzzMode::kRandom: {
            if (range_hi <= range_lo) return false;
            uint32_t s = seed + cursor * 2654435761u;
            out.card = range_lo + (lcg(s) % (range_hi - range_lo));
            ++cursor;
            return true;
        }
        case LfFuzzMode::kUidSearch: {
            // Binary-search style walk: emit the midpoint of the
            // still-open interval each step (reader response narrows
            // the interval outside this model).
            if (range_hi <= range_lo) return false;
            out.card = range_lo + (range_hi - range_lo) / 2;
            range_lo = out.card + 1; // default: assume "higher" branch
            ++cursor;
            return true;
        }
    }
    return false;
}
uint32_t LfFuzzer::remaining() const {
    switch (mode) {
        case LfFuzzMode::kDictionary: {
            int total = lf_fuzz_dictionary_count(proto);
            return cursor < (uint32_t)total ? (uint32_t)total - cursor : 0;
        }
        case LfFuzzMode::kSequential:
            return range_hi >= range_lo + cursor ? (range_hi - (range_lo + cursor)) + 1 : 0;
        case LfFuzzMode::kRandom: return 0xFFFFFFFFu; // unbounded until stopped
        case LfFuzzMode::kUidSearch:
            // Clamp: cursor can pass 32 on wide ranges; the unsigned
            // subtraction would wrap to ~4 billion "remaining".
            return (range_hi > range_lo && cursor < 32) ? 32 - cursor : 0;
    }
    return 0;
}

} // namespace ctf
