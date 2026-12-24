#include "sentry_packs.h"

#include <cstdio>
#include <cstring>
#include <new>

namespace {
constexpr std::size_t kMaxPacks = 4;
constexpr std::size_t kMaxEntries = 64;

struct PackEntry {
    char key[33];
    uint8_t cls;
    char label[32];
};
struct LoadedPack {
    bool used;
    char name[33];
    uint32_t version;
    PackEntry entries[kMaxEntries];
    std::size_t entry_count;
};
// DRAM budget (integration link fix, Dec 24 2026): the pack table is
// 4 x 64 entries x ~68 B = 17,072 B of static BSS, yet it holds only
// runtime-loaded definition packs -- zero packs exist at boot. It is
// allocated lazily on first pack load and kept for the device's life
// (pack lifetime is the session's, not a scope's). Allocation failure
// surfaces as SPACK_REJECT_FULL at load (no slot can be provided) and
// as "no packs" from every query path -- never a silent fake hit.
LoadedPack *g_packs = nullptr;
bool packs_ready() {
    if (g_packs == nullptr) {
        g_packs = new (std::nothrow) LoadedPack[kMaxPacks]();
    }
    return g_packs != nullptr;
}
SentryPackVerifyFn g_verify = nullptr;
uint8_t g_signer_pub[32];
bool g_signer_set = false;
uint32_t g_dropped_entries = 0;

uint32_t rd_u32le(const uint8_t *p) {
    return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) | (static_cast<uint32_t>(p[3]) << 24);
}

uint8_t class_of(const char *s, std::size_t n) {
    if (n == 7 && std::strncmp(s, "tracker", 7) == 0) return SPACK_TRACKER;
    if (n == 9 && std::strncmp(s, "evil-twin", 9) == 0) return SPACK_EVIL_TWIN;
    if (n == 7 && std::strncmp(s, "verdict", 7) == 0) return SPACK_VERDICT;
    return SPACK_NONE;
}
}  // namespace

void sentry_packs_bind_verifier(SentryPackVerifyFn fn, const uint8_t signer_pub[32]) {
    g_verify = fn;
    if (signer_pub != nullptr) {
        std::memcpy(g_signer_pub, signer_pub, 32);
        g_signer_set = true;
    } else {
        g_signer_set = false;
    }
}

SentryPackResult sentry_pack_load(const uint8_t *pack, std::size_t len) {
    // Layout (tools_files.h): magic "CTFPACK1" (8) | name (NUL-term,
    // <=32) | version u32 | body length u32 | body | Ed25519 sig (64).
    if (pack == nullptr || len < 8 + 2 + 4 + 4 + 64) return SPACK_REJECT_MALFORMED;
    if (std::memcmp(pack, "CTFPACK1", 8) != 0) return SPACK_REJECT_MALFORMED;
    std::size_t name_len = 0;
    while (name_len <= 32 && 8 + name_len < len && pack[8 + name_len] != 0) ++name_len;
    if (name_len > 32 || 8 + name_len >= len) return SPACK_REJECT_MALFORMED;
    const std::size_t hdr = 8 + name_len + 1;
    if (len < hdr + 4 + 4 + 64) return SPACK_REJECT_MALFORMED;
    const uint32_t version = rd_u32le(pack + hdr);
    const uint32_t body_len = rd_u32le(pack + hdr + 4);
    if (hdr + 8 + body_len + 64 != len) return SPACK_REJECT_MALFORMED;

    if (g_verify == nullptr || !g_signer_set || !g_verify(pack, len, g_signer_pub)) {
        return SPACK_REJECT_UNVERIFIED;
    }

    char name[33];
    std::memcpy(name, pack + 8, name_len);
    name[name_len] = 0;
    if (!packs_ready()) return SPACK_REJECT_FULL;  // allocation failure: no slot exists
    LoadedPack *slot = nullptr;
    for (std::size_t pi = 0; pi < kMaxPacks; ++pi) { LoadedPack &p = g_packs[pi];
        if (p.used && std::strcmp(p.name, name) == 0) return SPACK_REJECT_DUPLICATE;
        if (!p.used && slot == nullptr) slot = &p;
    }
    if (slot == nullptr) return SPACK_REJECT_FULL;
    *slot = LoadedPack{};
    slot->used = true;
    std::snprintf(slot->name, sizeof(slot->name), "%s", name);
    slot->version = version;

    // Parse body lines: key|class|label
    const char *body = reinterpret_cast<const char *>(pack + hdr + 8);
    std::size_t pos = 0;
    while (pos < body_len) {
        std::size_t eol = pos;
        while (eol < body_len && body[eol] != '\n') ++eol;
        const std::size_t line_len = eol - pos;
        if (line_len > 0 && body[pos] != '#') {
            const char *line = body + pos;
            const char *p1 = static_cast<const char *>(std::memchr(line, '|', line_len));
            const char *p2 = p1 ? static_cast<const char *>(
                                      std::memchr(p1 + 1, '|', line_len - (p1 + 1 - line)))
                                : nullptr;
            if (p1 != nullptr && p2 != nullptr) {
                const uint8_t cls = class_of(p1 + 1, static_cast<std::size_t>(p2 - (p1 + 1)));
                if (cls != SPACK_NONE) {
                    if (slot->entry_count < kMaxEntries) {
                        PackEntry &e = slot->entries[slot->entry_count++];
                        const std::size_t klen =
                            static_cast<std::size_t>(p1 - line) < 32
                                ? static_cast<std::size_t>(p1 - line)
                                : 32;
                        std::memcpy(e.key, line, klen);
                        e.key[klen] = 0;
                        e.cls = cls;
                        const std::size_t llen =
                            (line_len - static_cast<std::size_t>(p2 + 1 - line)) < 31
                                ? (line_len - static_cast<std::size_t>(p2 + 1 - line))
                                : 31;
                        std::memcpy(e.label, p2 + 1, llen);
                        e.label[llen] = 0;
                    } else {
                        ++g_dropped_entries;
                    }
                }
            }
        }
        pos = eol + 1;
    }
    return SPACK_OK;
}

bool sentry_pack_unload(const char *name) {
    if (g_packs == nullptr) return false;
    for (std::size_t pi = 0; pi < kMaxPacks; ++pi) { LoadedPack &p = g_packs[pi];
        if (p.used && std::strcmp(p.name, name) == 0) {
            p = LoadedPack{};
            return true;
        }
    }
    return false;
}

void sentry_packs_unload_all() {
    if (g_packs == nullptr) return;
    for (std::size_t pi = 0; pi < kMaxPacks; ++pi) g_packs[pi] = LoadedPack{};
}

std::size_t sentry_pack_count() {
    std::size_t n = 0;
    if (g_packs == nullptr) return 0;
    for (std::size_t pi = 0; pi < kMaxPacks; ++pi) { const LoadedPack &p = g_packs[pi];
        if (p.used) ++n;
    }
    return n;
}

bool sentry_pack_at(std::size_t i, char *name, std::size_t name_n,
                    uint32_t &version, std::size_t &entries) {
    if (g_packs == nullptr) return false;
    for (std::size_t pi = 0; pi < kMaxPacks; ++pi) { const LoadedPack &p = g_packs[pi];
        if (!p.used) continue;
        if (i-- == 0) {
            std::snprintf(name, name_n, "%s", p.name);
            version = p.version;
            entries = p.entry_count;
            return true;
        }
    }
    return false;
}

uint32_t sentry_pack_dropped_entries() { return g_dropped_entries; }

uint8_t sentry_packs_match(const char *id, char *label_out, std::size_t label_n) {
    if (id == nullptr || g_packs == nullptr) return SPACK_NONE;
    for (std::size_t pi = 0; pi < kMaxPacks; ++pi) { const LoadedPack &p = g_packs[pi];
        if (!p.used) continue;
        for (std::size_t i = 0; i < p.entry_count; ++i) {
            if (std::strcmp(p.entries[i].key, id) == 0) {
                if (label_out != nullptr && label_n > 0) {
                    std::snprintf(label_out, label_n, "%s", p.entries[i].label);
                }
                return p.entries[i].cls;
            }
        }
    }
    return SPACK_NONE;
}
