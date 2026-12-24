// tools/pack_verify — host mirror of the device pack check
// (SPEC-LOCKED DC-2, G2 pack-signing). A signed pack must pass this
// tool before it is published; the device then runs the same check
// (ctf::pack_verify over CTFPACK1) before it loads anything.
//
// Checks, in order:
//   1. Bound verifier: a maintainer public key must be supplied and
//      non-zero. No key bound = unbound verifier = NOTHING LOADS
//      (the G1/DC-2 rule): the tool exits non-zero before reading
//      the pack, extracts nothing, and records nothing.
//   2. Container parses as CTFPACK1 (ctf::pack_inspect).
//   3. Ed25519 signature verifies under the supplied public key
//      (ctf::pack_verify — the device's own function).
//   4. If the body carries a CTFMAN1 manifest (every pack emitted by
//      tools/pack_sign does), the manifest must agree with the outer
//      header (name, version), its payload hash must match, and —
//      when the manifest signer is a 16-hex fingerprint — it must be
//      the fingerprint of the supplied public key.
//   5. Monotonic version: with --state FILE, a pack whose version is
//      <= the last VERIFIED version recorded for that pack name is
//      rejected. The state file is updated only on success, so a
//      rejected pack never advances it (a bad pack is superseded by
//      a higher-version corrected pack; the last verified pack keeps
//      running until then — DC-2).
//
// Usage:
//   pack_verify --pack FILE (--pubkey FILE | --pubkey-hex HEX)
//               [--state FILE] [--extract-payload FILE]
//   Exit 0 = verified (payload extraction, if asked, happens only
//   after every check passes). Exit 1 = rejected. Exit 2 = usage /
//   unbound verifier.

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "pack_common.h"

using namespace packtool;

static void usage() {
    std::fprintf(stderr,
        "usage: pack_verify --pack FILE (--pubkey FILE | --pubkey-hex HEX)\n"
        "                   [--state FILE] [--extract-payload FILE]\n");
}

int main(int argc, char **argv) {
    std::string pack_path, pubkey_path, pubkey_hex, state_path, extract_path;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&](std::string &v) -> bool {
            if (i + 1 >= argc) return false;
            v = argv[++i];
            return true;
        };
        if (a == "--pack") { if (!next(pack_path)) { usage(); return 2; } }
        else if (a == "--pubkey") { if (!next(pubkey_path)) { usage(); return 2; } }
        else if (a == "--pubkey-hex") { if (!next(pubkey_hex)) { usage(); return 2; } }
        else if (a == "--state") { if (!next(state_path)) { usage(); return 2; } }
        else if (a == "--extract-payload") { if (!next(extract_path)) { usage(); return 2; } }
        else { std::fprintf(stderr, "pack_verify: unknown argument %s\n", a.c_str()); usage(); return 2; }
    }
    if (pack_path.empty()) { usage(); return 2; }

    // (1) Unbound verifier loads nothing.
    uint8_t pub[32];
    bool bound = false;
    if (!pubkey_hex.empty()) bound = hex_parse(pubkey_hex, pub, 32);
    else if (!pubkey_path.empty()) bound = load_key_file(pubkey_path, pub);
    if (!bound || all_zero(pub, 32)) {
        std::fprintf(stderr,
            "pack_verify: UNBOUND VERIFIER — no maintainer public key bound; "
            "nothing loads.\n");
        return 2;
    }

    std::vector<uint8_t> pack;
    if (!read_file(pack_path, pack)) {
        std::fprintf(stderr, "pack_verify: cannot read pack file\n");
        return 1;
    }
    // (2)+(3) The device's own parse + signature check.
    ctf::PackInfo info;
    std::size_t body_off = 0;
    if (!ctf::pack_inspect(pack, info, body_off)) {
        std::fprintf(stderr, "pack_verify: REJECTED — not a well-formed CTFPACK1 pack\n");
        return 1;
    }
    if (!ctf::pack_verify(pack, pub)) {
        std::fprintf(stderr, "pack_verify: REJECTED — Ed25519 signature does not verify "
                             "under the bound maintainer public key\n");
        return 1;
    }
    // (4) Manifest cross-checks when present.
    Manifest mf;
    std::string err;
    const uint8_t *body = pack.data() + body_off;
    if (!parse_manifest(body, info.body_size, mf, err)) {
        std::fprintf(stderr, "pack_verify: REJECTED — %s\n", err.c_str());
        return 1;
    }
    if (mf.present) {
        if (mf.name != info.name || mf.version != info.version) {
            std::fprintf(stderr, "pack_verify: REJECTED — manifest name/version disagree "
                                 "with the pack header\n");
            return 1;
        }
        // A 16-hex signer id is the key fingerprint by convention.
        bool looks_fp = mf.signer.size() == 16;
        if (looks_fp) for (char c : mf.signer) {
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) looks_fp = false;
        }
        if (looks_fp) {
            char fp[17];
            ctf::ed25519_fingerprint(pub, fp);
            if (mf.signer != fp) {
                std::fprintf(stderr, "pack_verify: REJECTED — manifest signer %s is not "
                                     "the bound key fingerprint %s\n",
                             mf.signer.c_str(), fp);
                return 1;
            }
        }
    }
    // (5) Monotonic version against the last verified pack.
    std::vector<std::pair<std::string, uint32_t>> st;
    if (!state_path.empty()) {
        state_load(state_path, st);
        uint32_t last = 0;
        if (state_lookup(st, info.name, last) && info.version <= last) {
            std::fprintf(stderr,
                "pack_verify: REJECTED — version %u is not newer than the last "
                "verified version %u for pack '%s' (monotonic rule, DC-2)\n",
                info.version, last, info.name.c_str());
            return 1;
        }
    }

    if (!state_path.empty() && !state_store(state_path, st, info.name, info.version)) {
        std::fprintf(stderr, "pack_verify: verified, but could not update state file\n");
        return 1;
    }
    if (!extract_path.empty()) {
        const uint8_t *payload = body + (mf.present ? mf.payload_offset : 0);
        std::size_t payload_len = info.body_size - (mf.present ? mf.payload_offset : 0);
        std::vector<uint8_t> out(payload, payload + payload_len);
        if (!write_file(extract_path, out)) {
            std::fprintf(stderr, "pack_verify: verified, but could not write payload\n");
            return 1;
        }
    }
    std::printf("verified pack '%s' version %u (%zu payload bytes)%s\n",
                info.name.c_str(), info.version,
                info.body_size - (mf.present ? mf.payload_offset : 0),
                mf.present ? "" : " [no manifest: legacy pack, signature only]");
    if (mf.present && !mf.notes.empty()) std::printf("notes: %s\n", mf.notes.c_str());
    if (mf.present) std::printf("signer: %s\n", mf.signer.c_str());
    return 0;
}
