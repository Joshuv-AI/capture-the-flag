#include "apps_parity.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "features/tools/ctf_crypto.h" // sha256 (M635 key-handle wrap)

namespace ctf {

// ---------------------------------------------------------------- SHA-1
namespace {
struct Sha1Ctx {
    uint32_t h[5] = {0x67452301u, 0xEFCDAB89u, 0x98BADCFEu, 0x10325476u, 0xC3D2E1F0u};
    uint64_t len = 0;
    uint8_t buf[64];
    size_t bufn = 0;
    static uint32_t rol(uint32_t v, int n) { return (v << n) | (v >> (32 - n)); }
    void block(const uint8_t *p) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i)
            w[i] = ((uint32_t)p[4 * i] << 24) | ((uint32_t)p[4 * i + 1] << 16) |
                   ((uint32_t)p[4 * i + 2] << 8) | p[4 * i + 3];
        for (int i = 16; i < 80; ++i) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (int i = 0; i < 80; ++i) {
            uint32_t f, k;
            if (i < 20) { f = (b & c) | ((~b) & d); k = 0x5A827999u; }
            else if (i < 40) { f = b ^ c ^ d; k = 0x6ED9EBA1u; }
            else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8F1BBCDCu; }
            else { f = b ^ c ^ d; k = 0xCA62C1D6u; }
            uint32_t t = rol(a, 5) + f + e + k + w[i];
            e = d; d = c; c = rol(b, 30); b = a; a = t;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e;
    }
    void update(const uint8_t *p, size_t n) {
        len += n;
        while (n) {
            size_t take = 64 - bufn;
            if (take > n) take = n;
            std::memcpy(buf + bufn, p, take);
            bufn += take;
            p += take;
            n -= take;
            if (bufn == 64) { block(buf); bufn = 0; }
        }
    }
    void final(uint8_t out[20]) {
        uint64_t bits = len * 8;
        uint8_t pad = 0x80;
        update(&pad, 1);
        uint8_t z = 0;
        while (bufn != 56) update(&z, 1);
        uint8_t lb[8];
        for (int i = 0; i < 8; ++i) lb[i] = (uint8_t)(bits >> (56 - 8 * i));
        // feed length directly (avoid recursive len counting)
        std::memcpy(buf + bufn, lb, 8);
        block(buf);
        for (int i = 0; i < 5; ++i) {
            out[4 * i] = (uint8_t)(h[i] >> 24);
            out[4 * i + 1] = (uint8_t)(h[i] >> 16);
            out[4 * i + 2] = (uint8_t)(h[i] >> 8);
            out[4 * i + 3] = (uint8_t)(h[i]);
        }
    }
};
} // namespace
void sha1(const uint8_t *data, size_t n, uint8_t out[20]) {
    Sha1Ctx c;
    c.update(data, n);
    c.final(out);
}
void hmac_sha1(const uint8_t *key, size_t key_n, const uint8_t *data,
               size_t data_n, uint8_t out[20]) {
    uint8_t k[64] = {};
    if (key_n > 64) sha1(key, key_n, k);
    else std::memcpy(k, key, key_n);
    std::vector<uint8_t> inner, outer;
    for (int i = 0; i < 64; ++i) inner.push_back((uint8_t)(k[i] ^ 0x36));
    inner.insert(inner.end(), data, data + data_n);
    uint8_t ih[20];
    sha1(inner.data(), inner.size(), ih);
    for (int i = 0; i < 64; ++i) outer.push_back((uint8_t)(k[i] ^ 0x5C));
    outer.insert(outer.end(), ih, ih + 20);
    sha1(outer.data(), outer.size(), out);
}
bool base32_decode(const std::string &s, std::vector<uint8_t> &out) {
    out.clear();
    uint32_t acc = 0;
    int nbits = 0;
    for (char c : s) {
        if (c == ' ' || c == '-') continue;
        if (c == '=') break;
        int v;
        if (c >= 'A' && c <= 'Z') v = c - 'A';
        else if (c >= 'a' && c <= 'z') v = c - 'a';
        else if (c >= '2' && c <= '7') v = c - '2' + 26;
        else return false;
        acc = (acc << 5) | (uint32_t)v;
        nbits += 5;
        if (nbits >= 8) {
            nbits -= 8;
            out.push_back((uint8_t)(acc >> nbits));
        }
    }
    return !out.empty();
}

// ---------------------------------------------------------------- M637
uint32_t hotp(const uint8_t *secret, size_t n, uint64_t counter, int digits) {
    if (digits < 1) digits = 1; // guard: mod would be 1 / digit loop meaningless
    if (digits > 10) digits = 10; // guard: 10^digits overflows uint32_t past 10
    uint8_t msg[8];
    for (int i = 0; i < 8; ++i) msg[i] = (uint8_t)(counter >> (56 - 8 * i));
    uint8_t mac[20];
    hmac_sha1(secret, n, msg, 8, mac);
    int off = mac[19] & 0x0F;
    uint32_t code = ((uint32_t)(mac[off] & 0x7F) << 24) | ((uint32_t)mac[off + 1] << 16) |
                    ((uint32_t)mac[off + 2] << 8) | mac[off + 3];
    uint32_t mod = 1;
    for (int i = 0; i < digits; ++i) mod *= 10;
    return code % mod;
}
uint32_t totp_at(const uint8_t *secret, size_t n, uint64_t unix_time,
                 int period_s, int digits) {
    if (period_s <= 0) period_s = 30; // guard: division by zero on a bad entry
    return hotp(secret, n, unix_time / (uint64_t)period_s, digits);
}
bool totp_parse_uri(const std::string &uri, TotpEntry &out, std::string &err) {
    const std::string pre = "otpauth://totp/";
    if (uri.rfind(pre, 0) != 0) { err = "not an otpauth totp uri"; return false; }
    out = TotpEntry{}; // never inherit digits/period from a previous parse
    std::string rest = uri.substr(pre.size());
    size_t q = rest.find('?');
    std::string label = q == std::string::npos ? rest : rest.substr(0, q);
    out.name = label;
    std::string query = q == std::string::npos ? "" : rest.substr(q + 1);
    std::string secret_b32;
    size_t p = 0;
    while (p < query.size()) {
        size_t amp = query.find('&', p);
        std::string kv = query.substr(p, amp == std::string::npos ? amp : amp - p);
        size_t eq = kv.find('=');
        if (eq != std::string::npos) {
            std::string k = kv.substr(0, eq), v = kv.substr(eq + 1);
            if (k == "secret") secret_b32 = v;
            else if (k == "digits") out.digits = std::atoi(v.c_str());
            else if (k == "period") out.period_s = std::atoi(v.c_str());
        }
        if (amp == std::string::npos) break;
        p = amp + 1;
    }
    if (secret_b32.empty() || !base32_decode(secret_b32, out.secret)) {
        err = "missing/invalid secret";
        return false;
    }
    if (out.digits < 1 || out.digits > 10) { err = "digits out of range"; return false; }
    if (out.period_s <= 0) { err = "period must be positive"; return false; }
    return true;
}

// ---------------------------------------------------------------- M635
namespace {
U2fSigner g_u2f_signer = nullptr;
void device_wrap_key(uint8_t out[32]) {
    // Device key handle wrap key: derived from a fixed device seed
    // label here; the production seed lives in the platform key store.
    const char *seed = "ctf-u2f-device-wrap-v1";
    sha256((const uint8_t *)seed, std::strlen(seed), out);
}
void hmac_sha256(const uint8_t *key, size_t kn, const uint8_t *d, size_t dn,
                 uint8_t out[32]) {
    uint8_t k[64] = {};
    if (kn > 64) sha256(key, kn, k);
    else std::memcpy(k, key, kn);
    std::vector<uint8_t> inner, outer;
    for (int i = 0; i < 64; ++i) inner.push_back((uint8_t)(k[i] ^ 0x36));
    inner.insert(inner.end(), d, d + dn);
    uint8_t ih[32];
    sha256(inner.data(), inner.size(), ih);
    for (int i = 0; i < 64; ++i) outer.push_back((uint8_t)(k[i] ^ 0x5C));
    outer.insert(outer.end(), ih, ih + 32);
    sha256(outer.data(), outer.size(), out);
}
} // namespace
void u2f_set_signer(U2fSigner s) { g_u2f_signer = s; }
bool u2f_parse(const std::vector<uint8_t> &apdu, U2fRequest &out) {
    // Raw U2F HID message payload: INS, P1, P2, len24, data...
    if (apdu.size() < 7) return false;
    out.ins = apdu[1];
    out.p1 = apdu[2];
    uint32_t len = ((uint32_t)apdu[4] << 16) | ((uint32_t)apdu[5] << 8) | apdu[6];
    if (apdu.size() < 7 + len) return false;
    out.data.assign(apdu.begin() + 7, apdu.begin() + 7 + len);
    return out.ins == 0x01 || out.ins == 0x02 || out.ins == 0x03;
}
U2fStatus u2f_register_handle(const uint8_t appid[32], U2fKeyHandle &out) {
    uint8_t wk[32];
    device_wrap_key(wk);
    uint8_t tag[32];
    hmac_sha256(wk, 32, appid, 32, tag);
    out.bytes.assign(appid, appid + 32);
    out.bytes.insert(out.bytes.end(), tag, tag + 16); // 48-byte handle
    out.counter = 0;
    if (!g_u2f_signer) return U2fStatus::kSignerUnavailable;
    return U2fStatus::kOk;
}
U2fStatus u2f_verify_handle(const uint8_t appid[32], const U2fKeyHandle &kh) {
    if (kh.bytes.size() != 48) return U2fStatus::kBadKeyHandle;
    if (std::memcmp(kh.bytes.data(), appid, 32) != 0) return U2fStatus::kBadKeyHandle;
    uint8_t wk[32];
    device_wrap_key(wk);
    uint8_t tag[32];
    hmac_sha256(wk, 32, appid, 32, tag);
    if (std::memcmp(kh.bytes.data() + 32, tag, 16) != 0) return U2fStatus::kBadKeyHandle;
    return U2fStatus::kOk;
}

// ---------------------------------------------------------------- M636
namespace {
void cbor_head(std::vector<uint8_t> &out, int major, uint64_t v) {
    uint8_t mt = (uint8_t)(major << 5);
    if (v < 24) out.push_back((uint8_t)(mt | v));
    else if (v < 256) { out.push_back((uint8_t)(mt | 24)); out.push_back((uint8_t)v); }
    else if (v < 65536) {
        out.push_back((uint8_t)(mt | 25));
        out.push_back((uint8_t)(v >> 8)); out.push_back((uint8_t)v);
    } else if (v < 4294967296ULL) {
        out.push_back((uint8_t)(mt | 26));
        for (int i = 3; i >= 0; --i) out.push_back((uint8_t)(v >> (8 * i)));
    } else {
        out.push_back((uint8_t)(mt | 27));
        for (int i = 7; i >= 0; --i) out.push_back((uint8_t)(v >> (8 * i)));
    }
}
} // namespace
std::vector<uint8_t> cbor_encode(const CborValue &v) {
    std::vector<uint8_t> out;
    switch (v.type) {
        case CborValue::kUint: cbor_head(out, 0, v.u); break;
        case CborValue::kInt:
            if (v.i >= 0) cbor_head(out, 0, (uint64_t)v.i);
            else cbor_head(out, 1, (uint64_t)(-1 - v.i));
            break;
        case CborValue::kBytes:
            cbor_head(out, 2, v.bytes.size());
            out.insert(out.end(), v.bytes.begin(), v.bytes.end());
            break;
        case CborValue::kText:
            cbor_head(out, 3, v.text.size());
            out.insert(out.end(), v.text.begin(), v.text.end());
            break;
        case CborValue::kArray:
            cbor_head(out, 4, v.items.size());
            for (const auto &it : v.items) {
                auto e = cbor_encode(it);
                out.insert(out.end(), e.begin(), e.end());
            }
            break;
        case CborValue::kMap:
            cbor_head(out, 5, v.pairs.size());
            for (const auto &pr : v.pairs) {
                auto a = cbor_encode(pr.first);
                auto b = cbor_encode(pr.second);
                out.insert(out.end(), a.begin(), a.end());
                out.insert(out.end(), b.begin(), b.end());
            }
            break;
        case CborValue::kBool:
            out.push_back(v.b ? 0xF5 : 0xF4);
            break;
    }
    return out;
}
bool cbor_decode_depth(const uint8_t *d, size_t n, CborValue &out, size_t &used,
                       int depth);
bool cbor_decode(const uint8_t *d, size_t n, CborValue &out, size_t &used) {
    return cbor_decode_depth(d, n, out, used, 0);
}
bool cbor_decode_depth(const uint8_t *d, size_t n, CborValue &out, size_t &used,
                       int depth) {
    if (depth > 32) return false; // hostile nesting: bound the recursion
    if (n < 1) return false;
    size_t p = 0;
    uint8_t ib = d[p++];
    int major = ib >> 5;
    int ai = ib & 0x1F;
    uint64_t val = 0;
    if (ai < 24) val = ai;
    else if (ai == 24) { if (p >= n) return false; val = d[p++]; }
    else if (ai == 25) {
        if (p + 2 > n) return false;
        if (major == 7) { // half float not modeled
            used = p + 2;
            out = CborValue{};
            out.type = CborValue::kUint;
            return true;
        }
        val = ((uint64_t)d[p] << 8) | d[p + 1]; p += 2;
    } else if (ai == 26) {
        if (p + 4 > n) return false;
        val = 0; for (int i = 0; i < 4; ++i) val = (val << 8) | d[p++];
    } else if (ai == 27) {
        if (p + 8 > n) return false;
        val = 0; for (int i = 0; i < 8; ++i) val = (val << 8) | d[p++];
    } else return false;
    out = CborValue{};
    switch (major) {
        case 0: out.type = CborValue::kUint; out.u = val; break;
        case 1: out.type = CborValue::kInt; out.i = -1 - (int64_t)val; break;
        case 2:
            if (p + val > n) return false;
            out.type = CborValue::kBytes;
            out.bytes.assign(d + p, d + p + val);
            p += (size_t)val;
            break;
        case 3:
            if (p + val > n) return false;
            out.type = CborValue::kText;
            out.text.assign((const char *)d + p, (size_t)val);
            p += (size_t)val;
            break;
        case 4: {
            out.type = CborValue::kArray;
            for (uint64_t i = 0; i < val; ++i) {
                CborValue item; size_t u2 = 0;
                if (!cbor_decode_depth(d + p, n - p, item, u2, depth + 1)) return false;
                p += u2;
                out.items.push_back(item);
            }
            break;
        }
        case 5: {
            out.type = CborValue::kMap;
            for (uint64_t i = 0; i < val; ++i) {
                CborValue k, v; size_t u2 = 0;
                if (!cbor_decode_depth(d + p, n - p, k, u2, depth + 1)) return false;
                p += u2;
                if (!cbor_decode_depth(d + p, n - p, v, u2, depth + 1)) return false;
                p += u2;
                out.pairs.push_back({k, v});
            }
            break;
        }
        case 7:
            // Only false/true are modeled. ai 25/26/27 are floats and
            // ai 24 carries a simple value: accept only 20/21 there,
            // reject the rest rather than silently decoding as false.
            if (ai == 20 || (ai == 24 && val == 20)) { out.type = CborValue::kBool; out.b = false; }
            else if (ai == 21 || (ai == 24 && val == 21)) { out.type = CborValue::kBool; out.b = true; }
            else if (ai == 22 || (ai == 24 && val == 22)) { out.type = CborValue::kBool; out.b = false; } // null -> false-valued bool slot
            else return false;
            break;
        default: return false;
    }
    used = p;
    return true;
}
CborValue fido2_get_info(const Fido2Info &info) {
    CborValue m;
    m.type = CborValue::kMap;
    auto key = [](uint64_t u) { CborValue v; v.type = CborValue::kUint; v.u = u; return v; };
    CborValue vers;
    vers.type = CborValue::kArray;
    for (const auto &s : info.versions) {
        CborValue t; t.type = CborValue::kText; t.text = s;
        vers.items.push_back(t);
    }
    CborValue opts;
    opts.type = CborValue::kMap;
    auto tkey = [](const char *s) { CborValue v; v.type = CborValue::kText; v.text = s; return v; };
    auto bval = [](bool b) { CborValue v; v.type = CborValue::kBool; v.b = b; return v; };
    opts.pairs.push_back({tkey("rk"), bval(info.resident_key)});
    opts.pairs.push_back({tkey("clientPin"), bval(info.client_pin)});
    m.pairs.push_back({key(0x01), vers});
    m.pairs.push_back({key(0x04), opts});
    return m;
}
bool ResidentKeyStore::add(const ResidentKey &k, std::string &err) {
    if (k.rp_id.empty()) { err = "rp id required"; return false; }
    if (keys.size() >= 32) { err = "resident key store full"; return false; }
    keys.push_back(k);
    return true;
}
const ResidentKey *ResidentKeyStore::find(const std::string &rp_id) const {
    for (const auto &k : keys) if (k.rp_id == rp_id) return &k;
    return nullptr;
}
std::string ResidentKeyStore::save() const {
    std::string s;
    char buf[64];
    for (const auto &k : keys) {
        s += k.rp_id;
        s += " ";
        for (uint8_t b : k.user_id) { std::snprintf(buf, sizeof buf, "%02X", b); s += buf; }
        std::snprintf(buf, sizeof buf, " %u\n", k.sign_count);
        s += buf;
    }
    return s;
}
bool ResidentKeyStore::load(const std::string &text) {
    keys.clear();
    const char *p = text.c_str();
    while (*p) {
        const char *eol = std::strchr(p, '\n');
        std::string line(p, eol ? (size_t)(eol - p) : std::strlen(p));
        size_t sp1 = line.find(' ');
        size_t sp2 = line.rfind(' ');
        if (sp1 != std::string::npos && sp2 != sp1) {
            ResidentKey k;
            k.rp_id = line.substr(0, sp1);
            std::string hex = line.substr(sp1 + 1, sp2 - sp1 - 1);
            for (size_t i = 0; i + 1 < hex.size(); i += 2)
                k.user_id.push_back((uint8_t)std::strtoul(hex.substr(i, 2).c_str(), nullptr, 16));
            k.sign_count = (uint32_t)std::strtoul(line.c_str() + sp2 + 1, nullptr, 10);
            keys.push_back(k);
        }
        if (!eol) break;
        p = eol + 1;
    }
    return true; // an empty store is a valid store (save() of one is "")
}

// ---------------------------------------------------------------- M658
bool fat_parse_boot(const uint8_t *img, size_t n, FatImage &out) {
    if (!img || n < 512) return false;
    if (img[510] != 0x55 || img[511] != 0xAA) return false;
    out.bytes_per_sector = img[11] | (img[12] << 8);
    out.sectors_per_cluster = img[13];
    uint16_t reserved = img[14] | (img[15] << 8);
    (void)reserved;
    out.root_entries = img[17] | (img[18] << 8);
    out.total_sectors = img[19] | (img[20] << 8);
    if (out.total_sectors == 0)
        out.total_sectors = (uint32_t)img[32] | ((uint32_t)img[33] << 8) |
                            ((uint32_t)img[34] << 16) | ((uint32_t)img[35] << 24);
    // FAT spec: bytes/sector is a power of two in [512, 4096].
    bool bps_ok = out.bytes_per_sector >= 512 && out.bytes_per_sector <= 4096 &&
                  (out.bytes_per_sector & (out.bytes_per_sector - 1)) == 0;
    out.valid = bps_ok && out.sectors_per_cluster > 0 && out.root_entries > 0;
    return out.valid;
}
bool fat_list_root(const uint8_t *img, size_t n, const FatImage &fs,
                   std::vector<FatDirEntry> &out) {
    if (!fs.valid) return false;
    uint16_t reserved = img[14] | (img[15] << 8);
    uint8_t fats = img[16];
    uint16_t spf = img[22] | (img[23] << 8);
    size_t root_off = (size_t)(reserved + fats * spf) * fs.bytes_per_sector;
    out.clear();
    for (uint16_t i = 0; i < fs.root_entries; ++i) {
        size_t off = root_off + (size_t)i * 32;
        if (off + 32 > n) break;
        const uint8_t *e = img + off;
        if (e[0] == 0x00) break;
        if (e[0] == 0xE5) continue;
        if ((e[11] & 0x0F) == 0x0F) continue; // LFN entry
        FatDirEntry de;
        std::string name((const char *)e, 8);
        std::string ext((const char *)e + 8, 3);
        while (!name.empty() && name.back() == ' ') name.pop_back();
        while (!ext.empty() && ext.back() == ' ') ext.pop_back();
        de.name = ext.empty() ? name : name + "." + ext;
        de.dir = (e[11] & 0x10) != 0;
        de.size = (uint32_t)e[28] | ((uint32_t)e[29] << 8) |
                  ((uint32_t)e[30] << 16) | ((uint32_t)e[31] << 24);
        out.push_back(de);
    }
    return true;
}

// ---------------------------------------------------------------- M659
bool fap_manifest_parse(const std::string &text, FapManifest &out, std::string &err) {
    out = FapManifest{};
    const char *p = text.c_str();
    auto get = [&](const char *key) -> std::string {
        std::string k = std::string(key) + "=";
        // Anchor to a line start: a bare find() would match "name="
        // inside "fap_name=" and return the wrong field.
        size_t pos = std::string::npos;
        size_t from = 0;
        while (from < text.size()) {
            size_t cand = text.find(k, from);
            if (cand == std::string::npos) break;
            if (cand == 0 || text[cand - 1] == '\n') { pos = cand; break; }
            from = cand + 1;
        }
        if (pos == std::string::npos) return "";
        size_t start = pos + k.size();
        size_t end = text.find('\n', start);
        std::string v = text.substr(start, end == std::string::npos ? end : end - start);
        while (!v.empty() && (v.back() == '\r' || v.back() == ' ')) v.pop_back();
        return v;
    };
    (void)p;
    out.appid = get("appid");
    out.name = get("name");
    out.version = get("fap_version");
    out.category = get("fap_category");
    std::string api = get("fap_api");
    if (api.empty()) api = get("api_version");
    size_t dot = api.find('.');
    if (dot != std::string::npos) {
        out.api_major = std::atoi(api.c_str());
        out.api_minor = std::atoi(api.c_str() + dot + 1);
    }
    if (out.appid.empty()) { err = "manifest missing appid"; return false; }
    return true;
}
FapCompat fap_check(const FapManifest &m, int dev_major, int dev_minor) {
    if (m.appid.empty()) return FapCompat::kMalformed;
    if (m.api_major > dev_major) return FapCompat::kApiTooNew;
    if (m.api_major < dev_major) return FapCompat::kApiTooOld;
    if (m.api_minor > dev_minor) return FapCompat::kApiTooNew;
    return FapCompat::kCompatible;
}
bool FapCatalog::install(const std::string &appid, std::string &err) {
    for (const auto &m : available)
        if (m.appid == appid) {
            for (const auto &id : installed_ids)
                if (id == appid) { err = "already installed"; return false; }
            installed_ids.push_back(appid);
            return true;
        }
    err = "not in catalog";
    return false;
}
bool FapCatalog::remove(const std::string &appid) {
    for (size_t i = 0; i < installed_ids.size(); ++i)
        if (installed_ids[i] == appid) {
            installed_ids.erase(installed_ids.begin() + (long)i);
            return true;
        }
    return false;
}

// ---------------------------------------------------------------- M660
namespace {
bool glob_match(const std::string &pat, const std::string &s) {
    // simple * and ? glob, case-insensitive
    size_t p = 0, t = 0;
    size_t star_p = std::string::npos, star_t = 0;
    auto low = [](char c) { return (char)std::tolower((unsigned char)c); };
    while (t < s.size()) {
        if (p < pat.size() && (pat[p] == '?' || low(pat[p]) == low(s[t]))) { ++p; ++t; }
        else if (p < pat.size() && pat[p] == '*') { star_p = p++; star_t = t; }
        else if (star_p != std::string::npos) { p = star_p + 1; t = ++star_t; }
        else return false;
    }
    while (p < pat.size() && pat[p] == '*') ++p;
    return p == pat.size();
}
} // namespace
std::vector<std::string> sd_search(const std::vector<std::string> &paths,
                                   const std::string &query) {
    std::vector<std::string> hits;
    bool glob = query.find('*') != std::string::npos || query.find('?') != std::string::npos;
    std::string q = query;
    for (auto &c : q) c = (char)std::tolower((unsigned char)c);
    for (const auto &path : paths) {
        if (glob) {
            if (glob_match(query, path)) hits.push_back(path);
        } else {
            std::string lp = path;
            for (auto &c : lp) c = (char)std::tolower((unsigned char)c);
            if (lp.find(q) != std::string::npos) hits.push_back(path);
        }
    }
    return hits;
}

// ---------------------------------------------------------------- M661
bool sim800_parse_csq(const std::string &resp, Sim800State &st) {
    size_t p = resp.find("+CSQ:");
    if (p == std::string::npos) return false;
    st.rssi = std::atoi(resp.c_str() + p + 5);
    return true;
}
bool sim800_parse_creg(const std::string &resp, Sim800State &st) {
    size_t p = resp.find("+CREG:");
    if (p == std::string::npos) return false;
    const char *s = resp.c_str() + p + 6;
    // format: n,stat or stat
    const char *comma = std::strchr(s, ',');
    int stat = comma ? std::atoi(comma + 1) : std::atoi(s);
    st.registered = (stat == 1 || stat == 5);
    return true;
}
bool sim800_parse_cmgr(const std::string &resp, Sim800State &st) {
    size_t p = resp.find("+CMGR:");
    if (p == std::string::npos) return false;
    // +CMGR: "REC READ","+1...",,"date"\r\nBODY\r\n
    size_t q1 = resp.find('"', p);
    size_t q2 = q1 == std::string::npos ? q1 : resp.find('"', q1 + 1);
    size_t q3 = q2 == std::string::npos ? q2 : resp.find('"', q2 + 1);
    size_t q4 = q3 == std::string::npos ? q3 : resp.find('"', q3 + 1);
    if (q4 == std::string::npos) return false;
    st.last_sms_sender = resp.substr(q3 + 1, q4 - q3 - 1);
    size_t nl = resp.find('\n', q4);
    if (nl == std::string::npos) return false;
    size_t end = resp.find("\r\nOK", nl);
    std::string body = resp.substr(nl + 1, end == std::string::npos ? end : end - nl - 1);
    while (!body.empty() && (body.back() == '\r' || body.back() == '\n')) body.pop_back();
    st.last_sms_body = body;
    return true;
}
std::string sim800_cmd_sms_send(const std::string &number) {
    return "AT+CMGS=\"" + number + "\"\r";
}
std::string sim800_cmd_ussd(const std::string &code) {
    return "AT+CUSD=1,\"" + code + "\",15\r";
}
std::string sim800_cmd_call(const std::string &number) {
    return "ATD" + number + ";\r";
}

// ---------------------------------------------------------------- M663
bool expansion_identify(const std::vector<uint8_t> &id_block, ExpansionModule &out) {
    out = ExpansionModule{};
    if (id_block.size() < 4) return false;
    // Descriptor: magic 'EX', kind byte, capability bitmask.
    if (id_block[0] != 'E' || id_block[1] != 'X') return false;
    out.detected = true;
    out.kind = id_block[2] == 1 ? "video-game" : "generic";
    uint8_t caps = id_block[3];
    out.hdmi_out = caps & 0x01;
    out.imu = caps & 0x02;
    out.module_apps = caps & 0x04;
    return true;
}

// ---------------------------------------------------------------- M664
PwmPlan pwm_plan(uint32_t freq_hz, int duty_pct) {
    PwmPlan p;
    p.freq_hz = freq_hz;
    p.duty_pct = duty_pct;
    if (freq_hz == 0 || duty_pct < 0 || duty_pct > 100) return p;
    // LEDC: freq = 80 MHz / (divider * 2^resolution). Pick the
    // largest resolution whose divider stays in range.
    for (int res = 20; res >= 1; --res) {
        double div = 80000000.0 / ((double)freq_hz * (1u << res));
        if (div >= 1.0 && div <= 1023.0) {
            p.resolution_bits = res;
            p.feasible = true;
            return p;
        }
    }
    return p;
}
uint32_t clockout_divider(uint32_t target_hz) {
    if (target_hz == 0) return 0;
    return 80000000u / target_hz;
}

// ---------------------------------------------------------------- M665
namespace {
// Code 39 patterns tabled in full (standard symbology).
struct C39 { char ch; const char *pat; };
const C39 kC39[] = {
    {'0', "000110100"}, {'1', "100100001"}, {'2', "001100001"}, {'3', "101100000"},
    {'4', "000110001"}, {'5', "100110000"}, {'6', "001110000"}, {'7', "000100101"},
    {'8', "100100100"}, {'9', "001100100"}, {'A', "100001001"}, {'B', "001001001"},
    {'C', "101001000"}, {'D', "000011001"}, {'E', "100011000"}, {'F', "001011000"},
    {'G', "000001101"}, {'H', "100001100"}, {'I', "001001100"}, {'J', "000011100"},
    {'K', "100000011"}, {'L', "001000011"}, {'M', "101000010"}, {'N', "000010011"},
    {'O', "100010010"}, {'P', "001010010"}, {'Q', "000000111"}, {'R', "100000110"},
    {'S', "001000110"}, {'T', "000010110"}, {'U', "110000001"}, {'V', "011000001"},
    {'W', "111000000"}, {'X', "010010001"}, {'Y', "110010000"}, {'Z', "011010000"},
    {'-', "010000101"}, {'.', "110000100"}, {' ', "011000100"}, {'*', "010010100"},
    {'$', "010101000"}, {'/', "010100010"}, {'+', "010001010"}, {'%', "000101010"},
};
const char *c39_pat(char c) {
    for (const auto &e : kC39) if (e.ch == c) return e.pat;
    return nullptr;
}
// Expand a 9-element narrow/wide pattern to module runs (wide = 3).
std::string c39_expand(const char *pat) {
    std::string out;
    for (int i = 0; i < 9; ++i) {
        int w = pat[i] == '1' ? 3 : 1;
        char m = (i % 2 == 0) ? '1' : '0';
        out.append((size_t)w, m);
    }
    return out;
}
const char *kEanL[10] = {"0001101", "0011001", "0010011", "0111101", "0100011",
                         "0110001", "0101111", "0111011", "0110111", "0001011"};
const char *kEanG[10] = {"0100111", "0110011", "0011011", "0100001", "0011101",
                         "0111001", "0000101", "0010001", "0001001", "0010111"};
const char *kEanR[10] = {"1110010", "1100110", "1101100", "1000010", "1011100",
                         "1001110", "1010000", "1000100", "1001000", "1110100"};
const char *kEanParity[10] = {"LLLLLL", "LLGLGG", "LLGGLG", "LLGGGL", "LGLLGG",
                              "LGGLLG", "LGGGLL", "LGLGLG", "LGLGGL", "LGGLGL"};
std::string ean_encode(const std::string &digits13) {
    std::string out = "101";
    int first = digits13[0] - '0';
    const char *par = kEanParity[first];
    for (int i = 0; i < 6; ++i) {
        int d = digits13[1 + i] - '0';
        out += (par[i] == 'L') ? kEanL[d] : kEanG[d];
    }
    out += "01010";
    for (int i = 0; i < 6; ++i) out += kEanR[digits13[7 + i] - '0'];
    out += "101";
    return out;
}
} // namespace
std::string barcode_code39(const std::string &text, std::string &err) {
    std::string body = "*";
    for (char c : text) {
        char u = (char)std::toupper((unsigned char)c);
        if (!c39_pat(u)) { err = "character not in Code 39 set"; return ""; }
        body += u;
    }
    body += "*";
    std::string out;
    for (size_t i = 0; i < body.size(); ++i) {
        out += c39_expand(c39_pat(body[i]));
        if (i + 1 < body.size()) out += "0"; // inter-character gap
    }
    return out;
}
int ean13_check_digit(const std::string &digits12) {
    int sum = 0;
    for (int i = 0; i < 12; ++i) {
        int d = digits12[i] - '0';
        sum += (i % 2 == 0) ? d : 3 * d;
    }
    return (10 - (sum % 10)) % 10;
}
std::string barcode_ean13(const std::string &digits12, std::string &err) {
    if (digits12.size() != 12) { err = "EAN-13 needs 12 digits"; return ""; }
    for (char c : digits12) if (!std::isdigit((unsigned char)c)) { err = "digits only"; return ""; }
    std::string full = digits12 + (char)('0' + ean13_check_digit(digits12));
    return ean_encode(full);
}
std::string barcode_upca(const std::string &digits11, std::string &err) {
    if (digits11.size() != 11) { err = "UPC-A needs 11 digits"; return ""; }
    for (char c : digits11) if (!std::isdigit((unsigned char)c)) { err = "digits only"; return ""; }
    // UPC-A check: odd positions x3 + even, over the 11 digits.
    int sum = 0;
    for (int i = 0; i < 11; ++i) {
        int d = digits11[i] - '0';
        sum += (i % 2 == 0) ? 3 * d : d;
    }
    int chk = (10 - (sum % 10)) % 10;
    return ean_encode("0" + digits11 + (char)('0' + chk));
}

// ---------------------------------------------------------------- M666
bool convert_units(const std::string &kind, double value,
                   const std::string &from, const std::string &to, double &out) {
    if (kind == "length") {
        auto to_m = [](const std::string &u, double &f) {
            if (u == "m") f = 1; else if (u == "km") f = 1000;
            else if (u == "cm") f = 0.01; else if (u == "mm") f = 0.001;
            else if (u == "in") f = 0.0254; else if (u == "ft") f = 0.3048;
            else if (u == "yd") f = 0.9144; else if (u == "mi") f = 1609.344;
            else return false;
            return true;
        };
        double a, b;
        if (!to_m(from, a) || !to_m(to, b)) return false;
        out = value * a / b;
        return true;
    }
    if (kind == "mass") {
        auto to_g = [](const std::string &u, double &f) {
            if (u == "g") f = 1; else if (u == "kg") f = 1000;
            else if (u == "lb") f = 453.59237; else if (u == "oz") f = 28.349523125;
            else return false;
            return true;
        };
        double a, b;
        if (!to_g(from, a) || !to_g(to, b)) return false;
        out = value * a / b;
        return true;
    }
    if (kind == "temp") {
        double c;
        if (from == "C") c = value;
        else if (from == "F") c = (value - 32) * 5 / 9;
        else if (from == "K") c = value - 273.15;
        else return false;
        if (to == "C") out = c;
        else if (to == "F") out = c * 9 / 5 + 32;
        else if (to == "K") out = c + 273.15;
        else return false;
        return true;
    }
    if (kind == "currency") {
        // Offline static snapshot rates (USD base) - labeled as a
        // snapshot in the UI; not a live feed.
        auto rate = [](const std::string &u, double &r) {
            if (u == "USD") r = 1; else if (u == "EUR") r = 0.92;
            else if (u == "GBP") r = 0.79; else if (u == "JPY") r = 149.0;
            else if (u == "CAD") r = 1.36; else if (u == "AUD") r = 1.52;
            else return false;
            return true;
        };
        double a, b;
        if (!rate(from, a) || !rate(to, b)) return false;
        out = value / a * b;
        return true;
    }
    return false;
}
namespace {
const char *kResColors[10] = {"black", "brown", "red", "orange", "yellow",
                              "green", "blue", "violet", "gray", "white"};
int res_color_idx(const std::string &s) {
    for (int i = 0; i < 10; ++i) if (s == kResColors[i]) return i;
    return -1;
}
} // namespace
std::string resistor_colors(double ohms, int tolerance_pct) {
    if (ohms <= 0) return "";
    int exp = 0;
    double v = ohms;
    while (v >= 100) { v /= 10; ++exp; }
    while (v < 10) { v *= 10; --exp; }
    int d1 = (int)std::floor(v / 10);
    int d2 = (int)std::floor(v - d1 * 10 + 0.5);
    if (d2 == 10) { d2 = 0; ++d1; }
    if (d1 == 10) { d1 = 1; d2 = 0; ++exp; } // 99.6 -> 100: renormalize, never index colors[10]
    if (exp > 9 || exp < -2) return ""; // outside the 4-band color range
    std::string tol = tolerance_pct == 5 ? "gold" : tolerance_pct == 10 ? "silver" : "none";
    std::string mult = exp >= 0 ? kResColors[exp] : (exp == -1 ? "gold" : "silver");
    return std::string(kResColors[d1]) + " " + kResColors[d2] + " " + mult + " " + tol;
}
bool resistor_value(const std::vector<std::string> &colors, double &ohms,
                    int &tolerance_pct) {
    if (colors.size() < 3) return false;
    int d1 = res_color_idx(colors[0]);
    int d2 = res_color_idx(colors[1]);
    // Multiplier may be a digit color, gold (x0.1) or silver (x0.01) —
    // resistor_colors() emits those for sub-10-ohm values, so the
    // parser must accept its own output.
    int mult = res_color_idx(colors[2]);
    if (mult < 0) {
        if (colors[2] == "gold") mult = -1;
        else if (colors[2] == "silver") mult = -2;
    }
    if (d1 < 0 || d2 < 0 || mult < -2) return false;
    ohms = (d1 * 10 + d2) * std::pow(10.0, mult);
    tolerance_pct = 20;
    if (colors.size() >= 4) {
        if (colors[3] == "gold") tolerance_pct = 5;
        else if (colors[3] == "silver") tolerance_pct = 10;
        else if (colors[3] == "brown") tolerance_pct = 1;
        else if (colors[3] == "red") tolerance_pct = 2;
    }
    return true;
}

// ---------------------------------------------------------------- M667
bool rtttl_parse(const std::string &song, std::vector<RtttlNote> &out,
                 std::string &err) {
    out.clear();
    size_t c1 = song.find(':');
    size_t c2 = c1 == std::string::npos ? c1 : song.find(':', c1 + 1);
    if (c2 == std::string::npos) { err = "RTTTL needs name:defaults:notes"; return false; }
    std::string defs = song.substr(c1 + 1, c2 - c1 - 1);
    int def_dur = 4, def_oct = 6;
    int bpm = 63;
    size_t p = 0;
    while (p < defs.size()) {
        size_t comma = defs.find(',', p);
        std::string kv = defs.substr(p, comma == std::string::npos ? comma : comma - p);
        if (kv.rfind("d=", 0) == 0) def_dur = std::atoi(kv.c_str() + 2);
        else if (kv.rfind("o=", 0) == 0) def_oct = std::atoi(kv.c_str() + 2);
        else if (kv.rfind("b=", 0) == 0) bpm = std::atoi(kv.c_str() + 2);
        if (comma == std::string::npos) break;
        p = comma + 1;
    }
    if (def_dur <= 0 || bpm <= 0) { err = "bad RTTTL defaults (d/b must be positive)"; return false; }
    std::string notes = song.substr(c2 + 1);
    p = 0;
    auto note_freq = [](char n, bool sharp, int oct) -> int {
        int semi = -1;
        switch (n) {
            case 'c': semi = 0; break; case 'd': semi = 2; break;
            case 'e': semi = 4; break; case 'f': semi = 5; break;
            case 'g': semi = 7; break; case 'a': semi = 9; break;
            case 'b': semi = 11; break; default: return 0;
        }
        if (sharp) ++semi;
        int midi = (oct + 1) * 12 + semi;
        return (int)std::lround(440.0 * std::pow(2.0, (midi - 69) / 12.0));
    };
    while (p < notes.size()) {
        size_t comma = notes.find(',', p);
        std::string tok = notes.substr(p, comma == std::string::npos ? comma : comma - p);
        if (comma == std::string::npos) p = notes.size(); else p = comma + 1;
        if (tok.empty()) continue;
        size_t i = 0;
        int dur = def_dur;
        if (std::isdigit((unsigned char)tok[i])) {
            dur = std::atoi(tok.c_str());
            while (i < tok.size() && std::isdigit((unsigned char)tok[i])) ++i;
        }
        if (i >= tok.size()) { err = "bad note token"; return false; }
        char n = (char)std::tolower((unsigned char)tok[i++]);
        bool sharp = false;
        if (i < tok.size() && tok[i] == '#') { sharp = true; ++i; }
        bool dotted = false;
        int oct = def_oct;
        if (i < tok.size() && tok[i] == '.') { dotted = true; ++i; }
        if (i < tok.size() && std::isdigit((unsigned char)tok[i])) oct = tok[i++] - '0';
        if (i < tok.size() && tok[i] == '.') dotted = true;
        if (dur <= 0) { err = "note duration must be positive"; return false; }
        RtttlNote rn;
        rn.rest = (n == 'p');
        rn.freq_hz = rn.rest ? 0 : note_freq(n, sharp, oct);
        double beats = 4.0 / dur;
        if (dotted) beats *= 1.5;
        rn.dur_ms = (int)std::lround(beats * 60000.0 / bpm);
        out.push_back(rn);
    }
    return !out.empty();
}
WavInfo wav_parse_header(const uint8_t *d, size_t n) {
    WavInfo w;
    if (!d || n < 44) return w;
    if (std::memcmp(d, "RIFF", 4) != 0 || std::memcmp(d + 8, "WAVE", 4) != 0) return w;
    // Walk chunks to find fmt + data.
    size_t p = 12;
    while (p + 8 <= n) {
        uint32_t sz = (uint32_t)d[p + 4] | ((uint32_t)d[p + 5] << 8) |
                      ((uint32_t)d[p + 6] << 16) | ((uint32_t)d[p + 7] << 24);
        if (std::memcmp(d + p, "fmt ", 4) == 0 && sz >= 16 && p + 8 + 16 <= n) {
            w.channels = d[p + 10] | (d[p + 11] << 8);
            w.sample_rate = (int)((uint32_t)d[p + 12] | ((uint32_t)d[p + 13] << 8) |
                                  ((uint32_t)d[p + 14] << 16) | ((uint32_t)d[p + 15] << 24));
            w.bits = d[p + 22] | (d[p + 23] << 8);
        } else if (std::memcmp(d + p, "data", 4) == 0) {
            w.data_bytes = sz;
        }
        p += 8 + sz + (sz & 1);
    }
    w.valid = w.channels > 0 && w.sample_rate > 0 && w.data_bytes > 0;
    return w;
}

// ---------------------------------------------------------------- M668
int TextPager::page_count() const {
    int lines = 1;
    for (char c : text) if (c == '\n') ++lines;
    return (lines + page_lines - 1) / page_lines;
}
std::string TextPager::page(int idx) const {
    std::vector<std::string> lines;
    std::string cur;
    for (char c : text) {
        if (c == '\n') { lines.push_back(cur); cur.clear(); }
        else cur += c;
    }
    lines.push_back(cur);
    std::string out;
    int start = idx * page_lines;
    for (int i = start; i < start + page_lines && i < (int)lines.size(); ++i) {
        out += lines[i];
        out += "\n";
    }
    return out;
}
std::string hex_dump(const uint8_t *d, size_t n, uint32_t base_addr) {
    std::string out;
    char buf[80];
    for (size_t off = 0; off < n; off += 16) {
        std::snprintf(buf, sizeof buf, "%08X  ", base_addr + (uint32_t)off);
        out += buf;
        for (int i = 0; i < 16; ++i) {
            if (off + i < n) {
                std::snprintf(buf, sizeof buf, "%02X ", d[off + i]);
                out += buf;
            } else out += "   ";
        }
        out += " |";
        for (int i = 0; i < 16 && off + i < n; ++i) {
            uint8_t c = d[off + i];
            out += (c >= 32 && c < 127) ? (char)c : '.';
        }
        out += "|\n";
    }
    return out;
}
bool HexEditor::set_byte(size_t off, uint8_t v) {
    if (off >= data.size()) return false;
    data[off] = v;
    dirty = true;
    return true;
}

// ---------------------------------------------------------------- M669
VibroPattern vibro_pattern_for(const std::string &alert_class) {
    VibroPattern p;
    if (alert_class == "alert") p.pulses_ms = {200, 100, 200};
    else if (alert_class == "warn") p.pulses_ms = {120, 80, 120};
    else if (alert_class == "info") p.pulses_ms = {60};
    else p.pulses_ms = {40};
    return p;
}
bool VibroChannel::enqueue(const std::string &alert_class) {
    (void)alert_class;
    if (!motor_present) return false; // grayed: visible, not live
    ++queued;
    return true;
}

// ---------------------------------------------------------------- M670
std::string Tally::save() const {
    char buf[48];
    std::snprintf(buf, sizeof buf, "count=%d target=%d\n", count, target);
    return buf;
}
bool Tally::load(const std::string &s) {
    int c, t;
    if (std::sscanf(s.c_str(), "count=%d target=%d", &c, &t) != 2) return false;
    count = c;
    target = t;
    return true;
}

} // namespace ctf
