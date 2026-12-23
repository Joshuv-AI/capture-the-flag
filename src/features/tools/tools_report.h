#pragma once

// Findings log store + signed reporting + export (Lane 4 platform).
//
// This is the data layer behind the Signed Logs screen (S19) and the
// export surface (M58/M8 logs, M59 GPS tags, M112 format interop).
// Behavior is fixed by docs/FUNCTIONAL-TEST-CASES.md gap #13 DECIDED:
//
//   Report layout, in order:
//     (1) header — report ID, device ID, firmware version,
//         definition-pack versions, generation timestamp, place
//         name (or "no place");
//     (2) summary — counts by category (devices seen, alerts,
//         watchlist hits, posture grades issued);
//     (3) one row per finding — timestamp, place, category, device
//         identity, verdict in plain language, GPS coordinates or
//         the literal "no fix";
//     (4) signature block — Ed25519 signature over the canonical
//         log + the device public-key fingerprint.
//   The plain-language companion carries the same findings in
//   sentence form, same order. CSV carries the finding rows as
//   columns in the same field order. KML carries one point per
//   finding that has a fix; unlocated findings are counted in the
//   KML header comment. NO GPS FIX NEVER BLOCKS AN EXPORT, and
//   coordinates are never invented or back-filled.
//
// Every file the export claims to have produced went through
// verified_write (M111): written, re-read, size + SHA-256 compared.
// A file that fails verification is reported as failed in the
// ExportResult — never silently, never as success (FT-72/FT-73).

#include <cstdint>
#include <string>
#include <vector>

#include "tools_storage.h"

namespace ctf {

constexpr const char *kFirmwareVersion = "0.1.0-dev";
constexpr const char *kLogPath = "/logs/findings.log";
constexpr const char *kExportDir = "/exports";

struct Finding {
    uint32_t ts = 0;             // unix seconds
    std::string place;           // place name; "" = no place
    std::string category;        // "wifi", "ble", "alert", "watchlist",
                                 // "posture", ... (summary counts these)
    std::string identity;        // device identity as recorded (name/MAC/...)
    std::string verdict;         // plain-language verdict
    bool has_fix = false;
    double lat = 0, lon = 0;     // valid only when has_fix
};

// Canonical one-line serialization of a finding (the log line and
// the unit the signature covers). Fields are tab-separated with
// backslash escaping, so the canonical form is unambiguous.
std::string finding_canonical(const Finding &f);
bool finding_parse(const std::string &line, Finding &out);

// ---- log store (append-only file on Storage) ----
// Appends are verified writes of the whole log at this scale: the
// log is rewritten and verified, so a "logged" result always means
// the bytes are on the card (M111). Returns kNone only then.
StorageProblem log_append(Storage &st, const Finding &f);
bool log_read_all(Storage &st, std::vector<Finding> &out);
std::size_t log_count(Storage &st);

// ---- report building ----
struct PackVersion {
    std::string name;
    std::string version;
};
struct ReportMeta {
    std::string report_id;       // caller-supplied or make_report_id()
    uint32_t generated_ts = 0;
    std::string place;           // report place; "" -> "no place"
    std::vector<PackVersion> packs;
};
std::string make_report_id(uint32_t ts, std::size_t finding_count);

// The canonical log the signature covers: canonical finding lines
// joined with '\n', in log order.
std::string canonical_log(const std::vector<Finding> &findings);

// Full signed report text (header/summary/rows/signature block).
// seed = device identity seed (tools_identity). The signature in the
// block covers canonical_log(findings).
std::string build_signed_report(const ReportMeta &meta,
                                const std::vector<Finding> &findings,
                                const uint8_t seed[32]);
// Plain-language companion: same findings, sentence form, same order.
std::string build_companion(const ReportMeta &meta,
                            const std::vector<Finding> &findings);
// Findings CSV: same field order as the report rows.
std::string build_csv(const std::vector<Finding> &findings);
// WiGLE-format CSV (M112 interop): WigleWifi-1.6 header; only
// findings whose category is "wifi" and whose identity parses as a
// MAC appear (WiGLE rows are per-AP). Empty result = header only.
std::string build_wigle_csv(const std::vector<Finding> &findings,
                            const std::string &device_model);
// KML: one Point per finding WITH a fix; header comment counts the
// unlocated findings. No-fix findings never appear as points.
std::string build_kml(const ReportMeta &meta,
                      const std::vector<Finding> &findings);

// Verify a signed report produced by build_signed_report: re-derive
// the canonical log from the report's own rows and check the
// Ed25519 signature under the given public key. Used by the host
// verifier path and the on-device self-check.
bool report_verify(const std::string &report_text, const uint8_t pub[32]);

// ---- export flow ----
// Writes report (.txt), companion (.txt), findings (.csv),
// WiGLE (.csv, only when it has data rows), and map (.kml) into
// kExportDir/<report_id>/, each via verified_write. Per-file results
// are reported individually; overall ok() only when every attempted
// file verified.
struct ExportFileResult {
    std::string name;
    StorageProblem problem = StorageProblem::kNone;
    uint64_t bytes = 0;
    bool ok() const { return problem == StorageProblem::kNone; }
};
struct ExportResult {
    std::vector<ExportFileResult> files;
    bool ok() const {
        if (files.empty()) return false;
        for (const auto &f : files) if (!f.ok()) return false;
        return true;
    }
};
ExportResult export_bundle(Storage &st, const ReportMeta &meta,
                           const std::vector<Finding> &findings,
                           const uint8_t seed[32]);

// ISO-8601 UTC timestamp ("2026-12-23T18:04:05Z") from unix seconds.
std::string iso8601_utc(uint32_t ts);

} // namespace ctf
