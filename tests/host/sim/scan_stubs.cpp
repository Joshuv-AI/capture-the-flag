// Scripted BLE + sub-GHz producers for the host sim — Lane 1's own
// stub file (the shared stubs.cpp stays untouched). Mirrors the real
// producers' contract: bounded batches, never an infinite instant
// drain (feed_poll_cb drains in a while loop). BLE adverts are
// classified by the real fingerprint pack (src/features/scan/
// fingerprints.cpp, linked into the sim), so a stub AirTag reaches
// the feed exactly as a device AirTag would.

#include "scan_stubs.h"

#include <cstdio>
#include <cstring>

#include "features/scan/ble_scan.h"
#include "features/scan/fingerprints.h"
#include "features/scan/subghz_scan.h"

namespace {

struct FakeBle {
    BleAdvert adv;
    const uint8_t *mfr;
    std::size_t mfr_len;
};

const uint8_t kFindMyMfr[] = {0x12, 0x19, 0x00, 0x00};
const uint8_t kIBeaconMfr[] = {0x02, 0x15, 0xE2, 0xC5, 0x6D, 0xB5, 0xDF, 0xFB,
                               0x48, 0xD2, 0xB0, 0x60, 0xD0, 0xF5, 0xA7, 0x10,
                               0x96, 0xE0, 0x03, 0xE8, 0x00, 0x01, 0xC5};

FakeBle make_ble(const char *name, bool has_company, uint16_t cid,
                 const uint8_t *mfr, std::size_t mfr_len, uint16_t uuid,
                 uint16_t svc_data_uuid, bool random_addr, int seed) {
    FakeBle f{};
    f.adv.mac[0] = random_addr ? 0x40 : 0x24;
    f.adv.mac[1] = 0x11;
    f.adv.mac[2] = 0x22;
    f.adv.mac[3] = 0x33;
    f.adv.mac[4] = 0x44;
    f.adv.mac[5] = static_cast<uint8_t>(seed);
    f.adv.random_addr = random_addr;
    std::strncpy(f.adv.name, name, sizeof(f.adv.name) - 1);
    f.adv.has_company = has_company;
    f.adv.company_id = cid;
    f.mfr = mfr;
    f.mfr_len = mfr_len;
    f.adv.mfr = mfr;
    f.adv.mfr_len = mfr_len;
    if (uuid != 0) f.adv.service_uuids[f.adv.service_uuid_count++] = uuid;
    f.adv.service_data_uuid = svc_data_uuid;
    f.adv.rssi = static_cast<int8_t>(-50 - (seed % 40));
    return f;
}

// One entry per L1-2/L1-9 shape the feed must survive: trackers,
// body-cam, skimmer, drone, glasses, iBeacon, an ordinary named
// device, and an anonymous randomized-MAC advert.
const FakeBle kBleDevices[] = {
    make_ble("", true, 0x004C, kFindMyMfr, sizeof(kFindMyMfr), 0, 0, true, 1),
    make_ble("Tile", false, 0, nullptr, 0, 0xFEED, 0, false, 2),
    make_ble("AXON BODY 4", true, 0x034D, nullptr, 0, 0, 0, false, 3),
    make_ble("HC-05", false, 0, nullptr, 0, 0, 0, false, 4),
    make_ble("", false, 0, nullptr, 0, 0, 0xFFFA, true, 5),
    make_ble("Ray-Ban Meta", false, 0, nullptr, 0, 0, 0, true, 6),
    make_ble("Beacon", true, 0x004C, kIBeaconMfr, sizeof(kIBeaconMfr), 0, 0, false, 7),
    make_ble("Living Room Speaker", false, 0, nullptr, 0, 0, 0, false, 8),
    make_ble("", false, 0, nullptr, 0, 0, 0, true, 9),
};
constexpr std::size_t kBleCount = sizeof(kBleDevices) / sizeof(kBleDevices[0]);

long g_ble_emitted = 0;
long g_subghz_emitted = 0;
unsigned g_ble_idx = 0;
unsigned g_sg_idx = 0;
int g_ble_batch = 0;    // results left in the current batch
int g_ble_wait = 0;     // empty polls to serve before the next batch
int g_sg_batch = 0;
int g_sg_wait = 0;
bool g_ble_announced = false;
bool g_sg_announced = false;

BleObserveStats g_stats{};

}  // namespace

long sim_ble_emitted() { return g_ble_emitted; }
long sim_subghz_emitted() { return g_subghz_emitted; }

void ble_scan_start() {}

bool ble_scan_poll(ScanResult &out) {
    if (g_ble_batch == 0) {
        if (g_ble_wait > 0) {
            --g_ble_wait;
            return false;
        }
        g_ble_batch = 4;
        g_ble_wait = 64;
    }
    --g_ble_batch;
    const FakeBle &f = kBleDevices[g_ble_idx++ % kBleCount];
    ++g_stats.adverts_seen;

    uint8_t uuid[16];
    uint16_t major = 0, minor = 0;
    if (ble_parse_ibeacon(f.adv, uuid, &major, &minor)) {
        ++g_stats.ibeacon_seen;
        g_stats.last_ibeacon_major = major;
        g_stats.last_ibeacon_minor = minor;
    }
    uint8_t confidence = 0;
    const Fingerprint *fp = fingerprint_match_ble(f.adv, &confidence);
    const int verdict = fingerprint_verdict(fp, confidence);

    std::memset(&out, 0, sizeof(out));
    out.radio = SCAN_RADIO_BLE;
    out.rssi = f.adv.rssi;
    std::snprintf(out.bssid, sizeof(out.bssid), "%02X:%02X:%02X:%02X:%02X:%02X",
                  f.adv.mac[0], f.adv.mac[1], f.adv.mac[2], f.adv.mac[3],
                  f.adv.mac[4], f.adv.mac[5]);
    if (fp != nullptr && verdict > 0) {
        std::strncpy(out.ssid, fp->display, sizeof(out.ssid) - 1);
        out.confidence = confidence;
        out.badge = verdict == 2 ? FEED_BADGE_ALERT : FEED_BADGE_NEW;
        std::snprintf(out.detail, sizeof(out.detail), "BLE - %s",
                      fp_category_name(fp->category));
    } else {
        std::strncpy(out.ssid, f.adv.name[0] != '\0' ? f.adv.name : "(unknown BLE)",
                     sizeof(out.ssid) - 1);
        out.badge = FEED_BADGE_NEW;
        std::snprintf(out.detail, sizeof(out.detail), "BLE - %s",
                      f.adv.random_addr ? "randomized MAC" : "no signature");
    }
    ++g_ble_emitted;
    if (!g_ble_announced) {
        g_ble_announced = true;
        std::printf("SCAN-STUB: BLE producer flowing (classified via fingerprint pack)\n");
    }
    return true;
}

void ble_observe_stats(BleObserveStats &out) { out = g_stats; }

#ifdef CTF_SUBGHZ_PRESENT
void subghz_scan_start() {}

bool subghz_scan_poll(ScanResult &out) {
    if (g_sg_batch == 0) {
        if (g_sg_wait > 0) {
            --g_sg_wait;
            return false;
        }
        g_sg_batch = 2;
        g_sg_wait = 96;
    }
    --g_sg_batch;
    const SubGhzBand &band = kSubGhzBands[g_sg_idx++ % kSubGhzBandCount];
    std::memset(&out, 0, sizeof(out));
    out.radio = SCAN_RADIO_SUBGHZ;
    out.rssi = -72;
    out.freq_khz = band.freq_khz;
    out.badge = FEED_BADGE_NEW;
    const char *name = subghz_classify(band.freq_khz, out.rssi, out.detail,
                                       sizeof(out.detail));
    std::strncpy(out.ssid, name, sizeof(out.ssid) - 1);
    std::snprintf(out.bssid, sizeof(out.bssid), "SG:%u",
                  static_cast<unsigned>(band.freq_khz));
    ++g_subghz_emitted;
    if (!g_sg_announced) {
        g_sg_announced = true;
        std::printf("SCAN-STUB: sub-GHz producer flowing (adapter-present stub)\n");
    }
    return true;
}
#endif  // CTF_SUBGHZ_PRESENT
