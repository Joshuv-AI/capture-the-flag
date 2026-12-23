// Host unit tests — Lane 1 scan core (BUILDOUT-TEST-PLAN §6 U-level
// items): L1-7 schedule numbers, L1-8 thresholds, L1-9 fingerprint
// matching, L1-15 sub-GHz families, L1-16 baseline change detection,
// plus the Lane-6 feed row format (FT-15 gap #5). Pure logic only;
// no LVGL, no Arduino. Run: tests/host/scan/run_scan_tests.sh

#include <cstdio>
#include <cstring>

#include "core/baseline.h"
#include "core/feed_format.h"
#include "core/scan_schedule.h"
#include "features/scan/fingerprints.h"
#include "features/scan/subghz_scan.h"

static int g_fail = 0;
#define CHECK(cond, name)                                       \
    do {                                                        \
        std::printf("CHECK %s: %s\n", name, (cond) ? "OK" : "FAIL"); \
        if (!(cond)) ++g_fail;                                  \
    } while (0)

static BleAdvert advert() {
    BleAdvert a{};
    a.mac[0] = 0x24; a.mac[1] = 0x11; a.mac[2] = 0x22;
    a.mac[3] = 0x33; a.mac[4] = 0x44; a.mac[5] = 0x55;
    return a;
}

int main() {
    // ---- L1-7: smart scan schedule numbers exist and match decisions
    const ScanSchedule &n = scan_schedule_for(SCAN_MODE_NORMAL);
    CHECK(n.wifi_sweep_interval_ms == 8000 && n.wifi_dwell_per_channel_ms == 120,
          "L1-7 normal Wi-Fi sweep 8 s / 120 ms dwell");
    CHECK(n.ble_window_ms == 4000 && n.ble_cycle_ms == 8000,
          "L1-7 normal BLE 4 s window / 8 s cycle");
    CHECK(n.subghz_dwell_ms == 250 && n.subghz_band_count == 4,
          "L1-7 sub-GHz 250 ms dwell x 4 bands");
    CHECK(kSentryWakePeriodMs == 120000 && kSentryScanMs == 10000,
          "L1-7 Sentry wake 2 min / scan 10 s (Lane-6 gap #8)");
    const ScanSchedule &s = scan_schedule_for(SCAN_MODE_SENTRY);
    CHECK(s.ble_window_ms == 10000 && s.radio_sleep_ms == 110000,
          "L1-7 Sentry schedule consistent with period");

    // ---- L1-9: fingerprint matching per category
    uint8_t conf = 0;
    {  // tracker: Tile service UUID
        BleAdvert a = advert();
        a.service_uuids[a.service_uuid_count++] = 0xFEED;
        const Fingerprint *fp = fingerprint_match_ble(a, &conf);
        CHECK(fp && fp->category == FP_TRACKER && conf == 90,
              "L1-9 Tile UUID -> tracker @90");
        CHECK(fingerprint_verdict(fp, conf) == 2,
              "L1-8 Tile UUID @90 meets tracker alert_min 85 -> ALERT");
    }
    {  // tracker: FindMy payload shape under Apple CID
        BleAdvert a = advert();
        const uint8_t mfr[] = {0x12, 0x19, 0x00};
        a.has_company = true; a.company_id = 0x004C;
        a.mfr = mfr; a.mfr_len = sizeof(mfr);
        const Fingerprint *fp = fingerprint_match_ble(a, &conf);
        CHECK(fp && fp->category == FP_TRACKER,
              "L1-9 FindMy payload -> tracker");
        // A bare Apple advert (no FindMy type) must NOT classify.
        const uint8_t mfr2[] = {0x10, 0x05, 0x00};
        a.mfr = mfr2; a.mfr_len = sizeof(mfr2);
        CHECK(fingerprint_match_ble(a, &conf) == nullptr,
              "L1-9 bare Apple CID does not classify as tracker");
    }
    {  // body-cam: Axon company ID alerts
        BleAdvert a = advert();
        a.has_company = true; a.company_id = 0x034D;
        const Fingerprint *fp = fingerprint_match_ble(a, &conf);
        CHECK(fp && fp->category == FP_BODYCAM && conf == 92,
              "L1-9 Axon CID -> body-cam @92");
        CHECK(fingerprint_verdict(fp, conf) == 2,
              "L1-8 Axon raises ALERT verdict");
    }
    {  // body-cam: Axon OUI on the Wi-Fi side
        const Fingerprint *fp = fingerprint_match_oui(0x0025DF, &conf);
        CHECK(fp && fp->category == FP_BODYCAM && conf == 90,
              "L1-9 Axon OUI 00:25:DF -> body-cam");
        CHECK(fingerprint_match_oui(0xAABBCC, &conf) == nullptr,
              "L1-9 unknown OUI -> no match");
    }
    {  // skimmer: HC-05 module name
        BleAdvert a = advert();
        std::strncpy(a.name, "HC-05", sizeof(a.name) - 1);
        const Fingerprint *fp = fingerprint_match_ble(a, &conf);
        CHECK(fp && fp->category == FP_SKIMMER,
              "L1-9 HC-05 -> skimmer");
        CHECK(fingerprint_verdict(fp, conf) == 2,
              "L1-8 skimmer @75 meets its alert_min 75");
    }
    {  // drone: ASTM Remote ID service data
        BleAdvert a = advert();
        a.service_data_uuid = 0xFFFA;
        const Fingerprint *fp = fingerprint_match_ble(a, &conf);
        CHECK(fp && fp->category == FP_DRONE && fingerprint_verdict(fp, conf) == 2,
              "L1-9 Remote ID 0xFFFA -> drone + ALERT");
    }
    {  // glasses: name class
        BleAdvert a = advert();
        std::strncpy(a.name, "Ray-Ban Meta Wayfarer", sizeof(a.name) - 1);
        const Fingerprint *fp = fingerprint_match_ble(a, &conf);
        CHECK(fp && fp->category == FP_GLASSES,
              "L1-9 Ray-Ban name -> glasses (Meta Glasses)");
    }
    {  // lock/door: name classifies but (honestly) rarely alerts
        BleAdvert a = advert();
        std::strncpy(a.name, "Schlage Encode", sizeof(a.name) - 1);
        const Fingerprint *fp = fingerprint_match_ble(a, &conf);
        CHECK(fp && fp->category == FP_LOCK_DOOR && fingerprint_verdict(fp, conf) == 1,
              "L1-9 Schlage name -> lock/door, classify-only");
        BleAdvert b = advert();
        std::strncpy(b.name, "Level Bolt", sizeof(b.name) - 1);
        const Fingerprint *fb = fingerprint_match_ble(b, &conf);
        CHECK(fb && conf == 35 && fingerprint_verdict(fb, conf) == 0,
              "L1-8 Level @35 suppressed by classify_min 40 (stealth lock honesty)");
    }
    {  // camera: Flock battery company ID
        BleAdvert a = advert();
        a.has_company = true; a.company_id = 0x09C8;
        const Fingerprint *fp = fingerprint_match_ble(a, &conf);
        CHECK(fp && fp->category == FP_CAMERA,
              "L1-9 XUNTONG CID -> Flock camera");
    }
    {  // ap/client: pentest gear by name
        const Fingerprint *fp = fingerprint_match_name("Flipper Zero", &conf);
        CHECK(fp && fp->category == FP_AP_CLIENT,
              "L1-9 Flipper name -> ap/client pentest class");
    }
    {  // iBeacon parse (M139)
        BleAdvert a = advert();
        const uint8_t mfr[] = {0x02, 0x15, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
                               11, 12, 13, 14, 15, 16, 0x03, 0xE8, 0x00, 0x01, 0xC5};
        a.has_company = true; a.company_id = 0x004C;
        a.mfr = mfr; a.mfr_len = sizeof(mfr);
        uint8_t uuid[16]; uint16_t major = 0, minor = 0;
        CHECK(ble_parse_ibeacon(a, uuid, &major, &minor) && major == 1000 && minor == 1,
              "L1-11 iBeacon UUID/major/minor parse");
    }

    // ---- L1-15: sub-GHz families classify by band
    {
        char detail[48];
        const char *name = subghz_classify(433920, -60, detail, sizeof(detail));
        CHECK(std::strstr(name, "fob") != nullptr &&
                  std::strcmp(detail, "433.92 MHz - key fob / garage / weather") == 0,
              "L1-15 433.92 MHz -> fob family row");
        name = subghz_classify(315000, -60, detail, sizeof(detail));
        CHECK(std::strstr(name, "TPMS") != nullptr &&
                  std::strcmp(detail, "315 MHz - TPMS / key fob band") == 0,
              "L1-15 315 MHz -> TPMS family row");
        CHECK(kSubGhzBandCount == 4, "L1-15 four census bands");
    }

    // ---- FT-15: governing feed row format
    {
        char t[9];
        feed_format_time12(13 * 3600 + 42 * 60, t);
        CHECK(std::strcmp(t, "1:42 PM") == 0, "FT-15 time12 PM");
        feed_format_time12(0, t);
        CHECK(std::strcmp(t, "12:00 AM") == 0, "FT-15 time12 midnight");
        ScanResult r{};
        std::strncpy(r.ssid, "Meta Glasses", sizeof(r.ssid) - 1);
        std::strncpy(r.detail, "BLE - glasses", sizeof(r.detail) - 1);
        r.badge = FEED_BADGE_NEW;
        r.rssi = -67;
        char row[128];
        feed_format_row(r, 9 * 3600 + 5 * 60, row, sizeof(row));
        CHECK(std::strcmp(row, "Meta Glasses\n9:05 AM - BLE - glasses - NEW  -67 dBm") == 0,
              "FT-15 row: name / time - detail - badge / RSSI");
        CHECK(std::strcmp(feed_badge_word(FEED_BADGE_ALERT), "ALERT") == 0 &&
                  std::strcmp(feed_badge_word(FEED_BADGE_KNOWN), "KNOWN") == 0,
              "FT-15 badge words KNOWN/NEW/ALERT");
    }

    // ---- L1-16: baseline change detection (FT-48 numbers)
    {
        BaselineTracker tr;
        const uint64_t dev = baseline_id("AA:BB:CC:DD:EE:01", SCAN_RADIO_WIFI);
        // Sessions 1..3 over 2 days -> persistent at session 3.
        tr.begin_session(0, 10); tr.observe(dev, 0); tr.end_session(10);
        tr.begin_session(0, 11); tr.observe(dev, 0); tr.end_session(11);
        tr.begin_session(1, 10); tr.observe(dev, 0);
        const uint32_t f = tr.end_session(24 + 10);
        CHECK((f & BASELINE_FLAG_NEW_PERSISTENT) != 0,
              "L1-16 persistent = >=3 sessions on >=2 days");
        // Absent 3 consecutive sessions spanning >= 24 h -> missing.
        tr.begin_session(2, 10); tr.end_session(48 + 10);
        tr.begin_session(3, 10); tr.end_session(72 + 10);
        tr.begin_session(4, 10);
        const uint32_t f2 = tr.end_session(96 + 10);
        CHECK((f2 & BASELINE_FLAG_MISSING) != 0,
              "L1-16 missing = absent 3 sessions over >=24 h");
    }
    {
        BaselineTracker tr;
        const uint64_t dev = baseline_id("AA:BB:CC:DD:EE:02", SCAN_RADIO_BLE);
        // Same persistent print at 3 places in 24 h -> follower;
        // trusted prints never flag.
        for (uint32_t d = 0; d < 2; ++d) {
            for (int sIdx = 0; sIdx < 2; ++sIdx) {
                tr.begin_session(d, 9);
                tr.observe(dev, 0);
                tr.end_session(d * 24 + 9);
            }
        }
        // Three distinct places inside one 24 h window (day 2).
        tr.begin_session(2, 9); tr.observe(dev, 0); tr.end_session(48 + 9);
        tr.begin_session(2, 10); tr.observe(dev, 1); tr.end_session(48 + 10);
        tr.begin_session(2, 11);
        BaselineDevice *bd = tr.observe(dev, 2);
        const uint32_t f = tr.end_session(48 + 11);
        CHECK(bd != nullptr && (f & BASELINE_FLAG_FOLLOWER) != 0,
              "L1-16 follower = >=3 places in 24 h");
        tr.set_trusted(dev, true);
        tr.begin_session(2, 10); tr.observe(dev, 3);
        const uint32_t f2 = tr.end_session(48 + 10);
        CHECK((f2 & BASELINE_FLAG_FOLLOWER) == 0,
              "L1-16 trusted print never follower-flags");
    }

    std::printf("SCAN UNIT: %s (%d failures)\n", g_fail == 0 ? "PASS" : "FAIL", g_fail);
    return g_fail;
}
