#pragma once

// Corpus Export — a DISTINCT dashboard action, adopted by Joshua on
// Dec 24, 2026 (4:36 AM ET) from the logging-for-improvement analysis.
// It is not Safe Export and is never presented as a variant of it:
//   * Safe Export = a share-ready copy of the user's own logs, with the
//     user's own devices, networks and location stripped.
//   * Corpus Export = the community definition-pack feedstock. It
//     carries patterns, hashes and counts ONLY.
//
// The corpus contract — what an export may contain, and nothing else:
//   * one entry per (source feature, record type, subject) group;
//   * the subject (peer/device/network id) appears ONLY as the SHA-256
//     hash of its id form — raw peer IDs never leave the device in a
//     corpus export;
//   * the count of records in the group;
//   * NO coordinates (dropped outright, never fuzzed), NO summaries,
//     NO evidence references, NO per-record timestamps — the only
//     timestamp is the export header's own.
//
// Lane 1B owns the device-side corpus primitive (built on Lane 1's
// platform log store / observation records). This header is the
// dashboard-side reference implementation of the contract, coded
// against the dashboard's log-source interface; the API's default
// corpus action stays an honest stub until Lane 1B's primitive is
// bound in by device glue (see dash_api.cpp).

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/dashboard/dash_log.h"

namespace ctf {
namespace dash {

struct CorpusEntry {
    std::string feature;       // source feature, e.g. "sentry"
    std::string type;          // record type name, e.g. "detection"
    std::string subject_hash;  // sha256 hex (64 chars) of the subject id form
    uint32_t count = 0;        // records aggregated into this group
};

// Aggregate log records into corpus entries. Only feature, type and
// subject are read from each record; coordinates, summaries and
// evidence are never touched, so they cannot leak into the output.
std::vector<CorpusEntry> corpus_build(const std::vector<LogRecord> &records);

// Stable JSON document for the entries: sorted by
// (feature, type, subject_hash), under a header that states the
// contract in plain words.
std::string corpus_to_json(const std::vector<CorpusEntry> &entries);

} // namespace dash
} // namespace ctf
