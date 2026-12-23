#include "tools_files.h"

#include <cstdio>
#include <cstring>

#include "ctf_crypto.h"

namespace ctf {
namespace {

void put_u32(std::string &s, uint32_t v) {
    for (int i = 0; i < 4; ++i) s += char((v >> (8 * i)) & 0xFF);
}
void put_u16(std::string &s, uint16_t v) {
    s += char(v & 0xFF);
    s += char((v >> 8) & 0xFF);
}
bool get_u32(const std::string &s, std::size_t &pos, uint32_t &v) {
    if (pos + 4 > s.size()) return false;
    v = 0;
    for (int i = 0; i < 4; ++i) v |= uint32_t(uint8_t(s[pos + i])) << (8 * i);
    pos += 4;
    return true;
}
bool get_u16(const std::string &s, std::size_t &pos, uint16_t &v) {
    if (pos + 2 > s.size()) return false;
    v = uint16_t(uint8_t(s[pos])) | (uint16_t(uint8_t(s[pos + 1])) << 8);
    pos += 2;
    return true;
}
constexpr const char *kBackupMagic = "CTFBK1";
constexpr uint32_t kBackupVersion = 1;

} // namespace

std::string config_backup_serialize(const std::vector<ConfigEntry> &entries) {
    std::string blob = kBackupMagic;
    put_u32(blob, kBackupVersion);
    put_u32(blob, uint32_t(entries.size()));
    for (const auto &e : entries) {
        put_u16(blob, uint16_t(e.key.size()));
        blob += e.key;
        put_u32(blob, uint32_t(e.value.size()));
        blob += e.value;
    }
    uint8_t digest[32];
    sha256(reinterpret_cast<const uint8_t *>(blob.data()), blob.size(), digest);
    blob.append(reinterpret_cast<const char *>(digest), 32);
    return blob;
}

bool config_backup_parse(const std::string &blob,
                         std::vector<ConfigEntry> &entries_out) {
    entries_out.clear();
    if (blob.size() < 6 + 4 + 4 + 32) return false;
    if (blob.compare(0, 6, kBackupMagic) != 0) return false;
    const std::size_t body_len = blob.size() - 32;
    uint8_t want[32];
    sha256(reinterpret_cast<const uint8_t *>(blob.data()), body_len, want);
    if (std::memcmp(want, blob.data() + body_len, 32) != 0) return false;
    std::size_t pos = 6;
    uint32_t version, count;
    if (!get_u32(blob, pos, version) || version != kBackupVersion) return false;
    if (!get_u32(blob, pos, count) || count > 4096) return false;
    std::vector<ConfigEntry> parsed;
    for (uint32_t i = 0; i < count; ++i) {
        uint16_t klen;
        uint32_t vlen;
        if (!get_u16(blob, pos, klen)) return false;
        if (pos + klen > body_len) return false;
        ConfigEntry e;
        e.key = blob.substr(pos, klen);
        pos += klen;
        if (!get_u32(blob, pos, vlen)) return false;
        if (pos + vlen > body_len) return false;
        e.value = blob.substr(pos, vlen);
        pos += vlen;
        parsed.push_back(e);
    }
    if (pos != body_len) return false;
    entries_out = parsed;
    return true;
}

StorageProblem config_backup_save(Storage &st, const std::string &path,
                                  const std::vector<ConfigEntry> &entries) {
    return verified_write(st, path, config_backup_serialize(entries));
}

bool config_backup_load(Storage &st, const std::string &path,
                        std::vector<ConfigEntry> &entries_out) {
    std::vector<uint8_t> bytes;
    if (!st.read_file(path, bytes)) return false;
    return config_backup_parse(
        std::string(reinterpret_cast<const char *>(bytes.data()), bytes.size()),
        entries_out);
}

bool file_list(Storage &st, const std::string &path, FileListing &out) {
    out = FileListing();
    if (!st.list_dir(path, out.entries)) return false;
    for (const auto &e : out.entries) {
        if (e.is_dir) out.dir_count++;
        else { out.file_count++; out.total_file_bytes += e.size; }
    }
    return true;
}

std::string file_size_human(uint64_t bytes) {
    char buf[24];
    if (bytes < 1024) std::snprintf(buf, sizeof(buf), "%llu B", (unsigned long long)bytes);
    else if (bytes < 1024 * 1024)
        std::snprintf(buf, sizeof(buf), "%.1f KiB", bytes / 1024.0);
    else if (bytes < 1024ull * 1024 * 1024)
        std::snprintf(buf, sizeof(buf), "%.1f MiB", bytes / (1024.0 * 1024));
    else std::snprintf(buf, sizeof(buf), "%.2f GiB", bytes / (1024.0 * 1024 * 1024));
    return buf;
}

// ---- definition packs ----
namespace {
constexpr const char *kPackMagic = "CTFPACK1";
bool pack_parse_header(const std::vector<uint8_t> &pack, PackInfo &info,
                       std::size_t &body_offset, std::size_t &sig_offset) {
    if (pack.size() < 8 + 1 + 4 + 4 + 64) return false;
    if (std::memcmp(pack.data(), kPackMagic, 8) != 0) return false;
    std::size_t pos = 8;
    std::string name;
    while (pos < pack.size() && pack[pos] != 0) {
        name += char(pack[pos]);
        if (++pos - 8 > 32) return false;
    }
    if (pos >= pack.size()) return false;
    ++pos;  // NUL
    if (pos + 8 > pack.size()) return false;
    uint32_t version = 0, body_len = 0;
    for (int i = 0; i < 4; ++i) version |= uint32_t(pack[pos + i]) << (8 * i);
    for (int i = 0; i < 4; ++i) body_len |= uint32_t(pack[pos + 4 + i]) << (8 * i);
    pos += 8;
    if (pos + body_len + 64 != pack.size()) return false;
    info.name = name;
    info.version = version;
    info.body_size = body_len;
    body_offset = pos;
    sig_offset = pos + body_len;
    return true;
}
} // namespace

bool pack_inspect(const std::vector<uint8_t> &pack, PackInfo &info,
                  std::size_t &body_offset) {
    std::size_t sig_off;
    return pack_parse_header(pack, info, body_offset, sig_off);
}

bool pack_verify(const std::vector<uint8_t> &pack, const uint8_t signer_pub[32]) {
    PackInfo info;
    std::size_t body_off, sig_off;
    if (!pack_parse_header(pack, info, body_off, sig_off)) return false;
    return ed25519_verify(signer_pub, pack.data(), sig_off, pack.data() + sig_off);
}

} // namespace ctf
