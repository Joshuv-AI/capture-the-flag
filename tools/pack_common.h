#pragma once
// Shared host-side helpers for tools/pack_sign and tools/pack_verify
// (SPEC-LOCKED DC-2, G2 pack-signing). Host-only code: it links the
// repo's existing Ed25519/SHA-256 core (src/features/tools/ctf_crypto)
// and the device's own pack parser/verifier
// (src/features/tools/tools_files: CTFPACK1) — no new crypto, no
// second pack format.
//
// Pack body layout emitted by pack_sign (the outer CTFPACK1 container
// is byte-for-byte the device format; the manifest rides at the front
// of the body, inside the signed region):
//
//   CTFMAN1\n
//   name: <pack name, same as outer header>\n
//   version: <u32, same as outer header>\n
//   signer: <signer id>\n
//   notes: <single release-notes line>\n
//   payload-bytes: <n>\n
//   payload-sha256: <64 lowercase hex>\n
//   \n
//   <payload bytes verbatim>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "features/tools/ctf_crypto.h"
#include "features/tools/tools_files.h"

namespace packtool {

inline bool read_file(const std::string &path, std::vector<uint8_t> &out) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}
inline bool write_file(const std::string &path, const std::vector<uint8_t> &data) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<const char *>(data.data()), std::streamsize(data.size()));
    return bool(f);
}
inline std::string hex_of(const uint8_t *d, std::size_t n) {
    std::vector<char> buf(2 * n + 1);
    ctf::hex_encode(d, n, buf.data());
    return std::string(buf.data(), 2 * n);
}
inline bool hex_parse(const std::string &s, uint8_t *out, std::size_t n) {
    if (s.size() != 2 * n) return false;
    auto val = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i < n; ++i) {
        int hi = val(s[2 * i]), lo = val(s[2 * i + 1]);
        if (hi < 0 || lo < 0) return false;
        out[i] = uint8_t((hi << 4) | lo);
    }
    return true;
}
inline std::string trim(const std::string &s) {
    std::size_t a = 0, b = s.size();
    while (a < b && std::isspace(uint8_t(s[a]))) ++a;
    while (b > a && std::isspace(uint8_t(s[b - 1]))) --b;
    return s.substr(a, b - a);
}

// A key file is either 32 raw bytes or 64 hex chars (whitespace ok).
inline bool load_key_file(const std::string &path, uint8_t key[32]) {
    std::vector<uint8_t> raw;
    if (!read_file(path, raw)) return false;
    if (raw.size() == 32) { std::memcpy(key, raw.data(), 32); return true; }
    std::string text(raw.begin(), raw.end());
    text = trim(text);
    // Allow an optional "0x" prefix.
    if (text.rfind("0x", 0) == 0) text = text.substr(2);
    return hex_parse(text, key, 32);
}
inline bool all_zero(const uint8_t *d, std::size_t n) {
    uint8_t acc = 0;
    for (std::size_t i = 0; i < n; ++i) acc |= d[i];
    return acc == 0;
}
inline bool valid_pack_name(const std::string &name) {
    if (name.empty() || name.size() > 32) return false;
    for (char c : name) {
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.';
        if (!ok) return false;
    }
    return true;
}

// True when `path` resolves inside a repo tree. The repo tree is any
// ancestor of the current working directory (or of the key path
// itself) that carries the repo marker src/features/tools/
// tools_files.h — plus the cwd subtree, which is where a maintainer
// runs the tool from inside the repo. Symlinks are resolved first.
inline bool path_inside_repo(const std::string &path) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path key = fs::canonical(path, ec);
    if (ec) key = fs::weakly_canonical(fs::absolute(path, ec));
    auto is_repo_root = [](const fs::path &p) {
        std::error_code e;
        return fs::exists(p / "src/features/tools/tools_files.h", e);
    };
    auto under = [&](const fs::path &root) {
        std::string k = key.string(), r = root.string();
        return k == r || (k.size() > r.size() && k.compare(0, r.size(), r) == 0 &&
                          k[r.size()] == '/');
    };
    fs::path cwd = fs::current_path(ec);
    // cwd subtree counts when cwd is inside/at a repo root.
    for (fs::path p = cwd; ; p = p.parent_path()) {
        if (is_repo_root(p) && under(p)) return true;
        if (p == p.parent_path()) break;
    }
    if (under(cwd)) {
        // Running from inside the repo working tree even if the marker
        // walk above started below the root.
        for (fs::path p = cwd; ; p = p.parent_path()) {
            if (is_repo_root(p)) return true;
            if (p == p.parent_path()) break;
        }
    }
    // Key path ancestors that are themselves a repo root.
    for (fs::path p = key.parent_path(); ; p = p.parent_path()) {
        if (is_repo_root(p) && under(p)) return true;
        if (p == p.parent_path()) break;
    }
    return false;
}

struct Manifest {
    bool present = false;
    std::string name;
    uint32_t version = 0;
    std::string signer;
    std::string notes;
    uint64_t payload_bytes = 0;
    std::string payload_sha256;
    std::size_t payload_offset = 0;  // offset within the pack body
};

// Parse the CTFMAN1 manifest at the front of a pack body. Bodies
// without the magic parse as present=false (legacy packs signed
// before this tool existed still verify on signature alone, exactly
// as the device treats them).
inline bool parse_manifest(const uint8_t *body, std::size_t body_len, Manifest &m,
                           std::string &err) {
    m = Manifest();
    static const char kMagic[] = "CTFMAN1\n";
    if (body_len < sizeof(kMagic) - 1 ||
        std::memcmp(body, kMagic, sizeof(kMagic) - 1) != 0) {
        m.present = false;
        return true;
    }
    m.present = true;
    std::size_t pos = sizeof(kMagic) - 1;
    bool have_name = false, have_ver = false, have_signer = false,
         have_bytes = false, have_hash = false;
    while (true) {
        std::size_t nl = pos;
        while (nl < body_len && body[nl] != '\n') ++nl;
        if (nl >= body_len) { err = "manifest: unterminated line"; return false; }
        std::string line(reinterpret_cast<const char *>(body + pos), nl - pos);
        pos = nl + 1;
        if (line.empty()) break;  // blank line ends the header
        auto field = [&](const char *key, std::string &v) {
            std::size_t klen = std::strlen(key);
            if (line.compare(0, klen, key) == 0) { v = line.substr(klen); return true; }
            return false;
        };
        std::string v;
        if (field("name: ", v)) { m.name = v; have_name = true; }
        else if (field("version: ", v)) {
            try { m.version = uint32_t(std::stoul(v)); } catch (...) { err = "manifest: bad version"; return false; }
            have_ver = true;
        }
        else if (field("signer: ", v)) { m.signer = v; have_signer = true; }
        else if (field("notes: ", v)) { m.notes = v; }
        else if (field("payload-bytes: ", v)) {
            try { m.payload_bytes = std::stoull(v); } catch (...) { err = "manifest: bad payload-bytes"; return false; }
            have_bytes = true;
        }
        else if (field("payload-sha256: ", v)) { m.payload_sha256 = v; have_hash = true; }
        else { err = "manifest: unknown field '" + line + "'"; return false; }
        if (pos > 4096) { err = "manifest: header too large"; return false; }
    }
    if (!have_name || !have_ver || !have_signer || !have_bytes || !have_hash) {
        err = "manifest: missing required field";
        return false;
    }
    if (m.payload_bytes != body_len - pos) { err = "manifest: payload-bytes mismatch"; return false; }
    uint8_t digest[32];
    ctf::sha256(body + pos, std::size_t(m.payload_bytes), digest);
    if (hex_of(digest, 32) != m.payload_sha256) { err = "manifest: payload sha256 mismatch"; return false; }
    m.payload_offset = pos;
    return true;
}

// ---- monotonic-version state file (pack_verify / pack_sign) ----
// Format: one line per pack, "<name> <version>\n". Only ever updated
// after a successful verification (verify) — a rejected pack never
// advances the recorded version.
inline bool state_load(const std::string &path, std::vector<std::pair<std::string, uint32_t>> &out) {
    out.clear();
    std::ifstream f(path);
    if (!f) return true;  // no state yet = nothing verified before
    std::string name;
    uint32_t ver;
    while (f >> name >> ver) out.push_back({name, ver});
    return true;
}
inline bool state_lookup(const std::vector<std::pair<std::string, uint32_t>> &st,
                         const std::string &name, uint32_t &ver) {
    for (auto &e : st) if (e.first == name) { ver = e.second; return true; }
    return false;
}
inline bool state_store(const std::string &path,
                        std::vector<std::pair<std::string, uint32_t>> st,
                        const std::string &name, uint32_t ver) {
    bool found = false;
    for (auto &e : st) if (e.first == name) { e.second = ver; found = true; }
    if (!found) st.push_back({name, ver});
    std::string tmp = path + ".tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        if (!f) return false;
        for (auto &e : st) f << e.first << ' ' << e.second << '\n';
        if (!f) return false;
    }
    std::error_code ec;
    std::filesystem::rename(tmp, path, ec);
    return !ec;
}

} // namespace packtool
