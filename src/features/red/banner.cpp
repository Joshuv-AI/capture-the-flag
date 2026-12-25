// Banner Grabber core - implementation (see banner.h).
#include "features/red/banner.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace banner {

namespace probes {
std::vector<Probe> default_set() {
    std::vector<Probe> v;
    auto add = [&](uint16_t port, const char *hint, bool send,
                   const char *bytes) {
        Probe p;
        p.port = port;
        p.greeting_hint = hint;
        p.send_something = send;
        if (bytes && *bytes) p.send_bytes.assign(bytes, bytes + strlen(bytes));
        v.push_back(p);
    };
    add(21,   "220", false, nullptr);                       // FTP greets
    add(22,   "SSH-", false, nullptr);                      // SSH greets
    add(23,   "", true, "\r\n");                            // Telnet NAWS poke
    add(25,   "220", false, nullptr);                       // SMTP
    add(80,   "", true, "HEAD / HTTP/1.0\r\n\r\n");         // HTTP pull
    add(110,  "+OK", false, nullptr);                       // POP3
    add(143,  "* OK", false, nullptr);                      // IMAP
    add(631,  "", true, "GET /ipp HTTP/1.1\r\nHost: ipp\r\n\r\n"); // IPP
    add(9100, "", true, "\x1D\x49\x01");                    // JetDirect: GS I 1 info!
    add(515,  "", true, "\x01\n");                          // LPD: restart-queue probe
    add(445,  "", true, "");                                // SMB negotiate tease
    add(161,  "", true, "");                                // SNMP (UDP, lane-wrapped)
    add(5060, "", true, "");                                // SIP (OPTIONS via sip ns)
    add(1883, "", true, "");                                // MQTT CONNpkt lane-wrapped
    add(502,  "", true, "");                                // Modbus lane-wrapped
    add(6379, "-ERR", true, "PING\r\n");                     // Redis
    add(5900, "RFB ", false, nullptr);                      // VNC greets
    add(3389, "", true, "");                                // RDP X.224 cc
    add(10001, "", true, "I10100\r");                       // ATG Veeder-Root!
    add(5555,  "", true, "adb");                            // ADB/TCP - Clover/Android register plane (build_connect() full CNXN in adb ns)
    return v;
}
}  // namespace probes

const char *proto_name(Proto p) {
    switch (p) {
        case Proto::kHttp: return "HTTP";
        case Proto::kFtp: return "FTP";
        case Proto::kSsh: return "SSH";
        case Proto::kTelnet: return "TELNET";
        case Proto::kSmtp: return "SMTP";
        case Proto::kPop3: return "POP3";
        case Proto::kImap: return "IMAP";
        case Proto::kIpp: return "IPP";
        case Proto::kJetDirect: return "JETDIRECT";
        case Proto::kLpd: return "LPD";
        case Proto::kSmb: return "SMB";
        case Proto::kSnmp: return "SNMP";
        case Proto::kSip: return "SIP";
        case Proto::kMqtt: return "MQTT";
        case Proto::kModbus: return "MODBUS";
        case Proto::kEscpos: return "ESC/POS";
        case Proto::kAtg: return "ATG";
        case Proto::kRedis: return "REDIS";
        case Proto::kVnc: return "VNC";
        case Proto::kRdp: return "RDP";
        default: return "UNKNOWN";
    }
}

namespace {
std::string upcase(std::string s) {
    for (char &c : s) c = static_cast<char>(toupper((unsigned char)c));
    return s;
}
// product/version from "Word/version" patterns like "Apache/2.4.62".
bool take_word_slash_version(const std::string &s, std::size_t from,
                             Fingerprint &out) {
    std::size_t i = from;
    while (i < s.size() && !isspace((unsigned char)s[i]) &&
           s[i] != ';' && s[i] != '(') ++i;
    std::string tok = s.substr(from, i - from);
    if (tok.empty()) return false;
    const std::size_t slash = tok.find('/');
    if (slash != std::string::npos) {
        out.product = tok.substr(0, slash);
        out.version = tok.substr(slash + 1);
    } else {
        out.product = tok;
    }
    return !out.product.empty();
}

bool starts_with(const std::string &s, const char *lit) {
    const std::size_t n = std::strlen(lit);
    return s.size() >= n && s.compare(0, n, lit) == 0;
}

// 220-class greeting: product/version from tokens. Prefers the first
// token carrying 'NAME/VERSION'; else first alphabetic token beyond
// greeting keywords (ESMTP/SMTP/FTP noise); extra stays verbatim.
void parse_greeting_words(const std::string &banner, Fingerprint &out) {
    std::vector<std::string> toks;
    std::size_t i = banner.find_first_not_of("0123456789 \t");
    std::string cur;
    for (; i <= banner.size(); ++i) {
        const char c = i < banner.size() ? banner[i] : ' ';
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            if (!cur.empty()) { toks.push_back(cur); cur.clear(); }
            if (i == banner.size()) break;
        } else {
            cur.push_back(c);
        }
    }
    bool smtplease = false;
    for (const auto &t : toks) {
        const std::size_t slash = t.find('/');
        if (slash != std::string::npos && t.size() > slash + 1 &&
            isalpha((unsigned char)t[0])) {
            out.product = t.substr(0, slash);
            out.version = t.substr(slash + 1);
            return;
        }
    }
    for (const auto &t : toks) {
        if (t == "ESMTP" || t == "SMTP" || t == "FTP") { smtplease = true; continue; }
        if (t.empty()) continue;
        if (isalpha((unsigned char)t[0]) && t.find('.') == std::string::npos) {
            out.product = t;
            return;
        }
        if (isdigit((unsigned char)t[0])) continue;   // skip version-like
        if (isalpha((unsigned char)t[0])) { out.product = t; return; }
    }
    (void)smtplease;
}
}  // namespace

Fingerprint http_parse(const std::string &headers) {
    Fingerprint f;
    f.proto = Proto::kHttp;
    std::string up = upcase(headers);
    std::size_t p = up.find("SERVER:");
    if (p != std::string::npos) {
        std::size_t v = p + 7;
        while (v < headers.size() && headers[v] == ' ') ++v;
        std::size_t e = headers.find("\r\n", v);
        if (e == std::string::npos) e = headers.size();
        take_word_slash_version(headers, v, f);
        // stacked: "Apache/2.4.62 (Unix) OpenSSL/1.1.1" - first wins,
        // remainder rides extra verbatim.
        if (e > v) f.extra = headers.substr(v, e - v);
    }
    p = up.find("X-POWERED-BY:");
    if (p != std::string::npos) {
        std::size_t v = p + 13;
        while (v < headers.size() && headers[v] == ' ') ++v;
        std::size_t e = headers.find("\r\n", v);
        if (e == std::string::npos) e = headers.size();
        if (f.extra.empty()) f.extra = headers.substr(v, e - v);
        else if (f.extra.find(headers.substr(v, e - v)) == std::string::npos)
            f.extra += " | " + headers.substr(v, e - v);
    }
    return f;
}

Fingerprint classify(const std::string &banner) {
    Fingerprint f;
    if (banner.empty()) return f;
    if (starts_with(banner, "SSH-")) {
        f.proto = Proto::kSsh;
        // "SSH-2.0-OpenSSH_9.6p1 Ubuntu..."
        const std::size_t sp = banner.find('-', 4);
        if (sp != std::string::npos) {
            std::size_t e = banner.find_first_of(" \r\n", sp + 1);
            if (e == std::string::npos) e = banner.size();
            std::string pv = banner.substr(sp + 1, e - sp - 1);
            const std::size_t us = pv.find('_');
            if (us != std::string::npos) {
                f.product = pv.substr(0, us);
                f.version = pv.substr(us + 1);
            } else {
                f.product = pv;
            }
        }
        return f;
    }
    if (starts_with(banner, "RFB ")) {
        f.proto = Proto::kVnc;
        f.product = "VNC";
        std::size_t e = banner.find_first_of("\r\n", 4);
        if (e == std::string::npos) e = banner.size();
        f.version = banner.substr(4, e - 4);
        return f;
    }
    if (starts_with(banner, "220")) {
        std::string up = upcase(banner);
        if (up.find("ESMTP") != std::string::npos ||
            up.find("SMTP") != std::string::npos)
            f.proto = Proto::kSmtp;
        else
            f.proto = Proto::kFtp;
        parse_greeting_words(banner, f);
        return f;
    }
    if (starts_with(banner, "+OK")) { f.proto = Proto::kPop3; return f; }
    if (starts_with(banner, "* OK")) { f.proto = Proto::kImap; return f; }
    if (starts_with(banner, "HTTP/")) return http_parse(banner);
    if (upcase(banner.substr(0, std::min<std::size_t>(banner.size(), 40)))
            .find("IPP/") != std::string::npos) {
        f.proto = Proto::kIpp;
        parse_greeting_words(banner, f);
        return f;
    }
    // Our domain tells:
    if (banner.find("I10100") != std::string::npos ||
        banner.find("I20100") != std::string::npos ||
        banner.find("GALAXY") != std::string::npos) {
        f.proto = Proto::kAtg;
        f.product = "Veeder-Root-TLS-compatible";
        return f;
    }
    // Generic KEY=value-ish fallback: unknown, verbatim preserved.
    f.extra = banner.substr(0, std::min<std::size_t>(banner.size(), 96));
    return f;
}

Fingerprint classify(const uint8_t *data, std::size_t len) {
    if (data == nullptr || len == 0) return Fingerprint{};
    std::string s(reinterpret_cast<const char *>(data),
                  std::min<std::size_t>(len, 512));
    return classify(s);
}

// ------------------------------------------------------------------ SIP
namespace sip {

std::string options_probe(const std::string &from_domain,
                          const std::string &user_ext,
                          const std::string &host) {
    std::string o;
    o += "OPTIONS sip:" + user_ext + "@" + host + " SIP/2.0\r\n";
    o += "Via: SIP/2.0/UDP " + from_domain + ";branch=z9hG4bKctf\r\n";
    o += "From: <sip:probe@" + from_domain + ">;tag=ctf\r\n";
    o += "To: <sip:" + user_ext + "@" + host + ">\r\n";
    o += "Call-ID: ctf-probe@" + from_domain + "\r\n";
    o += "CSeq: 1 OPTIONS\r\n";
    o += "Max-Forwards: 70\r\n";
    o += "Content-Length: 0\r\n";
    o += "\r\n";
    return o;
}

OptionsResponse parse_options(const std::string &resp) {
    OptionsResponse r;
    if (resp.compare(0, 7, "SIP/2.0") != 0) return r;
    r.ok = true;
    auto hdr = [&](const char *name) -> std::string {
        std::string up = upcase(resp);
        std::size_t p = up.find(upcase(name));
        if (p == std::string::npos) return "";
        p += strlen(name);
        while (p < resp.size() && (resp[p] == ':' || resp[p] == ' ')) ++p;
        std::size_t e = resp.find("\r\n", p);
        if (e == std::string::npos) e = resp.size();
        return resp.substr(p, e - p);
    };
    r.server = hdr("Server:");
    r.useragent = hdr("User-Agent:");
    r.auth_required = resp.find("WWW-Authenticate") != std::string::npos;
    if (r.auth_required) {
        const std::size_t rp = resp.find("realm=");
        if (rp != std::string::npos) {
            std::size_t q1 = resp.find('"', rp);
            if (q1 != std::string::npos) {
                std::size_t q2 = resp.find('"', q1 + 1);
                if (q2 != std::string::npos) r.realm = resp.substr(q1 + 1, q2 - q1 - 1);
            }
        }
    }
    return r;
}

std::vector<std::string> extension_candidates(uint16_t from, uint16_t to) {
    std::vector<std::string> out;
    if (to < from) return out;
    if (to - from > 2000) to = static_cast<uint16_t>(from + 2000);  // cap
    char b[8];
    for (uint16_t x = from; x <= to; ++x) {
        std::snprintf(b, sizeof(b), "%u", (unsigned)x);
        out.emplace_back(b);
    }
    return out;
}

ExtVerdict verdict_from_response(const OptionsResponse &r, int status_code) {
    if (!r.ok) return ExtVerdict::kNoResponse;
    // 404/403 with auth realm still identifies a live registrar that
    // KNOWS the extension space - classic discriminator is 200 OK.
    if (status_code == 200) return ExtVerdict::kDeclared;
    if (status_code == 401 || status_code == 407) return ExtVerdict::kMaybeAlive;
    return ExtVerdict::kNoResponse;
}

}  // namespace sip

// ------------------------------------------------------------------ ADB
namespace adb {

namespace {
// ADB header: 6 words, checksum last (sum of payload bytes, 32-bit).
constexpr uint32_t kAdbCnxn = 0x4E584E43;  // "CNXN" little-endian
constexpr uint32_t kAdbAuth = 0x48545541;  // "AUTH"
constexpr uint32_t kAdbVersion = 0x01000001;  // current protocol ver
constexpr uint32_t kAdbMaxPayload = 4096;

void put_u32(std::vector<uint8_t> &o, uint32_t v) {
    o.push_back(v & 0xFF); o.push_back((v >> 8) & 0xFF);
    o.push_back((v >> 16) & 0xFF); o.push_back((v >> 24) & 0xFF);
}
uint32_t get_u32(const uint8_t *d) {
    return (uint32_t)d[0] | ((uint32_t)d[1] << 8) |
           ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
}
}  // namespace

std::vector<uint8_t> build_connect() {
    const char *sys = "host::features=shell_v2";
    std::vector<uint8_t> o;
    put_u32(o, kAdbCnxn);
    put_u32(o, kAdbVersion);
    put_u32(o, kAdbMaxPayload);
    const std::size_t plen = strlen(sys);
    put_u32(o, static_cast<uint32_t>(plen));
    uint32_t sum = 0;
    for (std::size_t i = 0; i < plen; ++i)
        sum += static_cast<uint8_t>(sys[i]);
    put_u32(o, sum);
    o.insert(o.end(), sys, sys + plen);
    return o;
}

PeerReply parse_reply(const uint8_t *data, std::size_t len) {
    PeerReply r;
    // ADB message header = 5 words (cmd, arg0, arg1, data_len, crc)
    // = 20 bytes; payload follows immediately.
    if (data == nullptr || len < 20) return r;
    const uint32_t magic = get_u32(data);
    if (magic == kAdbCnxn) {
        r.kind = PeerReply::Kind::kCnxn;
        r.cnxn.valid = true;
        r.cnxn.version = get_u32(data + 4);
        r.cnxn.max_payload = get_u32(data + 8);
        const uint32_t dlen = get_u32(data + 12);
        if (dlen && len >= 20u + dlen)
            r.cnxn.system.assign(reinterpret_cast<const char *>(data + 20),
                                 std::min<std::size_t>(dlen, 128));
    } else if (magic == kAdbAuth) {
        r.kind = PeerReply::Kind::kAuth;
        const uint32_t tlen = get_u32(data + 12);
        if (tlen && len >= 20u + tlen)
            r.token.assign(data + 20, data + 20 + std::min<uint32_t>(tlen, 256));
    }
    return r;
}

}  // namespace adb

// --- Session frame builders/parsers (AOSP wire format, 20B header).
namespace adb {

namespace {
void put_hdr(std::vector<uint8_t> &o, uint32_t cmd, uint32_t a0,
             uint32_t a1, const std::vector<uint8_t> &payload) {
    put_u32(o, cmd);
    put_u32(o, a0);
    put_u32(o, a1);
    put_u32(o, static_cast<uint32_t>(payload.size()));
    uint32_t sum = 0;
    for (uint8_t b : payload) sum += b;
    put_u32(o, sum);
    o.insert(o.end(), payload.begin(), payload.end());
}
}  // namespace

std::vector<uint8_t> build_open(uint32_t local_id, uint32_t remote_id,
                                const std::string &service) {
    std::vector<uint8_t> svc(service.begin(), service.end());
    svc.push_back(0);  // NUL-terminated service string per AOSP
    std::vector<uint8_t> o;
    put_hdr(o, kAdbOpen, local_id, remote_id, svc);
    return o;
}

std::vector<uint8_t> build_shell_open(uint32_t local_id,
                                      const std::string &command) {
    std::string clean = command;
    // Strip control chars from the injected command string (honest
    // hygiene; the shell interprets everything else verbatim).
    std::string out;
    for (char c : clean)
        if (static_cast<unsigned char>(c) >= 0x20) out.push_back(c);
    return build_open(local_id, 0, "shell:" + out);
}

std::vector<uint8_t> build_wrte(uint32_t local_id, uint32_t remote_id,
                                const std::vector<uint8_t> &payload) {
    std::vector<uint8_t> o;
    put_hdr(o, kAdbWrte, local_id, remote_id, payload);
    return o;
}

std::vector<uint8_t> build_okay(uint32_t local_id, uint32_t remote_id) {
    std::vector<uint8_t> o;
    put_hdr(o, kAdbOkay, local_id, remote_id, {});
    return o;
}

std::vector<uint8_t> build_clse(uint32_t local_id, uint32_t remote_id) {
    std::vector<uint8_t> o;
    put_hdr(o, kAdbClse, local_id, remote_id, {});
    return o;
}

Frame parse_frame(const uint8_t *data, std::size_t len) {
    Frame f;
    if (data == nullptr || len < 20) return f;
    const uint32_t cmd = get_u32(data);
    f.arg0 = get_u32(data + 4);
    f.arg1 = get_u32(data + 8);
    const uint32_t dlen = get_u32(data + 12);
    switch (cmd) {
        case kAdbOkay: f.kind = Frame::Kind::kOkay; break;
        case kAdbWrte: f.kind = Frame::Kind::kWrte; break;
        case kAdbClse: f.kind = Frame::Kind::kClse; break;
        case kAdbOpen: f.kind = Frame::Kind::kOpen; break;
        default: return Frame{};  // unknown = invalid, verbatim discard
    }
    if (dlen && len >= 20u + dlen)
        f.payload.assign(data + 20,
                         data + 20 + std::min<uint32_t>(dlen, 4096));
    return f;
}

}  // namespace adb

std::string host_card_summary(const HostCard &c) {
    char b[160];
    std::snprintf(b, sizeof(b), "%s:%u %s %s%s%s",
                  c.ip.c_str(), (unsigned)c.port, proto_name(c.fp.proto),
                  c.fp.product.c_str(),
                  c.fp.version.empty() ? "" : " ",
                  c.fp.version.c_str());
    return std::string(b);
}

std::string host_card_json(const HostCard &c) {
    char b[320];
    std::snprintf(b, sizeof(b),
                  "{\"ip\":\"%s\",\"port\":%u,\"proto\":\"%s\","
                  "\"product\":\"%s\",\"version\":\"%s\",\"extra\":\"%s\"}",
                  c.ip.c_str(), (unsigned)c.port, proto_name(c.fp.proto),
                  c.fp.product.c_str(), c.fp.version.c_str(),
                  c.fp.extra.c_str());
    return std::string(b);
}

}  // namespace banner
