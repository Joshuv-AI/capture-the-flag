// tools/pack_sign — maintainer-side definition-pack signer
// (SPEC-LOCKED DC-2, G2 pack-signing).
//
// Takes a REVIEWED pack payload (review = the 4-step process in
// docs/PACK-SIGNING.md; this tool does not review, it signs what a
// maintainer hands it after review), a pack name, a monotonic
// version and a release-notes line, and emits a signed CTFPACK1 pack:
//
//   magic "CTFPACK1" | name NUL | version u32 LE | body len u32 LE |
//   body = CTFMAN1 manifest + payload | Ed25519 sig (64)
//
// The container is exactly the device format (tools_files.h); the
// signature covers everything before it, exactly as the device's
// pack_verify checks it. Crypto is the repo's existing Ed25519 core
// (ctf_crypto) — no new crypto.
//
// The signing key is a 32-byte Ed25519 seed held OFFLINE by the
// maintainers (docs/PACK-SIGNING.md). This tool REFUSES to run when
// the key path resolves inside the repo tree: the private key never
// lives in the repo, never on the device, never in CI (DC-2).
//
// Usage:
//   pack_sign --payload FILE --name NAME --version N --notes "line"
//             --key SEEDFILE --out PACKFILE [--signer ID] [--state FILE]
//   --key file: 32 raw bytes or 64 hex chars.
//   --signer defaults to the key fingerprint (first 16 hex of
//   SHA-256(public key), the repo identity convention).
//   --state, when given, enforces monotonicity at signing time too:
//   a version <= the last recorded version for NAME is refused.

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "pack_common.h"

using namespace packtool;

static void usage() {
    std::fprintf(stderr,
        "usage: pack_sign --payload FILE --name NAME --version N\n"
        "                 --notes LINE --key SEEDFILE --out PACKFILE\n"
        "                 [--signer ID] [--state STATEFILE]\n");
}

int main(int argc, char **argv) {
    std::string payload_path, name, notes, key_path, out_path, signer, state_path;
    long version = -1;
    bool have_notes = false;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&](std::string &v) -> bool {
            if (i + 1 >= argc) return false;
            v = argv[++i];
            return true;
        };
        if (a == "--payload") { if (!next(payload_path)) { usage(); return 2; } }
        else if (a == "--name") { if (!next(name)) { usage(); return 2; } }
        else if (a == "--version") { std::string v; if (!next(v)) { usage(); return 2; } version = std::atol(v.c_str()); }
        else if (a == "--notes") { if (!next(notes)) { usage(); return 2; } have_notes = true; }
        else if (a == "--key") { if (!next(key_path)) { usage(); return 2; } }
        else if (a == "--out") { if (!next(out_path)) { usage(); return 2; } }
        else if (a == "--signer") { if (!next(signer)) { usage(); return 2; } }
        else if (a == "--state") { if (!next(state_path)) { usage(); return 2; } }
        else { std::fprintf(stderr, "pack_sign: unknown argument %s\n", a.c_str()); usage(); return 2; }
    }
    if (payload_path.empty() || name.empty() || version < 1 || !have_notes ||
        key_path.empty() || out_path.empty()) {
        std::fprintf(stderr, "pack_sign: missing required argument(s)\n");
        usage();
        return 2;
    }
    if (!valid_pack_name(name)) {
        std::fprintf(stderr, "pack_sign: invalid pack name (1-32 chars of [A-Za-z0-9._-])\n");
        return 1;
    }
    if (version > 0xFFFFFFFFL) { std::fprintf(stderr, "pack_sign: version out of range\n"); return 1; }
    if (notes.find_first_of("\r\n") != std::string::npos || notes.size() > 512) {
        std::fprintf(stderr, "pack_sign: notes must be a single line of <=512 chars\n");
        return 1;
    }
    if (signer.find_first_of("\r\n") != std::string::npos || signer.size() > 64) {
        std::fprintf(stderr, "pack_sign: invalid signer id\n");
        return 1;
    }
    // DC-2 hard rule: the private key never lives in the repo.
    if (path_inside_repo(key_path)) {
        std::fprintf(stderr,
            "pack_sign: REFUSED — private key path resolves inside the repo tree.\n"
            "The pack-signing private key lives offline, never in the repo (DC-2).\n");
        return 1;
    }
    uint8_t seed[32];
    if (!load_key_file(key_path, seed)) {
        std::fprintf(stderr, "pack_sign: cannot read signing key (want 32 raw bytes or 64 hex chars)\n");
        return 1;
    }
    if (all_zero(seed, 32)) { std::fprintf(stderr, "pack_sign: signing key is all zero\n"); return 1; }

    if (!state_path.empty()) {
        std::vector<std::pair<std::string, uint32_t>> st;
        state_load(state_path, st);
        uint32_t last = 0;
        if (state_lookup(st, name, last) && uint32_t(version) <= last) {
            std::fprintf(stderr,
                "pack_sign: REFUSED — version %ld is not monotonic for pack '%s' "
                "(last recorded version %u)\n", version, name.c_str(), last);
            return 1;
        }
    }

    std::vector<uint8_t> payload;
    if (!read_file(payload_path, payload)) {
        std::fprintf(stderr, "pack_sign: cannot read payload file\n");
        return 1;
    }

    uint8_t pub[32];
    ctf::ed25519_pubkey(seed, pub);
    if (signer.empty()) {
        char fp[17];
        ctf::ed25519_fingerprint(pub, fp);
        signer = fp;
    }
    uint8_t digest[32];
    ctf::sha256(payload.data(), payload.size(), digest);

    std::string manifest = "CTFMAN1\n";
    manifest += "name: " + name + "\n";
    manifest += "version: " + std::to_string(version) + "\n";
    manifest += "signer: " + signer + "\n";
    manifest += "notes: " + notes + "\n";
    manifest += "payload-bytes: " + std::to_string(payload.size()) + "\n";
    manifest += "payload-sha256: " + hex_of(digest, 32) + "\n";
    manifest += "\n";

    std::vector<uint8_t> pack;
    const char *magic = "CTFPACK1";
    pack.insert(pack.end(), magic, magic + 8);
    pack.insert(pack.end(), name.begin(), name.end());
    pack.push_back(0);
    auto put32 = [&](uint32_t v) {
        for (int i = 0; i < 4; ++i) pack.push_back(uint8_t((v >> (8 * i)) & 0xFF));
    };
    put32(uint32_t(version));
    put32(uint32_t(manifest.size() + payload.size()));
    pack.insert(pack.end(), manifest.begin(), manifest.end());
    pack.insert(pack.end(), payload.begin(), payload.end());
    uint8_t sig[64];
    ctf::ed25519_sign(seed, pack.data(), pack.size(), sig);
    pack.insert(pack.end(), sig, sig + 64);

    if (!write_file(out_path, pack)) {
        std::fprintf(stderr, "pack_sign: cannot write output pack\n");
        return 1;
    }
    std::printf("signed pack '%s' version %ld -> %s (%zu bytes)\n",
                name.c_str(), version, out_path.c_str(), pack.size());
    std::printf("signer: %s\nsigner_pub: %s\n", signer.c_str(), hex_of(pub, 32).c_str());
    return 0;
}
