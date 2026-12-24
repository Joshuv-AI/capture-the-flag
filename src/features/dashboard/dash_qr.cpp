// QR encoder — see dash_qr.h for provenance (original implementation
// from the spec's public algorithm; no QR encoder exists in the pool).

#include "features/dashboard/dash_qr.h"

#include <algorithm>
#include <cstring>

namespace ctf {
namespace dash {
namespace {

// ---- GF(256), primitive polynomial 0x11D, generator 2 ------------------

uint8_t gf_mul(uint8_t x, uint8_t y) {
    uint16_t z = 0;
    for (int i = 7; i >= 0; --i) {
        z = static_cast<uint16_t>((z << 1) ^ ((z >> 7) * 0x11D));
        if ((y >> i) & 1) z ^= x;
    }
    return static_cast<uint8_t>(z);
}

// Reed-Solomon divisor coefficients (highest degree first, leading 1
// implied) for `degree` error-correction codewords.
std::vector<uint8_t> rs_divisor(int degree) {
    std::vector<uint8_t> result(static_cast<std::size_t>(degree), 0);
    result.back() = 1;  // start with monomial x^0
    uint8_t root = 1;
    for (int i = 0; i < degree; ++i) {
        for (std::size_t j = 0; j < result.size(); ++j) {
            result[j] = gf_mul(result[j], root);
            if (j + 1 < result.size()) result[j] ^= result[j + 1];
        }
        root = gf_mul(root, 0x02);
    }
    return result;
}

std::vector<uint8_t> rs_remainder(const std::vector<uint8_t> &data,
                                  const std::vector<uint8_t> &div) {
    std::vector<uint8_t> result(div.size(), 0);
    for (uint8_t b : data) {
        uint8_t factor = b ^ result.front();
        std::rotate(result.begin(), result.begin() + 1, result.end());
        result.back() = 0;
        for (std::size_t i = 0; i < result.size(); ++i)
            result[i] ^= gf_mul(div[i], factor);
    }
    return result;
}

// ---- ECC level M block table, versions 1..6 ----------------------------
// For level M every version in 1..6 uses equal-size blocks, so one
// row per version suffices. data_cw = total data codewords.

struct EccSpec {
    int total_cw;
    int ecc_per_block;
    int num_blocks;
    int remainder_bits;
};

const EccSpec kEccM[6] = {
    {26, 10, 1, 0},   // V1: 16 data cw
    {44, 16, 1, 7},   // V2: 28 data cw
    {70, 26, 1, 7},   // V3: 44 data cw
    {100, 18, 2, 7},  // V4: 64 data cw (2 x 32)
    {134, 24, 2, 7},  // V5: 86 data cw (2 x 43)
    {172, 16, 4, 7},  // V6: 108 data cw (4 x 27)
};

const int kAlignCenters[6][2] = {
    {0, 0}, {6, 18}, {6, 22}, {6, 26}, {6, 30}, {6, 34},
};

struct BitBuf {
    std::vector<uint8_t> bytes;
    int bit_len = 0;
    void append(uint32_t val, int len) {
        for (int i = len - 1; i >= 0; --i) {
            int idx = bit_len++;
            if (idx / 8 >= static_cast<int>(bytes.size())) bytes.push_back(0);
            if ((val >> i) & 1)
                bytes[static_cast<std::size_t>(idx) / 8] |=
                    static_cast<uint8_t>(0x80 >> (idx % 8));
        }
    }
    int get_bit(int i) const {
        return (bytes[static_cast<std::size_t>(i) / 8] >> (7 - (i % 8))) & 1;
    }
};

// Builds the full interleaved codeword stream for `text` at `version`.
bool build_codewords(const char *text, int version,
                     std::vector<uint8_t> &out) {
    const EccSpec &spec = kEccM[version - 1];
    int data_cw = spec.total_cw - spec.ecc_per_block * spec.num_blocks;
    int data_bits = data_cw * 8;
    std::size_t len = std::strlen(text);
    BitBuf bb;
    bb.append(0x4, 4);                                // byte mode
    bb.append(static_cast<uint32_t>(len), 8);         // count (V1-9: 8 bits)
    for (std::size_t i = 0; i < len; ++i)
        bb.append(static_cast<uint8_t>(text[i]), 8);
    if (bb.bit_len > data_bits) return false;
    bb.append(0, std::min(4, data_bits - bb.bit_len));  // terminator
    bb.append(0, (8 - bb.bit_len % 8) % 8);             // byte align
    for (uint32_t pad = 0xEC; bb.bit_len < data_bits; pad ^= 0xEC ^ 0x11)
        bb.append(pad, 8);
    // Split into blocks, compute ECC, interleave data then ECC.
    int per_block = data_cw / spec.num_blocks;
    std::vector<uint8_t> div = rs_divisor(spec.ecc_per_block);
    std::vector<std::vector<uint8_t>> blocks, eccs;
    for (int b = 0; b < spec.num_blocks; ++b) {
        std::vector<uint8_t> block(bb.bytes.begin() + b * per_block,
                                   bb.bytes.begin() + (b + 1) * per_block);
        eccs.push_back(rs_remainder(block, div));
        blocks.push_back(block);
    }
    out.clear();
    for (int i = 0; i < per_block; ++i)
        for (int b = 0; b < spec.num_blocks; ++b) out.push_back(blocks[b][i]);
    for (int i = 0; i < spec.ecc_per_block; ++i)
        for (int b = 0; b < spec.num_blocks; ++b) out.push_back(eccs[b][i]);
    return true;
}

// ---- Matrix construction ------------------------------------------------

struct Matrix {
    int size;
    std::vector<uint8_t> mod;   // 1 = dark
    std::vector<uint8_t> func;  // 1 = function module (data skips it)
    explicit Matrix(int sz)
        : size(sz),
          mod(static_cast<std::size_t>(sz) * sz, 0),
          func(static_cast<std::size_t>(sz) * sz, 0) {}
    void set_func(int x, int y, bool dark) {
        if (x < 0 || y < 0 || x >= size || y >= size) return;
        std::size_t i = static_cast<std::size_t>(y) * size + x;
        func[i] = 1;
        mod[i] = dark ? 1 : 0;
    }
    bool is_func(int x, int y) const {
        return func[static_cast<std::size_t>(y) * size + x] != 0;
    }
    bool get(int x, int y) const {
        return mod[static_cast<std::size_t>(y) * size + x] != 0;
    }
    void set_data(int x, int y, bool dark) {
        mod[static_cast<std::size_t>(y) * size + x] = dark ? 1 : 0;
    }
};

void draw_finder(Matrix &m, int left, int top) {
    for (int dy = -1; dy <= 7; ++dy) {
        for (int dx = -1; dx <= 7; ++dx) {
            int x = left + dx, y = top + dy;
            if (x < 0 || y < 0 || x >= m.size || y >= m.size) continue;
            int dist = std::max(std::max(dx, 0) - 5 + 5, 0);  // unused guard
            (void)dist;
            bool dark = (dx >= 0 && dx <= 6 && (dy == 0 || dy == 6)) ||
                        (dy >= 0 && dy <= 6 && (dx == 0 || dx == 6)) ||
                        (dx >= 2 && dx <= 4 && dy >= 2 && dy <= 4);
            m.set_func(x, y, dark);
        }
    }
}

int format_bits(int mask) {
    int data = mask;  // ECC level M indicator bits are 00, then mask.
    int rem = data;
    for (int i = 0; i < 10; ++i)
        rem = (rem << 1) ^ ((rem >> 9) * 0x537);
    return ((data << 10) | rem) ^ 0x5412;
}

void draw_format(Matrix &m, int mask) {
    int bits = format_bits(mask);
    auto bit = [&](int i) { return ((bits >> i) & 1) != 0; };
    for (int i = 0; i <= 5; ++i) m.set_func(8, i, bit(i));
    m.set_func(8, 7, bit(6));
    m.set_func(8, 8, bit(7));
    m.set_func(7, 8, bit(8));
    for (int i = 9; i < 15; ++i) m.set_func(14 - i, 8, bit(i));
    for (int i = 0; i < 8; ++i) m.set_func(m.size - 1 - i, 8, bit(i));
    for (int i = 8; i < 15; ++i) m.set_func(8, m.size - 15 + i, bit(i));
    m.set_func(8, m.size - 8, true);  // dark module
}

void draw_function_patterns(Matrix &m, int version) {
    // Timing first (finders overwrite their segments).
    for (int i = 0; i < m.size; ++i) {
        m.set_func(6, i, i % 2 == 0);
        m.set_func(i, 6, i % 2 == 0);
    }
    draw_finder(m, 0, 0);
    draw_finder(m, m.size - 7, 0);
    draw_finder(m, 0, m.size - 7);
    if (version > 1) {
        int c0 = kAlignCenters[version - 1][0];
        int c1 = kAlignCenters[version - 1][1];
        const int combos[4][2] = {{c0, c0}, {c0, c1}, {c1, c0}, {c1, c1}};
        for (auto &c : combos) {
            int x = c[0], y = c[1];
            // Skip the three positions that overlap finder patterns.
            bool near_finder = (x < 9 && y < 9) || (x > m.size - 10 && y < 9) ||
                               (x < 9 && y > m.size - 10);
            if (near_finder) continue;
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx) {
                    int ring = std::max(std::abs(dx), std::abs(dy));
                    m.set_func(x + dx, y + dy, ring != 1);
                }
        }
    }
    draw_format(m, 0);  // reserve format modules; real bits after masking
}

bool mask_bit(int mask, int x, int y) {
    switch (mask) {
        case 0: return (x + y) % 2 == 0;
        case 1: return y % 2 == 0;
        case 2: return x % 3 == 0;
        case 3: return (x + y) % 3 == 0;
        case 4: return (x / 3 + y / 2) % 2 == 0;
        case 5: return (x * y) % 2 + (x * y) % 3 == 0;
        case 6: return ((x * y) % 2 + (x * y) % 3) % 2 == 0;
        default: return ((x + y) % 2 + (x * y) % 3) % 2 == 0;
    }
}

int penalty(const Matrix &m) {
    int score = 0;
    int size = m.size;
    // Rule 1: runs of >= 5 same-colour modules, rows and columns.
    for (int y = 0; y < size; ++y) {
        for (int pass = 0; pass < 2; ++pass) {
            int run_color = -1, run_len = 0;
            for (int i = 0; i < size; ++i) {
                bool c = pass == 0 ? m.get(i, y) : m.get(y, i);
                if (c == (run_color == 1)) {
                    ++run_len;
                } else {
                    if (run_len >= 5) score += 3 + (run_len - 5);
                    run_color = c ? 1 : 0;
                    run_len = 1;
                }
            }
            if (run_len >= 5) score += 3 + (run_len - 5);
        }
    }
    // Rule 2: 2x2 same-colour blocks.
    for (int y = 0; y < size - 1; ++y)
        for (int x = 0; x < size - 1; ++x)
            if (m.get(x, y) == m.get(x + 1, y) &&
                m.get(x, y) == m.get(x, y + 1) &&
                m.get(x, y) == m.get(x + 1, y + 1))
                score += 3;
    // Rule 3: finder-like pattern with a 4-module light guard.
    auto scan = [&](bool horizontal, int line) {
        for (int i = 0; i + 7 <= size; ++i) {
            bool pat = true;
            const int want[7] = {1, 0, 1, 1, 1, 0, 1};
            for (int j = 0; j < 7; ++j) {
                bool c = horizontal ? m.get(i + j, line) : m.get(line, i + j);
                if (c != (want[j] != 0)) { pat = false; break; }
            }
            if (!pat) continue;
            bool guard_before = i >= 4, guard_after = i + 11 <= size;
            for (int j = 1; j <= 4 && guard_before; ++j)
                if (horizontal ? m.get(i - j, line) : m.get(line, i - j))
                    guard_before = false;
            for (int j = 0; j < 4 && guard_after; ++j)
                if (horizontal ? m.get(i + 7 + j, line)
                               : m.get(line, i + 7 + j))
                    guard_after = false;
            if (guard_before || guard_after) score += 40;
        }
    };
    for (int i = 0; i < size; ++i) { scan(true, i); scan(false, i); }
    // Rule 4: dark-module proportion away from 50%.
    long dark = 0;
    for (uint8_t v : m.mod) dark += v;
    long total = static_cast<long>(size) * size;
    long num = dark * 20 - total * 10;
    if (num < 0) num = -num;
    long k = (num + total - 1) / total - 1;
    if (k > 0) score += static_cast<int>(k) * 10;
    return score;
}

}  // namespace

bool qr_encode_text(const char *text, QrCode &out) {
    if (!text || !*text) return false;
    std::size_t len = std::strlen(text);
    for (int version = 1; version <= 6; ++version) {
        std::vector<uint8_t> codewords;
        if (!build_codewords(text, version, codewords)) continue;
        (void)len;
        int size = 4 * version + 17;
        const EccSpec &spec = kEccM[version - 1];
        int total_bits = spec.total_cw * 8 + spec.remainder_bits;
        int best_mask = 0, best_score = -1;
        Matrix best(size);
        for (int mask = 0; mask < 8; ++mask) {
            Matrix m(size);
            draw_function_patterns(m, version);
            // Place data bits in the zigzag, applying this mask.
            int bit_idx = 0;
            for (int right = size - 1; right >= 1; right -= 2) {
                if (right == 6) right = 5;
                for (int vert = 0; vert < size; ++vert) {
                    for (int j = 0; j < 2; ++j) {
                        int x = right - j;
                        bool upward = ((right + 1) & 2) == 0;
                        int y = upward ? size - 1 - vert : vert;
                        if (m.is_func(x, y)) continue;
                        bool dark = false;
                        if (bit_idx < spec.total_cw * 8) {
                            int byte_idx = bit_idx / 8;
                            dark = (codewords[static_cast<std::size_t>(byte_idx)] >>
                                    (7 - (bit_idx % 8))) & 1;
                        }
                        if (mask_bit(mask, x, y)) dark = !dark;
                        m.set_data(x, y, dark);
                        ++bit_idx;
                    }
                }
            }
            if (bit_idx != total_bits) continue;  // layout bug guard
            draw_format(m, mask);
            int s = penalty(m);
            if (best_score < 0 || s < best_score) {
                best_score = s;
                best_mask = mask;
                best = m;
            }
        }
        if (best_score < 0) return false;
        (void)best_mask;
        out.version = version;
        out.size = size;
        out.modules = best.mod;
        return true;
    }
    return false;
}

}  // namespace dash
}  // namespace ctf
