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
#include "features/dashboard/dash_export.h"
#include "features/dashboard/dash_http.h"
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

int main() {
    test_log_source();
    test_timeline_filter();
    test_wipe_hold();
    test_versions();
    test_redact();
    test_serializers();
    test_update_verify();
    test_router();
    test_corpus();
    test_http_wire();
    if (g_fail == 0) printf("dashboard_tests: all passed\n");
    else printf("dashboard_tests: %d FAILURES\n", g_fail);
    return g_fail;
}
