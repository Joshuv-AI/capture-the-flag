#include "features/dashboard/dash_update.h"

#include <cstring>

#include "features/tools/ctf_crypto.h"

namespace ctf {
namespace dash {

bool dash_verify_image(const uint8_t *image, std::size_t n,
                       const uint8_t signature[64],
                       const uint8_t pubkey[32]) {
    if (!image || n == 0) return false;
    uint8_t digest[32];
    ctf::sha256(image, n, digest);
    return ctf::ed25519_verify(pubkey, digest, sizeof(digest), signature);
}

UpdateStatus dash_evaluate_updates(
    const std::vector<std::pair<std::string, std::string>> &installed,
    const std::vector<RawCandidate> &candidates,
    const uint8_t pubkey[32]) {
    UpdateStatus out;
    for (const auto &c : candidates) {
        std::string cur;
        for (const auto &kv : installed)
            if (kv.first == c.kind) cur = kv.second;
        if (!cur.empty() &&
            version_compare(c.version.c_str(), cur.c_str()) <= 0)
            continue;  // not newer: not an update, not a rejection
        bool ok = c.has_signature &&
                  dash_verify_image(c.image, c.image_size, c.signature, pubkey);
        if (!ok) {
            ++out.unverified_count;
            continue;
        }
        UpdateCandidate u;
        snprintf(u.kind, sizeof(u.kind), "%s", c.kind.c_str());
        snprintf(u.version, sizeof(u.version), "%s", c.version.c_str());
        snprintf(u.notes, sizeof(u.notes), "%s", c.notes.c_str());
        u.size_bytes = static_cast<uint32_t>(c.image_size);
        u.verified = true;
        out.available.push_back(u);
    }
    out.any_available = !out.available.empty();
    return out;
}

} // namespace dash
} // namespace ctf
