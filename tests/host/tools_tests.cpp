// Host tests for Lane 4 (Tools + platform) logic the LVGL sim cannot
// reach: signing, export formatting, pack handling, NTLMv2, SATCOM,
// ESP-NOW framing, bus parsing, GPS. Run: tests/host/run_tools_tests.sh
//
// Expected values come from published vectors where they exist
// (RFC 8032, RFC 1320/1321 suites, FIPS 180-4 examples, MS-NLMP
// worked-example chain cross-checked with a reference HMAC-MD5).

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "features/tools/ctf_crypto.h"
#include "features/tools/ctf_hashes.h"
#include "features/tools/tools_files.h"
#include "features/tools/tools_gps.h"
#include "features/tools/tools_identity.h"
#include "features/tools/tools_intel.h"
#include "features/tools/tools_mesh_bus.h"
#include "features/tools/tools_report.h"
#include "features/tools/tools_scripts.h"
#include "features/tools/tools_residual.h"
#include "features/tools/tools_storage.h"

static int g_checks = 0, g_fails = 0;
static void check(bool cond, const char *name) {
    ++g_checks;
    if (!cond) { ++g_fails; std::printf("FAIL %s\n", name); }
    else std::printf("ok   %s\n", name);
}
static bool hex_eq(const uint8_t *data, std::size_t n, const char *hex) {
    char buf[256];
    if (2 * n + 1 > sizeof(buf)) return false;
    ctf::hex_encode(data, n, buf);
    return std::strcmp(buf, hex) == 0;
}
static void unhex(const char *s, uint8_t *out) {
    while (s[0] && s[1]) {
        unsigned v;
        std::sscanf(s, "%2x", &v);
        *out++ = uint8_t(v);
        s += 2;
    }
}

int main() {
    using namespace ctf;

    // ---------- hashes ----------
    uint8_t digest[64];
    md5((const uint8_t *)"", 0, digest);
    check(hex_eq(digest, 16, "d41d8cd98f00b204e9800998ecf8427e"), "md5 empty (RFC 1321)");
    md5((const uint8_t *)"abc", 3, digest);
    check(hex_eq(digest, 16, "900150983cd24fb0d6963f7d28e17f72"), "md5 abc (RFC 1321)");
    md4((const uint8_t *)"", 0, digest);
    check(hex_eq(digest, 16, "31d6cfe0d16ae931b73c59d7e0c089c0"), "md4 empty (RFC 1320)");
    md4((const uint8_t *)"abc", 3, digest);
    check(hex_eq(digest, 16, "a448017aaf21d8525fc10ae87aa6729d"), "md4 abc (RFC 1320)");
    md4((const uint8_t *)"abcdefghijklmnopqrstuvwxyz", 26, digest);
    check(hex_eq(digest, 16, "d79e1c308aa5bbcdeea8ed63df412da9"), "md4 alphabet (RFC 1320)");
    {
        uint8_t key[16];
        std::memset(key, 0x0b, 16);
        hmac_md5(key, 16, (const uint8_t *)"Hi There", 8, digest);
        check(hex_eq(digest, 16, "9294727a3638bb1c13f48ef8158bfc9d"), "hmac-md5 (RFC 2202 case 1)");
    }
    sha256((const uint8_t *)"abc", 3, digest);
    check(hex_eq(digest, 32, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"),
          "sha256 abc (FIPS 180-4)");
    sha512((const uint8_t *)"abc", 3, digest);
    check(hex_eq(digest, 64,
                 "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
                 "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f"),
          "sha512 abc (FIPS 180-4)");

    // ---------- Ed25519 ----------
    uint8_t seed[32], pub[32], sig[64];
    unhex("9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60", seed);
    ed25519_pubkey(seed, pub);
    check(hex_eq(pub, 32, "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a"),
          "ed25519 pubkey (RFC 8032 vector 1)");
    ed25519_sign(seed, (const uint8_t *)"", 0, sig);
    check(hex_eq(sig, 64,
                 "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e0652249015"
                 "55fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b"),
          "ed25519 sign (RFC 8032 vector 1)");
    check(ed25519_verify(pub, (const uint8_t *)"", 0, sig), "ed25519 verify");
    sig[40] ^= 1;
    check(!ed25519_verify(pub, (const uint8_t *)"", 0, sig), "ed25519 tamper rejected");
    {
        char fp[17];
        ed25519_fingerprint(pub, fp);
        check(std::strlen(fp) == 16, "fingerprint is 16 hex chars");
    }

    // ---------- identity ----------
    {
        // Deterministic entropy -> stable identity across "reboots".
        auto fill = [](uint8_t *out, std::size_t n) {
            for (std::size_t i = 0; i < n; ++i) out[i] = uint8_t(0xA0 + i);
        };
        identity_set_entropy(fill);
        uint8_t s1[32], s2[32];
        bool gen = false;
        check(identity_seed(s1, &gen) && gen, "identity generated at first run");
        check(identity_seed(s2) && std::memcmp(s1, s2, 32) == 0,
              "identity persists across calls");
        check(identity_fingerprint().size() == 16, "device fingerprint shape");
        check(identity_device_id().rfind("ctf-", 0) == 0, "device id prefix");
    }

    // ---------- findings + report ----------
    Finding f1{1766505600, "Home", "wifi", "AA:BB:CC:DD:EE:FF", "unknown router seen", true, 28.8, -81.3};
    Finding f2{1766505700, "", "alert", "DE:AD:BE:EF:00:01", "tracker-like beacon nearby", false, 0, 0};
    Finding f3{1766505800, "Home", "posture", "Front door lock", "grade B - auto-lock off", false, 0, 0};
    {
        Finding round;
        check(finding_parse(finding_canonical(f1), round) && round.has_fix &&
                  round.identity == f1.identity && round.verdict == f1.verdict,
              "finding canonical round-trip (with fix)");
        check(finding_parse(finding_canonical(f2), round) && !round.has_fix,
              "finding canonical round-trip (no fix)");
    }
    ReportMeta meta;
    meta.generated_ts = 1766505900;
    meta.report_id = make_report_id(meta.generated_ts, 3);
    meta.place = "Home";
    meta.packs = {{"oui-spy", "2026.12"}};
    const std::vector<Finding> findings = {f1, f2, f3};
    const std::string report = build_signed_report(meta, findings, seed);
    check(report.find("Report ID: " + meta.report_id) != std::string::npos, "report header: id");
    check(report.find("Device ID: ctf-") != std::string::npos, "report header: device id");
    check(report.find("Definition packs:") != std::string::npos, "report header: packs");
    check(report.find("Devices seen: 1") != std::string::npos, "report summary: devices");
    check(report.find("Alerts: 1") != std::string::npos, "report summary: alerts");
    check(report.find("Posture grades issued: 1") != std::string::npos, "report summary: posture");
    check(report.find("no fix") != std::string::npos, "report rows: literal 'no fix'");
    check(report.find("SIGNATURE") != std::string::npos, "report signature block present");
    check(report_verify(report, pub), "report_verify accepts own report");
    {
        std::string tampered = report;
        const auto p = tampered.find("unknown router");
        tampered[p] = 'X';
        check(!report_verify(tampered, pub), "report_verify rejects tampered row");
    }
    const std::string companion = build_companion(meta, findings);
    check(companion.find("tracker-like beacon") != std::string::npos &&
              companion.find("no GPS location was recorded") != std::string::npos,
          "companion: sentence form + no-GPS wording");
    const std::string csv = build_csv(findings);
    check(csv.find("timestamp,place,category,identity,verdict,latitude,longitude") == 0,
          "csv header field order");
    check(csv.find("28.800000,-81.300000") != std::string::npos, "csv carries fix");
    {
        // The no-fix row ends with two empty coordinate cells.
        const auto p = csv.find("tracker-like");
        check(csv.substr(p).find(",,\n") != std::string::npos, "csv no-fix = empty lat/lon");
    }
    const std::string kml = build_kml(meta, findings);
    check(kml.find("<Point>") != std::string::npos &&
              kml.find("2 finding(s) had no GPS fix") != std::string::npos,
          "kml: points only for fixes + unlocated count comment");
    check(kml.find("DE:AD:BE:EF") == std::string::npos, "kml: no-fix finding absent");
    const std::string wigle = build_wigle_csv(findings, "CYD");
    check(wigle.find("WigleWifi-1.6") == 0 && wigle.find("AA:BB:CC:DD:EE:FF") != std::string::npos,
          "wigle csv: header + wifi row");

    // ---------- storage + verified write + export ----------
    Storage &st = tools_storage();
    storage_memory_set_present(true);
    {
        check(verified_write(st, "/t/a.txt", std::string("hello")) == StorageProblem::kNone,
              "verified_write ok");
        check(verified_write(st, "/t/empty.bin", std::string("")) == StorageProblem::kEmptyWrite,
              "verified_write: empty = failure (FT-73)");
        storage_memory_fail_next_write(true);
        check(verified_write(st, "/t/b.txt", std::string("x")) == StorageProblem::kWriteFailed,
              "verified_write: write failure surfaced (FT-72)");
        storage_memory_corrupt_next_read(true);
        check(verified_write(st, "/t/c.txt", std::string("x")) == StorageProblem::kVerifyMismatch,
              "verified_write: read-back mismatch surfaced (M111)");
        const StorageStatus status = st.probe();
        check(status.present && status.total_bytes > 0 && status.fs_name[0] != 0,
              "storage probe reports size + filesystem (FT-74)");
    }
    {
        // Log store + export bundle end to end.
        check(log_append(st, f1) == StorageProblem::kNone, "log append 1 verified");
        check(log_append(st, f2) == StorageProblem::kNone, "log append 2 verified");
        std::vector<Finding> logged;
        check(log_read_all(st, logged) && logged.size() == 2, "log read back 2 findings");
        const ExportResult r = export_bundle(st, meta, logged, seed);
        check(r.ok(), "export bundle all files verified");
        bool saw_report = false, saw_kml = false, saw_csv = false, saw_wigle = false;
        for (const auto &fr : r.files) {
            if (fr.name == "report.txt") saw_report = true;
            if (fr.name == "map.kml") saw_kml = true;
            if (fr.name == "findings.csv") saw_csv = true;
            if (fr.name == "wigle.csv") saw_wigle = true;
        }
        check(saw_report && saw_kml && saw_csv && saw_wigle, "export file set complete");
        // Export still succeeds with NO findings having a GPS fix.
        const ExportResult r2 = export_bundle(st, meta, {f2, f3}, seed);
        check(r2.ok(), "export with zero fixes still succeeds (no-GPS never blocks)");
        // Failed storage -> export reports failure per file.
        storage_memory_fail_next_write(true);
        const ExportResult r3 = export_bundle(st, meta, logged, seed);
        check(!r3.ok(), "export surfaces storage failure, never silent");
    }

    // ---------- config backup ----------
    {
        const std::vector<ConfigEntry> entries = {{"wifi.home", "HomeNet"}, {"tools.ttl", "24"}};
        const std::string blob = config_backup_serialize(entries);
        std::vector<ConfigEntry> back;
        check(config_backup_parse(blob, back) && back.size() == 2 &&
                  back[0].value == "HomeNet",
              "config backup round-trip");
        std::string corrupt = blob;
        corrupt[12] ^= 0xFF;
        check(!config_backup_parse(corrupt, back), "config backup: corruption rejected whole");
        check(config_backup_save(st, "/cfg/backup.bin", entries) == StorageProblem::kNone &&
                  config_backup_load(st, "/cfg/backup.bin", back) && back.size() == 2,
              "config backup save/load via verified write");
    }

    // ---------- definition packs (FT-75) ----------
    {
        uint8_t signer_seed[32], signer_pub[32];
        unhex("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f", signer_seed);
        ed25519_pubkey(signer_seed, signer_pub);
        std::vector<uint8_t> pack;
        const char *magic = "CTFPACK1";
        pack.insert(pack.end(), magic, magic + 8);
        const char *name = "oui-spy";
        pack.insert(pack.end(), name, name + std::strlen(name) + 1);
        auto put32 = [&](uint32_t v) {
            for (int i = 0; i < 4; ++i) pack.push_back(uint8_t(v >> (8 * i)));
        };
        const std::string body = "oui|AABBCC|Acme\n";
        put32(7);
        put32(uint32_t(body.size()));
        pack.insert(pack.end(), body.begin(), body.end());
        uint8_t psig[64];
        ed25519_sign(signer_seed, pack.data(), pack.size(), psig);
        pack.insert(pack.end(), psig, psig + 64);
        PackInfo info;
        std::size_t off = 0;
        check(pack_inspect(pack, info, off) && info.name == "oui-spy" && info.version == 7,
              "pack inspect");
        check(pack_verify(pack, signer_pub), "pack verify: good signature accepted");
        std::vector<uint8_t> forged = pack;
        forged[off] ^= 1;
        check(!pack_verify(forged, signer_pub), "pack verify: forged body rejected (FT-75)");
        check(!pack_verify(pack, pub), "pack verify: wrong signer rejected");
    }

    // ---------- file manager ----------
    {
        FileListing listing;
        check(file_list(st, "/", listing) && listing.dir_count >= 1, "file_list root");
        check(file_size_human(512) == "512 B" && file_size_human(2048) == "2.0 KiB",
              "file_size_human");
    }

    // ---------- SATCOM ----------
    {
        const char *tle =
            "ISS (ZARYA)\n"
            "1 25544U 98067A   24001.50000000  .00016717  00000-0  10270-3 0  9000\n"
            "2 25544  51.6400 208.9163 0006703  69.9862  25.2906 15.72147104    10";
        TleSat sat;
        check(tle_parse(tle, sat) && sat.valid, "tle parse");
        check(sat.inclination_deg > 51.6 && sat.inclination_deg < 51.7, "tle inclination");
        const double period_min = 1440.0 / sat.mean_motion_rev_day;
        check(period_min > 90 && period_min < 95, "tle period ~92 min");
        const SatPosition p = sat_position_at(sat, 1766505600);
        check(p.valid && p.alt_km > 300 && p.alt_km < 500, "sat altitude plausible (~ISS)");
        check(p.lat_deg >= -51.7 && p.lat_deg <= 51.7, "sat latitude within inclination");
        SatPass pass;
        check(sat_next_pass(sat, 28.8, -81.3, 30, 1766505600, 3 * 86400, 10, pass) &&
                  pass.max_elev_deg >= 10 && pass.los_ts > pass.aos_ts,
              "sat pass prediction finds a pass in 3 days");
        check(!tle_parse("garbage", sat), "tle garbage rejected");
    }

    // ---------- NTLMv2 ----------
    {
        uint8_t nth[16];
        nt_hash("Password", nth);
        check(hex_eq(nth, 16, "a4f49c406510bdcab6824ee7c30fd852"), "nt hash of 'Password'");
        Ntlmv2Capture cap;
        cap.user = "User";
        cap.domain = "Domain";
        const uint8_t sc[8] = {0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef};
        std::memcpy(cap.server_challenge, sc, 8);
        const uint8_t blob[] = {0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
        cap.blob.assign(blob, blob + sizeof(blob));
        // MS-NLMP worked-example chain, cross-checked against a
        // reference HMAC-MD5 implementation.
        unhex("c60618298cac38e518bac188e58825e0", cap.nt_proof_str);
        check(ntlmv2_check("Password", cap), "ntlmv2 proof matches worked example");
        check(!ntlmv2_check("Passw0rd", cap), "ntlmv2 wrong password rejected");
        std::size_t tried = 0;
        const std::string hit = ntlmv2_crack(cap, {"letmein", "admin", "Password"}, &tried);
        check(hit == "Password" && tried == 3, "ntlmv2 crack finds password, counts tries");
        check(ntlmv2_crack(cap, {"nope", "nada"}).empty(), "ntlmv2 crack miss = empty");
    }

    // ---------- dead drop ----------
    {
        const uint32_t id = dead_drop_post(st, "meet at the bench", 1000, 3600);
        check(id != 0, "dead drop post");
        std::vector<DeadDropMessage> msgs;
        check(dead_drop_list(st, 2000, false, msgs) && msgs.size() == 1 &&
                  msgs[0].note == "meet at the bench",
              "dead drop list");
        check(dead_drop_list(st, 99999, true, msgs) && msgs.empty(),
              "dead drop expiry prunes");
        const uint32_t id2 = dead_drop_post(st, "second", 2000, 0);
        check(dead_drop_take(st, id2), "dead drop take (pickup removes)");
        check(!dead_drop_take(st, id2), "dead drop take twice = false");
    }

    // ---------- OUI + intel packs ----------
    {
        check(oui_lookup("2C:33:61:AA:BB:CC") == "Espressif", "oui built-in lookup");
        check(oui_lookup("00:00:00:00:00:00").empty(), "oui unknown = empty");
        std::vector<IntelEntry> entries;
        const std::size_t n = intel_pack_parse(
            "# comment\noui|AABBCC|Acme Corp\new|EW-1|Title|Body text\nbad line\n", entries);
        check(n == 2 && entries[0].kind == "oui" && entries[1].kind == "ew",
              "intel pack parse");
        check(oui_lookup("AA:BB:CC:00:00:00") == "Acme Corp", "oui pack entry extends table");
    }

    // ---------- GPS ----------
    {
        GpsFix fix;
        check(nmea_parse("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47", fix) &&
                  fix.valid && fix.satellites == 8,
              "nmea GGA parse");
        check(fix.lat > 48.117 && fix.lat < 48.118 && fix.lon > 11.516 && fix.lon < 11.517,
              "nmea coord conversion");
        check(!nmea_parse("$GPGGA,123519,4807.038,N,01131.000,E,1,08,0.9,545.4,M,46.9,M,,*00", fix),
              "nmea bad checksum rejected");
        NmeaStream stream;
        GpsFix streamed;
        check(!stream.feed("$GPGGA,123519,4807.038,N,", streamed), "nmea stream partial = no fix");
        check(stream.feed("01131.000,E,1,08,0.9,545.4,M,46.9,M,,*47\r\n", streamed) && streamed.valid,
              "nmea stream completes");
        const std::vector<Poi> pois = {{"far", 0, 0}, {"near", 48.12, 11.52}};
        double d = 0;
        check(poi_nearest(pois, fix.lat, fix.lon, &d) == 1 && d < 1000, "poi nearest");
        GeofenceTracker tracker;
        tracker.fence = {"site", 48.1173, 11.5167, 500};
        check(tracker.update(0, 0).empty(), "geofence prime: no event");
        check(tracker.update(fix.lat, fix.lon) == "enter:site", "geofence enter event");
        check(tracker.update(0, 0) == "exit:site", "geofence exit event");
        const MapTile t = map_tile_for(48.1173, 11.5167, 12);
        check(t.x == 2179 && t.y == 1421, "map tile z12 (slippy reference values)");
    }

    // ---------- ESP-NOW ----------
    {
        std::vector<uint8_t> payload(1000);
        for (std::size_t i = 0; i < payload.size(); ++i) payload[i] = uint8_t(i * 7 + 3);
        EspNowSender sender;
        sender.begin(9, payload, 200);
        check(sender.chunk_count() == 5, "espnow chunking 1000B / 200B = 5");
        EspNowReceiver receiver;
        check(receiver.on_frame(sender.begin_frame()), "espnow begin");
        for (uint32_t i = 0; i < sender.chunk_count(); ++i) {
            EspNowFrame f;
            check(sender.chunk_frame(i, f), "espnow chunk frame");
            const auto wire = espnow_frame_encode(f);
            check(wire.size() <= 14 + kEspNowMaxPayload + 2 - 40 + 40, "espnow wire size sane");
            EspNowFrame decoded;
            check(espnow_frame_decode(wire.data(), wire.size(), decoded), "espnow decode");
            receiver.on_frame(decoded);
        }
        check(!sender.complete(), "espnow not complete before ack");
        check(sender.on_ack(receiver.ack_frame()) && sender.complete(), "espnow ack completes");
        check(receiver.on_frame(sender.end_frame()), "espnow end frame CRC ok");
        std::vector<uint8_t> back;
        check(receiver.assemble(back) && back == payload, "espnow reassembly byte-exact");
        // Corrupted frame rejected.
        EspNowFrame f;
        sender.chunk_frame(0, f);
        auto wire = espnow_frame_encode(f);
        wire[20] ^= 0xFF;
        EspNowFrame decoded;
        check(!espnow_frame_decode(wire.data(), wire.size(), decoded),
              "espnow corrupt frame rejected by CRC");
        // Dropped chunk: missing list + incomplete end.
        EspNowReceiver r2;
        r2.on_frame(sender.begin_frame());
        for (uint32_t i = 0; i < sender.chunk_count(); ++i) {
            if (i == 2) continue;
            EspNowFrame cf;
            sender.chunk_frame(i, cf);
            r2.on_frame(cf);
        }
        check(!r2.complete() && !r2.on_frame(sender.end_frame()),
              "espnow missing chunk blocks completion");
    }

    // ---------- bus tools ----------
    {
        std::vector<BusOp> ops;
        std::string err;
        check(bus_parse_script("[ 0x9F r:3 ]", ops, err) && ops.size() == 4,
              "bus parse: start/write/read3/stop");
        check(ops[1].kind == BusOpKind::kWriteByte && ops[1].value == 0x9F &&
                  ops[2].kind == BusOpKind::kRead && ops[2].value == 3,
              "bus parse op values");
        check(bus_parse_script("[ \"AB\" d:100 A ]", ops, err) && ops.size() == 6,
              "bus parse: string/delay/aux");
        check(!bus_parse_script("[ 0x1FF ]", ops, err) && !err.empty(),
              "bus parse: oversized byte rejected with error");
        check(!bus_parse_script("[ ~ ]", ops, err), "bus parse: bad char rejected");
        uint8_t rom[8] = {0x01, 0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC, 0x00};
        rom[7] = dallas_crc8(rom, 7);
        check(ibutton_rom_valid(rom), "ibutton rom crc valid");
        rom[3] ^= 1;
        check(!ibutton_rom_valid(rom), "ibutton rom crc detects corruption");
        check(i2c_scan_format({0x3C, 0x50}) == "0x3C 0x50", "i2c scan format");
    }

    // ---------- scripts integration point ----------
    {
        const ScriptInfo info = script_info_parse("/scripts/demo.js",
                                                  "// @name Demo\n// @version 1.2\n");
        check(info.name == "Demo" && info.version == "1.2", "script header parse");
        check(!script_engine_present(), "script engine honestly absent");
        std::string out;
        check(script_run(st, "/scripts/demo.js", out) == ScriptRunStatus::kRuntimeNotInstalled,
              "script run reports runtime-not-installed, never fakes execution");
        check(verified_write(st, "/scripts/demo.js", std::string("// @name Demo\n")) ==
                  StorageProblem::kNone,
              "seed a script file");
        std::vector<ScriptInfo> scripts;
        check(script_list(st, "/scripts", scripts) && scripts.size() == 1 &&
                  scripts[0].name == "Demo",
              "script list from storage");
    }


    // ---------- Lane 4 residuals ----------
    {
        UsbDeviceDesc kb; kb.vid=0x1234; kb.interfaces={{3,1,1},{8,0,0}};
        auto hv = badusb_hunter_assess(kb);
        check(hv.level=="DANGEROUS", "badusb hunter: kb+storage composite dangerous (M69)");
        UsbDeviceDesc mouse; mouse.vid=0x046d; mouse.has_serial=true; mouse.interfaces={{3,0,2}};
        check(badusb_hunter_assess(mouse).level=="LOW RISK", "badusb hunter: known mouse low risk");
        std::vector<DuckyAction> acts; std::string err;
        check(ducky_parse("STRING hi\nDELAY 100\nENTER\n", acts, err) && acts.size()==3, "ducky dry-run parse (M103)");
        check(!ducky_parse("FLYAWAY\n", acts, err), "ducky unknown command rejected");
        DuckyIdentity did; check(ducky_identity_valid(did, err), "ducky identity valid (M304)");
        check(jiggler_pattern(42,5).size()==5, "mouse jiggler pattern (M306)");
        PrinterService pr{"OfficeJet","192.168.1.50",9100,"_pdl-datastream._tcp"};
        check(printer_classify(pr).find("9100")!=std::string::npos, "printer classify 9100 (M98)");
        check(printer_risk_flags(pr)[0].find("unauthenticated")!=std::string::npos, "printer risk flag");
        SerialCliState cli; cli.live_log={"boot ok","scan done"}; cli.prev_log={"old"};
        check(serial_cli_execute(cli,"help").find("dump_session")!=std::string::npos, "serial CLI help (M183)");
        check(serial_cli_execute(cli,"dump_session prev").find("old")!=std::string::npos, "dump_session prev (M559)");
        check(companion_parse_summary("{\"device\":\"detector2\",\"kind\":\"hit\"}").find("detector2")!=std::string::npos, "companion line summary (M270/M560)");
        check(clock_format_12h(13,5,9)=="1:05:09 PM", "clock 12h format (M258)");
        FocusTimer ft; ft.tick(1500); check(ft.resting, "focus timer enters rest (M470)"); ft.tick(300); check(ft.done, "focus timer completes");
        DrawCanvas dc; dc.add(0,0); dc.add(10,5); check(dc.width()==10&&dc.height()==5, "draw canvas bbox (M189)"); check(dc.undo()&&dc.pts.size()==1, "draw undo");
        std::vector<CanFrame> frames; for(int i=0;i<20;++i){ CanFrame f; f.id=0x7E8; f.len=3; f.ts_ms=i*50; frames.push_back(f);} 
        auto car = car_mode_analyze(frames, {0x100});
        check(car.unknown_ids==1 && car.karr_score>=60, "car mode + KARR verdict (M61/M93)");
        MeshPacket mp; mp.to=1; mp.from=2; mp.channel=3; mp.payload="hello mesh";
        auto wire = mesh_packet_encode(mp); MeshPacket back;
        check(mesh_packet_decode(wire.data(), wire.size(), back) && back.payload=="hello mesh", "mesh packet round-trip (M65/M88)");
        wire[5]^=1; check(!mesh_packet_decode(wire.data(), wire.size(), back), "mesh packet CRC rejects corruption");
        MeshContact mc; check(meshcore_advert_parse("Base|"+std::string(64,'a')+"|28.8|-81.3", mc) && mc.name=="Base", "meshcore advert parse (M389)");
        std::string sealed = meshcore_dm_seal("secret","meet at noon"); std::string opened;
        check(meshcore_dm_open("secret", sealed, opened) && opened=="meet at noon", "meshcore DM seal/open (M388)");
        check(!meshcore_dm_open("wrong", sealed, opened) || opened!="meet at noon", "meshcore DM wrong secret does not recover plaintext");
        check(webui_route("GET","/api/status",true).body.find("M253")!=std::string::npos, "webui status route (M253/M369)");
        check(webui_route("GET","/nope",false).status==404, "webui 404 honest");
        HeadlessState hs; headless_enter(hs); check(hs.enabled&&!hs.display_on, "headless enter (M186)"); headless_wake(hs,"serial"); check(hs.display_on, "headless wake");
        std::string fc, fp; check(flipper_parse(flipper_frame("storage_list","/ext"), fc, fp) && fc=="storage_list", "flipper companion frame (M184)");
        Ghostchi g; g.feed(); check(g.hunger==100, "ghostchi feed caps (M365)"); check(g.greet("PwnPeer").find("PwnPeer")!=std::string::npos, "ghostchi visitor greet (M474)"); check(!g.face().empty(), "ghostchi face");
        check(morse_encode("SOS")=="... --- ...", "morse encode (M613)");
        double cv=0; check(calc_eval("2*(3+4)", cv) && cv==14, "calculator eval (M613)"); check(!calc_eval("2+", cv), "calculator rejects bad expr");
        check(dice_roll(1,6)>=1&&dice_roll(1,6)<=6, "dice bounds (M613)");
        check(qr_payload_pix("k","n",1.5).find("PIX")!=std::string::npos, "QR PIX payload (M249)");
        check(compass_heading_deg(1,0)==0 && compass_heading_deg(0,1)==90, "compass heading (M350)");
        double pitch=0, roll=0; accel_tilt_deg(0,0,1,pitch,roll); check(pitch==0&&roll==0, "accel flat (M351)");
        check(env_comfort(22,45)=="comfortable", "env comfort (M352)");
        uint8_t sd[4]={0x5D,0,80,3}; int bat=0, cmd=0; check(salty_deep_parse(sd,4,bat,cmd)&&bat==80, "salty deep frame decode (M591)");
        SubFile sub; check(sub_parse("Frequency: 433920000\nProtocol: Princeton\nBit: 24\nKey: 00 00 00 00 00 12 34 56\nTE: 400\n", sub) && sub.frequency==433920000, "sub import parse (M112)");
        check(sub_write(sub).find("Flipper SubGhz")!=std::string::npos, "sub export write (M112)");
        check(hashcat22000_pmkid("0123456789abcdef0123456789abcdef","AA:BB:CC:DD:EE:FF","11:22:33:44:55:66","Net").rfind("WPA*01*",0)==0, "hashcat 22000 line (M112)");
        uint8_t pc[40]={0xd4,0xc3,0xb2,0xa1, 0,2,0,4, 0,0,0,0, 0,0,0,0, 0,0,0,0, 1,0,0,0}; uint32_t lt=0, pk=99; check(pcap_check(pc,24,lt,pk)&&lt==1&&pk==0, "pcap header check (M112)");
        check(mbtiles_key(2,1,1)!=mbtiles_key(2,1,2), "mbtiles TMS key distinct (M570)");
        TrackObs good{"dev1",28.8,-81.3,2.0,8,1}; TrackObs badfix{"dev1",28.9,-81.4,9.0,2,2};
        check(tracked_obs_accept(good)&&!tracked_obs_accept(badfix), "tracked obs fix-quality rejection (M575)");
        std::vector<TrackObs> obs={good, {"dev1",29.5,-82.0,2.0,8,3}};
        check(tracked_recurrence_label(obs,"dev1")=="recurring_across_locations", "recurrence label (M573)");
        check(map_cache_put(st,12,100,200,{1,2,3}), "map cache put verified (M570)");
        std::vector<uint8_t> tile; check(map_cache_get(st,12,100,200,tile)&&tile.size()==3, "map cache get (M570)");
        check(upload_chunks(3*1048576)==3 && upload_retry_delay_s(10)<=300, "direct upload plan (M172)");
        uint8_t mp3[16]={0xFF,0xFB,0x90,0x00}; int br=0, sr=0; std::size_t sk=0; check(mp3_frame_info(mp3,sizeof(mp3),br,sr,sk)&&br==128&&sr==44100, "mp3 frame header (M335)");
        AppManifest am; std::string merr; check(app_manifest_parse("name=Demo\nentry=main.js\nsdk=1\n", am, merr)&&am.name=="Demo", "app manifest parse (M359/M361)"); check(!app_manifest_parse("name=X\n", am, merr), "app manifest missing entry rejected");
        check(llm_sse_extract("data: {\"content\":\"Hel\"} data: {\"content\":\"lo\"}")=="Hello", "LLM SSE extract (M427)");
        check(theater_frame_at(1000,10,10,true)==0, "theater frame wrap (M473)");
        auto gl = ghostlink_encode(7,"display text"); uint8_t gc=0; std::string gt; check(ghostlink_decode(gl.data(),gl.size(),gc,gt)&&gc==7&&gt=="display text", "ghostlink round-trip (M377)");
        uint8_t img[32]={}; img[0]=0xE9; img[1]=2; std::string why; check(esp_image_validate(img,sizeof(img),why), "esp image validate (M488)"); img[0]=0; check(!esp_image_validate(img,sizeof(img),why), "esp image bad magic rejected");
        check(waterfall_row({-100,-30},4).size()==4, "waterfall row scaling (M533)");
        MassStorageMode msm; check(msm.enter() && !msm.device_fs_allowed(), "mass storage locks device FS (M267)"); check(msm.exit() && msm.device_fs_allowed(), "mass storage exit restores FS");
        uint8_t hid[8]={0,0,4,0,0,0,0,0}; HidReport hr; check(hid_boot_report_decode(hid,8,hr)&&hr.keys.size()==1&&hid_key_ascii(4,false)=='a', "HID host report decode (M301)");
        check(trackpad_gesture(0,-5,true)=="scroll_up", "trackpad two-finger scroll (M305)");
        int grssi=0; std::string gstate; check(gsm800_log_parse("GSM rssi=17 state=REG", grssi, gstate)&&grssi==17&&gstate=="REG", "SIM800 log parse (M622)");

    }

    std::printf("TOOLS TESTS: %d checks, %d failures\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
