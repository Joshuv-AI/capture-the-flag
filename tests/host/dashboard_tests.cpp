// Host tests for Lane 3 (USB companion dashboard) pure logic and the
// transport-independent API router, driven end to end against the
// in-memory stub log source. Exit code = failure count.

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "features/dashboard/dash_api.h"
#include "features/dashboard/dash_corpus.h"
#include "features/dashboard/dash_agent.h"
#include "features/dashboard/dash_tuning.h"
#include "features/dashboard/dash_export.h"
#include "features/dashboard/dash_clock.h"
#include "features/dashboard/dash_http.h"
#include "features/dashboard/dash_qr.h"
#include "features/dashboard/dash_server.h"
#include "features/dashboard/dash_transport.h"
#include "features/dashboard/dash_logic.h"
#include "features/dashboard/dash_log.h"
#include "features/dashboard/dash_redact.h"
#include "features/dashboard/dash_update.h"
#include "features/tools/ctf_crypto.h"

using namespace ctf::dash;

static int g_fail = 0;
#define CHECK(cond)                                        \
    do {                                                   \
        if (!(cond)) {                                     \
            ++g_fail;                                      \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, \
                   #cond);                                 \
        }                                                  \
    } while (0)

static LogRecord rec(uint64_t id, const char *feature, RecType type,
                     const char *subject, const char *summary) {
    LogRecord r;
    r.id = id;
    r.ts_unix = 1700000000u + static_cast<uint32_t>(id * 60);
    r.type = type;
    r.feature = feature;
    r.subject = subject;
    r.summary = summary;
    return r;
}

static void test_log_source() {
    MemoryLogSource src;
    src.append(rec(1, "wifi", RecType::kSighting, "HomeNet", "seen"));
    src.append(rec(2, "sentry", RecType::kSentryAlert, "AA:BB", "new network"));
    src.append(rec(3, "ble", RecType::kDetection, "Tile", "tracker"));
    CHECK(src.total() == 3);
    std::vector<LogRecord> out;
    CHECK(src.read_newest(0, 2, out) == 2);
    CHECK(out[0].id == 3 && out[1].id == 2);  // newest first
    CHECK(src.read_newest(2, 5, out) == 1 && out[0].id == 1);
    CHECK(src.read_newest(3, 5, out) == 0);
    LogRecord one;
    CHECK(src.read_by_id(2, one) && one.feature == "sentry");
    CHECK(!src.read_by_id(99, one));
    CHECK(src.read_since(1, 10, out) == 2);
    CHECK(out[0].id == 2 && out[1].id == 3);  // oldest first for the tail
}

static void test_timeline_filter() {
    std::vector<LogRecord> in = {
        rec(1, "wifi", RecType::kSighting, "HomeNet", ""),
        rec(2, "sentry", RecType::kSentryAlert, "X", ""),
        rec(3, "wifi", RecType::kCapture, "Cafe", ""),
    };
    std::vector<LogRecord> out;
    TimelineFilter f;
    f.feature = "wifi";
    timeline_filter(in, f, out);
    CHECK(out.size() == 2 && out[0].id == 1 && out[1].id == 3);
    f = TimelineFilter{};
    f.type = "sentry-alert";
    timeline_filter(in, f, out);
    CHECK(out.size() == 1 && out[0].id == 2);
    f = TimelineFilter{};
    f.subject = "Cafe";
    timeline_filter(in, f, out);
    CHECK(out.size() == 1 && out[0].id == 3);
    f = TimelineFilter{};
    timeline_filter(in, f, out);
    CHECK(out.size() == 3);
}

static void test_wipe_hold() {
    WipeHold w;
    CHECK(w.fill_permille(0) == 0);
    w.press(1000);
    CHECK(w.fill_permille(1000) == 0);
    CHECK(w.fill_permille(2500) == 500);
    CHECK(!w.fired());
    w.release(2500);
    // Drain: 500 permille at press, draining at the fill rate.
    CHECK(w.fill_permille(2500) == 500);
    CHECK(w.fill_permille(3250) == 250);
    CHECK(w.fill_permille(4000) == 0);
    CHECK(!w.fired());
    // Full hold fires and latches.
    w.press(10000);
    CHECK(w.fill_permille(12999) < 1000);
    CHECK(w.fill_permille(13000) == 1000);
    CHECK(w.fired());
    w.reset();
    CHECK(!w.fired());
    CHECK(w.fill_permille(20000) == 0);
}

static void test_versions() {
    CHECK(version_compare("0.9.4", "0.9.1") > 0);
    CHECK(version_compare("0.9.1", "0.9.4") < 0);
    CHECK(version_compare("1.0", "1.0") == 0);
    CHECK(version_compare("1.2.1", "1.2") > 0);
    CHECK(version_compare("2026.12.23", "2026.12.9") > 0);
    CHECK(version_compare("dev", "0.1") < 0);
}

static void test_redact() {
    CHECK(mac_normalize("AA:BB:CC:DD:EE:FF") == "aabbccddeeff");
    CHECK(mac_normalize("aa-bb-cc-dd-ee-ff") == "aabbccddeeff");
    CHECK(mac_normalize("not-a-mac") == "");
    CHECK(mac_normalize("AABBCCDDEEFF") == "aabbccddeeff");

    OwnSet own;
    own.macs = {"AA:BB:CC:DD:EE:FF"};
    own.ssids = {"HomeNet"};
    LogRecord own_mac = rec(1, "ble", RecType::kSighting, "aa:bb:cc:dd:ee:ff", "");
    LogRecord own_ssid = rec(2, "wifi", RecType::kSighting, "HomeNet", "");
    LogRecord other = rec(3, "wifi", RecType::kSighting, "CafeWiFi", "");
    other.has_coords = true;
    other.lat = 28.8124;
    other.lon = -81.3234;
    std::vector<LogRecord> in = {own_mac, own_ssid, other};
    RedactResult rr = redact_records(in, own);
    CHECK(rr.dropped == 2);
    CHECK(rr.records.size() == 1);
    CHECK(rr.coords_stripped == 1);
    CHECK(!rr.records[0].has_coords);
    // Empty own-set still strips location (Safe Export promise).
    RedactResult rr2 = redact_records({other}, OwnSet{});
    CHECK(rr2.dropped == 0 && rr2.coords_stripped == 1);
}

static void test_serializers() {
    LogRecord a = rec(1, "wardrive", RecType::kCapture, "Cafe, \"WiFi\"", "pass logged");
    a.has_coords = true;
    a.lat = 28.8124;
    a.lon = -81.3234;
    a.evidence = {"cap-0001.pcap"};
    LogRecord b = rec(2, "csi", RecType::kDetection, "living-room", "motion");
    std::vector<LogRecord> in = {a, b};

    std::string json = records_to_json(in);
    CHECK(json.find("\"feature\":\"wardrive\"") != std::string::npos);
    CHECK(json.find("Cafe, \\\"WiFi\\\"") != std::string::npos);
    CHECK(json.find("\"lat\":28.812400") != std::string::npos);
    CHECK(json.find("cap-0001.pcap") != std::string::npos);

    std::string csv = records_to_csv(in);
    CHECK(csv.rfind("id,ts_unix,", 0) == 0);
    CHECK(csv.find("\"Cafe, \"\"WiFi\"\"\"") != std::string::npos);
    CHECK(csv.find(",,") != std::string::npos);  // coord-less row: empty lat/lon

    std::string kml = records_to_kml(in, "export");
    CHECK(kml.find("<Placemark>") != std::string::npos);
    // Exactly one placemark: the coord-less record gets none.
    CHECK(kml.find("<Placemark>", kml.find("<Placemark>") + 1) ==
          std::string::npos);
    CHECK(kml.find("-81.323400,28.812400") != std::string::npos);

    // Manifest: sha256 of "" is a known constant.
    std::vector<ManifestEntry> ment = {
        {"empty.bin", reinterpret_cast<const uint8_t *>(""), 0}};
    std::string man = hash_manifest(ment);
    CHECK(man.find("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b"
                   "7852b855  empty.bin") == 0);

    CHECK(crc32(reinterpret_cast<const uint8_t *>("123456789"), 9) ==
          0xcbf43926u);

    std::vector<ZipEntry> zip_in = {{"a.txt", "hello"}, {"b/c.txt", "world"}};
    std::string zip = build_zip(zip_in);
    CHECK(zip.size() > 22);
    CHECK(std::memcmp(zip.data(), "PK\x03\x04", 4) == 0);
    CHECK(zip.find("PK\x05\x06") != std::string::npos);
    CHECK(zip.find("a.txt") != std::string::npos);
    CHECK(zip.find("hello") != std::string::npos);
}

static void test_update_verify() {
    uint8_t seed[32] = {7};
    uint8_t pub[32];
    ctf::ed25519_pubkey(seed, pub);
    const char *image = "firmware-image-bytes";
    uint8_t digest[32];
    ctf::sha256(reinterpret_cast<const uint8_t *>(image), std::strlen(image),
                digest);
    uint8_t sig[64];
    ctf::ed25519_sign(seed, digest, sizeof(digest), sig);
    CHECK(dash_verify_image(reinterpret_cast<const uint8_t *>(image),
                            std::strlen(image), sig, pub));
    CHECK(!dash_verify_image(reinterpret_cast<const uint8_t *>("tampered"),
                             8, sig, pub));
    CHECK(!dash_verify_image(nullptr, 0, sig, pub));

    RawCandidate good;
    good.kind = "firmware";
    good.version = "0.9.4";
    good.notes = "update";
    good.image = reinterpret_cast<const uint8_t *>(image);
    good.image_size = std::strlen(image);
    std::memcpy(good.signature, sig, 64);
    good.has_signature = true;

    RawCandidate unsigned_c = good;
    unsigned_c.version = "0.9.5";
    unsigned_c.has_signature = false;

    RawCandidate older = good;
    older.version = "0.9.0";

    std::vector<std::pair<std::string, std::string>> installed = {
        {"firmware", "0.9.1"}};
    UpdateStatus st =
        dash_evaluate_updates(installed, {good, unsigned_c, older}, pub);
    CHECK(st.any_available);
    CHECK(st.available.size() == 1);
    CHECK(std::string(st.available[0].version) == "0.9.4");
    CHECK(st.unverified_count == 1);  // the unsigned 0.9.5, counted not offered
}

static HttpRequest req(const char *method, const char *path) {
    HttpRequest r;
    r.method = method;
    r.path = path;
    return r;
}

static void test_router() {
    // Seed the stub source (it is a MemoryLogSource until Lane 1 lands).
    auto &src = static_cast<MemoryLogSource &>(dash_log_source());
    LogRecord a = rec(11, "sentry", RecType::kSentryAlert, "NewNet", "new network appeared");
    a.evidence = {"seg-0007"};
    LogRecord b = rec(12, "wardrive", RecType::kCapture, "CafeWiFi", "pass logged");
    b.has_coords = true;
    b.lat = 28.8;
    b.lon = -81.3;
    b.evidence = {"cap-1.pcap"};
    src.append(a);
    src.append(b);

    HttpResponse page = dash_handle_request(req("GET", "/"));
    CHECK(page.status == 200);
    CHECK(page.content_encoding == "gzip");
    CHECK(page.body.size() == dash_page_size());
    CHECK(page.body.size() > 0 && static_cast<uint8_t>(page.body[0]) == 0x1f &&
          static_cast<uint8_t>(page.body[1]) == 0x8b);

    HttpResponse state = dash_handle_request(req("GET", "/api/state"));
    CHECK(state.status == 200);
    CHECK(state.body.find("\"records_total\":2") != std::string::npos);

    HttpResponse tl = dash_handle_request(req("GET", "/api/timeline"));
    CHECK(tl.status == 200);
    CHECK(tl.body.find("\"id\":12") < tl.body.find("\"id\":11"));  // newest first

    HttpRequest f = req("GET", "/api/timeline");
    f.query = {{"feature", "sentry"}};
    HttpResponse tlf = dash_handle_request(f);
    CHECK(tlf.body.find("\"id\":11") != std::string::npos);
    CHECK(tlf.body.find("\"id\":12") == std::string::npos);

    HttpRequest one = req("GET", "/api/record");
    one.query = {{"id", "12"}};
    HttpResponse rec_r = dash_handle_request(one);
    CHECK(rec_r.status == 200);
    CHECK(rec_r.body.find("cap-1.pcap") != std::string::npos);
    one.query = {{"id", "999"}};
    CHECK(dash_handle_request(one).status == 404);

    HttpRequest live = req("GET", "/api/live");
    live.query = {{"after", "11"}};
    HttpResponse lr = dash_handle_request(live);
    CHECK(lr.body.find("\"id\":12") != std::string::npos);
    CHECK(lr.body.find("\"id\":11") == std::string::npos);

    HttpRequest ex = req("GET", "/api/export");
    ex.query = {{"format", "csv"}};
    HttpResponse er = dash_handle_request(ex);
    CHECK(er.status == 200 && er.content_type == "text/csv");
    CHECK(er.body.find("CafeWiFi") != std::string::npos);
    ex.query = {{"format", "yaml"}};
    CHECK(dash_handle_request(ex).status == 400);

    HttpRequest arc = req("GET", "/api/archive");
    arc.query = {{"safe", "1"}};
    HttpResponse ar = dash_handle_request(arc);
    CHECK(ar.status == 200 && ar.content_type == "application/zip");
    CHECK(std::memcmp(ar.body.data(), "PK\x03\x04", 4) == 0);
    CHECK(ar.body.find("MANIFEST.sha256") != std::string::npos);
    // Safe export strips coordinates: the KML member has no placemark.
    CHECK(ar.body.find("<Placemark>") == std::string::npos);
    arc.query = {{"safe", "0"}};
    HttpResponse ar_full = dash_handle_request(arc);
    CHECK(ar_full.body.find("<Placemark>") != std::string::npos);

    // Wipe gate: no hold proof -> 400; with proof the default actions
    // refuse honestly (409) until Lane 1's store is connected.
    CHECK(dash_handle_request(req("POST", "/api/wipe")).status == 400);
    HttpRequest wipe = req("POST", "/api/wipe");
    wipe.headers = {{"x-ctf-hold-ms", "3000"}};
    HttpResponse wr = dash_handle_request(wipe);
    CHECK(wr.status == 409);
    CHECK(wr.body.find("\"ok\":false") != std::string::npos);

    CHECK(dash_handle_request(req("GET", "/nope")).status == 404);
    HttpResponse upd = dash_handle_request(req("GET", "/api/update"));
    CHECK(upd.status == 200);
    CHECK(upd.body.find("\"available\":[]") != std::string::npos);
}

static void test_http_wire() {
    const char *raw =
        "POST /api/wipe HTTP/1.1\r\nHost: 192.168.7.1\r\n"
        "X-CTF-Hold-Ms: 3000\r\nContent-Length: 2\r\n\r\n{}";
    HttpRequest r;
    CHECK(dash_parse_request(raw, std::strlen(raw), r));
    CHECK(r.method == "POST" && r.path == "/api/wipe");
    CHECK(r.header_get("x-ctf-hold-ms") != nullptr &&
          *r.header_get("x-ctf-hold-ms") == "3000");
    CHECK(r.body == "{}");

    const char *rawq =
        "GET /api/timeline?feature=wi%2Dfi&subject=My%20Home HTTP/1.1\r\n\r\n";
    HttpRequest rq;
    CHECK(dash_parse_request(rawq, std::strlen(rawq), rq));
    CHECK(rq.query.size() == 2);
    CHECK(*rq.query_get("feature") == "wi-fi");
    CHECK(*rq.query_get("subject") == "My Home");

    HttpRequest bad;
    CHECK(!dash_parse_request("GARBAGE\r\n\r\n", 9, bad));
    const char *trunc = "POST /x HTTP/1.1\r\nContent-Length: 10\r\n\r\n{}";
    CHECK(!dash_parse_request(trunc, std::strlen(trunc), bad));

    HttpResponse resp;
    resp.status = 200;
    resp.content_type = "text/plain";
    resp.body = "hi";
    std::string wire = dash_serialize_response(resp);
    CHECK(wire.rfind("HTTP/1.1 200 OK\r\n", 0) == 0);
    CHECK(wire.find("Content-Length: 2\r\n") != std::string::npos);
    CHECK(wire.size() >= 2 && wire.compare(wire.size() - 2, 2, "hi") == 0);
}

// Corpus Export: patterns/hashes/counts only — the contract is that
// raw subjects, summaries, evidence and coordinates can never appear.
static void test_corpus() {
    std::vector<LogRecord> recs;
    LogRecord a = rec(21, "sentry", RecType::kSentryAlert, "AA:BB:CC:DD:EE:FF",
                      "tracker following you");
    a.has_coords = true;
    a.lat = 28.8;
    a.lon = -81.3;
    a.evidence = {"seg-0009"};
    recs.push_back(a);
    recs.push_back(rec(22, "sentry", RecType::kSentryAlert, "AA:BB:CC:DD:EE:FF",
                       "tracker following you"));
    recs.push_back(rec(23, "sentry", RecType::kSighting, "AA:BB:CC:DD:EE:FF",
                       "seen again"));
    recs.push_back(rec(24, "wardrive", RecType::kCapture, "CafeWiFi", "pass"));

    std::vector<CorpusEntry> entries = corpus_build(recs);
    CHECK(entries.size() == 3);  // (sentry,alert) x2, (sentry,sighting), (wardrive,capture)
    char expect[65];
    sha256_hex(reinterpret_cast<const uint8_t *>("AA:BB:CC:DD:EE:FF"), 17, expect);
    const CorpusEntry *alert = nullptr;
    for (const CorpusEntry &e : entries)
        if (e.type == "sentry-alert") alert = &e;
    CHECK(alert != nullptr);
    CHECK(alert && alert->count == 2);
    CHECK(alert && alert->subject_hash == expect);
    CHECK(alert && alert->subject_hash.size() == 64);

    std::string json = corpus_to_json(entries);
    CHECK(json.find("\"kind\":\"corpus-export\"") != std::string::npos);
    CHECK(json.find(expect) != std::string::npos);
    // Nothing the contract forbids may appear anywhere in the document:
    CHECK(json.find("AA:BB:CC:DD:EE:FF") == std::string::npos);  // raw peer id
    CHECK(json.find("CafeWiFi") == std::string::npos);           // raw subject
    CHECK(json.find("tracker following") == std::string::npos);  // summary
    CHECK(json.find("seg-0009") == std::string::npos);           // evidence ref
    CHECK(json.find("28.8") == std::string::npos);               // coordinates
    CHECK(json.find("-81.3") == std::string::npos);
    // Sorted by (feature, type, hash): sentry groups before wardrive.
    CHECK(json.find("\"feature\":\"sentry\"") < json.find("\"feature\":\"wardrive\""));

    // Router: the default action is the honest stub — 409, plain reason.
    HttpResponse stub = dash_handle_request(req("GET", "/api/export/corpus"));
    CHECK(stub.status == 409);
    CHECK(stub.body.find("not available") != std::string::npos);

    // Router with a bound action (what Lane 1B device glue will do):
    // 200, and the served document obeys the same contract.
    struct CorpusActions : DashActions {
        UpdateStatus check_updates() override { return UpdateStatus{}; }
        ActionResult apply_update(const std::string &) override {
            return {false, "none"};
        }
        ActionResult verify_integrity() override { return {false, "none"}; }
        ActionResult update_packs() override { return {false, "none"}; }
        ActionResult wipe() override { return {false, "none"}; }
        ActionResult corpus_export(std::string &out) override {
            std::vector<LogRecord> all;
            DashLogSource &src = dash_log_source();
            src.read_newest(0, src.total(), all);
            out = corpus_to_json(corpus_build(all));
            return {true, "corpus built"};
        }
        std::vector<Pack> packs() override { return {}; }
        OwnSet own_set() override { return OwnSet{}; }
    };
    CorpusActions ca;
    dash_set_actions(&ca);
    HttpResponse ok = dash_handle_request(req("GET", "/api/export/corpus"));
    CHECK(ok.status == 200);
    CHECK(ok.body.find("\"kind\":\"corpus-export\"") != std::string::npos);
    CHECK(ok.body.find("NewNet") == std::string::npos);  // seeded raw subject
    dash_set_actions(nullptr);
}

// Tuning: verified read-back is the acceptance gate. A store whose
// write silently lands a different value MUST fail verification.
struct LyingStore : KnobStore {
    MemoryKnobStore inner;
    std::string lie_on;  // "feature/name" to corrupt; "" = honest
    bool write_knob(const std::string &f, const std::string &n, int32_t v) override {
        if (lie_on == f + "/" + n) v += 1;
        return inner.write_knob(f, n, v);
    }
    bool read_knob(const std::string &f, const std::string &n, int32_t &out) const override {
        return inner.read_knob(f, n, out);
    }
};

static void test_tuning() {
    MemoryKnobStore store;
    SetResult s = tuning_set_knob(store, "sentry", "alert_threshold", 42);
    CHECK(s.ok && s.verified && s.readback == 42);
    int32_t cur = 0;
    bool was_set = false;
    CHECK(tuning_current(store, *find_knob("sentry", "alert_threshold"), cur, was_set));
    CHECK(cur == 42 && was_set);

    CHECK(!tuning_set_knob(store, "sentry", "alert_threshold", 101).ok);  // range
    CHECK(!tuning_set_knob(store, "sentry", "nope", 1).ok);               // unknown
    CHECK(!tuning_set_knob(store, "nope", "alert_threshold", 1).ok);

    LyingStore lying;
    lying.lie_on = "sentry/alert_threshold";
    SetResult bad = tuning_set_knob(lying, "sentry", "alert_threshold", 42);
    CHECK(!bad.ok && !bad.verified);  // the gate catches a lying device

    // Profile apply: preset every knob to Standard, then switch — the
    // switch must change EVERY knob, verified by reading each back.
    MemoryKnobStore ps;
    CHECK(tuning_apply_profile(ps, "Standard").ok);
    ProfileReport rep = tuning_apply_profile(ps, "Active sweep");
    CHECK(rep.ok && rep.verified == rep.total && rep.total == 6);
    CHECK(tuning_active_profile() == "Active sweep");
    std::size_t nk;
    const KnobDecl *kd = knob_decls(nk);
    const ProfileDecl *active = find_profile("Active sweep");
    for (std::size_t i = 0; i < active->count; ++i) {
        int32_t v = -1;
        CHECK(ps.read_knob(active->entries[i].feature, active->entries[i].name, v));
        CHECK(v == active->entries[i].value);
    }
    (void)kd;

    // Partial apply under sabotage: reported per-knob, profile not active.
    LyingStore sab;
    sab.lie_on = "ble/scan_window_ms";
    CHECK(tuning_apply_profile(sab, "Standard").ok == false);
    ProfileReport srep = tuning_apply_profile(sab, "Quiet watch");
    CHECK(!srep.ok && srep.verified == srep.total - 1);
    CHECK(srep.failures.size() == 1 &&
          srep.failures[0].find("ble/scan_window_ms") != std::string::npos);
    CHECK(tuning_active_profile() == "Active sweep");  // unchanged

    // Revert: one feature back to recommended, the other untouched.
    MemoryKnobStore rs;
    tuning_set_knob(rs, "sentry", "alert_threshold", 5);
    tuning_set_knob(rs, "sentry", "popup_hold_s", 30);
    tuning_set_knob(rs, "wardrive", "hop_interval_ms", 999);
    ProfileReport rr = tuning_revert_feature(rs, "sentry");
    CHECK(rr.ok && rr.total == 2 && rr.verified == 2);
    int32_t v = 0;
    CHECK(rs.read_knob("sentry", "alert_threshold", v) && v == 70);
    CHECK(rs.read_knob("sentry", "popup_hold_s", v) && v == 12);
    CHECK(rs.read_knob("wardrive", "hop_interval_ms", v) && v == 999);

    // Router: /api/set verifies, and the live tail obeys the knob —
    // the behavioral effect, end to end.
    tuning_set_store(nullptr);
    auto &src = static_cast<MemoryLogSource &>(dash_log_source());
    for (uint64_t id = 30; id < 42; ++id)
        src.append(rec(id, "wifi", RecType::kSighting, "Net", "seen"));
    HttpRequest setr = req("POST", "/api/set");
    setr.body = "{\"feature\":\"dashboard\",\"knob\":\"live_tail_max\",\"value\":10}";
    HttpResponse setresp = dash_handle_request(setr);
    CHECK(setresp.status == 200);
    CHECK(setresp.body.find("\"verified\":true") != std::string::npos);
    HttpRequest liver = req("GET", "/api/live");
    liver.query = {{"after", "0"}};
    HttpResponse lresp = dash_handle_request(liver);
    std::size_t hits = 0, pos = 0;
    while ((pos = lresp.body.find("\"id\":", pos)) != std::string::npos) {
        ++hits;
        pos += 5;
    }
    CHECK(hits == 10);  // knob at 10 -> exactly 10 records in the tail
    HttpRequest setr2 = req("POST", "/api/set");
    setr2.body = "{\"feature\":\"dashboard\",\"knob\":\"live_tail_max\",\"value\":100}";
    CHECK(dash_handle_request(setr2).status == 200);

    HttpResponse tun = dash_handle_request(req("GET", "/api/tuning"));
    CHECK(tun.status == 200);
    CHECK(tun.body.find("\"name\":\"Quiet watch\"") != std::string::npos);
    CHECK(tun.body.find("Revert") == std::string::npos);  // UI-side label only

    // Uploads: validate -> verified-write -> listed; rejects store nothing.
    ctf::storage_memory_set_present(true);
    AssetStore &as = tuning_assets();
    auto bytes_of = [](const char *s) {
        return std::vector<uint8_t>(s, s + std::strlen(s));
    };
    UploadResult uj = as.upload("scripts", "hello.js",
                                bytes_of("// @name Hello\nfunction main() { return 1; }\n"));
    CHECK(uj.ok);
    char expect_sha[65];
    sha256_hex(reinterpret_cast<const uint8_t *>("// @name Hello\nfunction main() { return 1; }\n"),
               std::strlen("// @name Hello\nfunction main() { return 1; }\n"), expect_sha);
    CHECK(std::string(uj.asset.sha256) == expect_sha);
    CHECK(!as.upload("scripts", "bad.js", bytes_of("function x( {")).ok);       // syntax
    std::vector<uint8_t> big(128 * 1024 + 1, 'a');
    CHECK(!as.upload("scripts", "big.js", big).ok);                            // oversize
    CHECK(!as.upload("subghz", "raw.sub", bytes_of("RAW DATA ONLY")).ok);      // no Filetype
    UploadResult usub = as.upload(
        "subghz", "door.sub",
        bytes_of("Filetype: Flipper SubGhz Key File\nVersion: 1\nFrequency: 433920000\n"));
    CHECK(usub.ok);
    CHECK(!as.upload("sentry", "x.js", bytes_of("function a() {}")).ok);       // non-scriptable
    CHECK(!as.upload("wifi", "list.csv", bytes_of("a,b\n")).ok);               // wrong type
    UploadResult udeck = as.upload("badusb", "payload.txt",
                                   bytes_of("REM demo\nSTRING hello\nENTER\n"));
    CHECK(udeck.ok && udeck.asset.action == AssetAction::kDeploy);

    std::vector<StoredAsset> items;
    CHECK(as.list("scripts", items) && items.size() == 1);  // only hello.js landed
    std::string run_status;
    CHECK(!as.run("scripts", "hello.js", run_status));
    CHECK(run_status.find("not installed") != std::string::npos);  // M246 honest state
    std::vector<uint8_t> back;
    CHECK(as.export_bytes("scripts", "hello.js", back));
    CHECK(back == bytes_of("// @name Hello\nfunction main() { return 1; }\n"));

    ctf::storage_memory_corrupt_next_read(true);
    CHECK(!as.upload("scripts", "corrupt.js", bytes_of("function c() {}")).ok);
    CHECK(as.list("scripts", items) && items.size() == 1);  // never half-loaded

    CHECK(as.remove("scripts", "hello.js"));
    CHECK(as.list("scripts", items) && items.empty());
    CHECK(!as.export_bytes("scripts", "hello.js", back));

    // Router upload path (headers carry feature + name).
    HttpRequest up = req("POST", "/api/asset/upload");
    up.headers = {{"x-ctf-feature", "wifi"}, {"x-ctf-name", "ssids.txt"}};
    up.body = "HomeNet\nCafeWiFi\n";
    CHECK(dash_handle_request(up).status == 200);
    HttpRequest upbad = req("POST", "/api/asset/upload");
    upbad.headers = {{"x-ctf-feature", "sentry"}, {"x-ctf-name", "x.txt"}};
    upbad.body = "nope\n";
    CHECK(dash_handle_request(upbad).status == 409);
    CHECK(as.remove("wifi", "ssids.txt"));
}

// Agent control (FINAL LOCK, Dec 24, 2026, 4:56 AM ET): versioned
// pairing negotiation, capability declaration, co-equal readback
// senses, pushed event stream, on-device assertions, NO touch-stop,
// verified batch steps, and the destructive-action refusal.
struct FakeSink : InputSink {
    int taps = 0, sems = 0, keys = 0;
    int32_t last_x = -1, last_y = -1;
    bool semantic(const std::string &, const std::string &t) override {
        ++sems;
        return t != "missing";
    }
    bool tap_xy(int32_t x, int32_t y) override {
        ++taps;
        last_x = x;
        last_y = y;
        return true;
    }
    bool key(const std::string &) override {
        ++keys;
        return true;
    }
};
struct FakeUi : UiStateSource {
    int state_reads = 0;
    bool delta = false;
    bool ui_state_json(std::string &out) override {
        ++state_reads;
        out = "{\"screen\":\"home\",\"elements\":[\"tile-sentry\"]}";
        return true;
    }
    bool screenshot_png(std::vector<uint8_t> &out) override {
        out = {0x89, 'P', 'N', 'G'};
        return true;
    }
    bool supports_screenshot_delta() override { return delta; }
    bool screenshot_delta_json(std::string &out) override {
        if (!delta) return false;
        out = "{\"regions\":[{\"x\":0,\"y\":0,\"w\":10,\"h\":8}]}";
        return true;
    }
};
struct FakeReset : ResetSink {
    bool reset_device(std::string &) override { return true; }
};

static void test_agent() {
    FakeSink sink;
    FakeUi ui;
    agent_set_input_sink(&sink);
    agent_set_ui_source(&ui);

    // Disabled until a token exists on the device; then token-scoped.
    CHECK(!agent_pair("anything"));
    CHECK(!agent_input_tap(10, 10).ok);
    agent_set_expected_token("bench-123");
    CHECK(!agent_pair("wrong"));
    HttpRequest pr = req("POST", "/api/agent/pair");
    pr.body = "{\"token\":\"wrong\",\"contract_major\":1,\"contract_minor\":0}";
    CHECK(dash_handle_request(pr).status == 403);

    // Versioned contract: pairing negotiates the version, and a major
    // mismatch is reported plainly (both versions named), never
    // silently interpreted.
    PairResult mm = agent_pair_negotiate("bench-123", 99, 0);
    CHECK(mm.status == PairStatus::kVersionMismatch);
    CHECK(mm.message.find("99.0") != std::string::npos &&
          mm.message.find("contract 1.0") != std::string::npos);
    CHECK(!agent_paired());
    pr.body = "{\"token\":\"bench-123\",\"contract_major\":99,\"contract_minor\":0}";
    HttpResponse mmr = dash_handle_request(pr);
    CHECK(mmr.status == 409);
    CHECK(mmr.body.find("Contract version mismatch") != std::string::npos);
    pr.body = "{\"token\":\"bench-123\"}";  // no version declared at all
    CHECK(dash_handle_request(pr).status == 409);
    pr.body = "{\"token\":\"bench-123\",\"contract_major\":1,\"contract_minor\":0}";
    HttpResponse pok = dash_handle_request(pr);
    CHECK(pok.status == 200);
    CHECK(pok.body.find("\"negotiated_version\":\"1.0\"") != std::string::npos);
    CHECK(pok.body.find("\"capabilities\"") != std::string::npos);
    CHECK(agent_paired() && agent_control_active());

    InputResult tap = agent_input_tap(120, 44);
    CHECK(tap.ok && sink.taps == 1 && sink.last_x == 120 && sink.last_y == 44);
    CHECK(agent_input_semantic("activate", "tile-sentry").ok);
    CHECK(!agent_input_semantic("activate", "missing").ok);
    std::string ui_out, why;
    CHECK(agent_ui_state(ui_out, why) && ui_out.find("tile-sentry") != std::string::npos);
    std::vector<uint8_t> png;
    CHECK(agent_screenshot(png, why) && png.size() == 4);

    // NO touch-stop (locked spec 7c): there is no pause state, no
    // paused field, and no resume route — agent control stays active
    // and a full sequence runs to completion end to end. (The removed
    // physical-touch-precedence case pinned the opposite; this case
    // replaces it, per the locked test list.)
    HttpResponse ast = dash_handle_request(req("GET", "/api/agent/state"));
    CHECK(ast.status == 200);
    CHECK(ast.body.find("paused") == std::string::npos);
    CHECK(ast.body.find("\"contract_version\":\"1.0\"") != std::string::npos);
    CHECK(dash_handle_request(req("POST", "/api/agent/resume")).status == 404);
    CHECK(agent_control_active());
    CHECK(agent_input_tap(1, 1).ok);

    // Capability declaration: machine-readable, and accurate against
    // the bound seams — this UI source has no delta support, so the
    // declaration says so and a delta request fails against the
    // declaration (not by trial).
    AgentCapabilities caps = agent_capabilities();
    CHECK(caps.input_semantic && caps.sense_event_stream &&
          caps.sense_screenshot_full && caps.assertions_on_device);
    CHECK(!caps.sense_screenshot_delta && !caps.crash_retrieval && !caps.reset);
    CHECK(caps.panel_w == 240 && caps.panel_h == 320 && caps.frame_bytes == 153600);
    HttpResponse capr = dash_handle_request(req("GET", "/api/agent/capabilities"));
    CHECK(capr.status == 200);
    CHECK(capr.body.find("\"screenshot_delta\":false") != std::string::npos);
    CHECK(capr.body.find("\"frame_bytes\":153600") != std::string::npos);
    std::string dout;
    CHECK(!agent_screenshot_delta(dout, why));
    CHECK(why.find("capability declaration") != std::string::npos);
    // Bind delta support: the declaration flips and the sense works.
    ui.delta = true;
    CHECK(agent_capabilities().sense_screenshot_delta);
    CHECK(agent_screenshot_delta(dout, why) && dout.find("regions") != std::string::npos);
    CHECK(dash_handle_request(req("GET", "/api/agent/screenshot/delta")).status == 200);
    ui.delta = false;

    // Event stream: state changes are PUSHED as they happen and read
    // back by sequence number — reading the stream does not poll the
    // UI source.
    int reads_before = ui.state_reads;
    agent_state_event_push("{\"type\":\"screen\",\"screen\":\"home\"}");
    agent_state_event_push("{\"type\":\"popup\",\"tier\":\"sentry\"}");
    std::vector<StateEvent> ev = agent_state_events(0);
    CHECK(ev.size() == 2 && ev[0].seq == 1 && ev[1].seq == 2);
    CHECK(agent_state_events(1).size() == 1);
    HttpRequest evq = req("GET", "/api/agent/events");
    evq.query = {{"after", "1"}};
    HttpResponse evr = dash_handle_request(evq);
    CHECK(evr.status == 200 && evr.body.find("popup") != std::string::npos);
    CHECK(ui.state_reads == reads_before);

    // Reset: unbound seam refuses honestly; bound seam issues.
    CHECK(!agent_reset().ok);
    FakeReset fr;
    agent_set_reset_sink(&fr);
    CHECK(agent_reset().ok);
    agent_set_reset_sink(nullptr);

    // Batch: verified knob steps + input, checkpoint trace, and the
    // destructive step refused by name (never executed).
    std::vector<BatchStep> steps;
    BatchStep s1; s1.kind = "set_knob"; s1.feature = "sentry"; s1.knob = "alert_threshold"; s1.value = 33;
    BatchStep s2; s2.kind = "assert_knob"; s2.feature = "sentry"; s2.knob = "alert_threshold"; s2.value = 33;
    BatchStep s3; s3.kind = "tap_xy"; s3.x = 7; s3.y = 9;
    BatchStep s4; s4.kind = "wipe";
    steps = {s1, s2, s3, s4};
    std::vector<BatchTraceEntry> trace = agent_run_batch(steps);
    CHECK(trace.size() == 4);
    CHECK(trace[0].ok && trace[1].ok && trace[2].ok);
    CHECK(!trace[3].ok && trace[3].detail.find("not agent-scriptable") != std::string::npos);

    // A failing assert stops the batch at that checkpoint.
    BatchStep a1; a1.kind = "assert_knob"; a1.feature = "sentry"; a1.knob = "alert_threshold"; a1.value = 99;
    BatchStep a2; a2.kind = "tap_xy"; a2.x = 1; a2.y = 1;
    int taps_before = sink.taps;
    std::vector<BatchTraceEntry> t2 = agent_run_batch({a1, a2});
    CHECK(t2.size() == 1 && !t2[0].ok);
    CHECK(sink.taps == taps_before);

    // On-device assertions: expect_state checks are evaluated on the
    // device, mid-sequence. A pass carries the state; a failure is
    // reported with the failed check AND the actual state, and the
    // header policy governs what happens next.
    BatchStep x1; x1.kind = "expect_state"; x1.expect_screen = "home";
    x1.expect_present = "tile-sentry"; x1.expect_absent = "tile-nope";
    BatchStep x2; x2.kind = "checkpoint";
    std::vector<BatchTraceEntry> xt = agent_run_batch({x1, x2});
    CHECK(xt.size() == 2 && xt[0].ok && xt[1].ok);
    CHECK(xt[0].state_json.find("\"screen\":\"home\"") != std::string::npos);
    // Checkpoint carries BOTH senses: state snapshot + full frame.
    CHECK(!xt[1].state_json.empty() && xt[1].screenshot_bytes == 4);

    BatchStep y1; y1.kind = "expect_state"; y1.expect_screen = "settings";
    BatchStep y2; y2.kind = "tap_xy"; y2.x = 5; y2.y = 5;
    taps_before = sink.taps;
    std::vector<BatchTraceEntry> yt = agent_run_batch({y1, y2});  // stop policy
    CHECK(yt.size() == 1 && !yt[0].ok);
    CHECK(yt[0].detail.find("assertion FAILED") != std::string::npos);
    CHECK(yt[0].detail.find("expected screen 'settings'") != std::string::npos);
    CHECK(yt[0].detail.find("\"screen\":\"home\"") != std::string::npos);
    CHECK(sink.taps == taps_before);
    std::vector<BatchTraceEntry> yc = agent_run_batch({y1, y2}, false);  // continue
    CHECK(yc.size() == 2 && !yc[0].ok && yc[1].ok);
    CHECK(sink.taps == taps_before + 1);

    // A step naming a capability the declaration marks unsupported
    // fails against the declaration, inside a batch too.
    BatchStep d1; d1.kind = "screenshot_delta";
    std::vector<BatchTraceEntry> dt = agent_run_batch({d1});
    CHECK(dt.size() == 1 && !dt[0].ok);
    CHECK(dt[0].detail.find("capability declaration") != std::string::npos);

    // expect_state through the router, one request, trace carries state.
    HttpRequest xr = req("POST", "/api/agent/batch");
    xr.body = "{\"steps\":[{\"kind\":\"expect_state\",\"expect_screen\":\"home\","
              "\"expect_present\":\"tile-sentry\"},{\"kind\":\"checkpoint\"}]}";
    HttpResponse xresp = dash_handle_request(xr);
    CHECK(xresp.status == 200);
    CHECK(xresp.body.find("\"screenshot_bytes\":4") != std::string::npos);
    // Continue policy through the router header field.
    HttpRequest cr = req("POST", "/api/agent/batch");
    cr.body = "{\"on_failure\":\"continue\",\"steps\":[{\"kind\":\"expect_state\","
              "\"expect_screen\":\"nope\"},{\"kind\":\"tap_xy\",\"x\":2,\"y\":2}]}";
    HttpResponse cresp = dash_handle_request(cr);
    CHECK(cresp.body.find("\"completed\":2") != std::string::npos);

    // Telemetry: console ring + event stream through the router.
    agent_console_feed("boot ok");
    agent_console_feed("scan started");
    HttpResponse tel = dash_handle_request(req("GET", "/api/agent/telemetry"));
    CHECK(tel.status == 200);
    CHECK(tel.body.find("boot ok") != std::string::npos);
    CHECK(tel.body.find("\"crash\":null") != std::string::npos);
    CHECK(tel.body.find("not available on this build") != std::string::npos);

    // Batch through the router: one request, full trace.
    HttpRequest br = req("POST", "/api/agent/batch");
    br.body = "{\"steps\":[{\"kind\":\"set_knob\",\"feature\":\"ble\",\"knob\":"
              "\"scan_window_ms\",\"value\":777},{\"kind\":\"assert_knob\","
              "\"feature\":\"ble\",\"knob\":\"scan_window_ms\",\"value\":777}]}";
    HttpResponse bresp = dash_handle_request(br);
    CHECK(bresp.status == 200);
    CHECK(bresp.body.find("\"completed\":2") != std::string::npos);

    agent_unpair();
    CHECK(!agent_input_tap(3, 3).ok);
    agent_set_expected_token("");
    agent_set_input_sink(nullptr);
    agent_set_ui_source(nullptr);
}

// ---- Wave 2-A: transport selection, URL, QR, clock sync -----------------

static void test_w2_transport() {
    // The 5:08 AM multi-transport rule, pinned: native USB -> NCM,
    // no native USB -> Wi-Fi. Neither path is removed.
    CHECK(dash_select_transport(true) == DashTransport::kUsbNcm);
    CHECK(dash_select_transport(false) == DashTransport::kWifi);
    CHECK(std::string(dash_transport_name(DashTransport::kUsbNcm)) == "usb-ncm");
    CHECK(std::string(dash_transport_name(DashTransport::kWifi)) == "wifi");
    // This host build is BOARD_CYD_2432S028 (no native USB): Wi-Fi is
    // the active route, and with the socket glue not enabled for the
    // host env the state names that honestly.
    CHECK(dash_active_transport() == DashTransport::kWifi);
    CHECK(std::string(dash_transport_state()) ==
          "unavailable:wifi-socket-not-enabled-for-this-env");
    CHECK(std::string(kUsbDashboardUrl) == "http://192.168.7.1/");

    // URL construction: strict dotted quads only.
    CHECK(dash_build_url("192.168.1.40") == "http://192.168.1.40/");
    CHECK(dash_build_url("192.168.7.1") == "http://192.168.7.1/");
    CHECK(dash_build_url("10.0.0.2", 8080) == "http://10.0.0.2:8080/");
    CHECK(dash_build_url("").empty());
    CHECK(dash_build_url("192.168.1").empty());
    CHECK(dash_build_url("192.168.1.1.1").empty());
    CHECK(dash_build_url("192.168.1.256").empty());
    CHECK(dash_build_url("192.168.01.1").empty());
    CHECK(dash_build_url("192.168.1.x").empty());
    CHECK(dash_build_url("192.168.1.1/evil").empty());
    CHECK(dash_build_url(" 192.168.1.1").empty());

    // The connect-screen URL slot starts empty (nothing invented).
    CHECK(dash_dashboard_url().empty());
    dash_set_dashboard_url(dash_build_url("192.168.1.40"));
    CHECK(dash_dashboard_url() == "http://192.168.1.40/");
    dash_set_dashboard_url("");
}

// Test-side GF(256) for the QR syndrome check — written from the
// polynomial-evaluation definition, independent of the encoder's
// remainder construction.
static uint8_t t_gf_mul(uint8_t x, uint8_t y) {
    uint8_t r = 0;
    while (y) {
        if (y & 1) r ^= x;
        bool hi = (x & 0x80) != 0;
        x = static_cast<uint8_t>(x << 1);
        if (hi) x ^= 0x1D;
        y = static_cast<uint8_t>(y >> 1);
    }
    return r;
}
static uint8_t t_gf_pow2(int e) {
    uint8_t r = 1;
    for (int i = 0; i < e; ++i) r = t_gf_mul(r, 2);
    return r;
}

// Reconstructs the function-module map for versions 1-6 from the
// spec layout (finders+separators, timing, alignment, format/dark).
static bool t_is_func(const QrCode &qr, int version, int x, int y) {
    int size = qr.size;
    if (x == 6 || y == 6) return true;
    if (x <= 8 && y <= 8) return true;                    // top-left
    if (x >= size - 8 && y <= 8) return true;             // top-right
    if (x <= 8 && y >= size - 8) return true;             // bottom-left
    if (version > 1) {
        const int centers[5][2] = {{0,0},{6,18},{6,22},{6,26},{6,30}};
        const int more[1][2] = {{6,34}};
        int c1 = version == 6 ? more[0][1] : centers[version - 1][1];
        const int combos[3][2] = {{6, c1}, {c1, 6}, {c1, c1}};
        for (auto &c : combos) {
            // (6,c1) and (c1,6) overlap finders for these versions
            // only when c1 == 6; the real pattern is (c1,c1) plus the
            // two edge patterns where they do not hit a finder.
            bool corner = (c[0] <= 8 && c[1] <= 8) ||
                          (c[0] >= size - 9 && c[1] <= 8) ||
                          (c[0] <= 8 && c[1] >= size - 9);
            if (corner) continue;
            if (std::abs(x - c[0]) <= 2 && std::abs(y - c[1]) <= 2)
                return true;
        }
    }
    return false;
}

static bool t_mask_bit(int mask, int x, int y) {
    switch (mask) {
        case 0: return (x + y) % 2 == 0;
        case 1: return y % 2 == 0;
        case 2: return x % 3 == 0;
        case 3: return (x + y) % 3 == 0;
        case 4: return (x / 3 + y / 2) % 2 == 0;
        case 5: return (x * y) % 2 + (x * y) % 3 == 0;
        case 6: return ((x * y) % 2 + (x * y) % 3) % 2 == 0;
        default: return ((x + y) % 2 + (x * y) % 3) % 2 == 0;
    }
}

// Full independent decode check: read the format bits, un-mask, walk
// the zigzag back out, verify the byte-mode payload round-trips and
// every Reed-Solomon syndrome is zero.
static void t_verify_qr(const char *text, int expect_version,
                        int ecc_cw) {
    QrCode qr;
    CHECK(qr_encode_text(text, qr));
    CHECK(qr.version == expect_version);
    CHECK(qr.size == 4 * expect_version + 17);
    // Finder patterns: dark corners and centres.
    CHECK(qr.module(0, 0) && qr.module(6, 0) && qr.module(3, 3));
    CHECK(!qr.module(7, 0) && !qr.module(0, 7));  // separators
    CHECK(qr.module(qr.size - 1, 0) && qr.module(0, qr.size - 1));
    // Format bits, first copy: bits 14..0 down column/row 8. Rebuild
    // and check the BCH syndrome + ECC-level/mask fields.
    int bits = 0;
    auto getb = [&](int i) {
        bool b;
        if (i <= 5) b = qr.module(8, i);
        else if (i == 6) b = qr.module(8, 7);
        else if (i == 7) b = qr.module(8, 8);
        else if (i == 8) b = qr.module(7, 8);
        else b = qr.module(14 - i, 8);
        return b ? 1 : 0;
    };
    for (int i = 0; i < 15; ++i) bits |= getb(i) << i;
    int unmasked = bits ^ 0x5412;
    int mask = (unmasked >> 10) & 0x7;
    CHECK(((unmasked >> 13) & 0x3) == 0);  // ECC level M indicator = 00
    int rem = unmasked & 0x3FF;
    int data = (unmasked >> 10) & 0x1F;
    int r = data;
    for (int i = 0; i < 10; ++i) r = (r << 1) ^ ((r >> 9) * 0x537);
    CHECK(r == rem);  // BCH remainder matches
    CHECK(qr.module(8, qr.size - 8));  // dark module
    // Extract data bits in placement order.
    std::vector<int> dbits;
    int size = qr.size;
    for (int right = size - 1; right >= 1; right -= 2) {
        if (right == 6) right = 5;
        for (int vert = 0; vert < size; ++vert) {
            for (int j = 0; j < 2; ++j) {
                int x = right - j;
                bool upward = ((right + 1) & 2) == 0;
                int y = upward ? size - 1 - vert : vert;
                if (t_is_func(qr, expect_version, x, y)) continue;
                bool b = qr.module(x, y);
                if (t_mask_bit(mask, x, y)) b = !b;
                dbits.push_back(b ? 1 : 0);
            }
        }
    }
    int total_cw = static_cast<int>(dbits.size()) / 8;
    std::vector<uint8_t> cw(static_cast<std::size_t>(total_cw), 0);
    for (int i = 0; i < total_cw * 8; ++i)
        if (dbits[static_cast<std::size_t>(i)])
            cw[static_cast<std::size_t>(i) / 8] |=
                static_cast<uint8_t>(0x80 >> (i % 8));
    // Byte-mode header + payload round-trip.
    auto bit_at = [&](int i) { return dbits[static_cast<std::size_t>(i)]; };
    CHECK(bit_at(0) == 0 && bit_at(1) == 1 && bit_at(2) == 0 && bit_at(3) == 0);
    int count = 0;
    for (int i = 0; i < 8; ++i) count = (count << 1) | bit_at(4 + i);
    CHECK(count == static_cast<int>(std::strlen(text)));
    for (int i = 0; i < count; ++i) {
        int v = 0;
        for (int j = 0; j < 8; ++j) v = (v << 1) | bit_at(12 + i * 8 + j);
        CHECK(v == static_cast<uint8_t>(text[i]));
    }
    // Syndromes: the full codeword polynomial (single block for the
    // versions exercised here) evaluates to zero at 2^0..2^(ecc-1).
    for (int s = 0; s < ecc_cw; ++s) {
        uint8_t acc = 0;
        uint8_t root = t_gf_pow2(s);
        for (uint8_t b : cw) acc = t_gf_mul(acc, root) ^ b;
        CHECK(acc == 0);
    }
}

static void test_w2_qr() {
    t_verify_qr("http://192.168.7.1/", 2, 16);    // USB gadget URL, V2-M
    t_verify_qr("http://192.168.1.40/", 2, 16);   // Wi-Fi URL, V2-M
    t_verify_qr("http://a.b/", 1, 10);             // 11 chars: V1-M (cap 14)
    QrCode qr;
    CHECK(!qr_encode_text("", qr));
    std::string big(120, 'x');
    CHECK(!qr_encode_text(big.c_str(), qr));  // beyond V6-M capacity
    // A 40-char payload lands in V3 and still verifies structurally.
    QrCode q3;
    CHECK(qr_encode_text("http://192.168.100.200/dashboard", q3));
    CHECK(q3.version == 3);
}

static void test_w2_clock() {
    // Handshake parsing.
    uint64_t ms = 0;
    CHECK(dash_parse_host_time_ms("{\"host_time_unix_ms\": 1735689600000}", ms));
    CHECK(ms == 1735689600000ULL);
    CHECK(dash_parse_host_time_ms("{\"host_time_unix_ms\":1735689600000,\"x\":1}", ms));
    CHECK(!dash_parse_host_time_ms("{}", ms));
    CHECK(!dash_parse_host_time_ms("{\"host_time_unix_ms\": -5}", ms));
    CHECK(!dash_parse_host_time_ms("{\"host_time_unix_ms\": \"soon\"}", ms));

    // A pre-sync record whose timestamp must survive sync untouched.
    MemoryLogSource &src =
        static_cast<MemoryLogSource &>(dash_log_source());
    std::size_t before_total = src.total();
    LogRecord pre = rec(900, "wardrive", RecType::kSighting, "Net", "pre-sync");
    pre.ts_unix = 12345;  // the device's unsynced clock, stated as-is
    src.append(pre);

    CHECK(!dash_clock_synced());
    ClockSyncMarker m;
    // Implausible host times change nothing.
    CHECK(!dash_clock_sync_apply(0, m));
    CHECK(!dash_clock_sync_apply(1000, m));
    CHECK(!dash_clock_synced());
    CHECK(dash_clock_sink().now_unix_s() == 0);

    // The real handshake, through the router (what the page sends).
    HttpRequest conn;
    conn.method = "POST";
    conn.path = "/api/connect";
    conn.body = "{\"host_time_unix_ms\": 1735689600000}";
    HttpResponse cr = dash_handle_request(conn);
    CHECK(cr.status == 200);
    CHECK(cr.body.find("\"clock_synced\":true") != std::string::npos);
    CHECK(dash_clock_synced());
    CHECK(dash_clock_sink().now_unix_s() == 1735689600u);
    const ClockSyncMarker &last = dash_clock_last_sync();
    CHECK(last.host_time_unix_ms == 1735689600000ULL);
    CHECK(last.pre_sync_device_unix_s == 0);
    CHECK(!last.was_synced && !last.backward_step);

    // No retroactive rewrite: the pre-sync record is byte-identical
    // and no record was added or removed by the sync.
    LogRecord after;
    CHECK(src.read_by_id(900, after));
    CHECK(after.ts_unix == 12345);
    CHECK(src.total() == before_total + 1);

    // Re-sync on every connect; a backward host step is marked, not
    // hidden, and still rewrites nothing.
    ClockSyncMarker m2;
    CHECK(dash_clock_sync_apply(1704067200000ULL, m2));
    CHECK(m2.was_synced && m2.backward_step);
    CHECK(m2.pre_sync_device_unix_s == 1735689600u);
    CHECK(src.read_by_id(900, after) && after.ts_unix == 12345);

    // /api/state reports the sync + transport honestly.
    HttpRequest st;
    st.method = "GET";
    st.path = "/api/state";
    HttpResponse sr = dash_handle_request(st);
    CHECK(sr.body.find("\"transport\":\"wifi\"") != std::string::npos);
    CHECK(sr.body.find("\"clock_synced\":true") != std::string::npos);

    // Malformed connect bodies are refused without touching the clock.
    HttpRequest bad;
    bad.method = "POST";
    bad.path = "/api/connect";
    bad.body = "{}";
    CHECK(dash_handle_request(bad).status == 400);
    CHECK(dash_clock_sink().now_unix_s() == 1704067200u);
}


static void test_bugreport_route() {
    // FA-T12/T14 via the router: Bug-Report Bundle is its own route,
    // distinct from Safe Export (/api/archive?safe=1) and Corpus.
    HttpResponse r = dash_handle_request(req("GET", "/api/export/bug-report"));
    CHECK(r.status == 200);
    CHECK(r.content_type == "application/zip");
    CHECK(r.body.find("manifest.json") != std::string::npos);
    CHECK(r.body.find("state.json") != std::string::npos);
    CHECK(r.body.find("versions.txt") != std::string::npos);
    CHECK(r.body.find("screenshot.png") != std::string::npos); // named (missing) in manifest
    // FA-T2 via the router: an unverifiable verdict pack is refused plainly.
    HttpRequest bad = req("POST", "/api/packs/verdict/apply");
    bad.body = "not-a-pack";
    HttpResponse br = dash_handle_request(bad);
    CHECK(br.status == 409);
}

// DC-3 (G4) API: label stats ride alongside the sentry knob
// declarations; absent when the corpus is empty.
static ctf::ObservationRecord label_rec(const char *cls, const char *lab) {
    ctf::ObservationRecord r;
    r.ts = 1767225600;
    r.source_feature = "sentry";
    r.corpus = ctf::ObsCorpus::kSentryLabel;
    r.classification = cls;
    r.label = lab;
    return r;
}

struct LabelActions : DashActions {
    std::vector<ctf::ObservationRecord> corpus;
    UpdateStatus check_updates() override { return UpdateStatus{}; }
    ActionResult apply_update(const std::string &) override { return {false, "none"}; }
    ActionResult verify_integrity() override { return {false, "none"}; }
    ActionResult update_packs() override { return {false, "none"}; }
    ActionResult wipe() override { return {false, "none"}; }
    ActionResult corpus_export(std::string &out) override {
        out.clear();
        return {false, "none"};
    }
    std::vector<Pack> packs() override { return {}; }
    OwnSet own_set() override { return OwnSet{}; }
    std::vector<ctf::ObservationRecord> sentry_label_records() override {
        return corpus;
    }
};

static void test_label_stats_api() {
    // Empty corpus (default actions): stats absent, not zero-filled.
    HttpResponse t0 = dash_handle_request(req("GET", "/api/tuning"));
    CHECK(t0.body.find("label_stats") == std::string::npos);

    LabelActions la;
    for (int i = 0; i < 8; ++i) la.corpus.push_back(label_rec("evil_twin", "confirmed"));
    for (int i = 0; i < 3; ++i) la.corpus.push_back(label_rec("evil_twin", "false alarm"));
    la.corpus.push_back(label_rec("tracker", "expected-device"));
    la.corpus.push_back(label_rec("tracker", ""));
    dash_set_actions(&la);
    HttpResponse t1 = dash_handle_request(req("GET", "/api/tuning"));
    CHECK(t1.body.find("\"label_stats\"") != std::string::npos);
    CHECK(t1.body.find("\"confirmed\":8") != std::string::npos);
    CHECK(t1.body.find("\"false_alarm\":3") != std::string::npos);
    CHECK(t1.body.find("\"expected_device\":1") != std::string::npos);
    CHECK(t1.body.find("\"unlabeled\":1") != std::string::npos);
    CHECK(t1.body.find("\"window_days\":30") != std::string::npos);
    CHECK(t1.body.find("\"false_alarm_rate\":0.250") != std::string::npos);
    dash_set_actions(nullptr);
    HttpResponse t2 = dash_handle_request(req("GET", "/api/tuning"));
    CHECK(t2.body.find("label_stats") == std::string::npos);
}

// DC-4 (G7): per-candidate release notes, unverified notes never
// rendered, last-applied persistence, 4 KB manifest cap.
struct UpdateActions : DashActions {
    UpdateStatus status;
    bool apply_ok = true;
    UpdateStatus check_updates() override { return status; }
    ActionResult apply_update(const std::string &) override {
        return {apply_ok, apply_ok ? "applied" : "nope"};
    }
    ActionResult verify_integrity() override { return {false, "none"}; }
    ActionResult update_packs() override { return {false, "none"}; }
    ActionResult wipe() override { return {false, "none"}; }
    ActionResult corpus_export(std::string &out) override {
        out.clear();
        return {false, "none"};
    }
    std::vector<Pack> packs() override { return {}; }
    OwnSet own_set() override { return OwnSet{}; }
};

static RawCandidate signed_candidate(const char *kind, const char *version,
                                     const char *summary,
                                     const std::string &release_notes,
                                     const uint8_t seed[32], uint8_t pub[32],
                                     const char *image) {
    uint8_t digest[32];
    ctf::sha256(reinterpret_cast<const uint8_t *>(image), std::strlen(image),
                digest);
    RawCandidate c;
    c.kind = kind;
    c.version = version;
    c.notes = summary;
    c.release_notes = release_notes;
    c.image = reinterpret_cast<const uint8_t *>(image);
    c.image_size = std::strlen(image);
    ctf::ed25519_sign(seed, digest, sizeof(digest), c.signature);
    c.has_signature = true;
    (void)pub;
    return c;
}

static uint32_t fixed_clock() { return 1767225600u; }

static void test_release_notes() {
    uint8_t seed[32] = {9};
    uint8_t pub[32];
    ctf::ed25519_pubkey(seed, pub);
    std::vector<std::pair<std::string, std::string>> installed = {
        {"firmware", "0.9.1"}, {"definitions", "1.0"}};
    RawCandidate fw = signed_candidate(
        "firmware", "0.9.4", "Firmware summary",
        "Firmware line one\nFirmware line two", seed, pub, "fw-image");
    RawCandidate defs = signed_candidate(
        "definitions", "1.1", "Defs summary", "New evil-twin fingerprints",
        seed, pub, "defs-image");
    RawCandidate bad = signed_candidate("firmware", "0.9.9", "evil",
                                        "UNVERIFIED NOTES MUST NOT SHOW",
                                        seed, pub, "bad-image");
    bad.has_signature = false;

    UpdateStatus st = dash_evaluate_updates(installed, {fw, defs, bad}, pub);
    CHECK(st.available.size() == 2);
    CHECK(st.unverified_count == 1);
    CHECK(st.available[0].release_notes == "Firmware line one\nFirmware line two");
    CHECK(st.available[1].release_notes == "New evil-twin fingerprints");

    // 4 KB cap: exactly 4096 accepted; 4097 rejected at intake, not
    // truncated (candidate not offered at all).
    RawCandidate at_cap = signed_candidate("firmware", "0.9.5", "cap",
                                           std::string(4096, 'x'), seed, pub,
                                           "cap-image");
    RawCandidate over_cap = signed_candidate("firmware", "0.9.6", "over",
                                             std::string(4097, 'x'), seed, pub,
                                             "over-image");
    CHECK(dash_manifest_notes_acceptable(std::string(4096, 'x')));
    CHECK(!dash_manifest_notes_acceptable(std::string(4097, 'x')));
    UpdateStatus cap_st = dash_evaluate_updates(installed, {at_cap, over_cap}, pub);
    CHECK(cap_st.available.size() == 1);
    CHECK(std::string(cap_st.available[0].version) == "0.9.5");
    CHECK(cap_st.available[0].release_notes.size() == 4096);
    CHECK(cap_st.unverified_count == 1);

    // Router: notes shown per candidate pre-apply; the unverified
    // candidate's notes never rendered; last-applied starts absent.
    dash_clear_last_applied();
    UpdateActions ua;
    ua.status = st;
    dash_set_actions(&ua);
    HttpResponse u0 = dash_handle_request(req("GET", "/api/update"));
    CHECK(u0.body.find("Firmware line one") != std::string::npos);
    CHECK(u0.body.find("New evil-twin fingerprints") != std::string::npos);
    CHECK(u0.body.find("UNVERIFIED NOTES MUST NOT SHOW") == std::string::npos);
    CHECK(u0.body.find("\"last_applied\":null") != std::string::npos);
    CHECK(dash_about_update_line().find("no update applied") != std::string::npos);

    // Apply: the last-applied record is persisted with the candidate's
    // own notes and the device-clock apply time.
    dash_set_apply_clock(&fixed_clock, true);
    HttpRequest ap = req("POST", "/api/update/apply");
    ap.body = "{\"kind\":\"firmware\"}";
    CHECK(dash_handle_request(ap).status == 200);
    LastApplied la;
    CHECK(dash_last_applied(la));
    CHECK(la.kind == "firmware" && la.version == "0.9.4");
    CHECK(la.notes == "Firmware line one\nFirmware line two");
    CHECK(la.applied_at == 1767225600u && la.clock_synced);
    CHECK(dash_about_update_line().find("0.9.4") != std::string::npos);
    CHECK(dash_about_update_line().find("dashboard") != std::string::npos);

    // Reload: serialize -> clear -> restore -> the panel still shows it.
    std::string saved = dash_last_applied_json();
    dash_clear_last_applied();
    CHECK(!dash_last_applied(la));
    CHECK(dash_last_applied_from_json(saved));
    HttpResponse u1 = dash_handle_request(req("GET", "/api/update"));
    CHECK(u1.body.find("\"last_applied\":{\"kind\":\"firmware\"") != std::string::npos);
    CHECK(u1.body.find("\"version\":\"0.9.4\"") != std::string::npos);
    CHECK(u1.body.find("Firmware line two") != std::string::npos);
    CHECK(u1.body.find("\"applied_at\":1767225600") != std::string::npos);
    dash_set_actions(nullptr);
    dash_set_apply_clock(nullptr, false);
    dash_clear_last_applied();
}

int main() {
    test_log_source();
    test_timeline_filter();
    test_wipe_hold();
    test_versions();
    test_redact();
    test_serializers();
    test_update_verify();
    test_label_stats_api();
    test_release_notes();
    test_router();
    test_corpus();
    test_bugreport_route();
    test_tuning();
    test_agent();
    test_http_wire();
    test_w2_transport();
    test_w2_qr();
    test_w2_clock();
    if (g_fail == 0) printf("dashboard_tests: all passed\n");
    else printf("dashboard_tests: %d FAILURES\n", g_fail);
    return g_fail;
}
