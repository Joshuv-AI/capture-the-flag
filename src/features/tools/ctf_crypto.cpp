#include "ctf_crypto.h"

#include <cstring>

namespace ctf {

// ====================================================================
// SHA-256
// ====================================================================
namespace {
const uint32_t kK256[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
inline uint32_t rotr32(uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

void sha256_block(uint32_t h[8], const uint8_t *p) {
    uint32_t w[64];
    for (int i = 0; i < 16; ++i)
        w[i] = (uint32_t(p[4 * i]) << 24) | (uint32_t(p[4 * i + 1]) << 16) |
               (uint32_t(p[4 * i + 2]) << 8) | uint32_t(p[4 * i + 3]);
    for (int i = 16; i < 64; ++i) {
        const uint32_t s0 = rotr32(w[i - 15], 7) ^ rotr32(w[i - 15], 18) ^ (w[i - 15] >> 3);
        const uint32_t s1 = rotr32(w[i - 2], 17) ^ rotr32(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 64; ++i) {
        const uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
        const uint32_t ch = (e & f) ^ (~e & g);
        const uint32_t t1 = hh + S1 + ch + kK256[i] + w[i];
        const uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
        const uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
        const uint32_t t2 = S0 + mj;
        hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}
} // namespace

Sha256::Sha256() : len(0), buflen(0) {
    h[0] = 0x6a09e667; h[1] = 0xbb67ae85; h[2] = 0x3c6ef372; h[3] = 0xa54ff53a;
    h[4] = 0x510e527f; h[5] = 0x9b05688c; h[6] = 0x1f83d9ab; h[7] = 0x5be0cd19;
}
void Sha256::update(const uint8_t *data, std::size_t n) {
    len += n;
    while (n > 0) {
        const std::size_t take = (64 - buflen < n) ? (64 - buflen) : n;
        std::memcpy(buf + buflen, data, take);
        buflen += take; data += take; n -= take;
        if (buflen == 64) { sha256_block(h, buf); buflen = 0; }
    }
}
void Sha256::final(uint8_t out[32]) {
    const uint64_t bits = len * 8;
    uint8_t pad = 0x80;
    update(&pad, 1);
    pad = 0;
    while (buflen != 56) update(&pad, 1);
    uint8_t lb[8];
    for (int i = 0; i < 8; ++i) lb[i] = uint8_t(bits >> (56 - 8 * i));
    // Feed length directly (update() would count it in len, harmlessly
    // after bits was captured, but keep the buffer path identical).
    std::memcpy(buf + buflen, lb, 8);
    sha256_block(h, buf);
    for (int i = 0; i < 8; ++i) {
        out[4 * i] = uint8_t(h[i] >> 24); out[4 * i + 1] = uint8_t(h[i] >> 16);
        out[4 * i + 2] = uint8_t(h[i] >> 8); out[4 * i + 3] = uint8_t(h[i]);
    }
}
void sha256(const uint8_t *data, std::size_t n, uint8_t out[32]) {
    Sha256 s; s.update(data, n); s.final(out);
}

// ====================================================================
// SHA-512
// ====================================================================
namespace {
const uint64_t kK512[80] = {
    0x428a2f98d728ae22ULL, 0x7137449123ef65cdULL, 0xb5c0fbcfec4d3b2fULL, 0xe9b5dba58189dbbcULL,
    0x3956c25bf348b538ULL, 0x59f111f1b605d019ULL, 0x923f82a4af194f9bULL, 0xab1c5ed5da6d8118ULL,
    0xd807aa98a3030242ULL, 0x12835b0145706fbeULL, 0x243185be4ee4b28cULL, 0x550c7dc3d5ffb4e2ULL,
    0x72be5d74f27b896fULL, 0x80deb1fe3b1696b1ULL, 0x9bdc06a725c71235ULL, 0xc19bf174cf692694ULL,
    0xe49b69c19ef14ad2ULL, 0xefbe4786384f25e3ULL, 0x0fc19dc68b8cd5b5ULL, 0x240ca1cc77ac9c65ULL,
    0x2de92c6f592b0275ULL, 0x4a7484aa6ea6e483ULL, 0x5cb0a9dcbd41fbd4ULL, 0x76f988da831153b5ULL,
    0x983e5152ee66dfabULL, 0xa831c66d2db43210ULL, 0xb00327c898fb213fULL, 0xbf597fc7beef0ee4ULL,
    0xc6e00bf33da88fc2ULL, 0xd5a79147930aa725ULL, 0x06ca6351e003826fULL, 0x142929670a0e6e70ULL,
    0x27b70a8546d22ffcULL, 0x2e1b21385c26c926ULL, 0x4d2c6dfc5ac42aedULL, 0x53380d139d95b3dfULL,
    0x650a73548baf63deULL, 0x766a0abb3c77b2a8ULL, 0x81c2c92e47edaee6ULL, 0x92722c851482353bULL,
    0xa2bfe8a14cf10364ULL, 0xa81a664bbc423001ULL, 0xc24b8b70d0f89791ULL, 0xc76c51a30654be30ULL,
    0xd192e819d6ef5218ULL, 0xd69906245565a910ULL, 0xf40e35855771202aULL, 0x106aa07032bbd1b8ULL,
    0x19a4c116b8d2d0c8ULL, 0x1e376c085141ab53ULL, 0x2748774cdf8eeb99ULL, 0x34b0bcb5e19b48a8ULL,
    0x391c0cb3c5c95a63ULL, 0x4ed8aa4ae3418acbULL, 0x5b9cca4f7763e373ULL, 0x682e6ff3d6b2b8a3ULL,
    0x748f82ee5defb2fcULL, 0x78a5636f43172f60ULL, 0x84c87814a1f0ab72ULL, 0x8cc702081a6439ecULL,
    0x90befffa23631e28ULL, 0xa4506cebde82bde9ULL, 0xbef9a3f7b2c67915ULL, 0xc67178f2e372532bULL,
    0xca273eceea26619cULL, 0xd186b8c721c0c207ULL, 0xeada7dd6cde0eb1eULL, 0xf57d4f7fee6ed178ULL,
    0x06f067aa72176fbaULL, 0x0a637dc5a2c898a6ULL, 0x113f9804bef90daeULL, 0x1b710b35131c471bULL,
    0x28db77f523047d84ULL, 0x32caab7b40c72493ULL, 0x3c9ebe0a15c9bebcULL, 0x431d67c49c100d4cULL,
    0x4cc5d4becb3e42b6ULL, 0x597f299cfc657e2aULL, 0x5fcb6fab3ad6faecULL, 0x6c44198c4a475817ULL};
inline uint64_t rotr64(uint64_t x, int n) { return (x >> n) | (x << (64 - n)); }

void sha512_block(uint64_t h[8], const uint8_t *p) {
    uint64_t w[80];
    for (int i = 0; i < 16; ++i) {
        uint64_t v = 0;
        for (int j = 0; j < 8; ++j) v = (v << 8) | p[8 * i + j];
        w[i] = v;
    }
    for (int i = 16; i < 80; ++i) {
        const uint64_t s0 = rotr64(w[i - 15], 1) ^ rotr64(w[i - 15], 8) ^ (w[i - 15] >> 7);
        const uint64_t s1 = rotr64(w[i - 2], 19) ^ rotr64(w[i - 2], 61) ^ (w[i - 2] >> 6);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint64_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
    for (int i = 0; i < 80; ++i) {
        const uint64_t S1 = rotr64(e, 14) ^ rotr64(e, 18) ^ rotr64(e, 41);
        const uint64_t ch = (e & f) ^ (~e & g);
        const uint64_t t1 = hh + S1 + ch + kK512[i] + w[i];
        const uint64_t S0 = rotr64(a, 28) ^ rotr64(a, 34) ^ rotr64(a, 39);
        const uint64_t mj = (a & b) ^ (a & c) ^ (b & c);
        const uint64_t t2 = S0 + mj;
        hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
    }
    h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
}
} // namespace

Sha512::Sha512() : len_lo(0), len_hi(0), buflen(0) {
    h[0] = 0x6a09e667f3bcc908ULL; h[1] = 0xbb67ae8584caa73bULL;
    h[2] = 0x3c6ef372fe94f82bULL; h[3] = 0xa54ff53a5f1d36f1ULL;
    h[4] = 0x510e527fade682d1ULL; h[5] = 0x9b05688c2b3e6c1fULL;
    h[6] = 0x1f83d9abfb41bd6bULL; h[7] = 0x5be0cd19137e2179ULL;
}
void Sha512::update(const uint8_t *data, std::size_t n) {
    len_lo += n;
    if (len_lo < n) ++len_hi;
    while (n > 0) {
        const std::size_t take = (128 - buflen < n) ? (128 - buflen) : n;
        std::memcpy(buf + buflen, data, take);
        buflen += take; data += take; n -= take;
        if (buflen == 128) { sha512_block(h, buf); buflen = 0; }
    }
}
void Sha512::final(uint8_t out[64]) {
    const uint64_t bits_lo = len_lo * 8;
    const uint64_t bits_hi = (len_hi << 3) | (len_lo >> 61);
    uint8_t pad = 0x80;
    update(&pad, 1);
    pad = 0;
    while (buflen != 112) update(&pad, 1);
    uint8_t lb[16];
    for (int i = 0; i < 8; ++i) lb[i] = uint8_t(bits_hi >> (56 - 8 * i));
    for (int i = 0; i < 8; ++i) lb[8 + i] = uint8_t(bits_lo >> (56 - 8 * i));
    std::memcpy(buf + buflen, lb, 16);
    sha512_block(h, buf);
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 8; ++j) out[8 * i + j] = uint8_t(h[i] >> (56 - 8 * j));
}
void sha512(const uint8_t *data, std::size_t n, uint8_t out[64]) {
    Sha512 s; s.update(data, n); s.final(out);
}

// ====================================================================
// Ed25519 — radix-2^51 field arithmetic (ref10-style layout), extended
// twisted-Edwards coordinates, Hisil et al. unified addition for
// a = -1. Scalar arithmetic mod L via a small 512-bit bignum with
// shift/subtract reduction: slow but obviously correct, and signing
// happens once per export, never in a hot loop.
// ====================================================================
namespace {

using fe = uint64_t[5];  // 5 x 51-bit limbs, values kept < 2^52ish
constexpr uint64_t kMask51 = (uint64_t(1) << 51) - 1;

void fe_carry(fe h) {
    uint64_t c;
    c = h[0] >> 51; h[0] &= kMask51; h[1] += c;
    c = h[1] >> 51; h[1] &= kMask51; h[2] += c;
    c = h[2] >> 51; h[2] &= kMask51; h[3] += c;
    c = h[3] >> 51; h[3] &= kMask51; h[4] += c;
    c = h[4] >> 51; h[4] &= kMask51; h[0] += c * 19;
    c = h[0] >> 51; h[0] &= kMask51; h[1] += c;
}
void fe_copy(fe out, const fe in) { std::memcpy(out, in, sizeof(fe)); }
void fe_0(fe out) { std::memset(out, 0, sizeof(fe)); }
void fe_1(fe out) { fe_0(out); out[0] = 1; }
void fe_from_u64(fe out, uint64_t v) { fe_0(out); out[0] = v; fe_carry(out); }
void fe_add(fe out, const fe a, const fe b) {
    for (int i = 0; i < 5; ++i) out[i] = a[i] + b[i];
}
void fe_sub(fe out, const fe a, const fe b) {
    // Add 2p first (limb form) so limbs stay positive.
    static const uint64_t kTwoP[5] = {
        (uint64_t(1) << 52) - 38, (uint64_t(1) << 52) - 2, (uint64_t(1) << 52) - 2,
        (uint64_t(1) << 52) - 2, (uint64_t(1) << 52) - 2};
    for (int i = 0; i < 5; ++i) out[i] = a[i] + kTwoP[i] - b[i];
    fe_carry(out);
}
void fe_neg(fe out, const fe a) {
    fe z; fe_0(z); fe_sub(out, z, a);
}
// 128-bit multiply-accumulate without __int128: the Xtensa GCC
// toolchain has no __int128, so products are built from 32-bit
// halves. (On the host this is a little slower than the native
// type; correctness is identical and pinned by the RFC vectors.)
struct U128 { uint64_t lo = 0, hi = 0; };
U128 mul64(uint64_t a, uint64_t b) {
    const uint64_t a0 = a & 0xFFFFFFFFULL, a1 = a >> 32;
    const uint64_t b0 = b & 0xFFFFFFFFULL, b1 = b >> 32;
    const uint64_t p00 = a0 * b0, p01 = a0 * b1, p10 = a1 * b0, p11 = a1 * b1;
    const uint64_t mid1 = p01 + (p00 >> 32);
    const uint64_t carry1 = mid1 < p01 ? 1 : 0;
    const uint64_t mid2 = mid1 + p10;
    const uint64_t carry2 = mid2 < mid1 ? 1 : 0;
    U128 r;
    r.hi = p11 + (mid2 >> 32) + ((carry1 + carry2) << 32);
    r.lo = (mid2 << 32) | (p00 & 0xFFFFFFFFULL);
    return r;
}
void add128(U128 &acc, const U128 &v) {
    const uint64_t lo = acc.lo + v.lo;
    acc.hi += v.hi + (lo < acc.lo ? 1 : 0);
    acc.lo = lo;
}
void add_u64(U128 &acc, uint64_t v) {
    const uint64_t lo = acc.lo + v;
    acc.hi += (lo < acc.lo ? 1 : 0);
    acc.lo = lo;
}

void fe_mul(fe out, const fe a, const fe b) {
    const uint64_t b1_19 = b[1] * 19, b2_19 = b[2] * 19, b3_19 = b[3] * 19, b4_19 = b[4] * 19;
    U128 s[5];
    auto term = [&](int i, uint64_t x, uint64_t y) { add128(s[i], mul64(x, y)); };
    term(0, a[0], b[0]); term(0, a[1], b4_19); term(0, a[2], b3_19); term(0, a[3], b2_19); term(0, a[4], b1_19);
    term(1, a[0], b[1]); term(1, a[1], b[0]);  term(1, a[2], b4_19); term(1, a[3], b3_19); term(1, a[4], b2_19);
    term(2, a[0], b[2]); term(2, a[1], b[1]);  term(2, a[2], b[0]);   term(2, a[3], b4_19); term(2, a[4], b3_19);
    term(3, a[0], b[3]); term(3, a[1], b[2]);  term(3, a[2], b[1]);   term(3, a[3], b[0]);   term(3, a[4], b4_19);
    term(4, a[0], b[4]); term(4, a[1], b[3]);  term(4, a[2], b[2]);   term(4, a[3], b[1]);   term(4, a[4], b[0]);
    fe r;
    for (int i = 0; i < 5; ++i) {
        r[i] = s[i].lo & kMask51;
        const uint64_t carry = (s[i].lo >> 51) | (s[i].hi << 13);
        if (i < 4) add_u64(s[i + 1], carry);
        else r[0] += carry * 19;
    }
    fe_carry(r);
    fe_copy(out, r);
}
void fe_sq(fe out, const fe a) { fe_mul(out, a, a); }

// Fully reduce and serialize to 32 little-endian bytes. Inputs are
// always small multiples of the residue (every fe op ends in
// fe_carry), so: accumulate the radix-51 limbs into bytes exactly,
// then subtract p in byte arithmetic until below p (a few passes).
void fe_tobytes(uint8_t out[32], const fe in) {
    fe t; fe_copy(t, in); fe_carry(t); fe_carry(t);
    uint8_t bytes[32] = {0};
    for (int i = 0; i < 5; ++i) {
        const uint64_t v = t[i];
        const int bit = 51 * i;
        int b = bit / 8;
        const int off = bit % 8;
        // v < 2^51 and off < 8, so v << off fits one uint64_t; add it
        // into the byte array starting at byte b with carry ripple.
        uint64_t add = v << off;
        unsigned carry = 0;
        while ((add > 0 || carry) && b < 32) {
            const unsigned sum = bytes[b] + unsigned(add & 0xFF) + carry;
            bytes[b] = uint8_t(sum & 0xFF);
            carry = sum >> 8;
            add >>= 8;
            ++b;
        }
    }
    // bytes now hold value mod 2^255 possibly >= p (inputs are only
    // ever small multiples of the true residue, and bit 255 is 0
    // because every fe op result is < 2^256 with top limb < 2^51...
    // to be exact, reduce: while value >= p subtract p (at most a
    // few times for our bounded inputs).
    static const uint8_t kP[32] = {
        0xED, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F};
    for (int iter = 0; iter < 8; ++iter) {
        int cmp = 0;
        for (int i = 31; i >= 0; --i) {
            if (bytes[i] != kP[i]) { cmp = bytes[i] > kP[i] ? 1 : -1; break; }
        }
        if (cmp < 0) break;
        int borrow = 0;
        for (int i = 0; i < 32; ++i) {
            const int d = int(bytes[i]) - int(kP[i]) - borrow;
            if (d < 0) { bytes[i] = uint8_t(d + 256); borrow = 1; } else { bytes[i] = uint8_t(d); borrow = 0; }
        }
        if (borrow) break;  // was < p after all (cannot happen if cmp>0)
    }
    std::memcpy(out, bytes, 32);
}

void fe_frombytes(fe out, const uint8_t in[32]) {
    auto load = [](const uint8_t *p, int nbytes) -> uint64_t {
        uint64_t v = 0;
        for (int i = nbytes - 1; i >= 0; --i) v = (v << 8) | p[i];
        return v;
    };
    out[0] = load(in, 8) & kMask51;
    out[1] = (load(in + 6, 8) >> 3) & kMask51;
    out[2] = (load(in + 12, 8) >> 6) & kMask51;
    out[3] = (load(in + 19, 8) >> 1) & kMask51;
    out[4] = (load(in + 24, 8) >> 12) & kMask51;
}

bool fe_iszero(const fe a) {
    uint8_t b[32]; fe_tobytes(b, a);
    uint8_t acc = 0;
    for (int i = 0; i < 32; ++i) acc |= b[i];
    return acc == 0;
}
bool fe_eq(const fe a, const fe b) {
    uint8_t x[32], y[32]; fe_tobytes(x, a); fe_tobytes(y, b);
    return std::memcmp(x, y, 32) == 0;
}
int fe_isnegative(const fe a) {  // x mod 2 after canonical reduction
    uint8_t b[32]; fe_tobytes(b, a);
    return b[0] & 1;
}

// out = in^exp, exp as 32 little-endian bytes (square/multiply, MSB first).
void fe_pow(fe out, const fe in, const uint8_t exp[32]) {
    fe result; fe_1(result);
    fe base; fe_copy(base, in);
    for (int bit = 255; bit >= 0; --bit) {
        fe_sq(result, result);
        if ((exp[bit / 8] >> (bit % 8)) & 1) fe_mul(result, result, base);
    }
    fe_copy(out, result);
}
void fe_invert(fe out, const fe in) {
    static const uint8_t kPm2[32] = {
        0xEB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F};
    fe_pow(out, in, kPm2);
}

// Curve constant d = -121665/121666 mod p, and sqrt(-1); computed once.
struct CurveConsts {
    fe d;
    fe d2;       // 2*d
    fe sqrt_m1;
    bool ready = false;
};
CurveConsts &consts() { static CurveConsts c; return c; }
void ensure_consts() {
    CurveConsts &c = consts();
    if (c.ready) return;
    fe num, den, inv;
    fe_from_u64(num, 121665);
    fe_from_u64(den, 121666);
    fe_invert(inv, den);
    fe_mul(c.d, num, inv);
    fe_neg(c.d, c.d);
    fe_add(c.d2, c.d, c.d);
    static const uint8_t kPm1Over4[32] = {
        0xFB, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x1F};
    fe two; fe_from_u64(two, 2);
    fe_pow(c.sqrt_m1, two, kPm1Over4);
    c.ready = true;
}

// ---- extended points: (X, Y, Z, T), x = X/Z, y = Y/Z, T = XY/Z ----
struct Ge {
    fe x, y, z, t;
};
void ge_identity(Ge &p) { fe_0(p.x); fe_1(p.y); fe_1(p.z); fe_0(p.t); }

void ge_add(Ge &out, const Ge &a, const Ge &b) {
    ensure_consts();
    fe A, B, C, D, E, F, G, H, t1, t2;
    fe_sub(t1, a.y, a.x); fe_sub(t2, b.y, b.x); fe_mul(A, t1, t2);
    fe_add(t1, a.y, a.x); fe_add(t2, b.y, b.x); fe_mul(B, t1, t2);
    fe_mul(t1, a.t, b.t); fe_mul(C, t1, consts().d2);
    fe_mul(t1, a.z, b.z); fe_add(D, t1, t1);
    fe_sub(E, B, A);
    fe_sub(F, D, C);
    fe_add(G, D, C);
    fe_add(H, B, A);
    fe_mul(out.x, E, F);
    fe_mul(out.y, G, H);
    fe_mul(out.t, E, H);
    fe_mul(out.z, F, G);
}

void ge_scalarmult(Ge &out, const Ge &point, const uint8_t scalar[32]) {
    Ge r; ge_identity(r);
    // Double-and-add from the top bit; simple and constant-shape
    // enough for an export-time signature (not a hot path).
    Ge q = point;
    // Precompute doublings by scanning bits MSB-first with doubling.
    for (int bit = 255; bit >= 0; --bit) {
        Ge dbl; ge_add(dbl, r, r); r = dbl;
        if ((scalar[bit / 8] >> (bit % 8)) & 1) { Ge s; ge_add(s, r, q); r = s; }
    }
    out = r;
}

void ge_tobytes(uint8_t out[32], const Ge &p) {
    fe zinv, x, y;
    fe_invert(zinv, p.z);
    fe_mul(x, p.x, zinv);
    fe_mul(y, p.y, zinv);
    fe_tobytes(out, y);
    out[31] |= uint8_t(fe_isnegative(x) << 7);
}

bool ge_frombytes(Ge &out, const uint8_t in[32]) {
    ensure_consts();
    fe y, yy, u, v, x, vx2;
    fe_frombytes(y, in);
    const int neg = (in[31] >> 7) & 1;
    fe_sq(yy, y);
    fe_1(u); fe_sub(u, yy, u);            // u = y^2 - 1
    fe_mul(v, yy, consts().d); fe_1(x); fe_add(v, v, x);  // v = d y^2 + 1
    // x = (u/v)^((p+5)/8)
    fe vinv, uv;
    fe_invert(vinv, v);
    fe_mul(uv, u, vinv);
    static const uint8_t kP58[32] = {
        0xFE, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
        0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x0F};
    fe_pow(x, uv, kP58);
    fe_sq(vx2, x); fe_mul(vx2, vx2, v);   // v x^2
    if (!fe_eq(vx2, u)) {
        fe_mul(x, x, consts().sqrt_m1);
        fe_sq(vx2, x); fe_mul(vx2, vx2, v);
        if (!fe_eq(vx2, u)) return false;
    }
    if (fe_isnegative(x) != neg) fe_neg(x, x);
    fe_copy(out.x, x);
    fe_copy(out.y, y);
    fe_1(out.z);
    fe_mul(out.t, x, y);
    return true;
}

const Ge &base_point() {
    ensure_consts();
    static Ge b;
    static bool ready = false;
    if (!ready) {
        // Compressed base point: 0x58 followed by 31 x 0x66.
        uint8_t enc[32];
        enc[0] = 0x58;
        std::memset(enc + 1, 0x66, 31);
        ge_frombytes(b, enc);
        ready = true;
    }
    return b;
}

// ---- scalars mod L: 512-bit bignum, shift/subtract reduction ----
// L = 2^252 + 27742317777372353535851937790883648493
//   = 0x1000000000000000000000000000000014DEF9DEA2F79CD65812631A5CF5D3ED
void load_L(uint32_t L[8]) {
    static const char *kLHex =
        "1000000000000000000000000000000014DEF9DEA2F79CD65812631A5CF5D3ED";
    for (int i = 0; i < 8; ++i) {
        uint32_t v = 0;
        for (int j = 0; j < 8; ++j) {
            const char ch = kLHex[64 - 8 * (i + 1) + j];
            v = (v << 4) | uint32_t(ch <= '9' ? ch - '0' : ch - 'A' + 10);
        }
        L[i] = v;
    }
}

// Reduce a 512-bit little-endian-limb number mod L -> 32 bytes LE.
void sc_reduce(const uint32_t in[16], uint8_t out[32]) {
    uint32_t L[8]; load_L(L);
    uint32_t rem[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    for (int bit = 511; bit >= 0; --bit) {
        // rem <<= 1; rem |= next bit
        uint32_t carry = (in[bit / 32] >> (bit % 32)) & 1;
        for (int i = 0; i < 9; ++i) {
            const uint32_t next = rem[i] >> 31;
            rem[i] = (rem[i] << 1) | carry;
            carry = next;
        }
        // if rem >= L (as 256-bit compare against zero-extended L), rem -= L
        bool ge = true;
        if (rem[8] == 0) {
            ge = false;
            for (int i = 7; i >= 0; --i) {
                if (rem[i] > L[i]) { ge = true; break; }
                if (rem[i] < L[i]) { ge = false; break; }
                if (i == 0) ge = true;  // equal
            }
        }
        if (ge) {
            uint64_t borrow = 0;
            for (int i = 0; i < 8; ++i) {
                const uint64_t d = uint64_t(rem[i]) - L[i] - borrow;
                rem[i] = uint32_t(d);
                borrow = (d >> 63) & 1;
            }
            rem[8] = uint32_t(uint64_t(rem[8]) - borrow);
        }
    }
    for (int i = 0; i < 8; ++i)
        for (int j = 0; j < 4; ++j) out[4 * i + j] = uint8_t(rem[i] >> (8 * j));
}

void bytes_to_limbs(const uint8_t *b, std::size_t nbytes, uint32_t *limbs) {
    for (std::size_t i = 0; i < nbytes; ++i)
        limbs[i / 4] |= uint32_t(b[i]) << (8 * (i % 4));
}

// S = (a * b + c) mod L, a/b/c 32-byte LE scalars (c may exceed L).
void sc_muladd(uint8_t out[32], const uint8_t a[32], const uint8_t b[32],
               const uint8_t c[32]) {
    uint32_t al[8] = {0}, bl[8] = {0};
    bytes_to_limbs(a, 32, al);
    bytes_to_limbs(b, 32, bl);
    uint32_t prod[16] = {0};
    for (int i = 0; i < 8; ++i) {
        uint64_t carry = 0;
        for (int j = 0; j < 8; ++j) {
            const uint64_t cur = uint64_t(prod[i + j]) + uint64_t(al[i]) * bl[j] + carry;
            prod[i + j] = uint32_t(cur);
            carry = cur >> 32;
        }
        prod[i + 8] = uint32_t(uint64_t(prod[i + 8]) + carry);
    }
    // add c (zero-extended)
    uint32_t cl[8] = {0};
    bytes_to_limbs(c, 32, cl);
    uint64_t carry = 0;
    for (int i = 0; i < 8; ++i) {
        const uint64_t cur = uint64_t(prod[i]) + cl[i] + carry;
        prod[i] = uint32_t(cur);
        carry = cur >> 32;
    }
    if (carry) {  // cannot exceed 512 bits in practice; keep exact anyway
        uint64_t cr = carry;
        for (int i = 8; i < 16 && cr; ++i) {
            const uint64_t cur = uint64_t(prod[i]) + cr;
            prod[i] = uint32_t(cur);
            cr = cur >> 32;
        }
    }
    sc_reduce(prod, out);
}

bool sc_is_valid(const uint8_t s[32]) {  // s < L
    uint32_t L[8]; load_L(L);
    uint32_t sl[8] = {0};
    bytes_to_limbs(s, 32, sl);
    for (int i = 7; i >= 0; --i) {
        if (sl[i] < L[i]) return true;
        if (sl[i] > L[i]) return false;
    }
    return false;  // equal to L is out of range
}

void hash_to_scalar(const uint8_t hash[64], uint8_t out[32]) {
    uint32_t limbs[16] = {0};
    bytes_to_limbs(hash, 64, limbs);
    sc_reduce(limbs, out);
}

void clamp_and_expand(const uint8_t seed[32], uint8_t az[64], uint8_t pub[32]) {
    sha512(seed, 32, az);
    az[0] &= 248; az[31] &= 63; az[31] |= 64;
    Ge A;
    ge_scalarmult(A, base_point(), az);
    ge_tobytes(pub, A);
}

} // namespace

void ed25519_pubkey(const uint8_t seed[32], uint8_t pub[32]) {
    uint8_t az[64];
    clamp_and_expand(seed, az, pub);
}

void ed25519_sign(const uint8_t seed[32], const uint8_t *msg, std::size_t n,
                  uint8_t sig[64]) {
    uint8_t az[64], pub[32];
    clamp_and_expand(seed, az, pub);
    Sha512 h;
    h.update(az + 32, 32);
    h.update(msg, n);
    uint8_t rhash[64];
    h.final(rhash);
    uint8_t r[32];
    hash_to_scalar(rhash, r);
    Ge R;
    ge_scalarmult(R, base_point(), r);
    uint8_t renc[32];
    ge_tobytes(renc, R);
    Sha512 h2;
    h2.update(renc, 32);
    h2.update(pub, 32);
    h2.update(msg, n);
    uint8_t khash[64];
    h2.final(khash);
    uint8_t k[32];
    hash_to_scalar(khash, k);
    uint8_t S[32];
    sc_muladd(S, k, az, r);  // az[0..32) is the clamped scalar a
    std::memcpy(sig, renc, 32);
    std::memcpy(sig + 32, S, 32);
}

bool ed25519_verify(const uint8_t pub[32], const uint8_t *msg, std::size_t n,
                    const uint8_t sig[64]) {
    if (!sc_is_valid(sig + 32)) return false;
    Ge A, R;
    if (!ge_frombytes(A, pub)) return false;
    if (!ge_frombytes(R, sig)) return false;
    Sha512 h;
    h.update(sig, 32);
    h.update(pub, 32);
    h.update(msg, n);
    uint8_t khash[64];
    h.final(khash);
    uint8_t k[32];
    hash_to_scalar(khash, k);
    Ge lhs, rhs, kA;
    ge_scalarmult(lhs, base_point(), sig + 32);
    ge_scalarmult(kA, A, k);
    ge_add(rhs, R, kA);
    uint8_t le[32], re[32];
    ge_tobytes(le, lhs);
    ge_tobytes(re, rhs);
    return std::memcmp(le, re, 32) == 0;
}

void hex_encode(const uint8_t *data, std::size_t n, char *out) {
    static const char *kHex = "0123456789abcdef";
    for (std::size_t i = 0; i < n; ++i) {
        out[2 * i] = kHex[data[i] >> 4];
        out[2 * i + 1] = kHex[data[i] & 0xF];
    }
    out[2 * n] = '\0';
}

void ed25519_fingerprint(const uint8_t pub[32], char out[17]) {
    uint8_t digest[32];
    sha256(pub, 32, digest);
    char hex[65];
    hex_encode(digest, 32, hex);
    std::memcpy(out, hex, 16);
    out[16] = '\0';
}

} // namespace ctf
