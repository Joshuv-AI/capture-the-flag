#pragma once

// Safe Export redaction (dashboard requirement 6, headline quick
// action): strips the user's own devices, networks, and location from
// an export so captures can be shared with the community.
//
// Rules:
//  - A record whose subject is one of the user's own devices or
//    networks is dropped entirely — a redacted subject line would
//    still leak that the device exists.
//  - Coordinates are stripped from every surviving record (the field
//    goes absent, per the coordinates rule — never replaced with a
//    fuzzed estimate presented as real).
//  - Evidence refs that name a dropped record's files are dropped
//    with it; refs are otherwise kept.
// The own-set comes from the device's own identity data (paired/own
// MACs, home SSIDs) — supplied by the caller from tools_identity /
// baseline storage; this module is pure matching logic.

#include <cstddef>
#include <string>
#include <vector>

#include "features/dashboard/dash_log.h"

namespace ctf {
namespace dash {

struct OwnSet {
    std::vector<std::string> macs;   // any case, ':' or '-' separated, or bare hex
    std::vector<std::string> ssids;  // exact match
    bool empty() const { return macs.empty() && ssids.empty(); }
};

// Normalizes a MAC-ish string to 12 lowercase hex chars; returns ""
// when the input is not MAC-shaped.
std::string mac_normalize(const std::string &in);

bool subject_is_own(const std::string &subject, const OwnSet &own);

struct RedactResult {
    std::vector<LogRecord> records;  // survivors, coordinates stripped
    std::size_t dropped = 0;         // records removed as the user's own
    std::size_t coords_stripped = 0; // surviving records that lost coords
};

RedactResult redact_records(const std::vector<LogRecord> &in,
                            const OwnSet &own);

} // namespace dash
} // namespace ctf
