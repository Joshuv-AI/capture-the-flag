#include "ctf_hashes.h"

#include <cstring>
#include <vector>

namespace ctf {
namespace {

inline uint32_t rol32(uint32_t x, int n) { return (x << n) | (x >> (32 - n)); }
inline uint32_t load32(const uint8_t *p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) |
           (uint32_t(p[3]) << 24);
}
void store32(uint8_t *p, uint32_t v) {
    p[0] = uint8_t(v); p[1] = uint8_t(v >> 8); p[2] = uint8_t(v >> 16); p[3] = uint8_t(v >> 24);
}

// Shared MD4/MD5 padding + block driver.
template <typename BlockFn>
void md_driver(const uint8_t *data, std::size_t n, uint32_t state[4], BlockFn block) {
    std::size_t pos = 0;
    while (pos + 64 <= n) { block(state, data + pos); pos += 64; }
    uint8_t tail[128];
    const std::size_t rem = n - pos;
    std::memcpy(tail, data + pos, rem);
    tail[rem] = 0x80;
    const std::size_t tail_len = rem < 56 ? 64 : 128;
    std::memset(tail + rem + 1, 0, tail_len - rem - 1 - 8);
    const uint64_t bits = uint64_t(n) * 8;
    for (int i = 0; i < 8; ++i) tail[tail_len - 8 + i] = uint8_t(bits >> (8 * i));
    block(state, tail);
    if (tail_len == 128) block(state, tail + 64);
}

void md4_block(uint32_t st[4], const uint8_t *p) {
    uint32_t x[16];
    for (int i = 0; i < 16; ++i) x[i] = load32(p + 4 * i);
    uint32_t a = st[0], b = st[1], c = st[2], d = st[3];
    auto F = [](uint32_t x, uint32_t y, uint32_t z) { return (x & y) | (~x & z); };
    auto G = [](uint32_t x, uint32_t y, uint32_t z) { return (x & y) | (x & z) | (y & z); };
    auto H = [](uint32_t x, uint32_t y, uint32_t z) { return x ^ y ^ z; };
    const int s1[4] = {3, 7, 11, 19};
    const int s2[4] = {3, 5, 9, 13};
    const int s3[4] = {3, 9, 11, 15};
    const int o2[16] = {0, 4, 8, 12, 1, 5, 9, 13, 2, 6, 10, 14, 3, 7, 11, 15};
    const int o3[16] = {0, 8, 4, 12, 2, 10, 6, 14, 1, 9, 5, 13, 3, 11, 7, 15};
    // Straight-line rounds (clearer than index gymnastics).
    a = rol32(a + F(b, c, d) + x[0], s1[0]);  d = rol32(d + F(a, b, c) + x[1], s1[1]);
    c = rol32(c + F(d, a, b) + x[2], s1[2]);  b = rol32(b + F(c, d, a) + x[3], s1[3]);
    a = rol32(a + F(b, c, d) + x[4], s1[0]);  d = rol32(d + F(a, b, c) + x[5], s1[1]);
    c = rol32(c + F(d, a, b) + x[6], s1[2]);  b = rol32(b + F(c, d, a) + x[7], s1[3]);
    a = rol32(a + F(b, c, d) + x[8], s1[0]);  d = rol32(d + F(a, b, c) + x[9], s1[1]);
    c = rol32(c + F(d, a, b) + x[10], s1[2]); b = rol32(b + F(c, d, a) + x[11], s1[3]);
    a = rol32(a + F(b, c, d) + x[12], s1[0]); d = rol32(d + F(a, b, c) + x[13], s1[1]);
    c = rol32(c + F(d, a, b) + x[14], s1[2]); b = rol32(b + F(c, d, a) + x[15], s1[3]);
    for (int i = 0; i < 16; ++i) {
        uint32_t &t = (i % 4 == 0) ? a : (i % 4 == 1) ? d : (i % 4 == 2) ? c : b;
        const uint32_t f = (i % 4 == 0) ? G(b, c, d) : (i % 4 == 1) ? G(a, b, c)
                           : (i % 4 == 2) ? G(d, a, b) : G(c, d, a);
        t = rol32(t + f + x[o2[i]] + 0x5A827999, s2[i % 4]);
    }
    for (int i = 0; i < 16; ++i) {
        uint32_t &t = (i % 4 == 0) ? a : (i % 4 == 1) ? d : (i % 4 == 2) ? c : b;
        const uint32_t f = (i % 4 == 0) ? H(b, c, d) : (i % 4 == 1) ? H(a, b, c)
                           : (i % 4 == 2) ? H(d, a, b) : H(c, d, a);
        t = rol32(t + f + x[o3[i]] + 0x6ED9EBA1, s3[i % 4]);
    }
    st[0] += a; st[1] += b; st[2] += c; st[3] += d;
}

void md5_block(uint32_t st[4], const uint8_t *p) {
    static const uint32_t K[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501,
        0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122, 0xfd987193, 0xa679438e, 0x49b40821,
        0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8,
        0x21e1cde6, 0xc33707d6, 0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a,
        0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60, 0xbebfbc70,
        0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665,
        0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039, 0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1,
        0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
    static const uint8_t S[64] = {
        7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
        5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20, 5, 9, 14, 20,
        4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
        6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21};
    uint32_t x[16];
    for (int i = 0; i < 16; ++i) x[i] = load32(p + 4 * i);
    uint32_t a = st[0], b = st[1], c = st[2], d = st[3];
    for (int i = 0; i < 64; ++i) {
        uint32_t f;
        int g;
        if (i < 16)      { f = (b & c) | (~b & d); g = i; }
        else if (i < 32) { f = (d & b) | (~d & c); g = (5 * i + 1) % 16; }
        else if (i < 48) { f = b ^ c ^ d;          g = (3 * i + 5) % 16; }
        else             { f = c ^ (b | ~d);       g = (7 * i) % 16; }
        const uint32_t tmp = d;
        d = c;
        c = b;
        b = b + rol32(a + f + K[i] + x[g], S[i]);
        a = tmp;
    }
    st[0] += a; st[1] += b; st[2] += c; st[3] += d;
}

} // namespace

void md4(const uint8_t *data, std::size_t n, uint8_t out[16]) {
    uint32_t st[4] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476};
    md_driver(data, n, st, md4_block);
    for (int i = 0; i < 4; ++i) store32(out + 4 * i, st[i]);
}
void md5(const uint8_t *data, std::size_t n, uint8_t out[16]) {
    uint32_t st[4] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476};
    md_driver(data, n, st, md5_block);
    for (int i = 0; i < 4; ++i) store32(out + 4 * i, st[i]);
}
void hmac_md5(const uint8_t *key, std::size_t key_n, const uint8_t *data,
              std::size_t data_n, uint8_t out[16]) {
    uint8_t k[64] = {0};
    if (key_n > 64) md5(key, key_n, k);
    else std::memcpy(k, key, key_n);
    std::vector<uint8_t> inner(64 + data_n), outer(64 + 16);
    for (int i = 0; i < 64; ++i) {
        inner[i] = k[i] ^ 0x36;
        outer[i] = k[i] ^ 0x5C;
    }
    std::memcpy(inner.data() + 64, data, data_n);
    uint8_t ih[16];
    md5(inner.data(), inner.size(), ih);
    std::memcpy(outer.data() + 64, ih, 16);
    md5(outer.data(), outer.size(), out);
}

} // namespace ctf
