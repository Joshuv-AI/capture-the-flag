#include "features/dashboard/dash_api.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "features/dashboard/dash_assets.h"
#include "features/dashboard/dash_clock.h"
#include "features/dashboard/dash_export.h"
#include "features/dashboard/dash_agent.h"
#include "features/dashboard/dash_server.h"
#include "features/dashboard/dash_transport.h"
#include "features/dashboard/dash_tuning.h"
#include "features/dashboard/dash_bugreport.h"
#include "features/dashboard/dash_firstrun.h"
#include "features/dashboard/dash_packs.h"
#include "features/dashboard/dash_update.h"

namespace ctf {
namespace dash {

const uint8_t *dash_page_data() { return DASH_PAGE_GZIP; }
std::size_t dash_page_size() { return sizeof(DASH_PAGE_GZIP); }
std::size_t dash_page_raw_size() { return DASH_PAGE_RAW_SIZE; }

// ---- request helpers --------------------------------------------------

const std::string *HttpRequest::query_get(const std::string &k) const {
    for (const auto &kv : query)
        if (kv.first == k) return &kv.second;
    return nullptr;
}

const std::string *HttpRequest::header_get(const std::string &k) const {
    for (const auto &kv : headers)
        if (kv.first == k) return &kv.second;
    return nullptr;
}

// ---- JSON writing ------------------------------------------------------

static void jesc(const std::string &in, std::string &out) {
    for (char c : in) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += c;
                }
        }
    }
}

static std::string jstr(const std::string &in) {
    std::string out = "\"";
    jesc(in, out);
    out += "\"";
    return out;
}

static std::string record_json(const LogRecord &r) {
    std::string out = "{\"id\":";
    out += std::to_string(r.id);
    out += ",\"ts\":";
    out += std::to_string(r.ts_unix);
    out += ",\"type\":";
    out += jstr(rec_type_name(r.type));
    out += ",\"feature\":";
    out += jstr(r.feature);
    out += ",\"subject\":";
    out += jstr(r.subject);
    out += ",\"summary\":";
    out += jstr(r.summary);
    if (r.has_coords) {
        char buf[64];
        snprintf(buf, sizeof(buf), ",\"lat\":%.6f,\"lon\":%.6f", r.lat, r.lon);
        out += buf;
    }
    out += ",\"evidence\":[";
    for (std::size_t i = 0; i < r.evidence.size(); ++i) {
        if (i) out += ",";
        out += jstr(r.evidence[i]);
    }
    out += "]}";
    return out;
}

static HttpResponse json_response(int status, const std::string &body) {
    HttpResponse r;
    r.status = status;
    r.content_type = "application/json";
    r.body = body;
    return r;
}

static HttpResponse error_response(int status, const char *msg) {
    return json_response(status, "{\"error\":" + jstr(msg) + "}");
}

static long query_long(const HttpRequest &req, const char *k, long dflt) {
    const std::string *v = req.query_get(k);
    if (!v) return dflt;
    char *end = nullptr;
    long n = std::strtol(v->c_str(), &end, 10);
    return end == v->c_str() ? dflt : n;
}

// ---- FA-4 / FA-1 default actions ---------------------------------------
static void collect_all_fwd(std::vector<LogRecord> &out);
// Screenshot slot for the bundle rides the agent/dashboard framebuffer
// path (agent_screenshot); unbound/unpaired = honest missing, named in
// the manifest by build_bug_report.
namespace {
struct AgentShotSource : ScreenshotSource {
    bool capture_png(std::vector<uint8_t> &out, std::string &why) override {
        return agent_screenshot(out, why);
    }
};
AgentShotSource g_agent_shot;
} // namespace
ActionResult DashActions::bug_report(std::string &out_zip) {
    bugreport_set_screenshot_source(&g_agent_shot);
    std::vector<LogRecord> all; collect_all_fwd(all);
    DashDeviceState st; dash_device_state(st);
    BugReportState bs; bs.firmware_version = st.firmware_version; bs.board = "board";
    bs.sd_present = st.sd_present; bs.sd_logging = st.sd_logging; bs.internal_rotating = st.internal_rotating;
    CrashSource *crash = agent_crash_source(); if (crash) bs.last_reset_reason = crash->reset_reason();
    for (auto &pk : packs()) bs.pack_versions.push_back({pk.name, pk.version});
    if (verdict_pack_store().current().loaded)
        bs.pack_versions.push_back({kVerdictPackId, std::to_string(verdict_pack_store().current().version)});
    BugReportResult r = build_bug_report(all, own_set(), bs);
    out_zip = r.zip; return {r.ok, r.note};
}
ActionResult DashActions::verdict_pack_apply(const std::string &pack_bytes) {
    std::string why; auto res = verdict_pack_store().apply(
        reinterpret_cast<const uint8_t *>(pack_bytes.data()), pack_bytes.size(), why);
    return {res == VerdictApplyResult::kApplied, why.empty() ? std::string(verdict_apply_result_name(res)) : why};
}
ActionResult DashActions::verdict_pack_rollback() {
    std::string why; bool ok = verdict_pack_store().rollback(why);
    return {ok, ok ? std::string("rolled back to the retained previous verdict pack") : why};
}

// ---- default actions (stub-backed, honest) -----------------------------

class DefaultActions : public DashActions {
public:
    UpdateStatus check_updates() override {
        // No update source is reachable from the stub build: firmware
        // arrives over this USB connection as a verified image pushed
        // by the host flasher path, and no candidate store exists yet.
        // Report none rather than inventing one.
        return UpdateStatus{};
    }
    ActionResult apply_update(const std::string &) override {
        return {false, "No verified update is staged on this device."};
    }
    ActionResult verify_integrity() override {
        // Lane 1 owns the signed segments; until its store lands there
        // is nothing signed to check, and the dashboard says so.
        return {false, "Signed log store is not present yet — nothing to verify."};
    }
    ActionResult update_packs() override {
        return {false, "No definition pack source is configured yet."};
    }
    ActionResult wipe() override {
        // The stub store holds nothing persistent; Lane 1's wipe hooks
        // replace this. Reporting a wipe that cleared nothing real
        // would break the honesty rule, so this refuses plainly.
        return {false, "Wipe is unavailable until the log store is connected."};
    }
    ActionResult corpus_export(std::string &out_json) override {
        // STUB until Lane 1B's device-side corpus primitive lands.
        // The dashboard codes against the contract in dash_corpus.h;
        // device glue overrides this with the primitive when it
        // arrives. Emitting a corpus the device did not actually build
        // would break the honesty rule, so this refuses plainly.
        out_json.clear();
        return {false, "Corpus export is not available on this device yet — "
                       "it arrives with the on-device corpus builder."};
    }
    std::vector<Pack> packs() override { return {}; }
    OwnSet own_set() override { return OwnSet{}; }
};

static void collect_all_fwd(std::vector<LogRecord> &out);
static DefaultActions g_default_actions;
static DashActions *g_actions = &g_default_actions;

DashActions &dash_actions() { return *g_actions; }
void dash_set_actions(DashActions *a) { g_actions = a ? a : &g_default_actions; }

// ---- export set ---------------------------------------------------------

static void collect_all(std::vector<LogRecord> &out) {
    DashLogSource &src = dash_log_source();
    src.read_newest(0, src.total(), out);
}

static void collect_all_fwd(std::vector<LogRecord> &out) { collect_all(out); }
static std::vector<LogRecord> export_records(bool safe) {
    std::vector<LogRecord> all;
    collect_all(all);
    if (!safe) return all;
    return redact_records(all, dash_actions().own_set()).records;
}

// ---- routes --------------------------------------------------------------

static HttpResponse route_state(const HttpRequest &) {
    DashDeviceState st;
    dash_device_state(st);
    DashLogSource &src = dash_log_source();
    std::string out = "{";
    out += "\"firmware\":" + jstr(st.firmware_version);
    out += ",\"sd_present\":";
    out += st.sd_present ? "true" : "false";
    out += ",\"sd_logging\":";
    out += st.sd_logging ? "true" : "false";
    out += ",\"internal_rotating\":";
    out += st.internal_rotating ? "true" : "false";
    out += ",\"sd_total_bytes\":" + std::to_string(st.sd_total_bytes);
    out += ",\"sd_free_bytes\":" + std::to_string(st.sd_free_bytes);
    out += ",\"sentry_posture\":" + jstr(st.sentry_posture);
    out += ",\"sentry_coverage\":" + jstr(st.sentry_coverage);
    out += ",\"records_total\":" + std::to_string(src.total());
    out += ",\"records_today\":" + std::to_string(st.records_today);
    out += ",\"detections_today\":" + std::to_string(st.detections_today);
    out += ",\"agent_control\":" + std::string(agent_control_active() ? "true" : "false");
    // No agent_paused field: the FINAL-LOCKED agent-control spec
    // (Dec 24, 2026, 4:54 AM) abolished the paused state — touch does
    // not pause agent control and no resume exists (see dash_agent.h).
    // The Wave 2-B alignment removed agent_paused(); this field, a
    // pre-alignment leftover in route_state, goes with it.
    out += ",\"agent_contract_version\":" + jstr(agent_contract_version());
    // Multi-transport state (Wave 2-A): which route serves this
    // dashboard, the address the connect screen shows, and the
    // clock-sync state (FA-3 — synced or not, never a rewritten time).
    out += ",\"transport\":" + jstr(dash_transport_name(dash_active_transport()));
    out += ",\"transport_state\":" + jstr(dash_transport_state());
    out += ",\"dashboard_url\":" + jstr(dash_dashboard_url());
    out += ",\"clock_synced\":" + std::string(dash_clock_synced() ? "true" : "false");
    if (dash_clock_synced()) {
        out += ",\"clock_last_sync_host_ms\":" +
               std::to_string(dash_clock_last_sync().host_time_unix_ms);
    }
    out += "}";
    return json_response(200, out);
}

// Silent clock sync (FA-3 / requirement 9): the dashboard page POSTs
// {host_time_unix_ms} once on load — no user action, no response the
// UI surfaces. The reply is a bare acknowledgement for the wire log;
// the page ignores it. An implausible host time is refused (409) and
// the clock is left exactly as it was.
static HttpResponse route_connect(const HttpRequest &req) {
    uint64_t host_ms = 0;
    if (!dash_parse_host_time_ms(req.body, host_ms))
        return error_response(400, "missing host_time_unix_ms");
    ClockSyncMarker marker;
    if (!dash_clock_sync_apply(host_ms, marker))
        return error_response(409, "host time implausible — clock unchanged");
    std::string out = "{\"ok\":true,\"clock_synced\":true";
    out += ",\"pre_sync_device_unix_s\":" +
           std::to_string(marker.pre_sync_device_unix_s);
    out += ",\"backward_step\":" +
           std::string(marker.backward_step ? "true" : "false");
    out += "}";
    return json_response(200, out);
}

static HttpResponse route_timeline(const HttpRequest &req) {
    long skip = query_long(req, "skip", 0);
    long count = query_long(req, "count", 100);
    if (skip < 0) skip = 0;
    if (count < 1) count = 1;
    if (count > 500) count = 500;
    TimelineFilter f;
    if (const std::string *v = req.query_get("feature")) f.feature = *v;
    if (const std::string *v = req.query_get("type")) f.type = *v;
    if (const std::string *v = req.query_get("subject")) f.subject = *v;
    // Filtering happens over a window larger than the page so a
    // filtered view still fills: pull the whole store when a filter is
    // set (stores are rotation-capped by design), else just the page.
    std::vector<LogRecord> page;
    DashLogSource &src = dash_log_source();
    bool filtered = !f.feature.empty() || !f.type.empty() || !f.subject.empty();
    if (filtered) {
        std::vector<LogRecord> all;
        src.read_newest(0, src.total(), all);
        std::vector<LogRecord> kept;
        timeline_filter(all, f, kept);
        for (std::size_t i = static_cast<std::size_t>(skip);
             i < kept.size() && page.size() < static_cast<std::size_t>(count);
             ++i)
            page.push_back(kept[i]);
    } else {
        src.read_newest(static_cast<std::size_t>(skip),
                        static_cast<std::size_t>(count), page);
    }
    std::string out = "{\"records\":[";
    for (std::size_t i = 0; i < page.size(); ++i) {
        if (i) out += ",";
        out += record_json(page[i]);
    }
    out += "]}";
    return json_response(200, out);
}

static HttpResponse route_record(const HttpRequest &req) {
    long id = query_long(req, "id", -1);
    if (id < 0) return error_response(400, "missing id");
    LogRecord r;
    if (!dash_log_source().read_by_id(static_cast<uint64_t>(id), r))
        return error_response(404, "record not found");
    // The evidence bundle: the record plus the store paths it owns.
    // Bundle file bytes are pulled from the SD card / export archive;
    // the dashboard lists them with their owning record (provenance).
    return json_response(200, "{\"record\":" + record_json(r) + "}");
}

static HttpResponse route_live(const HttpRequest &req) {
    long after = query_long(req, "after", 0);
    if (after < 0) after = 0;
    std::vector<LogRecord> rows;
    // The live-tail cap is the dashboard.live_tail_max knob, read from
    // the device store on every poll — change the knob and the tail
    // length changes with it (the tuning behavioral-effect proof).
    const KnobDecl *tail = find_knob("dashboard", "live_tail_max");
    int32_t cap = 100;
    if (tail) {
        bool was_set = false;
        tuning_current(tuning_store(), *tail, cap, was_set);
    }
    dash_log_source().read_since(static_cast<uint64_t>(after),
                                 static_cast<std::size_t>(cap), rows);
    std::string out = "{\"records\":[";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i) out += ",";
        out += record_json(rows[i]);
    }
    out += "]}";
    return json_response(200, out);
}

static HttpResponse route_export(const HttpRequest &req) {
    const std::string *fmt = req.query_get("format");
    if (!fmt) return error_response(400, "missing format");
    bool safe = query_long(req, "safe", 0) != 0;
    std::vector<LogRecord> records = export_records(safe);
    HttpResponse r;
    if (*fmt == "json") {
        r.content_type = "application/json";
        r.body = records_to_json(records);
    } else if (*fmt == "csv") {
        r.content_type = "text/csv";
        r.body = records_to_csv(records);
    } else if (*fmt == "kml") {
        r.content_type = "application/vnd.google-earth.kml+xml";
        r.body = records_to_kml(records, "Capture The Flag export");
    } else {
        return error_response(400, "unknown format");
    }
    return r;
}

static HttpResponse route_corpus(const HttpRequest &) {
    std::string body;
    ActionResult a = dash_actions().corpus_export(body);
    if (!a.ok) return error_response(409, a.message.c_str());
    HttpResponse r;
    r.content_type = "application/json";
    r.body = body;
    return r;
}

static HttpResponse route_manifest(const HttpRequest &req) {
    bool safe = query_long(req, "safe", 0) != 0;
    std::vector<LogRecord> records = export_records(safe);
    std::string json = records_to_json(records);
    std::string csv = records_to_csv(records);
    std::string kml = records_to_kml(records, "Capture The Flag export");
    std::vector<ManifestEntry> entries = {
        {"logs.json", reinterpret_cast<const uint8_t *>(json.data()), json.size()},
        {"logs.csv", reinterpret_cast<const uint8_t *>(csv.data()), csv.size()},
        {"locations.kml", reinterpret_cast<const uint8_t *>(kml.data()), kml.size()},
    };
    HttpResponse r;
    r.content_type = "text/plain";
    r.body = hash_manifest(entries);
    return r;
}

static std::string body_field(const std::string &body, const char *key);
static HttpResponse action_response(const ActionResult &a);

static HttpResponse route_update(const HttpRequest &) {
    UpdateStatus s = dash_actions().check_updates();
    std::string out = "{\"available\":[";
    bool first = true;
    for (const auto &c : s.available) {
        if (!c.verified) continue;  // never offer an unverified image
        if (!first) out += ",";
        first = false;
        out += "{\"kind\":";
        out += jstr(c.kind);
        out += ",\"version\":";
        out += jstr(c.version);
        out += ",\"notes\":";
        out += jstr(c.notes);
        // DC-4 (G7): EVERY verified candidate shows its own multi-line
        // release notes pre-apply, not only candidate[0]'s summary.
        // Unverified candidates never reach this list, so their notes
        // are never rendered.
        out += ",\"release_notes\":";
        out += jstr(c.release_notes);
        out += ",\"size_bytes\":";
        out += std::to_string(c.size_bytes);
        out += "}";
    }
    out += "],\"unverified_count\":";
    out += std::to_string(s.unverified_count);
    // DC-4: the persisted last-applied record ("Last updated" line).
    out += ",\"last_applied\":";
    out += dash_last_applied_json();
    out += "}";
    return json_response(200, out);
}

static HttpResponse route_update_apply(const HttpRequest &req) {
    std::string kind = body_field(req.body, "kind");
    // Capture the verified candidate BEFORE applying, so its own
    // notes are what the last-applied record keeps.
    UpdateStatus s = dash_actions().check_updates();
    const UpdateCandidate *cand = nullptr;
    for (const auto &c : s.available)
        if (c.verified && kind == c.kind) cand = &c;
    ActionResult a = dash_actions().apply_update(kind);
    if (a.ok && cand) {
        dash_record_applied(cand->kind, cand->version, cand->release_notes,
                            dash_apply_now(), dash_apply_clock_synced());
    }
    return action_response(a);
}

static HttpResponse action_response(const ActionResult &a) {
    std::string out = "{\"ok\":";
    out += a.ok ? "true" : "false";
    out += ",\"message\":";
    out += jstr(a.message);
    out += "}";
    return json_response(a.ok ? 200 : 409, out);
}

static std::string body_field(const std::string &body, const char *key) {
    // Minimal flat-JSON field read for the one field POST bodies carry.
    std::string needle = "\"";
    needle += key;
    needle += "\"";
    std::size_t p = body.find(needle);
    if (p == std::string::npos) return "";
    p = body.find(':', p + needle.size());
    if (p == std::string::npos) return "";
    p = body.find('"', p);
    if (p == std::string::npos) return "";
    std::size_t e = body.find('"', p + 1);
    if (e == std::string::npos) return "";
    return body.substr(p + 1, e - p - 1);
}

static long body_long(const std::string &body, const char *key, long dflt,
                      bool &found) {
    std::string needle = "\"";
    needle += key;
    needle += "\"";
    std::size_t p = body.find(needle);
    found = false;
    if (p == std::string::npos) return dflt;
    p = body.find(':', p + needle.size());
    if (p == std::string::npos) return dflt;
    char *end = nullptr;
    long v = std::strtol(body.c_str() + p + 1, &end, 10);
    if (end == body.c_str() + p + 1) return dflt;
    found = true;
    return v;
}

// ---- agent control / bench automation (dash_agent.h) --------------------
// All routes except pair require an active pairing (the handlers gate
// on it); destructive actions have no agent route at all. There is
// NO resume route and no paused field: touch does not pause agent
// control (locked spec 7c, Dec 24, 2026, 4:54 AM ET).

static HttpResponse route_agent_pair(const HttpRequest &req) {
    std::string token = body_field(req.body, "token");
    bool fm = false, fn = false;
    long major = body_long(req.body, "contract_major", -1, fm);
    long minor = body_long(req.body, "contract_minor", 0, fn);
    if (!fm) {
        // No version declared: report the device's version plainly
        // instead of guessing at the client's contract.
        std::string msg = "contract version not declared: this device speaks "
                          "contract " +
                          agent_contract_version() +
                          "; declare contract_major/contract_minor at pairing";
        return error_response(409, msg.c_str());
    }
    PairResult r = agent_pair_negotiate(token, static_cast<int>(major),
                                        static_cast<int>(minor));
    if (r.status == PairStatus::kVersionMismatch)
        return error_response(409, r.message.c_str());
    if (r.status != PairStatus::kPaired)
        return error_response(403, r.message.c_str());
    std::string out = "{\"ok\":true,\"contract_version\":";
    out += jstr(agent_contract_version());
    out += ",\"negotiated_version\":\"" +
           std::to_string(r.negotiated_major) + "." +
           std::to_string(r.negotiated_minor) + "\"";
    out += ",\"message\":" + jstr(r.message);
    out += ",\"capabilities\":" + agent_capabilities_json() + "}";
    return json_response(200, out);
}

static HttpResponse route_agent_state(const HttpRequest &) {
    std::string out = "{\"paired\":";
    out += agent_paired() ? "true" : "false";
    out += ",\"active\":";
    out += agent_control_active() ? "true" : "false";
    out += ",\"contract_version\":" + jstr(agent_contract_version());
    out += "}";
    return json_response(200, out);
}

static HttpResponse route_agent_capabilities(const HttpRequest &) {
    if (!agent_paired()) return error_response(403, "agent control is not paired");
    return json_response(200, agent_capabilities_json());
}

static HttpResponse route_agent_events(const HttpRequest &req) {
    if (!agent_paired()) return error_response(403, "agent control is not paired");
    long after = query_long(req, "after", 0);
    if (after < 0) after = 0;
    std::vector<StateEvent> events =
        agent_state_events(static_cast<uint64_t>(after));
    std::string out = "{\"events\":[";
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (i) out += ",";
        out += "{\"seq\":" + std::to_string(events[i].seq);
        out += ",\"event\":" + events[i].json + "}";
    }
    out += "]}";
    return json_response(200, out);
}

static HttpResponse route_agent_screenshot_delta(const HttpRequest &) {
    std::string out, why;
    if (!agent_screenshot_delta(out, why)) return error_response(409, why.c_str());
    return json_response(200, out);
}

static HttpResponse route_agent_input(const HttpRequest &req) {
    std::string kind = body_field(req.body, "kind");
    bool f1 = false, f2 = false;
    InputResult r;
    if (kind == "tap_xy") {
        long x = body_long(req.body, "x", -1, f1);
        long y = body_long(req.body, "y", -1, f2);
        r = agent_input_tap(static_cast<int32_t>(x), static_cast<int32_t>(y));
    } else if (kind == "key") {
        r = agent_input_key(body_field(req.body, "key"));
    } else {
        r = agent_input_semantic(body_field(req.body, "action"),
                                 body_field(req.body, "target"));
    }
    std::string out = "{\"ok\":" + std::string(r.ok ? "true" : "false");
    out += ",\"message\":" + jstr(r.message) + "}";
    return json_response(r.ok ? 200 : 409, out);
}

static HttpResponse route_agent_batch(const HttpRequest &req) {
    // Minimal array-of-flat-objects parse: each {...} inside "steps".
    std::vector<BatchStep> steps;
    std::size_t p = req.body.find("\"steps\"");
    if (p != std::string::npos) {
        p = req.body.find('[', p);
        while (p != std::string::npos) {
            std::size_t open = req.body.find('{', p);
            if (open == std::string::npos) break;
            std::size_t close = req.body.find('}', open);
            if (close == std::string::npos) break;
            std::string obj = req.body.substr(open, close - open + 1);
            BatchStep s;
            s.kind = body_field(obj, "kind");
            s.feature = body_field(obj, "feature");
            s.knob = body_field(obj, "knob");
            s.target = body_field(obj, "target");
            s.action = body_field(obj, "action");
            s.key_name = body_field(obj, "key");
            s.expect_screen = body_field(obj, "expect_screen");
            s.expect_present = body_field(obj, "expect_present");
            s.expect_absent = body_field(obj, "expect_absent");
            bool f = false;
            s.value = static_cast<int32_t>(body_long(obj, "value", 0, f));
            s.x = static_cast<int32_t>(body_long(obj, "x", 0, f));
            s.y = static_cast<int32_t>(body_long(obj, "y", 0, f));
            s.wait_ms = static_cast<int32_t>(body_long(obj, "wait_ms", 0, f));
            steps.push_back(s);
            p = close + 1;
            if (req.body.find(']', p) < req.body.find('{', p)) break;
        }
    }
    if (steps.empty()) return error_response(400, "no steps in batch");
    // Sequence header policy: "on_failure":"continue" runs past a
    // failed step/assertion; anything else is the stop policy.
    bool stop_on_failure = body_field(req.body, "on_failure") != "continue";
    std::vector<BatchTraceEntry> trace = agent_run_batch(steps, stop_on_failure);
    std::string out = "{\"contract_version\":" + jstr(agent_contract_version());
    out += ",\"trace\":[";
    bool all_ok = true;
    for (std::size_t i = 0; i < trace.size(); ++i) {
        if (i) out += ",";
        if (!trace[i].ok) all_ok = false;
        out += "{\"index\":" + std::to_string(trace[i].index);
        out += ",\"kind\":" + jstr(trace[i].kind);
        out += ",\"ok\":" + std::string(trace[i].ok ? "true" : "false");
        out += ",\"detail\":" + jstr(trace[i].detail);
        if (!trace[i].state_json.empty())
            out += ",\"state\":" + trace[i].state_json;
        if (trace[i].screenshot_bytes)
            out += ",\"screenshot_bytes\":" +
                   std::to_string(trace[i].screenshot_bytes);
        out += "}";
    }
    out += "],\"completed\":" + std::to_string(trace.size());
    out += ",\"total\":" + std::to_string(steps.size()) + "}";
    return json_response(all_ok && trace.size() == steps.size() ? 200 : 409, out);
}

static HttpResponse route_agent_ui(const HttpRequest &) {
    std::string out, why;
    if (!agent_ui_state(out, why)) return error_response(409, why.c_str());
    return json_response(200, out);
}

static HttpResponse route_agent_screenshot(const HttpRequest &) {
    std::vector<uint8_t> png;
    std::string why;
    if (!agent_screenshot(png, why)) return error_response(409, why.c_str());
    HttpResponse r;
    r.content_type = "image/png";
    r.body.assign(reinterpret_cast<const char *>(png.data()), png.size());
    return r;
}

static HttpResponse route_agent_telemetry(const HttpRequest &req) {
    if (!agent_paired()) return error_response(403, "agent control is not paired");
    long after = query_long(req, "after", 0);
    if (after < 0) after = 0;
    std::vector<LogRecord> rows;
    dash_log_source().read_since(static_cast<uint64_t>(after), 200, rows);
    std::string out = "{\"events\":[";
    for (std::size_t i = 0; i < rows.size(); ++i) {
        if (i) out += ",";
        out += record_json(rows[i]);
    }
    out += "],\"console\":[";
    std::vector<std::string> lines;
    agent_console_source().console_lines(lines);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (i) out += ",";
        out += jstr(lines[i]);
    }
    out += "],\"crash\":";
    CrashSource *crash = agent_crash_source();
    std::string summary;
    if (crash && crash->last_crash(summary)) {
        out += jstr(summary);
    } else {
        out += "null";
    }
    out += ",\"reset_reason\":";
    out += crash ? jstr(crash->reset_reason())
                 : jstr("not available on this build");
    out += "}";
    return json_response(200, out);
}

static HttpResponse route_agent_reset(const HttpRequest &) {
    InputResult r = agent_reset();
    std::string out = "{\"ok\":" + std::string(r.ok ? "true" : "false");
    out += ",\"message\":" + jstr(r.message) + "}";
    return json_response(r.ok ? 200 : 409, out);
}

// ---- tuning: knobs, profiles, uploads (dash_tuning.h) -------------------
// Every write path here returns the device's read-back state, never the
// request echo: a knob shows as applied only when tuning_set_knob /
// tuning_apply_profile verified it against the store (Joshua's
// acceptance gate, Dec 24, 2026, 4:41 AM ET).

static std::string report_json(const ProfileReport &rep) {
    std::string out = "{\"ok\":";
    out += rep.ok ? "true" : "false";
    out += ",\"verified\":" + std::to_string(rep.verified);
    out += ",\"total\":" + std::to_string(rep.total);
    out += ",\"active_profile\":" + jstr(rep.active_profile);
    out += ",\"failures\":[";
    for (std::size_t i = 0; i < rep.failures.size(); ++i) {
        if (i) out += ",";
        out += jstr(rep.failures[i]);
    }
    out += "]}";
    return out;
}

static HttpResponse route_tuning(const HttpRequest &) {
    std::string out = "{\"active_profile\":" + jstr(tuning_active_profile());
    out += ",\"knobs\":[";
    std::size_t nk;
    const KnobDecl *kd = knob_decls(nk);
    for (std::size_t i = 0; i < nk; ++i) {
        if (i) out += ",";
        int32_t cur = 0;
        bool was_set = false;
        tuning_current(tuning_store(), kd[i], cur, was_set);
        out += "{\"feature\":" + jstr(kd[i].feature);
        out += ",\"name\":" + jstr(kd[i].name);
        out += ",\"type\":\"" + std::string(kd[i].type == KnobType::kBool ? "bool" : "int") + "\"";
        out += ",\"min\":" + std::to_string(kd[i].min_v);
        out += ",\"max\":" + std::to_string(kd[i].max_v);
        out += ",\"recommended\":" + std::to_string(kd[i].recommended);
        out += ",\"current\":" + std::to_string(cur);
        out += ",\"is_set\":" + std::string(was_set ? "true" : "false");
        out += ",\"label\":" + jstr(kd[i].label);
        // DC-3 (G4): label stats alongside the knob declaration, for
        // knobs that declare a label scope. Absent (not zero-filled)
        // when the corpus holds no records in the knob's scope.
        if (kd[i].label_class) {
            SentryLabelStats ls;
            if (sentry_label_stats_for(dash_actions().sentry_label_records(),
                                       kd[i].label_class, ls)) {
                out += ",\"label_stats\":{\"class\":" + jstr(ls.det_class);
                out += ",\"confirmed\":" + std::to_string(ls.confirmed);
                out += ",\"false_alarm\":" + std::to_string(ls.false_alarm);
                out += ",\"expected_device\":" +
                       std::to_string(ls.expected_device);
                out += ",\"unlabeled\":" + std::to_string(ls.unlabeled);
                out += ",\"labeled\":" + std::to_string(ls.labeled());
                out += ",\"window_days\":" + std::to_string(ls.window_days);
                out += ",\"false_alarm_rate\":";
                if (ls.has_rate) {
                    char rb[16];
                    snprintf(rb, sizeof(rb), "%.3f",
                             ls.false_alarm_rate_milli / 1000.0);
                    out += rb;
                } else {
                    out += "null";  // panel shows "not enough labels yet"
                }
                out += "}";
            }
        }
        out += "}";
    }
    out += "],\"profiles\":[";
    std::size_t np;
    const ProfileDecl *pd = profile_decls(np);
    for (std::size_t i = 0; i < np; ++i) {
        if (i) out += ",";
        out += "{\"name\":" + jstr(pd[i].name) + ",\"blurb\":" + jstr(pd[i].blurb) + "}";
    }
    out += "],\"features\":[";
    std::size_t nf;
    const FeatureAssets *fa = feature_assets(nf);
    for (std::size_t i = 0; i < nf; ++i) {
        if (i) out += ",";
        out += "{\"feature\":" + jstr(fa[i].feature);
        out += ",\"accepts\":" + std::string(fa[i].accepts ? "true" : "false");
        if (!fa[i].accepts && fa[i].no_accept_reason)
            out += ",\"reason\":" + jstr(fa[i].no_accept_reason);
        out += ",\"formats\":[";
        for (std::size_t j = 0; j < fa[i].count; ++j) {
            if (j) out += ",";
            out += "{\"ext\":" + jstr(fa[i].formats[j].ext);
            out += ",\"action\":\"" + std::string(asset_action_name(fa[i].formats[j].action)) + "\"";
            out += ",\"max_bytes\":" + std::to_string(fa[i].formats[j].max_bytes);
            out += ",\"note\":" + jstr(fa[i].formats[j].note) + "}";
        }
        out += "]}";
    }
    out += "]}";
    return json_response(200, out);
}

static HttpResponse route_set(const HttpRequest &req) {
    std::string feature = body_field(req.body, "feature");
    std::string name = body_field(req.body, "knob");
    bool found = false;
    long value = body_long(req.body, "value", 0, found);
    if (feature.empty() || name.empty() || !found)
        return error_response(400, "feature, knob and value are required");
    SetResult s = tuning_set_knob(tuning_store(), feature, name,
                                  static_cast<int32_t>(value));
    std::string out = "{\"ok\":" + std::string(s.ok ? "true" : "false");
    out += ",\"verified\":" + std::string(s.verified ? "true" : "false");
    out += ",\"readback\":" + std::to_string(s.readback);
    out += ",\"message\":" + jstr(s.message) + "}";
    return json_response(s.ok ? 200 : 409, out);
}

static HttpResponse route_profile_apply(const HttpRequest &req) {
    std::string name = body_field(req.body, "name");
    if (name.empty()) return error_response(400, "profile name is required");
    ProfileReport rep = tuning_apply_profile(tuning_store(), name);
    return json_response(rep.ok ? 200 : 409, report_json(rep));
}

static HttpResponse route_revert(const HttpRequest &req) {
    std::string feature = body_field(req.body, "feature");
    if (feature.empty()) return error_response(400, "feature is required");
    ProfileReport rep = tuning_revert_feature(tuning_store(), feature);
    return json_response(rep.ok ? 200 : 409, report_json(rep));
}

static HttpResponse route_assets(const HttpRequest &req) {
    const std::string *f = req.query_get("feature");
    if (!f) return error_response(400, "feature is required");
    std::vector<StoredAsset> items;
    tuning_assets().list(*f, items);
    std::string out = "{\"assets\":[";
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i) out += ",";
        out += "{\"name\":" + jstr(items[i].name);
        out += ",\"ext\":" + jstr(items[i].ext);
        out += ",\"action\":\"" + std::string(asset_action_name(items[i].action)) + "\"";
        out += ",\"size\":" + std::to_string(items[i].size);
        out += ",\"sha256\":" + jstr(items[i].sha256);
        out += ",\"last_run\":" + jstr(items[i].last_run) + "}";
    }
    out += "]}";
    return json_response(200, out);
}

static HttpResponse route_asset_upload(const HttpRequest &req) {
    const std::string *feature = req.header_get("x-ctf-feature");
    const std::string *name = req.header_get("x-ctf-name");
    if (!feature || !name)
        return error_response(400, "x-ctf-feature and x-ctf-name headers are required");
    std::vector<uint8_t> bytes(req.body.begin(), req.body.end());
    UploadResult u = tuning_assets().upload(*feature, *name, bytes);
    if (!u.ok) return error_response(409, u.message.c_str());
    std::string out = "{\"ok\":true,\"message\":" + jstr(u.message);
    out += ",\"sha256\":" + jstr(u.asset.sha256);
    out += ",\"size\":" + std::to_string(u.asset.size) + "}";
    return json_response(200, out);
}

static HttpResponse route_asset_run(const HttpRequest &req) {
    std::string feature = body_field(req.body, "feature");
    std::string name = body_field(req.body, "name");
    std::string status;
    bool ran = tuning_assets().run(feature, name, status);
    std::string out = "{\"ok\":" + std::string(ran ? "true" : "false");
    out += ",\"status\":" + jstr(status) + "}";
    return json_response(200, out);
}

static HttpResponse route_asset_remove(const HttpRequest &req) {
    std::string feature = body_field(req.body, "feature");
    std::string name = body_field(req.body, "name");
    if (!tuning_assets().remove(feature, name))
        return error_response(404, "no stored file with that name for that feature");
    return json_response(200, "{\"ok\":true,\"message\":\"Removed from the device.\"}");
}

static HttpResponse route_asset_export(const HttpRequest &req) {
    const std::string *f = req.query_get("feature");
    const std::string *n = req.query_get("name");
    if (!f || !n) return error_response(400, "feature and name are required");
    std::vector<uint8_t> bytes;
    if (!tuning_assets().export_bytes(*f, *n, bytes))
        return error_response(404, "no stored file with that name for that feature");
    HttpResponse r;
    r.content_type = "application/octet-stream";
    r.body.assign(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    return r;
}

static HttpResponse route_archive(const HttpRequest &req) {
    bool safe = query_long(req, "safe", 0) != 0;
    std::vector<LogRecord> records = export_records(safe);
    std::string json = records_to_json(records);
    std::string csv = records_to_csv(records);
    std::string kml = records_to_kml(records, "Capture The Flag export");
    std::vector<ManifestEntry> ment = {
        {"logs.json", reinterpret_cast<const uint8_t *>(json.data()), json.size()},
        {"logs.csv", reinterpret_cast<const uint8_t *>(csv.data()), csv.size()},
        {"locations.kml", reinterpret_cast<const uint8_t *>(kml.data()), kml.size()},
    };
    std::vector<ZipEntry> zip = {
        {"logs.json", json},
        {"logs.csv", csv},
        {"locations.kml", kml},
        {"MANIFEST.sha256", hash_manifest(ment)},
    };
    HttpResponse r;
    r.content_type = "application/zip";
    r.body = build_zip(zip);
    return r;
}

static HttpResponse route_bug_report(const HttpRequest &) {
    std::string zip; ActionResult a = dash_actions().bug_report(zip);
    if (!a.ok) return error_response(409, a.message.c_str());
    HttpResponse r; r.content_type = "application/zip"; r.body = zip; return r;
}
static HttpResponse route_packs(const HttpRequest &) {
    auto packs = dash_actions().packs();
    if (verdict_pack_store().current().loaded)
        packs.push_back({kVerdictPackId, std::to_string(verdict_pack_store().current().version), "current"});
    if (verdict_pack_store().has_previous())
        packs.push_back({std::string(kVerdictPackId) + " (previous, rollback target)",
                         std::to_string(verdict_pack_store().previous().version), "retained"});
    std::string out = "{\"packs\":[";
    for (std::size_t i = 0; i < packs.size(); ++i) {
        if (i) out += ",";
        out += "{\"name\":";
        out += jstr(packs[i].name);
        out += ",\"version\":";
        out += jstr(packs[i].version);
        out += ",\"state\":";
        out += jstr(packs[i].state);
        out += "}";
    }
    out += "]}";
    return json_response(200, out);
}

HttpResponse dash_handle_request(const HttpRequest &req) {
    const std::string &p = req.path;
    if (req.method == "GET" && (p == "/" || p == "/index.html")) {
        HttpResponse r;
        r.content_type = "text/html; charset=utf-8";
        r.content_encoding = "gzip";
        r.body.assign(reinterpret_cast<const char *>(dash_page_data()),
                      dash_page_size());
        return r;
    }
    if (req.method == "GET" && p == "/api/state") return route_state(req);
    if (req.method == "POST" && p == "/api/connect") return route_connect(req);
    if (req.method == "GET" && p == "/api/timeline") return route_timeline(req);
    if (req.method == "GET" && p == "/api/record") return route_record(req);
    if (req.method == "GET" && p == "/api/live") return route_live(req);
    if (req.method == "GET" && p == "/api/export/corpus") return route_corpus(req);
    if (req.method == "GET" && p == "/api/export/bug-report") return route_bug_report(req);
    if (req.method == "POST" && p == "/api/packs/verdict/apply")
        return action_response(dash_actions().verdict_pack_apply(req.body));
    if (req.method == "POST" && p == "/api/packs/verdict/rollback")
        return action_response(dash_actions().verdict_pack_rollback());
    if (req.method == "GET" && p == "/api/export") return route_export(req);
    if (req.method == "GET" && p == "/api/manifest") return route_manifest(req);
    if (req.method == "GET" && p == "/api/archive") return route_archive(req);
    if (p.rfind("/api/firstrun", 0) == 0) return dash_firstrun_handle(req);
    if (req.method == "GET" && p == "/api/update") return route_update(req);
    if (req.method == "GET" && p == "/api/packs") return route_packs(req);
    if (req.method == "GET" && p == "/api/tuning") return route_tuning(req);
    if (req.method == "GET" && p == "/api/assets") return route_assets(req);
    if (req.method == "GET" && p == "/api/asset/export") return route_asset_export(req);
    if (req.method == "POST" && p == "/api/set") return route_set(req);
    if (req.method == "POST" && p == "/api/profile/apply")
        return route_profile_apply(req);
    if (req.method == "POST" && p == "/api/revert") return route_revert(req);
    if (req.method == "POST" && p == "/api/asset/upload")
        return route_asset_upload(req);
    if (req.method == "POST" && p == "/api/asset/run") return route_asset_run(req);
    if (req.method == "POST" && p == "/api/asset/remove")
        return route_asset_remove(req);
    if (req.method == "POST" && p == "/api/agent/pair") return route_agent_pair(req);
    if (req.method == "GET" && p == "/api/agent/state") return route_agent_state(req);
    if (req.method == "POST" && p == "/api/agent/input") return route_agent_input(req);
    if (req.method == "POST" && p == "/api/agent/batch") return route_agent_batch(req);
    if (req.method == "GET" && p == "/api/agent/ui") return route_agent_ui(req);
    if (req.method == "GET" && p == "/api/agent/screenshot")
        return route_agent_screenshot(req);
    if (req.method == "GET" && p == "/api/agent/telemetry")
        return route_agent_telemetry(req);
    if (req.method == "POST" && p == "/api/agent/reset") return route_agent_reset(req);
    if (req.method == "GET" && p == "/api/agent/capabilities")
        return route_agent_capabilities(req);
    if (req.method == "GET" && p == "/api/agent/events")
        return route_agent_events(req);
    if (req.method == "GET" && p == "/api/agent/screenshot/delta")
        return route_agent_screenshot_delta(req);
    if (req.method == "POST" && p == "/api/update/apply")
        return route_update_apply(req);
    if (req.method == "POST" && p == "/api/verify")
        return action_response(dash_actions().verify_integrity());
    if (req.method == "POST" && p == "/api/packs/update")
        return action_response(dash_actions().update_packs());
    if (req.method == "POST" && p == "/api/wipe") {
        const std::string *hold = req.header_get("x-ctf-hold-ms");
        long held = hold ? std::strtol(hold->c_str(), nullptr, 10) : 0;
        if (held < static_cast<long>(kWipeHoldMs))
            return error_response(400, "wipe requires the full press-and-hold");
        return action_response(dash_actions().wipe());
    }
    return error_response(404, "not found");
}

} // namespace dash
} // namespace ctf
