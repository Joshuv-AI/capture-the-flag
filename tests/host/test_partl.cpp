// Host sim tests for Lane 4 (Part L) pure-logic engines: M625-M628,
// M630-M634 (M629 is CUT and has no code). Build/run:
// tests/host/run_partl_tests.sh. Every expectation traces to the
// briefs in docs/ADOPTION-BRIEFS-2026-12-24.md (Part L + CR-1..CR-4,
// CR-7) and the Gray-Out Rule in docs/SPEC-LOCKED.md.

#include <cstdio>
#include <cstring>

#include "features/blue/cellular_detect.h"
#include "features/red/beacon_response.h"
#include "features/red/companion_radio.h"
#include "features/red/evil_enterprise.h"
#include "features/red/lidar_map.h"
#include "features/red/wired_eth.h"
#include "features/tools/node_link.h"

static int g_checks = 0, g_fails = 0;
#define CHECK(cond, name)                                       \
    do {                                                        \
        ++g_checks;                                             \
        if (!(cond)) { ++g_fails; std::printf("FAIL %s\n", name); } \
    } while (0)

static CellObs cell(uint16_t pci, const char *plmn, uint8_t extra_sibs, bool sib1) {
    CellObs o{};
    o.pci = pci;
    std::snprintf(o.plmn, sizeof(o.plmn), "%s", plmn);
    o.band = 3;
    o.tac = 100;
    o.cell_id = 55;
    o.signal_db = -70;
    o.sib1_present = sib1;
    o.sib_extra_scheduled = extra_sibs;
    return o;
}

static void test_m625() {
    cell_detect_reset();
    CellAlert a[8];
    // New tower is diagnostic INFO, incomplete SIB flags.
    std::size_t n = cell_detect_observe(cell(10, "310260", 1, true), a, 8);
    CHECK(n >= 2, "M625: new tower + incomplete SIB alerts");
    CHECK(cell_detect_status(CELLCHK_INCOMPLETE_SIB, 10, "310260") == CELLSTAT_FLAGGED,
          "M625: SIB1 scheduling 1 extra SIB flags incomplete");
    // Complete SIB chain clears; same tower is no longer new.
    cell_detect_observe(cell(10, "310260", 4, true), a, 8);
    CHECK(cell_detect_status(CELLCHK_INCOMPLETE_SIB, 10, "310260") == CELLSTAT_CLEAR,
          "M625: >=2 extra SIBs clears incomplete");
    // Weak cell without SIB1: NO_DATA, never a fake clear or flag.
    cell_detect_observe(cell(11, "310260", 0, false), a, 8);
    CHECK(cell_detect_status(CELLCHK_INCOMPLETE_SIB, 11, "310260") == CELLSTAT_NO_DATA,
          "M625: no SIB1 decoded = NO_DATA");
    // SIB6/7 unfed = NO_DATA; fed with 2G ranked above 4G = flagged.
    CHECK(cell_detect_status(CELLCHK_SIB67_DOWNGRADE, 10, "310260") == CELLSTAT_NO_DATA,
          "M625: SIB6/7 unfed shows NO_DATA");
    CellObs o = cell(12, "310260", 4, true);
    o.sib67_decoded = true;
    o.prio_2g = 5;
    o.prio_4g_peer = 2;
    cell_detect_observe(o, a, 8);
    CHECK(cell_detect_status(CELLCHK_SIB67_DOWNGRADE, 12, "310260") == CELLSTAT_FLAGGED,
          "M625: SIB6/7 2G-over-4G priority flags downgrade");
    // Pair lane: full IMSI chain flags; identity+auth+disconnect does not.
    PairEvent ev{};
    ev.pci = 20;
    std::snprintf(ev.plmn, sizeof(ev.plmn), "310260");
    ev.kind = PAIR_CONNECT; ev.at_s = 0; cell_detect_pair_event(ev, a, 8);
    ev.kind = PAIR_IDENTITY_REQ; ev.at_s = 5; cell_detect_pair_event(ev, a, 8);
    ev.kind = PAIR_DISCONNECT; ev.at_s = 30;
    n = cell_detect_pair_event(ev, a, 8);
    CHECK(n == 1 && a[0].check == CELLCHK_IMSI_REQUESTED, "M625: IMSI chain flags");
    ev.kind = PAIR_CONNECT; ev.at_s = 100; cell_detect_pair_event(ev, a, 8);
    ev.kind = PAIR_IDENTITY_REQ; ev.at_s = 105; cell_detect_pair_event(ev, a, 8);
    ev.kind = PAIR_AUTH_DONE; ev.at_s = 110; cell_detect_pair_event(ev, a, 8);
    ev.kind = PAIR_DISCONNECT; ev.at_s = 130;
    n = cell_detect_pair_event(ev, a, 8);
    CHECK(n == 0, "M625: authenticated session does not flag");
    // Null cipher at NAS flags separately from RRC.
    ev.kind = PAIR_SEC_MODE_NAS; ev.cipher = 0; ev.at_s = 200;
    n = cell_detect_pair_event(ev, a, 8);
    CHECK(n == 1 && a[0].check == CELLCHK_NULL_CIPHER_NAS, "M625: NAS EEA0 flags");
    CHECK(cell_detect_status(CELLCHK_NULL_CIPHER_RRC, 20, "310260") == CELLSTAT_NO_DATA,
          "M625: RRC check untouched by NAS event");
    CHECK(!cell_detect_enabled(CELLCHK_NO_NAS), "M625: No-NAS experimental off by default");
}

static void test_m626_m627() {
    node_prov_reset();
    CHECK(!node_prov_flash(), "M626: flash refused before any gate step");
    CHECK(!node_prov_identify("ASR1603", "v1"), "M626: look-alike chipset refused");
    CHECK(node_prov_stage() == NODE_REFUSED, "M626: refusal is a stage, not a crash");
    node_prov_reset();
    CHECK(node_prov_identify("MSM8916", "UZ801_V3.0"), "M626: MSM8916 identified");
    CHECK(node_prov_backup_done(true), "M626: backup recorded");
    CalStore partial{};
    partial.modemst1 = true;
    CHECK(!node_prov_cal_sliced(partial), "M626: incomplete calibration refuses");
    node_prov_reset();
    node_prov_identify("MSM8916", "UZ801_V3.0");
    node_prov_backup_done(true);
    CalStore full{};
    full.modemst1 = full.modemst2 = full.fsg = full.fsc = full.persist = full.sec = true;
    CHECK(cal_store_complete(full), "M626: complete store verifies");
    CHECK(node_prov_cal_sliced(full), "M626: calibration verified");
    CHECK(node_prov_flash(), "M626: flash offered only after cal verification");
    CHECK(node_prov_reinject() && node_prov_configure() && node_prov_health_ok(),
          "M626: gate completes in order");
    CHECK(node_shutdown_uses_halt(), "M626: halt-not-poweroff");
    // Failover honesty.
    NodeTelemetry t{};
    t.link_up = true; t.lan_up = false; t.modem_registered = false;
    node_feed_telemetry(t);
    CHECK(node_alert_route() == ROUTE_NONE, "M626: LAN down + modem unregistered = no route");
    t.modem_registered = true;
    node_feed_telemetry(t);
    CHECK(node_alert_route() == ROUTE_CELLULAR, "M626: failover to cellular");
    CHECK(node_present(), "M626: node present when link up");
    // M627.
    dns_reset();
    CHECK(dns_set_blocklist(200000), "M627: list at ceiling accepted");
    CHECK(!dns_set_blocklist(200001), "M627: list above ceiling refused up front");
    CHECK(dns_query("c1", "ads.example", true, 1, false) == DNS_BLOCKED_TRACKER,
          "M627: tracker blocked");
    CHECK(dns_query("c1", "evil.example", true, 2, false) == DNS_BLOCKED_MALWARE,
          "M627: malware blocked");
    CHECK(dns_query("c1", "plain.example", false, 0, false) == DNS_ALLOWED,
          "M627: clean domain allowed");
    uint32_t tot, blk;
    dns_counts(tot, blk);
    CHECK(tot == 3 && blk == 2, "M627: counts");
}

static void build_ld19_frame(uint8_t *f, uint16_t start_cdeg, uint16_t end_cdeg, uint16_t dist) {
    std::memset(f, 0, kLd19FrameLen);
    f[0] = kLd19Header;
    f[1] = kLd19Verlen;
    f[4] = start_cdeg & 0xFF;
    f[5] = start_cdeg >> 8;
    for (int i = 0; i < kLd19PointsPerPack; ++i) {
        f[6 + i * 3] = dist & 0xFF;
        f[7 + i * 3] = dist >> 8;
        f[8 + i * 3] = 200;
    }
    f[42] = end_cdeg & 0xFF;
    f[43] = end_cdeg >> 8;
    f[kLd19FrameLen - 1] = lidar_crc8(f, kLd19FrameLen - 1);
}

static void test_m628() {
    lidar_reset();
    uint8_t f[kLd19FrameLen];
    build_ld19_frame(f, 0, 1100, 3000);  // 0..11 deg, 3 m
    // Garbage prefix + split feed must still sync and decode.
    const uint8_t junk[3] = {0x01, 0x02, 0x03};
    CHECK(lidar_feed(junk, 3) == 0, "M628: junk ignored");
    CHECK(lidar_feed(f, 20) == 0, "M628: partial frame pending");
    CHECK(lidar_feed(f + 20, kLd19FrameLen - 20) == 1, "M628: frame decoded");
    uint16_t d;
    uint8_t inten;
    CHECK(lidar_bin(5, d, inten) && d == 3000 && inten == 200, "M628: bin populated");
    CHECK(lidar_nearest_mm() == 3000, "M628: nearest");
    // Corrupt CRC is counted, not decoded.
    f[10] ^= 0xFF;
    CHECK(lidar_feed(f, kLd19FrameLen) == 0, "M628: bad CRC dropped");
    uint32_t ok, bad, bytes;
    lidar_stats(ok, bad, bytes);
    CHECK(ok == 1 && bad == 1, "M628: stats honest");
    // Sonar mapping endpoints.
    uint16_t hz, ms;
    lidar_sonar(0, hz, ms);
    CHECK(hz == 0, "M628: sonar silent with no target");
    lidar_sonar(8000, hz, ms);
    CHECK(hz == 600 && ms == 1200, "M628: sonar far endpoint");
    lidar_sonar(100, hz, ms);
    CHECK(hz > 1500 && ms < 100, "M628: sonar near endpoint");
    CHECK(lidar_zoom_range_mm() == 4000, "M628: default zoom 4 m");
    lidar_zoom_out();
    lidar_zoom_out();
    lidar_zoom_out();
    CHECK(lidar_zoom_range_mm() == 16000, "M628: zoom clamps at 16 m");
    CHECK(!lidar_sensor_present(), "M628: sensor absent until adapter lane reports it");
}

static void test_m630_m631() {
    RadioCaps main{};
    main.fitted = true;
    main.band[BAND_24] = true;
    radio_set_caps(0, main);
    RadioCaps c5{};
    c5.fitted = true;
    c5.band[BAND_24] = c5.band[BAND_5] = true;
    radio_set_caps(1, c5);
    BandPlan p{};
    p.enabled = true;
    radio_plan_set(BAND_24, p);
    radio_plan_set(BAND_5, p);
    radio_plan_set(BAND_6, p);
    CHECK(radio_band_available(BAND_5), "M630: 5 GHz via companion");
    CHECK(radio_band_gated(BAND_6), "M630: 6 GHz hardware-gated without node adapter");
    ChannelVisit v[64];
    const std::size_t nv = radio_schedule(v, 64);
    CHECK(nv > 20, "M630: merged schedule produced");
    bool saw_dfs_listen_only = true;
    for (std::size_t i = 0; i < nv; ++i)
        if (v[i].band == BAND_5 && radio_channel_is_dfs(v[i].channel) && !v[i].listen_only)
            saw_dfs_listen_only = false;
    CHECK(saw_dfs_listen_only, "M630: DFS visits are listen-only");
    radio_coverage_reset();
    CHECK(!radio_coverage_visited(BAND_5, 36), "M630: unvisited is not covered");
    radio_coverage_mark(BAND_5, 36);
    CHECK(radio_coverage_visited(BAND_5, 36), "M630: visited marked");
    // Recon merge dedupes by BSSID across backends.
    recon_reset();
    ReconRecord r{};
    std::snprintf(r.bssid, sizeof(r.bssid), "AA:BB:CC:DD:EE:FF");
    r.band = BAND_5;
    r.channel = 36;
    r.source_backend = 1;
    CHECK(recon_merge(r), "M630: first merge creates");
    r.source_backend = 2;
    CHECK(!recon_merge(r) && recon_count() == 1, "M630: same BSSID merges, one record");
    // CR-2 roles.
    radio_roles_reset();
    CHECK(radio_assign_role(0, ROLE_RECON), "M631: recon on main");
    CHECK(radio_assign_role(1, ROLE_AP), "M631: AP on companion");
    CHECK(radio_dual_active(), "M631: dual-radio active");
    CHECK(!radio_degraded(), "M631: not degraded while both radios live");
    radio_backend_lost(1);
    CHECK(radio_degraded(), "M631: companion loss = labelled degraded mode");
    CHECK(!radio_dual_active(), "M631: dual no longer claimed when degraded");
    radio_backend_back(1);
    CHECK(!radio_degraded(), "M631: recovery clears degraded");
    radio_set_ap_channel(6);
    CHECK(radio_channel_costly(5) && radio_channel_costly(7) && !radio_channel_costly(11),
          "M631: AP channel neighbours costly for recon");
    CHECK(radio_lock_target(0, 36) == false, "M631: first lock unmerged");
    CHECK(radio_lock_target(1, 36) == true, "M631: same-channel locks merge");
    // Timeline stays timestamp-ordered.
    RadioEvent e{};
    e.at_s = 50; e.kind = 2; radio_event_push(e);
    e.at_s = 10; e.kind = 1; radio_event_push(e);
    CHECK(radio_event_at(0)->at_s == 10 && radio_event_at(1)->at_s == 50,
          "M631: merged timeline ordered");
}

static void test_m632() {
    br_reset();
    CHECK(br_probe("AA:01", "HomeNet", 0x1111, 0x2222, 0) == BR_ANSWER, "M632: loud answers");
    CHECK(br_probe("AA:01", "", 0x1111, 0x2222, 1) == BR_SILENT_WILDCARD,
          "M632: wildcard logged, not answered");
    br_ssid_deny("CorpNet");
    CHECK(br_probe("AA:02", "CorpNet", 0x3333, 0x4444, 2) == BR_SILENT_DENY,
          "M632: deny SSID never answered");
    br_mac_deny("AA:03");
    CHECK(br_probe("AA:03", "HomeNet", 0x5555, 0x6666, 3) == BR_SILENT_DENY,
          "M632: deny MAC never answered");
    br_set_mode(BR_STEALTH);
    CHECK(br_probe("AA:04", "OtherNet", 0x7777, 0x8888, 4) == BR_SILENT_STEALTH,
          "M632: stealth silent for unlisted");
    br_ssid_allow("OtherNet");
    CHECK(br_probe("AA:04", "OtherNet", 0x7777, 0x8888, 5) == BR_ANSWER,
          "M632: stealth answers allow-listed");
    // Deny outranks allow even in stealth.
    br_ssid_allow("CorpNet");
    CHECK(br_probe("AA:05", "CorpNet", 0x9999, 0xAAAA, 6) == BR_SILENT_DENY,
          "M632: deny outranks allow");
    // PNL accumulation on the answering station.
    const BrStation *st = nullptr;
    for (std::size_t i = 0; i < br_station_count(); ++i)
        if (std::strcmp(br_station_at(i)->mac, "AA:01") == 0) st = br_station_at(i);
    CHECK(st && st->ssid_count == 1, "M632: PNL holds probed SSIDs");
    CHECK(br_log_count() >= 7, "M632: decisions logged either way");
    // Re-link scoring: same IE fingerprint + SSID overlap scores high.
    BrStation stored{};
    std::snprintf(stored.mac, sizeof(stored.mac), "BB:01");
    std::snprintf(stored.ssids[0], 33, "HomeNet");
    stored.ssid_count = 1;
    stored.ie_fingerprint = 0x1111;
    stored.rate_signature = 0x2222;
    const char *ssids[1] = {"HomeNet"};
    CHECK(br_link_score(stored, 0x1111, 0x2222, ssids, 1) >= kBrLinkThreshold,
          "M632: re-link score above threshold for same signature");
    CHECK(br_link_score(stored, 0xDEAD, 0xBEEF, ssids, 1) < kBrLinkThreshold,
          "M632: different signature stays unmerged");
}

static void test_m633() {
    ent_reset();
    CertSpec bad{};
    CHECK(!ent_cert_valid(bad), "M633: wizard refuses empty cert");
    CertSpec good{};
    std::snprintf(good.common_name, sizeof(good.common_name), "corp-wifi");
    good.validity_days = 365;
    CHECK(ent_cert_valid(good), "M633: complete cert accepted");
    // Pinning, validating client vs untrusted cert: RESISTED (positive finding).
    EntClient strict{};
    std::snprintf(strict.mac, sizeof(strict.mac), "CC:01");
    std::snprintf(strict.identity, sizeof(strict.identity), "alice@corp");
    strict.validates_cert = true;
    strict.pins_ca = true;
    strict.methods_mask = (1 << EAPM_PEAP_MSCHAPV2);
    CHECK(ent_attempt(strict) == ENT_RESISTED_CERT, "M633: validating client resists");
    // Non-validating client on PEAP: challenge/response captured.
    EntClient lax{};
    std::snprintf(lax.mac, sizeof(lax.mac), "CC:02");
    std::snprintf(lax.identity, sizeof(lax.identity), "bob@corp");
    lax.methods_mask = (1 << EAPM_PEAP_MSCHAPV2) | (1 << EAPM_GTC);
    lax.accepts_cleartext = false;
    CHECK(ent_attempt(lax) == ENT_CAPTURED_CHALLENGE, "M633: challenge/response captured");
    // EAP-TLS-only client: attempt recorded, no password material.
    EntClient tls{};
    std::snprintf(tls.mac, sizeof(tls.mac), "CC:03");
    tls.methods_mask = (1 << EAPM_TLS);
    CHECK(ent_attempt(tls) == ENT_TLS_NO_PASSWORD, "M633: EAP-TLS yields no password");
    const EntLoot *loot = ent_loot_at(1);
    CHECK(loot && loot->export_line[0] != '\0', "M633: export line written for capture");
    uint32_t cap, res, nev;
    ent_report(cap, res, nev);
    CHECK(cap == 1 && res == 2 && nev == 0, "M633: three-outcome report");
}

static void test_m634() {
    weth_reset();
    weth_set_adapter_present(false);
    WethHost h{};
    h.ip = 0xC0A8010A;
    CHECK(!weth_host_seen(h), "M634: no adapter = scan refused, not faked");
    char buf[96];
    weth_summary(buf, sizeof(buf));
    CHECK(std::strstr(buf, "needs a wired network adapter") != nullptr,
          "M634: gray-out label uses general words only");
    weth_set_adapter_present(true);
    weth_set_link(true, 0xC0A80101, 0xFFFFFF00);
    CHECK(weth_can_scan(), "M634: adapter + link = scannable");
    CHECK(weth_sweep_targets(0xC0A80101, 0xFFFFFF00) == 254, "M634: /24 sweep size");
    CHECK(weth_host_seen(h) && weth_host_count() == 1, "M634: host mapped");
    CHECK(std::strcmp(weth_service_name(554), "RTSP (camera)") == 0, "M634: service label");
    CHECK(weth_service_name(59999)[0] == '\0', "M634: unknown port unlabelled");
}

int main() {
    test_m625();
    test_m626_m627();
    test_m628();
    test_m630_m631();
    test_m632();
    test_m633();
    test_m634();
    std::printf("partl: %d checks, %d fails\n", g_checks, g_fails);
    return g_fails == 0 ? 0 : 1;
}
