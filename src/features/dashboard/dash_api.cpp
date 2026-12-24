#include "features/dashboard/dash_api.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "features/dashboard/dash_assets.h"
#include "features/dashboard/dash_export.h"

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

static DefaultActions g_default_actions;
static DashActions *g_actions = &g_default_actions;

DashActions &dash_actions() { return *g_actions; }
void dash_set_actions(DashActions *a) { g_actions = a ? a : &g_default_actions; }

// ---- export set ---------------------------------------------------------

static void collect_all(std::vector<LogRecord> &out) {
    DashLogSource &src = dash_log_source();
    src.read_newest(0, src.total(), out);
}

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
    dash_log_source().read_since(static_cast<uint64_t>(after), 100, rows);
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
        out += ",\"size_bytes\":";
        out += std::to_string(c.size_bytes);
        out += "}";
    }
    out += "],\"unverified_count\":";
    out += std::to_string(s.unverified_count);
    out += "}";
    return json_response(200, out);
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

static HttpResponse route_packs(const HttpRequest &) {
    auto packs = dash_actions().packs();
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
    if (req.method == "GET" && p == "/api/timeline") return route_timeline(req);
    if (req.method == "GET" && p == "/api/record") return route_record(req);
    if (req.method == "GET" && p == "/api/live") return route_live(req);
    if (req.method == "GET" && p == "/api/export/corpus") return route_corpus(req);
    if (req.method == "GET" && p == "/api/export") return route_export(req);
    if (req.method == "GET" && p == "/api/manifest") return route_manifest(req);
    if (req.method == "GET" && p == "/api/archive") return route_archive(req);
    if (req.method == "GET" && p == "/api/update") return route_update(req);
    if (req.method == "GET" && p == "/api/packs") return route_packs(req);
    if (req.method == "POST" && p == "/api/update/apply")
        return action_response(dash_actions().apply_update(body_field(req.body, "kind")));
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
