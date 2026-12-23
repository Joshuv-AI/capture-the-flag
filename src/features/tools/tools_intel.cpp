#include "tools_intel.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "ctf_hashes.h"

namespace ctf {
namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kMuEarth = 398600.4418;   // km^3/s^2
constexpr double kEarthKm = 6378.137;      // equatorial radius
double rad(double deg) { return deg * kPi / 180.0; }
double deg(double r) { return r * 180.0 / kPi; }

// GMST in radians for unix ts (standard low-precision formula).
double gmst_rad(uint32_t ts) {
    const double jd = ts / 86400.0 + 2440587.5;
    const double t = (jd - 2451545.0) / 36525.0;
    double g = 280.46061837 + 360.98564736629 * (jd - 2451545.0) +
               0.000387933 * t * t - t * t * t / 38710000.0;
    g = std::fmod(g, 360.0);
    if (g < 0) g += 360.0;
    return rad(g);
}

void eci_from_elements(const TleSat &sat, double t_since_epoch_s,
                       double &x, double &y, double &z) {
    const double n = sat.mean_motion_rev_day * 2 * kPi / 86400.0;  // rad/s
    const double a = std::cbrt(kMuEarth / (n * n));                 // km
    const double e = sat.eccentricity;
    double M = rad(sat.mean_anomaly_deg) + n * t_since_epoch_s;
    M = std::fmod(M, 2 * kPi);
    if (M < 0) M += 2 * kPi;
    // Solve Kepler E - e sinE = M (Newton, plenty for e < 0.8).
    double E = M;
    for (int i = 0; i < 12; ++i) {
        const double dE = (E - e * std::sin(E) - M) / (1 - e * std::cos(E));
        E -= dE;
        if (std::fabs(dE) < 1e-10) break;
    }
    const double xp = a * (std::cos(E) - e);
    const double yp = a * std::sqrt(1 - e * e) * std::sin(E);
    const double cw = std::cos(rad(sat.arg_perigee_deg));
    const double sw = std::sin(rad(sat.arg_perigee_deg));
    const double xr = xp * cw - yp * sw;
    const double yr = xp * sw + yp * cw;
    const double zr = 0;
    const double ci = std::cos(rad(sat.inclination_deg));
    const double si = std::sin(rad(sat.inclination_deg));
    const double x1 = xr, y1 = yr * ci - zr * si, z1 = yr * si + zr * ci;
    const double co = std::cos(rad(sat.raan_deg));
    const double so = std::sin(rad(sat.raan_deg));
    x = x1 * co - y1 * so;
    y = x1 * so + y1 * co;
    z = z1;
}

double epoch_unix(const TleSat &sat) {
    // Fractional year -> unix seconds (approximation good to ~a day,
    // acceptable for the simplified model; TLEs are re-fetched often).
    const int year = int(sat.epoch_year);
    const double frac = sat.epoch_year - year;
    // Days from 1970-01-01 to year-01-01.
    int64_t days = 0;
    for (int y = 1970; y < year; ++y)
        days += (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)) ? 366 : 365;
    return double(days) * 86400.0 + frac * 365.25 * 86400.0;
}

double elevation_deg(const TleSat &sat, uint32_t ts, double obs_lat,
                     double obs_lon, double obs_alt_m) {
    const SatPosition p = sat_position_at(sat, ts);
    if (!p.valid) return -90;
    // Observer ECEF (spherical earth, consistent with the model).
    const double ro = (kEarthKm + obs_alt_m / 1000.0);
    const double la = rad(obs_lat), lo = rad(obs_lon);
    const double ox = ro * std::cos(la) * std::cos(lo);
    const double oy = ro * std::cos(la) * std::sin(lo);
    const double oz = ro * std::sin(la);
    const double rs = kEarthKm + p.alt_km;
    const double pla = rad(p.lat_deg), plo = rad(p.lon_deg);
    const double sx = rs * std::cos(pla) * std::cos(plo);
    const double sy = rs * std::cos(pla) * std::sin(plo);
    const double sz = rs * std::sin(pla);
    const double dx = sx - ox, dy = sy - oy, dz = sz - oz;
    const double range = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (range <= 0) return -90;
    // Local up at the observer.
    const double ux = std::cos(la) * std::cos(lo);
    const double uy = std::cos(la) * std::sin(lo);
    const double uz = std::sin(la);
    const double cos_el = (dx * ux + dy * uy + dz * uz) / range;
    return deg(std::asin(std::max(-1.0, std::min(1.0, cos_el))));
}
} // namespace

bool tle_parse(const std::string &text, TleSat &out) {
    // Find lines starting with '1' and '2' of length >= 69/69ish.
    std::string l1, l2, name;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const auto nl = text.find('\n', pos);
        std::string line = text.substr(pos, nl == std::string::npos ? nl : nl - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.size() >= 2 && line[0] == '1' && line[1] == ' ') l1 = line;
        else if (line.size() >= 2 && line[0] == '2' && line[1] == ' ') l2 = line;
        else if (!line.empty() && line[0] != '#') name = line;
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    if (l1.size() < 61 || l2.size() < 63) return false;
    auto field = [](const std::string &s, std::size_t a, std::size_t b) {
        return std::stod(s.substr(a, b - a));
    };
    try {
        out.name = name;
        // Epoch: cols 19-20 year (2-digit), cols 21-32 day of year.
        const int yy = int(field(l1, 18, 20));
        const double day = field(l1, 20, 32);
        const int year = yy < 57 ? 2000 + yy : 1900 + yy;
        out.epoch_year = year + (day - 1) / 365.25;
        out.inclination_deg = field(l2, 8, 16);
        out.raan_deg = field(l2, 17, 25);
        std::string ecc = l2.substr(26, 7);
        out.eccentricity = std::stod("0." + ecc);
        out.arg_perigee_deg = field(l2, 34, 42);
        out.mean_anomaly_deg = field(l2, 43, 51);
        out.mean_motion_rev_day = field(l2, 52, 63);
    } catch (...) {
        return false;
    }
    out.valid = out.mean_motion_rev_day > 0;
    return out.valid;
}

SatPosition sat_position_at(const TleSat &sat, uint32_t ts) {
    SatPosition p;
    if (!sat.valid) return p;
    double x, y, z;
    eci_from_elements(sat, double(ts) - epoch_unix(sat), x, y, z);
    const double r = std::sqrt(x * x + y * y + z * z);
    if (r <= 0) return p;
    p.alt_km = r - kEarthKm;
    p.lat_deg = deg(std::asin(z / r));
    double lon = deg(std::atan2(y, x)) - deg(gmst_rad(ts));
    while (lon > 180) lon -= 360;
    while (lon < -180) lon += 360;
    p.lon_deg = lon;
    p.valid = true;
    return p;
}

bool sat_next_pass(const TleSat &sat, double obs_lat, double obs_lon,
                   double obs_alt_m, uint32_t from_ts, uint32_t window_s,
                   double min_elev_deg, SatPass &out) {
    const uint32_t step = 20;
    bool in_pass = false;
    uint32_t aos = 0;
    double max_el = -90;
    for (uint32_t t = from_ts; t <= from_ts + window_s; t += step) {
        const double el = elevation_deg(sat, t, obs_lat, obs_lon, obs_alt_m);
        if (el >= min_elev_deg) {
            if (!in_pass) { in_pass = true; aos = t; max_el = el; }
            else if (el > max_el) max_el = el;
        } else if (in_pass) {
            out.aos_ts = aos;
            out.los_ts = t;
            out.max_elev_deg = max_el;
            return true;
        }
    }
    return false;
}

// ---------------- NTLMv2 ----------------
namespace {
void utf16le(const std::string &s, std::vector<uint8_t> &out, bool upper) {
    out.clear();
    for (char ch : s) {
        char c = upper ? char(std::toupper(static_cast<unsigned char>(ch))) : ch;
        out.push_back(uint8_t(c));
        out.push_back(0);
    }
}
} // namespace

void nt_hash(const std::string &password, uint8_t out[16]) {
    std::vector<uint8_t> u;
    utf16le(password, u, false);
    md4(u.data(), u.size(), out);
}

void ntlmv2_proof(const std::string &password, const Ntlmv2Capture &cap,
                  uint8_t out[16]) {
    uint8_t nth[16];
    nt_hash(password, nth);
    std::vector<uint8_t> id;
    std::vector<uint8_t> u, d;
    utf16le(cap.user, u, true);
    utf16le(cap.domain, d, false);
    id.insert(id.end(), u.begin(), u.end());
    id.insert(id.end(), d.begin(), d.end());
    uint8_t v2hash[16];
    hmac_md5(nth, 16, id.data(), id.size(), v2hash);
    std::vector<uint8_t> msg;
    msg.insert(msg.end(), cap.server_challenge, cap.server_challenge + 8);
    msg.insert(msg.end(), cap.blob.begin(), cap.blob.end());
    hmac_md5(v2hash, 16, msg.data(), msg.size(), out);
}

bool ntlmv2_check(const std::string &password, const Ntlmv2Capture &cap) {
    uint8_t proof[16];
    ntlmv2_proof(password, cap, proof);
    uint8_t diff = 0;
    for (int i = 0; i < 16; ++i) diff |= proof[i] ^ cap.nt_proof_str[i];
    return diff == 0;
}

std::string ntlmv2_crack(const Ntlmv2Capture &cap,
                         const std::vector<std::string> &candidates,
                         std::size_t *tried_out) {
    std::size_t tried = 0;
    for (const auto &c : candidates) {
        ++tried;
        if (ntlmv2_check(c, cap)) {
            if (tried_out) *tried_out = tried;
            return c;
        }
    }
    if (tried_out) *tried_out = tried;
    return "";
}

// ---------------- WiFi Dead Drop ----------------
namespace {
constexpr const char *kDropPath = "/deaddrop/messages.txt";
std::string drop_serialize(const DeadDropMessage &m) {
    // id \t dropped \t expires \t escaped-note
    std::string s = std::to_string(m.id) + "\t" + std::to_string(m.dropped_ts) +
                    "\t" + std::to_string(m.expires_ts) + "\t";
    for (char c : m.note) {
        if (c == '\\') s += "\\\\";
        else if (c == '\t') s += "\\t";
        else if (c == '\n') s += "\\n";
        else s += c;
    }
    return s;
}
bool drop_parse(const std::string &line, DeadDropMessage &m) {
    const auto t1 = line.find('\t');
    const auto t2 = t1 == std::string::npos ? t1 : line.find('\t', t1 + 1);
    const auto t3 = t2 == std::string::npos ? t2 : line.find('\t', t2 + 1);
    if (t3 == std::string::npos) return false;
    m.id = uint32_t(std::strtoul(line.substr(0, t1).c_str(), nullptr, 10));
    m.dropped_ts = uint32_t(std::strtoul(line.substr(t1 + 1, t2 - t1 - 1).c_str(), nullptr, 10));
    m.expires_ts = uint32_t(std::strtoul(line.substr(t2 + 1, t3 - t2 - 1).c_str(), nullptr, 10));
    m.note.clear();
    const std::string raw = line.substr(t3 + 1);
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\\' && i + 1 < raw.size()) {
            ++i;
            m.note += raw[i] == 't' ? '\t' : raw[i] == 'n' ? '\n' : raw[i];
        } else m.note += raw[i];
    }
    return true;
}
bool drop_read(Storage &st, std::vector<DeadDropMessage> &out) {
    out.clear();
    std::vector<uint8_t> bytes;
    if (!st.read_file(kDropPath, bytes)) return false;
    const std::string text(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    std::size_t pos = 0;
    while (pos < text.size()) {
        const auto nl = text.find('\n', pos);
        const std::string line = text.substr(pos, nl == std::string::npos ? nl : nl - pos);
        if (!line.empty()) {
            DeadDropMessage m;
            if (drop_parse(line, m)) out.push_back(m);
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    return true;
}
StorageProblem drop_write(Storage &st, const std::vector<DeadDropMessage> &msgs) {
    std::string text;
    for (const auto &m : msgs) text += drop_serialize(m) + "\n";
    if (text.empty()) text = "\n";  // verified_write rejects 0 bytes by design
    return verified_write(st, kDropPath, text);
}
} // namespace

uint32_t dead_drop_post(Storage &st, const std::string &note, uint32_t now_ts,
                        uint32_t ttl_s) {
    std::vector<DeadDropMessage> msgs;
    drop_read(st, msgs);
    uint32_t next = 1;
    for (const auto &m : msgs) if (m.id >= next) next = m.id + 1;
    DeadDropMessage m;
    m.id = next;
    m.dropped_ts = now_ts;
    m.expires_ts = ttl_s ? now_ts + ttl_s : 0;
    m.note = note;
    msgs.push_back(m);
    if (drop_write(st, msgs) != StorageProblem::kNone) return 0;
    return next;
}

bool dead_drop_list(Storage &st, uint32_t now_ts, bool prune,
                    std::vector<DeadDropMessage> &out) {
    std::vector<DeadDropMessage> all;
    if (!drop_read(st, all)) { out.clear(); return false; }
    out.clear();
    bool dropped_any = false;
    for (const auto &m : all) {
        if (m.expires_ts != 0 && now_ts >= m.expires_ts) { dropped_any = true; continue; }
        out.push_back(m);
    }
    if (prune && dropped_any) drop_write(st, out);
    return true;
}

bool dead_drop_take(Storage &st, uint32_t id) {
    std::vector<DeadDropMessage> all;
    if (!drop_read(st, all)) return false;
    std::vector<DeadDropMessage> kept;
    bool found = false;
    for (const auto &m : all) {
        if (m.id == id) found = true;
        else kept.push_back(m);
    }
    if (!found) return false;
    return drop_write(st, kept) == StorageProblem::kNone;
}

// ---------------- OUI + intel packs ----------------
namespace {
struct OuiRow { const char *prefix; const char *vendor; };
// Small starter set (very common prefixes); definition packs extend.
const OuiRow kOuiStarter[] = {
    {"001C10", "Cisco-Linksys"}, {"F0D1A9", "Apple"}, {"3C0754", "Apple"},
    {"ACDE48", "Apple"}, {"001422", "Dell"}, {"0024E8", "Dell"},
    {"001A11", "Google"}, {"F4F5D8", "Google"}, {"001D0F", "TP-Link"},
    {"50C7BF", "TP-Link"}, {"002272", "American Micro-Fuel"},
    {"B827EB", "Raspberry Pi"}, {"DC A6 32", "Raspberry Pi"},
    {"001B63", "Apple"}, {"002332", "Apple"}, {"08863B", "Apple"},
    {"2C3361", "Espressif"}, {"240AC4", "Espressif"}, {"7CDFA1", "Espressif"},
    {"001E8C", "ASUSTek"}, {"001DD8", "Microsoft"}, {"7C2F80", "Microsoft"},
    {"001B21", "Intel"}, {"8C8D28", "Intel"}, {"000C29", "VMware"},
    {"005056", "VMware"}, {"080027", "PCS/VirtualBox"},
};
std::string mac_prefix(const std::string &mac) {
    std::string p;
    for (char c : mac) {
        if (c == ':' || c == '-' || c == ' ') continue;
        p += char(std::toupper(static_cast<unsigned char>(c)));
        if (p.size() == 6) break;
    }
    return p;
}
std::vector<IntelEntry> &pack_entries() {
    static std::vector<IntelEntry> entries;
    return entries;
}
} // namespace

std::string oui_lookup(const std::string &mac) {
    const std::string prefix = mac_prefix(mac);
    if (prefix.size() != 6) return "";
    for (const auto &row : kOuiStarter) {
        std::string rp;
        for (const char *p = row.prefix; *p; ++p)
            if (*p != ' ') rp += char(std::toupper(static_cast<unsigned char>(*p)));
        if (rp == prefix) return row.vendor;
    }
    for (const auto &e : pack_entries())
        if (e.kind == "oui" && mac_prefix(e.key) == prefix) return e.title;
    return "";
}

std::size_t intel_pack_parse(const std::string &text,
                             std::vector<IntelEntry> &entries_out) {
    entries_out.clear();
    std::size_t pos = 0;
    while (pos < text.size()) {
        const auto nl = text.find('\n', pos);
        std::string line = text.substr(pos, nl == std::string::npos ? nl : nl - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (nl == std::string::npos) pos = text.size(); else pos = nl + 1;
        if (line.empty() || line[0] == '#') continue;
        // kind|key|title|body (body optional, may contain further '|')
        const auto p1 = line.find('|');
        const auto p2 = p1 == std::string::npos ? p1 : line.find('|', p1 + 1);
        if (p2 == std::string::npos) continue;
        const auto p3 = line.find('|', p2 + 1);
        IntelEntry e;
        e.kind = line.substr(0, p1);
        e.key = line.substr(p1 + 1, p2 - p1 - 1);
        if (p3 == std::string::npos) {
            e.title = line.substr(p2 + 1);
        } else {
            e.title = line.substr(p2 + 1, p3 - p2 - 1);
            e.body = line.substr(p3 + 1);
        }
        if (e.kind != "oui" && e.kind != "ew") continue;
        entries_out.push_back(e);
        pack_entries().push_back(e);
    }
    return entries_out.size();
}

} // namespace ctf
