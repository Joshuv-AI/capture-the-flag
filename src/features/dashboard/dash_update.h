#pragma once

// Update candidate evaluation (requirement 7): a candidate is offered
// only when it is strictly newer than what is installed AND its image
// passes Ed25519 verification over the image's SHA-256 (the signed /
// verified-write principles — an unverified image is counted, named
// as rejected in the UI, and never offered or flashed).

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/dashboard/dash_logic.h"

namespace ctf {
namespace dash {

struct RawCandidate {
    std::string kind;      // "firmware" | "definitions"
    std::string version;
    std::string notes;
    const uint8_t *image = nullptr;
    std::size_t image_size = 0;
    uint8_t signature[64] = {};
    bool has_signature = false;
};

// Verifies sig over SHA-256(image) under the pack/firmware public key.
bool dash_verify_image(const uint8_t *image, std::size_t n,
                       const uint8_t signature[64],
                       const uint8_t pubkey[32]);

// installed: map of kind -> installed version. Candidates that are
// not newer, or fail verification, land in unverified_count only when
// they were newer but unverifiable (older candidates are just noise).
UpdateStatus dash_evaluate_updates(
    const std::vector<std::pair<std::string, std::string>> &installed,
    const std::vector<RawCandidate> &candidates,
    const uint8_t pubkey[32]);

} // namespace dash
} // namespace ctf
