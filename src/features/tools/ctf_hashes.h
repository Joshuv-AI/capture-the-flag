#pragma once

// MD4 + MD5 + HMAC-MD5 — present for exactly one reason: the
// on-device NTLMv2 bench cracker (M67, Intel Library) needs them to
// recompute NTLMv2 responses from candidate passwords for the user's
// OWN captured hashes. MD4/MD5 are broken as general-purpose hashes
// and are used nowhere else in the firmware; the signed-report path
// uses SHA-256/SHA-512 + Ed25519 (ctf_crypto).
//
// Implementations follow RFC 1320 (MD4) and RFC 1321 (MD5), pinned
// by the RFC test suites in tests/host/tools_tests.cpp.

#include <cstddef>
#include <cstdint>

namespace ctf {

void md4(const uint8_t *data, std::size_t n, uint8_t out[16]);
void md5(const uint8_t *data, std::size_t n, uint8_t out[16]);
void hmac_md5(const uint8_t *key, std::size_t key_n, const uint8_t *data,
              std::size_t data_n, uint8_t out[16]);

} // namespace ctf
