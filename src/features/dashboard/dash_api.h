#pragma once

// Transport-independent HTTP API for the companion dashboard. The
// router takes a parsed request and returns a full response; the USB
// transport (dash_server.cpp) only moves bytes. Host tests drive this
// router directly, which is how the dashboard is exercised end to end
// without hardware.
//
// Routes:
//   GET  /                        dashboard page (embedded, gzipped)
//   GET  /api/state               device state + headline counts
//                                 (+ transport, dashboard_url and
//                                 clock-sync state, Wave 2-A)
//   POST /api/connect             silent clock-sync handshake (FA-3):
//                                 {host_time_unix_ms} — sent by the
//                                 page on load, no user action
//   GET  /api/timeline            unified timeline (filters: feature,
//                                 type, subject, skip, count)
//   GET  /api/record?id=N         one record + its evidence bundle list
//   GET  /api/live?after=N        live tail: records newer than N
//   GET  /api/export?format=json|csv|kml&safe=1
//                                 one archive member, standard format;
//                                 safe=1 applies Safe Export redaction
//   GET  /api/manifest?safe=1     hash manifest over the export set
//   GET  /api/export/corpus       Corpus Export — a DISTINCT action,
//                                 separate from Safe Export (adopted
//                                 Dec 24, 2026, 4:36 AM ET): patterns,
//                                 hashes and counts only; coordinates
//                                 dropped, peer IDs SHA-256 hashed.
//                                 Backed by Lane 1B's device-side
//                                 corpus primitive; the default action
//                                 refuses honestly (409) until bound
//   GET  /api/archive?safe=1      single ZIP archive: logs.json,
//                                 logs.csv, locations.kml (when any
//                                 record has coordinates) and
//                                 MANIFEST.sha256 over the members
//   GET  /api/update              update check (verified candidates only)
//   POST /api/update/apply        apply a verified update (kind in body)
//   POST /api/verify              verify signed-log integrity
//   GET  /api/export/bug-report   FA-4 Bug-Report Bundle: one ZIP
//                                 (manifest.json, redacted logs/,
//                                 state.json, versions.txt, screenshot
//                                 slot named missing when unavailable)
//   POST /api/packs/verdict/apply raw CTFPACK1 verdict pack body
//   POST /api/packs/verdict/rollback  restore retained previous pack
//   GET  /api/packs               definition packs + state
//   POST /api/packs/update        update definition packs
//   GET  /api/tuning              knob catalog + values read back from
//                                 the device store, profiles, per-feature
//                                 upload capability (dash_tuning.h)
//   POST /api/set                 {feature, knob, value} — one knob,
//                                 verified by device read-back (200 only
//                                 when the read-back matches)
//   POST /api/profile/apply       {name} — full tune set; 200 only when
//                                 every knob read back verified
//   POST /api/revert              {feature} — that feature's knobs back
//                                 to the recommended defaults, verified
//   GET  /api/assets?feature=F    stored uploads for a feature
//   POST /api/asset/upload        raw body; headers x-ctf-feature,
//                                 x-ctf-name — validate, verified-write
//   POST /api/asset/run           {feature, name} — M246 seam for .js;
//                                 honest status for load/deploy files
//   POST /api/asset/remove        {feature, name}
//   GET  /api/asset/export?feature=F&name=N
//                                 the stored file's bytes (share/import
//                                 rides the same flow as upload)
//   POST /api/wipe                wipe stored data; requires the
//                                 press-and-hold proof header
//                                 "x-ctf-hold-ms: 3000" (the UI's hold
//                                 fills for exactly kWipeHoldMs)

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/dashboard/dash_logic.h"
#include "features/dashboard/dash_log.h"
#include "features/dashboard/dash_redact.h"
#include "features/platform/observation_record.h"

namespace ctf {
namespace dash {

struct HttpRequest {
    std::string method;                     // "GET" / "POST"
    std::string path;                       // no query string
    std::vector<std::pair<std::string, std::string>> query;
    std::vector<std::pair<std::string, std::string>> headers;  // lowercased names
    std::string body;
    const std::string *query_get(const std::string &k) const;
    const std::string *header_get(const std::string &k) const;
};

struct HttpResponse {
    int status = 200;
    std::string content_type = "application/json";
    std::string content_encoding;           // "gzip" for the page
    std::string body;
};

// Device actions the dashboard triggers. The default implementation
// (dash_api.cpp) works against the stub log source and reports
// honestly what it cannot do yet; device glue overrides the pieces
// Lane 1 / the update path own when they land.
struct ActionResult {
    bool ok = false;
    std::string message;   // plain-language outcome, shown in the UI
};

class DashActions {
public:
    virtual ~DashActions() = default;
    virtual UpdateStatus check_updates() = 0;
    virtual ActionResult apply_update(const std::string &kind) = 0;
    virtual ActionResult verify_integrity() = 0;
    virtual ActionResult update_packs() = 0;
    virtual ActionResult wipe() = 0;
    // Corpus Export (dash_corpus.h contract). On success `out_json`
    // holds the corpus document. The device-side primitive is Lane
    // 1B's; the default implementation refuses honestly until the
    // primitive is bound in by device glue.
    virtual ActionResult corpus_export(std::string &out_json) = 0;
    // FA-4 Bug-Report Bundle (dash_bugreport.h): its own Safe
    // Export-family action. Default (dash_api.cpp) builds it from the
    // log source + own set + device state; device glue may override.
    virtual ActionResult bug_report(std::string &out_zip);
    // FA-1 verdict pack apply/rollback (dash_packs.h): raw CTFPACK1
    // bytes in; the global VerdictPackStore is the default target.
    virtual ActionResult verdict_pack_apply(const std::string &pack_bytes);
    virtual ActionResult verdict_pack_rollback();
    // Definition packs: name, version, state ("current"/"update").
    struct Pack {
        std::string name;
        std::string version;
        std::string state;
    };
    virtual std::vector<Pack> packs() = 0;
    virtual OwnSet own_set() = 0;
    // DC-3 (G4): the device's own Sentry-label corpus, for the tuning
    // panel's display-only label stats. Default: no corpus bound, so
    // stats are absent from /api/tuning — never zero-filled, never
    // estimated. Device glue overrides with the ObservationStore's
    // SentryLabel records.
    virtual std::vector<ObservationRecord> sentry_label_records() {
        return {};
    }
};

DashActions &dash_actions();
void dash_set_actions(DashActions *a);  // device glue / tests

HttpResponse dash_handle_request(const HttpRequest &req);

// Embedded dashboard page (generated: dash_assets.h).
const uint8_t *dash_page_data();
std::size_t dash_page_size();      // gzipped bytes = the flash cost
std::size_t dash_page_raw_size();  // uncompressed page size

} // namespace dash
} // namespace ctf
