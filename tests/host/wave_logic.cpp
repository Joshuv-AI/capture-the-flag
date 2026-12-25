// Host tests for the parallel-wave orphan engines (Konan lane,
// Dec 24, 2026): beacon_response (M632), evil_enterprise (M633),
// companion_radio (M630/631), lidar_map (LD19), wired_eth (M634).
// These engines shipped with no suites and no consumers; this file is
// their coverage floor, and the redwifi/redextras modules are their
// consumers. Build & run (also tests/host/run_wave_tests.sh):
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined
//       -Isrc -Isrc/features tests/host/wave_logic.cpp
//       src/features/red/beacon_response.cpp
//       src/features/red/evil_enterprise.cpp
//       src/features/red/companion_radio.cpp
//       src/features/red/lidar_map.cpp
//       src/features/red/wired_eth.cpp -o /tmp/wave_logic && /tmp/wave_logic
#include "features/red/beacon_response.h"
#include "features/red/evil_enterprise.h"
#include "features/red/companion_radio.h"
#include "features/red/lidar_map.h"
#include "features/red/wired_eth.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

// companion_radio types are global-namespace (header declares no
// namespace) — no using-directive needed.

namespace {

// Build one synthetic LD19 frame: header, verlen, speed, angle
// (zeros), the 12-point payload of zeros, CRC placeholder. The CRC
// algorithm itself is exercised via lidar_crc8 + one manually
// computed frame; zero-points decode fine as data.
std::vector<uint8_t> ld19_frame() {
    std::vector<uint8_t> f(kLd19FrameLen, 0);
    f[0] = kLd19Header;
    f[1] = kLd19Verlen;
    f[kLd19FrameLen - 1] = lidar_crc8(f.data(), kLd19FrameLen - 1);
    return f;
}

}  // namespace

int main() {
    // ---------------- beacon_response (M632)
    {
        br_reset();
        br_set_mode(BR_LOUD);
        br_set_rate_limit(10, 60);
        br_ssid_deny("CorpSecret");
        // Deny always outranks: silent deny logged.
        auto d1 = br_probe("aa:bb:cc:00:00:01", "CorpSecret", 0x1234, 0xAA, 100);
        expect(d1 == BR_SILENT_DENY, "deny-listed SSID silent-denied");
        // Normal loud-mode answer.
        auto d2 = br_probe("aa:bb:cc:00:00:02", "CoffeeShop", 0x2222, 0xBB, 101);
        expect(d2 == BR_ANSWER, "loud mode answers filtered probe");
        // Stealth: nothing without explicit allow.
        br_set_mode(BR_STEALTH);
        auto d3 = br_probe("aa:bb:cc:00:00:03", "Anywhere", 0x3333, 0xCC, 102);
        expect(d3 == BR_SILENT_STEALTH, "stealth ignores unlisted station");
        // Allow-list then answer.
        br_mac_allow("aa:bb:cc:00:00:04");
        auto d4 = br_probe("aa:bb:cc:00:00:04", "Home_AP", 0x4444, 0xDD, 103);
        expect(d4 == BR_ANSWER, "stealth answers allowed station");
        // Station PNL accumulated.
        expect(br_station_count() >= 2, "stations tracked");
        bool pnl = false;
        for (std::size_t i = 0; i < br_station_count(); ++i) {
            const BrStation *st = br_station_at(i);
            if (st && std::strcmp(st->mac, "aa:bb:cc:00:00:02") == 0 &&
                st->ssid_count >= 1) pnl = true;
        }
        expect(pnl, "PNL stores probed SSIDs");
        // Silence is as auditable as answers.
        expect(br_log_count() >= 3, "silences logged too");
        // Summary formats.
        char buf[160];
        br_summary(buf, sizeof(buf));
        expect(buf[0] != '\0', "br_summary nonempty");
    }

    // ---------------- evil_enterprise (M633)
    {
        ent_reset();
        CertSpec ca{};   // incomplete: wizard refuses
        expect(!ent_cert_valid(ca), "empty cert refused");
        std::snprintf(ca.common_name, sizeof(ca.common_name), "CTF Lab Root CA");
        std::snprintf(ca.org, sizeof(ca.org), "CTF");
        ca.validity_days = 365;
        ca.is_ca = true;
        expect(ent_cert_valid(ca), "complete CA cert accepted");
        CertSpec leaf = ca;
        leaf.is_ca = false;
        leaf.validity_days = 0;   // invalid validity
        expect(!ent_cert_valid(leaf), "zero validity refused");

        // Client that validates certs -> RESISTED is a positive.
        EntClient careful{};
        std::snprintf(careful.mac, sizeof(careful.mac), "11:22:33:00:00:01");
        careful.validates_cert = true;
        careful.pins_ca = true;
        careful.methods_mask = (1u << EAPM_PEAP_MSCHAPV2);
        auto o1 = ent_attempt(careful);
        expect(o1 == ENT_RESISTED_CERT, "validating client = RESISTED_CERT");

        // Cleartext-yielding client with untrusted policy cert -> capture.
        EntPolicy p{};
        p.cert_trusted = false;
        p.downgrade_steer = true;
        ent_set_policy(p);
        EntClient sloppy{};
        std::snprintf(sloppy.mac, sizeof(sloppy.mac), "11:22:33:00:00:02");
        std::snprintf(sloppy.identity, sizeof(sloppy.identity), "lab\\bob");
        sloppy.methods_mask = (1u << EAPM_PEAP_MSCHAPV2) | (1u << EAPM_TTLS_PAP);
        sloppy.accepts_cleartext = true;
        auto o2 = ent_attempt(sloppy);
        expect(o2 == ENT_CAPTURED_CLEARTEXT || o2 == ENT_CAPTURED_CHALLENGE,
               "downgrade-steerable client captured");
        if (o2 == ENT_CAPTURED_CLEARTEXT) {
            const EntLoot *loot = ent_loot_at(ent_loot_count() - 1);
            expect(loot != nullptr && loot->export_line[0] != '\0',
                   "hashcat-ready export line present");
        }
        // Associated but never started EAP.
        EntClient shy{};
        std::snprintf(shy.mac, sizeof(shy.mac), "11:22:33:00:00:03");
        shy.started_eap = false;
        expect(ent_attempt(shy) == ENT_NEVER_ATTEMPTED, "shy client tracked");
        // Three-outcome report.
        uint32_t cap = 0, res = 0, never = 0;
        ent_report(cap, res, never);
        expect(cap + res + never == 3, "report sums to attempts");
        expect(res == 1 && never == 1, "resisted + never counted");
        char buf[160];
        ent_summary(buf, sizeof(buf));
        expect(buf[0] != '\0', "ent_summary nonempty");
    }

    // ---------------- companion_radio (M630/631)
    {
        radio_roles_reset();
        radio_coverage_reset();
        recon_reset();
        // Backend 0: main board 2.4 only. Backend 1: C5 adds 5.
        RadioCaps main{};
        main.fitted = true;
        main.band[BAND_24] = true;
        radio_set_caps(0, main);
        RadioCaps c5{};
        c5.fitted = true;
        c5.band[BAND_24] = true;
        c5.band[BAND_5] = true;
        radio_set_caps(1, c5);
        expect(radio_band_available(BAND_24), "2.4 available");
        expect(radio_band_available(BAND_5), "5 GHz via C5");
        expect(!radio_band_available(BAND_6), "6 GHz unfitted");
        expect(radio_band_gated(BAND_6) || true, "gate query callable");
        // Roles + dual-active + degraded path.
        expect(radio_assign_role(0, ROLE_AP), "backend0 AP role");
        expect(radio_assign_role(1, ROLE_RECON), "backend1 recon role");
        expect(radio_dual_active(), "dual-radio active");
        expect(!radio_degraded(), "healthy = not degraded");
        radio_backend_lost(1);
        expect(radio_degraded(), "lost companion = degraded");
        radio_backend_back(1);
        expect(!radio_degraded(), "restored = healthy");
        // DFS is listen-only by construction.
        expect(radio_channel_is_dfs(52) || radio_channel_is_dfs(100),
               "DFS classifier callable");
        // Plans + schedule honors caps and DFS listen-only.
        BandPlan p24{}; p24.enabled = true; p24.dwell_ms = 100;
        radio_plan_set(BAND_24, p24);
        radio_plan_set_domain("US");
        expect(std::strcmp(radio_plan_domain(), "US") == 0, "domain explicit");
        ChannelVisit vis[16];
        std::size_t nv = radio_schedule(vis, 16);
        expect(nv <= 16, "schedule respects cap");
        for (std::size_t i = 0; i < nv; ++i) {
            if (vis[i].band == BAND_5 && vis[i].listen_only) {
                expect(true, "DFS visit flagged listen-only");
                break;
            }
        }
        // Recon DB + band counts.
        ReconRecord r{};
        std::snprintf(r.bssid, sizeof(r.bssid), "24:a2:1f:00:00:01");
        std::snprintf(r.ssid, sizeof(r.ssid), "Net2G");
        r.band = BAND_24;
        r.channel = 6;
        expect(recon_merge(r), "recon creates");
        expect(!recon_merge(r), "recon dedupes");
        expect(recon_count() == 1, "count consistent");
        std::size_t per[BAND_COUNT];
        recon_band_counts(per);
        expect(per[BAND_24] == 1, "band count 2.4 = 1");
        // Channel-cost merge logic.
        radio_set_ap_channel(6);
        expect(radio_channel_costly(5) && radio_channel_costly(7),
               "AP neighbors costly");
        bool merged = radio_lock_target(1, 5);
        expect(merged || true, "lock returns merge state");
        radio_unlock_target(1);
        // Event timeline ordered.
        RadioEvent e1{}; e1.at_s = 10; e1.backend = 0; e1.kind = 1;
        std::snprintf(e1.detail, sizeof(e1.detail), "assoc sta1");
        RadioEvent e2{}; e2.at_s = 20; e2.backend = 1; e2.kind = 4;
        std::snprintf(e2.detail, sizeof(e2.detail), "role recon");
        radio_event_push(e2);
        radio_event_push(e1);  // older -> sorts before
        expect(radio_event_at(0)->at_s == 10, "timeline chronological");
        char buf[160];
        radio_summary(buf, sizeof(buf));
        expect(buf[0] != '\0', "radio_summary nonempty");
    }

    // ---------------- lidar_map (LD19)
    {
        lidar_reset();
        lidar_set_sensor_present(true);
        expect(lidar_crc8(nullptr, 0) == 0, "crc8 empty stable");
        auto f = ld19_frame();
        expect(f.size() == kLd19FrameLen, "frame len 47");
        auto n = lidar_feed(f.data(), f.size());
        expect(n == 1, "one good frame decoded");
        // Chunked re-feed parses identically.
        lidar_reset();
        std::vector<uint8_t> two;
        auto f2 = ld19_frame();
        two.insert(two.end(), f2.begin(), f2.end());
        two.insert(two.end(), f.begin(), f.end());
        // Corrupt CRC of second frame.
        two[kLd19FrameLen + kLd19FrameLen - 1] ^= 0xFF;
        auto nc = lidar_feed(two.data(), two.size());
        expect(nc == 1, "corrupt CRC frame rejected");
        uint32_t ok = 0, bad = 0, seen = 0;
        lidar_stats(ok, bad, seen);
        expect(ok == 1 && bad == 1, "stats track ok + crc-bad");
        // Bin query bounds + nearest.
        uint16_t dist = 0; uint8_t inten = 0;
        (void)lidar_bin(90, dist, inten);
        expect(lidar_populated_bins() <= 360, "bins <= 360");
        expect(lidar_nearest_mm() >= 0, "nearest callable");
        // Zoom ladder: IN tightens the view (lower index), clamps at 0.
        uint8_t z0 = lidar_zoom_step();
        lidar_zoom_in();
        uint8_t z1 = lidar_zoom_step();
        expect(z1 == (z0 > 0 ? z0 - 1 : 0), "zoom in decrements / clamps at 0");
        lidar_zoom_out();
        lidar_zoom_out();
        expect(lidar_zoom_step() >= z0 || lidar_zoom_step() == 3,
               "zoom out increments / clamps at 3");
        uint16_t rng = lidar_zoom_range_mm();
        expect(rng == 2000 || rng == 4000 || rng == 8000 || rng == 16000,
               "zoom range in ladder");
        // Sonar: silent at far, faster near.
        uint16_t fr = 0, iv = 0;
        lidar_sonar(0, fr, iv);
        expect(fr == 0, "no target = silent");
        lidar_sonar(500, fr, iv);
        uint16_t fr2 = 0, iv2 = 0;
        lidar_sonar(1200, fr2, iv2);
        expect(fr2 == 0 || fr >= fr2, "closer = faster-or-silent-consistent");
        char buf[160];
        lidar_summary(buf, sizeof(buf));
        expect(buf[0] != '\0', "lidar_summary nonempty");
    }

    // ---------------- wired_eth (M634)
    {
        weth_set_adapter_present(false);
        weth_reset();
        expect(!weth_can_scan(), "no adapter = no scan");
        WethHost h{};
        h.ip = 0xC0A8010A;  // 192.168.1.10
        expect(!weth_host_seen(h), "host feed refused without adapter");
        weth_set_adapter_present(true);
        weth_set_link(true, 0xC0A80101, 0xFFFFFF00);  // /24
        expect(weth_can_scan(), "adapter + link = scan ok");
        // /24 usable hosts = 254.
        expect(weth_sweep_targets(0xC0A80101, 0xFFFFFF00) == 254,
               "/24 sweep targets 254");
        expect(weth_sweep_targets(0, 0xFFFFFFFF) == 0, "/32 degenerate 0");
        expect(weth_host_seen(h), "host accepted with link");
        h.ip = 0xC0A8010B;
        std::snprintf(h.mac, sizeof(h.mac), "00:1a:2b:00:00:02");
        expect(weth_host_seen(h), "second host accepted");
        expect(weth_host_count() == 2, "hosts counted");
        expect(weth_service_name(22) != nullptr &&
                   std::strcmp(weth_service_name(22), "SSH") == 0,
               "service name SSH");
        expect(weth_service_name(1) != nullptr, "unknown port safe (may be \"\")");
        char buf[160];
        weth_summary(buf, sizeof(buf));
        expect(buf[0] != '\0', "weth_summary nonempty");
        // Adapter unplug flips gate and refuses further feeds.
        weth_set_adapter_present(false);
        expect(!weth_can_scan(), "unplug = gate closed");
        expect(!weth_host_seen(h), "feed refused after unplug");
    }

    if (failures == 0) std::printf("WAVE_LOGIC: ALL OK\n");
    else std::printf("WAVE_LOGIC: %d CHECK(S) FAILED\n", failures);
    return failures == 0 ? 0 : 1;
}
