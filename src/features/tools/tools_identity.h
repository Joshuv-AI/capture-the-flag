#pragma once

// Device identity for signed reporting (gap #13 DECIDED): an Ed25519
// keypair generated on-device at first run and stored in NVS. The
// signature's identity IS that key; its fingerprint (first 16 hex of
// SHA-256 of the public key) is the device ID printed in every report
// header and shown in Settings -> About & Board. No cloud identity,
// no key escrow.
//
// The seed store is an interface so the logic is host-testable:
// device = NVS (Preferences, namespace "ctf_id"), host/sim = memory.

#include <cstdint>
#include <string>

namespace ctf {

struct SeedStore {
    virtual ~SeedStore() = default;
    virtual bool load(uint8_t seed[32]) = 0;        // false = none yet
    virtual bool save(const uint8_t seed[32]) = 0;
};

// Entropy source for first-run generation. Device: esp_random().
// Host: a caller-provided fill (tests use a deterministic one).
using EntropyFill = void (*)(uint8_t *out, std::size_t n);
void identity_set_entropy(EntropyFill fn);  // host/tests only

// Returns the device seed, generating + persisting one on first run.
// generated_out (optional) reports whether this call created it.
bool identity_seed(uint8_t seed[32], bool *generated_out = nullptr);
void identity_pubkey(uint8_t pub[32]);
std::string identity_fingerprint();  // 16 hex chars
std::string identity_device_id();    // "ctf-" + fingerprint

// Override the seed store (tests). Default: NVS on device, memory on host.
void identity_set_store(SeedStore *store);

} // namespace ctf
