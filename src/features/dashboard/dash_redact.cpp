#include "features/dashboard/dash_redact.h"

#include <cctype>

namespace ctf {
namespace dash {

std::string mac_normalize(const std::string &in) {
    std::string hex;
    for (char c : in) {
        if (c == ':' || c == '-' || c == '.' || c == ' ') continue;
        if (!std::isxdigit(static_cast<unsigned char>(c))) return "";
        hex.push_back(static_cast<char>(
            std::tolower(static_cast<unsigned char>(c))));
    }
    return hex.size() == 12 ? hex : "";
}

bool subject_is_own(const std::string &subject, const OwnSet &own) {
    for (const auto &s : own.ssids) {
        if (subject == s) return true;
    }
    std::string norm = mac_normalize(subject);
    if (norm.empty()) return false;
    for (const auto &m : own.macs) {
        if (mac_normalize(m) == norm) return true;
    }
    return false;
}

RedactResult redact_records(const std::vector<LogRecord> &in,
                            const OwnSet &own) {
    RedactResult res;
    for (const auto &r : in) {
        if (subject_is_own(r.subject, own)) {
            ++res.dropped;
            continue;
        }
        LogRecord copy = r;
        if (copy.has_coords) {
            copy.has_coords = false;
            copy.lat = 0.0;
            copy.lon = 0.0;
            ++res.coords_stripped;
        }
        res.records.push_back(std::move(copy));
    }
    return res;
}

} // namespace dash
} // namespace ctf
