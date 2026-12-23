#pragma once

// Crypto core for Lane 4 (Tools + platform): SHA-256, SHA-512 and
// Ed25519 sign/verify, written for the signed-reporting original
// (docs/FUNCTIONAL-TEST-CASES.md gap #13 DECIDED: Ed25519 keypair
// generated on-device at first run, fingerprint = first 16 hex of
// SHA-256(public key)). No upstream winner exists for signed
// reporting — it is a Konan original (docs/CURATED-FEATURES.md), so
// this code is ours. Algorithms follow FIPS 180-4 (hashes) and
// RFC 8032 (Ed25519); correctness is pinned by the published test
// vectors in tests/host/tools_tests.cpp.
//
// Pure C++, no Arduino/LVGL dependencies: host-testable as-is.

#include <cstddef>
#include <cstdint>

namespace ctf {

// ---- SHA-256 (FIPS 180-4) ----
struct Sha256 {
    uint32_t h[8];
    uint64_t len;
    uint8_t buf[64];
    std::size_t buflen;
    Sha256();
    void update(const uint8_t *data, std::size_t n);
    void final(uint8_t out[32]);
};
void sha256(const uint8_t *data, std::size_t n, uint8_t out[32]);

// ---- SHA-512 (FIPS 180-4) ----
struct Sha512 {
    uint64_t h[8];
    uint64_t len_lo, len_hi;
    uint8_t buf[128];
    std::size_t buflen;
    Sha512();
    void update(const uint8_t *data, std::size_t n);
    void final(uint8_t out[64]);
};
void sha512(const uint8_t *data, std::size_t n, uint8_t out[64]);

// ---- Ed25519 (RFC 8032) ----
// Keypair from a 32-byte seed (the seed is what identity storage
// keeps in NVS; the public key is derived, never stored separately).
void ed25519_pubkey(const uint8_t seed[32], uint8_t pub[32]);
// Deterministic RFC 8032 signature of msg under the seed's keypair.
void ed25519_sign(const uint8_t seed[32], const uint8_t *msg, std::size_t n,
                  uint8_t sig[64]);
// Verification equation check: [S]B == R + [k]A. Returns false on any
// malformed input (bad point encoding, S out of range, mismatch).
bool ed25519_verify(const uint8_t pub[32], const uint8_t *msg, std::size_t n,
                    const uint8_t sig[64]);

// Device fingerprint per gap #13: first 16 hex chars of SHA-256(pub).
// Writes 17 bytes (16 hex + NUL) to out.
void ed25519_fingerprint(const uint8_t pub[32], char out[17]);

// Lowercase hex helpers (report formatting).
void hex_encode(const uint8_t *data, std::size_t n, char *out);  // out: 2n+1

} // namespace ctf
