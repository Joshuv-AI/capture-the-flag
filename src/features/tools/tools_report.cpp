#include "tools_report.h"

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <map>

#include "ctf_crypto.h"
#include "tools_identity.h"

namespace ctf {
namespace {

std::string esc(const std::string &s) {
    std::string out;
    for (char c : s) {
        if (c == '\\') out += "\\\\";
        else if (c == '\t') out += "\\t";
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}
bool unesc(const std::string &s, std::string &out) {
    out.clear();
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\') {
            if (++i >= s.size()) return false;
            if (s[i] == 't') out += '\t';
            else if (s[i] == 'n') out += '\n';
            else if (s[i] == '\\') out += '\\';
            else return false;
        } else out += s[i];
    }
    return true;
}
std::string fmt_coord(double v) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%.6f", v);
    return buf;
}
bool parse_mac(const std::string &s, std::string &mac_out) {
    // Accept "AA:BB:CC:DD:EE:FF" (any case) as a WiGLE MAC identity.
    if (s.size() != 17) return false;
    for (int i = 0; i < 17; ++i) {
        if (i % 3 == 2) { if (s[i] != ':') return false; }
        else if (!std::isxdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    mac_out = s;
    for (char &c : mac_out) c = char(std::toupper(static_cast<unsigned char>(c)));
    return true;
}

} // namespace

std::string iso8601_utc(uint32_t ts) {
    // Civil-date conversion (Howard Hinnant's algorithm), no libc
    // timezone involvement — always UTC.
    const int64_t days = ts / 86400;
    const uint32_t secs = ts % 86400;
    const int64_t z = days + 719468;
    const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const uint32_t doe = uint32_t(z - era * 146097);
    const uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int64_t y = int64_t(yoe) + era * 400;
    const uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const uint32_t mp = (5 * doy + 2) / 153;
    const uint32_t d = doy - (153 * mp + 2) / 5 + 1;
    const uint32_t m = mp < 10 ? mp + 3 : mp - 9;
    y += (m <= 2);
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%04" PRId64 "-%02u-%02uT%02u:%02u:%02uZ",
                  y, m, d, secs / 3600, (secs / 60) % 60, secs % 60);
    return buf;
}

std::string finding_canonical(const Finding &f) {
    std::string line = std::to_string(f.ts);
    line += '\t'; line += esc(f.place);
    line += '\t'; line += esc(f.category);
    line += '\t'; line += esc(f.identity);
    line += '\t'; line += esc(f.verdict);
    line += '\t';
    if (f.has_fix) {
        line += fmt_coord(f.lat);
        line += ',';
        line += fmt_coord(f.lon);
    } else {
        line += "nofix";
    }
    return line;
}

bool finding_parse(const std::string &line, Finding &out) {
    std::vector<std::string> fields;
    std::string cur;
    for (std::size_t i = 0; i <= line.size(); ++i) {
        if (i == line.size() || line[i] == '\t') {
            fields.push_back(cur);
            cur.clear();
        } else cur += line[i];
    }
    if (fields.size() != 6) return false;
    char *end = nullptr;
    const unsigned long ts = std::strtoul(fields[0].c_str(), &end, 10);
    if (end == fields[0].c_str()) return false;
    out.ts = uint32_t(ts);
    if (!unesc(fields[1], out.place)) return false;
    if (!unesc(fields[2], out.category)) return false;
    if (!unesc(fields[3], out.identity)) return false;
    if (!unesc(fields[4], out.verdict)) return false;
    if (fields[5] == "nofix") {
        out.has_fix = false;
    } else {
        const auto comma = fields[5].find(',');
        if (comma == std::string::npos) return false;
        out.lat = std::strtod(fields[5].substr(0, comma).c_str(), nullptr);
        out.lon = std::strtod(fields[5].substr(comma + 1).c_str(), nullptr);
        out.has_fix = true;
    }
    return true;
}

// ---- log store ----
namespace {
bool read_log_text(Storage &st, std::string &text) {
    std::vector<uint8_t> bytes;
    if (!st.read_file(kLogPath, bytes)) return false;
    text.assign(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    return true;
}
} // namespace

StorageProblem log_append(Storage &st, const Finding &f) {
    std::string text;
    read_log_text(st, text);  // missing file = empty log, not an error
    if (!text.empty() && text.back() != '\n') text += '\n';
    text += finding_canonical(f);
    text += '\n';
    return verified_write(st, kLogPath, text);
}

bool log_read_all(Storage &st, std::vector<Finding> &out) {
    out.clear();
    std::string text;
    if (!read_log_text(st, text)) return false;
    std::size_t pos = 0;
    while (pos < text.size()) {
        const auto nl = text.find('\n', pos);
        const std::string line = text.substr(pos, nl == std::string::npos ? nl : nl - pos);
        if (!line.empty()) {
            Finding f;
            if (finding_parse(line, f)) out.push_back(f);
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    return true;
}

std::size_t log_count(Storage &st) {
    std::vector<Finding> all;
    return log_read_all(st, all) ? all.size() : 0;
}

// ---- report building ----
std::string make_report_id(uint32_t ts, std::size_t finding_count) {
    const std::string iso = iso8601_utc(ts);  // 2026-12-23T...
    char buf[40];
    std::snprintf(buf, sizeof(buf), "CTF-%c%c%c%c%c%c%c%c-%04u",
                  iso[0], iso[1], iso[2], iso[3], iso[5], iso[6], iso[8], iso[9],
                  unsigned(finding_count % 10000));
    return buf;
}

std::string canonical_log(const std::vector<Finding> &findings) {
    std::string out;
    for (std::size_t i = 0; i < findings.size(); ++i) {
        if (i) out += '\n';
        out += finding_canonical(findings[i]);
    }
    return out;
}

namespace {
struct Summary {
    std::size_t devices = 0;     // wifi + ble sightings
    std::size_t alerts = 0;
    std::size_t watchlist = 0;
    std::size_t posture = 0;
    std::map<std::string, std::size_t> by_category;
};
Summary summarize(const std::vector<Finding> &fs) {
    Summary s;
    for (const auto &f : fs) {
        s.by_category[f.category]++;
        if (f.category == "wifi" || f.category == "ble") s.devices++;
        else if (f.category == "alert") s.alerts++;
        else if (f.category == "watchlist") s.watchlist++;
        else if (f.category == "posture") s.posture++;
    }
    return s;
}
std::string header_block(const ReportMeta &meta, const std::string &title) {
    std::string out = title + "\n";
    out += "Report ID: " + meta.report_id + "\n";
    out += "Device ID: " + identity_device_id() + "\n";
    out += "Firmware: " + std::string(kFirmwareVersion) + "\n";
    out += "Definition packs:";
    if (meta.packs.empty()) out += " none recorded";
    out += "\n";
    for (const auto &p : meta.packs) out += "  - " + p.name + " " + p.version + "\n";
    out += "Generated: " + iso8601_utc(meta.generated_ts) + "\n";
    out += "Place: " + (meta.place.empty() ? std::string("no place") : meta.place) + "\n";
    return out;
}
std::string gps_cell(const Finding &f) {
    if (!f.has_fix) return "no fix";
    return fmt_coord(f.lat) + ", " + fmt_coord(f.lon);
}
} // namespace

std::string build_signed_report(const ReportMeta &meta,
                                const std::vector<Finding> &findings,
                                const uint8_t seed[32]) {
    std::string out = header_block(meta, "CAPTURE THE FLAG - SIGNED REPORT");
    const Summary s = summarize(findings);
    out += "\nSUMMARY\n";
    out += "Devices seen: " + std::to_string(s.devices) + "\n";
    out += "Alerts: " + std::to_string(s.alerts) + "\n";
    out += "Watchlist hits: " + std::to_string(s.watchlist) + "\n";
    out += "Posture grades issued: " + std::to_string(s.posture) + "\n";
    for (const auto &kv : s.by_category)
        out += "  " + kv.first + ": " + std::to_string(kv.second) + "\n";
    out += "\nFINDINGS\n";
    for (const auto &f : findings) {
        out += iso8601_utc(f.ts) + " | " +
               (f.place.empty() ? std::string("no place") : f.place) + " | " +
               f.category + " | " + f.identity + " | " + f.verdict + " | " +
               gps_cell(f) + "\n";
    }
    // Signature block: Ed25519 over the canonical log.
    const std::string canon = canonical_log(findings);
    uint8_t sig[64];
    ed25519_sign(seed, reinterpret_cast<const uint8_t *>(canon.data()),
                 canon.size(), sig);
    char sig_hex[129];
    hex_encode(sig, 64, sig_hex);
    uint8_t pub[32];
    ed25519_pubkey(seed, pub);
    out += "\nSIGNATURE\n";
    out += "Algorithm: Ed25519\n";
    out += "Signed: canonical findings log (tab-separated, one line per finding)\n";
    out += "Signature: " + std::string(sig_hex) + "\n";
    out += "Public key fingerprint: " + identity_fingerprint() + "\n";
    return out;
}

std::string build_companion(const ReportMeta &meta,
                            const std::vector<Finding> &findings) {
    std::string out = header_block(meta, "CAPTURE THE FLAG - REPORT IN PLAIN WORDS");
    out += "\nWhat this report is: a signed record of what the device saw, "
           "in the same order as the signed report.\n\n";
    if (findings.empty()) {
        out += "Nothing was recorded in this report.\n";
        return out;
    }
    for (const auto &f : findings) {
        out += "On " + iso8601_utc(f.ts);
        out += f.place.empty() ? " (place not recorded)" : " at " + f.place;
        out += ", the device recorded a " + f.category + " finding for " +
               f.identity + ": " + f.verdict;
        out += f.has_fix ? " (location " + gps_cell(f) + ").\n"
                         : " (no GPS location was recorded for this finding).\n";
    }
    return out;
}

namespace {
std::string csv_cell(const std::string &s) {
    if (s.find_first_of(",\"\n") == std::string::npos) return s;
    std::string out = "\"";
    for (char c : s) { if (c == '"') out += "\"\""; else out += c; }
    out += "\"";
    return out;
}
} // namespace

std::string build_csv(const std::vector<Finding> &findings) {
    std::string out = "timestamp,place,category,identity,verdict,latitude,longitude\n";
    for (const auto &f : findings) {
        out += iso8601_utc(f.ts) + "," + csv_cell(f.place) + "," +
               csv_cell(f.category) + "," + csv_cell(f.identity) + "," +
               csv_cell(f.verdict) + ",";
        if (f.has_fix) out += fmt_coord(f.lat) + "," + fmt_coord(f.lon);
        else out += ",";
        out += "\n";
    }
    return out;
}

std::string build_wigle_csv(const std::vector<Finding> &findings,
                            const std::string &device_model) {
    std::string out = "WigleWifi-1.6,appRelease=CaptureTheFlag " +
                      std::string(kFirmwareVersion) + ",model=" + device_model +
                      ",release=" + std::string(kFirmwareVersion) +
                      ",device=ctf,display=3,board=ESP32,brand=AntarcticLabs\n";
    out += "MAC,SSID,AuthMode,FirstSeen,Channel,RSSI,CurrentLatitude,CurrentLongitude,"
           "AltitudeMeters,AccuracyMeters,Type\n";
    for (const auto &f : findings) {
        if (f.category != "wifi") continue;
        std::string mac;
        if (!parse_mac(f.identity, mac)) continue;
        out += mac + ",,," + iso8601_utc(f.ts).substr(0, 10) + " " +
               iso8601_utc(f.ts).substr(11, 8) + ",0,0,";
        if (f.has_fix) out += fmt_coord(f.lat) + "," + fmt_coord(f.lon);
        else out += ",";
        out += ",0,0,WIFI\n";
    }
    return out;
}

std::string build_kml(const ReportMeta &meta,
                      const std::vector<Finding> &findings) {
    std::size_t unlocated = 0;
    for (const auto &f : findings) if (!f.has_fix) ++unlocated;
    std::string out = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out += "<!-- Capture The Flag export " + meta.report_id + ": " +
           std::to_string(unlocated) +
           " finding(s) had no GPS fix and are not shown as points. -->\n";
    out += "<kml xmlns=\"http://www.opengis.net/kml/2.2\">\n<Document>\n<name>" +
           meta.report_id + "</name>\n";
    for (const auto &f : findings) {
        if (!f.has_fix) continue;
        out += "<Placemark><name>" + f.identity + "</name><description>" +
               f.category + ": " + f.verdict + " (" + iso8601_utc(f.ts) +
               ")</description><Point><coordinates>" + fmt_coord(f.lon) + "," +
               fmt_coord(f.lat) + ",0</coordinates></Point></Placemark>\n";
    }
    out += "</Document>\n</kml>\n";
    return out;
}

bool report_verify(const std::string &report_text, const uint8_t pub[32]) {
    // Extract the FINDINGS rows, rebuild findings, recompute the
    // canonical log, and check the signature block against it.
    const auto fpos = report_text.find("\nFINDINGS\n");
    const auto spos = report_text.find("\nSIGNATURE\n");
    if (fpos == std::string::npos || spos == std::string::npos || spos < fpos)
        return false;
    const std::string rows = report_text.substr(fpos + 10, spos - fpos - 10);
    std::vector<Finding> findings;
    std::size_t pos = 0;
    while (pos < rows.size()) {
        const auto nl = rows.find('\n', pos);
        const std::string line = rows.substr(pos, nl == std::string::npos ? nl : nl - pos);
        pos = (nl == std::string::npos) ? rows.size() : nl + 1;
        if (line.empty()) continue;
        // Row: ts | place | category | identity | verdict | gps
        std::vector<std::string> cells;
        std::size_t cp = 0;
        while (true) {
            const auto bar = line.find(" | ", cp);
            if (bar == std::string::npos) { cells.push_back(line.substr(cp)); break; }
            cells.push_back(line.substr(cp, bar - cp));
            cp = bar + 3;
        }
        if (cells.size() != 6) return false;
        Finding f;
        // Timestamp cell is ISO; recover unix seconds by re-parsing
        // is lossy, so the canonical reconstruction uses the stored
        // row fields and the ISO string round-trip instead: parse
        // ISO back to unix via the inverse of iso8601_utc.
        int Y, M, D, hh, mm, ss;
        if (std::sscanf(cells[0].c_str(), "%d-%d-%dT%d:%d:%dZ", &Y, &M, &D, &hh, &mm, &ss) != 6)
            return false;
        const int64_t y = Y - (M <= 2);
        const int64_t era = (y >= 0 ? y : y - 399) / 400;
        const uint32_t yoe = uint32_t(y - era * 400);
        const uint32_t doy = (153 * uint32_t(M > 2 ? M - 3 : M + 9) + 2) / 5 + uint32_t(D) - 1;
        const uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        const int64_t days = era * 146097 + int64_t(doe) - 719468;
        f.ts = uint32_t(days * 86400 + hh * 3600 + mm * 60 + ss);
        f.place = cells[1] == "no place" ? "" : cells[1];
        f.category = cells[2];
        f.identity = cells[3];
        f.verdict = cells[4];
        if (cells[5] == "no fix") f.has_fix = false;
        else {
            double la, lo;
            if (std::sscanf(cells[5].c_str(), "%lf, %lf", &la, &lo) != 2) return false;
            f.lat = la; f.lon = lo; f.has_fix = true;
        }
        findings.push_back(f);
    }
    const auto sigpos = report_text.find("Signature: ", spos);
    if (sigpos == std::string::npos) return false;
    const std::string sig_hex = report_text.substr(sigpos + 11, 128);
    if (sig_hex.size() != 128) return false;
    uint8_t sig[64];
    for (int i = 0; i < 64; ++i) {
        unsigned v;
        if (std::sscanf(sig_hex.c_str() + 2 * i, "%2x", &v) != 1) return false;
        sig[i] = uint8_t(v);
    }
    const std::string canon = canonical_log(findings);
    return ed25519_verify(pub, reinterpret_cast<const uint8_t *>(canon.data()),
                          canon.size(), sig);
}

ExportResult export_bundle(Storage &st, const ReportMeta &meta,
                           const std::vector<Finding> &findings,
                           const uint8_t seed[32]) {
    ExportResult result;
    const std::string dir = std::string(kExportDir) + "/" + meta.report_id;
    auto add = [&](const std::string &name, const std::string &content) {
        ExportFileResult fr;
        fr.name = name;
        fr.bytes = content.size();
        fr.problem = verified_write(st, dir + "/" + name, content);
        result.files.push_back(fr);
    };
    add("report.txt", build_signed_report(meta, findings, seed));
    add("report-plain.txt", build_companion(meta, findings));
    add("findings.csv", build_csv(findings));
    const std::string wigle = build_wigle_csv(findings, "CYD ESP32-2432S028");
    // WiGLE file only when it carries at least one data row.
    if (wigle.find("\n", wigle.find("\n") + 1) != std::string::npos &&
        wigle.size() > wigle.find("\n", wigle.find("\n") + 1) + 1)
        add("wigle.csv", wigle);
    add("map.kml", build_kml(meta, findings));
    return result;
}

} // namespace ctf
