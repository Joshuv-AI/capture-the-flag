#pragma once

#include <cstddef>
#include <cstdint>

// Community definition packs — Sentry side (SPEC-LOCKED.md, Sentry
// professional requirement #4; platform M57 Definition Updates).
// Shareable, SIGNED signature packs — tracker fingerprints,
// evil-twin patterns, verdict data — loaded like antivirus
// definitions.
//
// Verification already exists (Lane 4, tools_files.cpp:
// ctf::pack_verify / ctf::pack_inspect, FT-75 — a pack is accepted
// only with a valid Ed25519 signature from the pack signer key).
// This file is the loading/management layer built around it: it
// parses the same CTFPACK1 layout, refuses anything the bound
// verifier rejects, and serves lookups to the Sentry layer.
//
// The verifier is bound as a function pointer so this Blue engine
// stays free of the Tools lane's std::vector surface; the app layer
// binds a one-line adapter over ctf::pack_verify with the trusted
// signer key. UNBOUND VERIFIER = NO PACK LOADS (reject, stated) —
// never accept-on-trust.

enum SentryPackClass : uint8_t {
    SPACK_NONE = 0,
    SPACK_TRACKER = 1,     // fingerprint id -> tracker verdict
    SPACK_EVIL_TWIN = 2,   // SSID pattern -> evil-twin watch
    SPACK_VERDICT = 3,     // fingerprint id -> named verdict (KARR-style)
};

// Verifier signature-compatible with ctf::pack_verify's contract:
// (pack bytes, len, trusted signer public key) -> signature valid.
using SentryPackVerifyFn = bool (*)(const uint8_t *pack, std::size_t len,
                                    const uint8_t signer_pub[32]);
void sentry_packs_bind_verifier(SentryPackVerifyFn fn, const uint8_t signer_pub[32]);

enum SentryPackResult : uint8_t {
    SPACK_OK = 0,
    SPACK_REJECT_MALFORMED,
    SPACK_REJECT_UNVERIFIED,  // no verifier bound, or signature invalid
    SPACK_REJECT_FULL,
    SPACK_REJECT_DUPLICATE,
};

// Pack body format (ours, inside the signed CTFPACK1 envelope):
// newline-separated entries, one per line:
//   <id-or-ssid-pattern>|<class>|<label>
// class is one of: tracker, evil-twin, verdict. Lines starting
// with '#' are comments. Entries are capped; overflow lines are
// counted and dropped (sentry_pack_dropped_entries()).
SentryPackResult sentry_pack_load(const uint8_t *pack, std::size_t len);
bool sentry_pack_unload(const char *name);
void sentry_packs_unload_all();

std::size_t sentry_pack_count();
bool sentry_pack_at(std::size_t i, char *name, std::size_t name_n,
                    uint32_t &version, std::size_t &entries);
uint32_t sentry_pack_dropped_entries();

// Lookup: class of a fingerprint id / SSID across all loaded packs
// (SPACK_NONE when no pack names it). On a hit, label_out receives
// the pack's plain-language label when a buffer is given.
uint8_t sentry_packs_match(const char *id, char *label_out, std::size_t label_n);
