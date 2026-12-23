#pragma once

#include <cstddef>
#include <cstdint>

// Fingerprint field specs per category (parity M10) + the six
// signature classes (M562, winner: OUI-Spy Unified Blue, MIT — MERGE)
// + OUI identification (M108, OUI-Spy, MIT) + SDP corroboration hook
// (M561, Flock-You, MIT). Lane 1, Dec 23 2026. Pure logic, no LVGL /
// no Arduino: the feed, the Blue detectors and the host unit tests all
// consume these same tables.
//
// A fingerprint entry states, per category, exactly which advert /
// frame fields identify the device:
//   tracker   : BLE company ID + service UUID (FindMy / Tile /
//               SmartThings Find), name substring as corroboration
//   camera    : BLE/Wi-Fi name, company ID, OUI (Flock battery CID)
//   body-cam  : BLE company ID + service UUIDs + Wi-Fi OUI (Axon set)
//   glasses   : composite (company ID + UUID in the same advert) or
//               name — RPA-safe, per the M562 composite class
//   skimmer   : classic-BT/BLE module name substrings (HC-05 class)
//   drone     : BLE service-data UUID 0xFFFA (ASTM F3411 Remote ID),
//               Wi-Fi Remote ID SSID prefix on the AP side
//   lock/door : BLE name substrings per DOOR-SIGNATURES.md brand matrix
//               (BLE-quiet locks honestly classify low — see Level)
//   ap/client : Wi-Fi OUI + pentest-gear names (M26/M298 classes)
//
// Confidence is per-entry (the strength of that one signature) and
// each category carries false-positive thresholds: a match below
// classify_min is suppressed (not shown as classified), a match at or
// above alert_min raises the ALERT badge. Thresholds are the Lane 1
// numbers for BUILDOUT-TEST-PLAN L1-8 (M11).

enum FpCategory : uint8_t {
    FP_TRACKER = 0,
    FP_CAMERA,
    FP_BODYCAM,
    FP_GLASSES,
    FP_SKIMMER,
    FP_DRONE,
    FP_LOCK_DOOR,
    FP_AP_CLIENT,
    FP_CATEGORY_COUNT,
    FP_UNKNOWN = 0xFF,
};

// The six signature classes of M562.
enum SigClass : uint8_t {
    SIG_OUI = 0,        // 24-bit OUI prefix (key_a)
    SIG_FULL_MAC,       // full address (key_a/key_b unused; name_key = MAC)
    SIG_COMPANY_ID,     // BT SIG company ID (key_a)
    SIG_SERVICE_UUID,   // 16-bit service UUID (key_a)
    SIG_NAME_SUBSTR,    // device-name substring (name_key)
    SIG_COMPOSITE,      // company ID (key_a) AND UUID (key_b) together
};

struct Fingerprint {
    FpCategory category;
    SigClass sig_class;
    const char *display;   // classified name for the feed ("AirTag")
    uint32_t key_a;
    uint32_t key_b;
    const char *name_key;  // substring for SIG_NAME_SUBSTR / SIG_FULL_MAC
    uint8_t confidence;    // 0..100 strength of this signature alone
    bool alert_class;      // watchlist-class: ALERT badge at alert_min
};

struct FpThresholds {
    uint8_t classify_min;  // below: shown unclassified, no category
    uint8_t alert_min;     // at/above + alert_class: ALERT badge
};

// One parsed BLE advertisement, radio-agnostic shape filled by the
// device producer (ble_scan.cpp) and by the sim stubs from the same
// struct, so classification is identical on host and device.
struct BleAdvert {
    uint8_t mac[6];
    bool random_addr;          // top two bits of mac[0] mark random static/RPA
    char name[32];
    bool has_company;
    uint16_t company_id;
    const uint8_t *mfr;        // manufacturer data after the company ID
    std::size_t mfr_len;
    uint16_t service_uuids[8];
    std::size_t service_uuid_count;
    uint16_t service_data_uuid;  // 0 when none
    int8_t rssi;
};

// The fingerprint pack (v1, in-firmware; Definition Updates replace
// this table at runtime later — M57/M10 pack format is Lane 4/5 work).
extern const Fingerprint kFingerprints[];
extern const std::size_t kFingerprintCount;
extern const FpThresholds kFpThresholds[FP_CATEGORY_COUNT];

const char *fp_category_name(FpCategory c);

// Match one BLE advert against the pack. Returns the strongest entry
// or nullptr; *confidence_out receives the entry confidence.
const Fingerprint *fingerprint_match_ble(const BleAdvert &adv,
                                         uint8_t *confidence_out);

// Match a Wi-Fi OUI (24-bit, host order: 0xAABBCC for AA:BB:CC).
const Fingerprint *fingerprint_match_oui(uint32_t oui24,
                                         uint8_t *confidence_out);

// Match a Wi-Fi SSID / BLE name against the name-class entries of a
// radio-agnostic kind (drone Remote ID SSIDs, pentest gear).
const Fingerprint *fingerprint_match_name(const char *name,
                                          uint8_t *confidence_out);

// Verdict from category thresholds: 0 = suppress classification,
// 1 = show classified, 2 = show classified + ALERT badge.
int fingerprint_verdict(const Fingerprint *fp, uint8_t confidence);

// iBeacon parse (M139 winner: ESP32Marauder, MIT): Apple company data
// with subtype 0x02 / length 0x15. On success fills uuid (17 bytes,
// NUL-terminated hex string form is the caller's job), major, minor.
bool ble_parse_ibeacon(const BleAdvert &adv, uint8_t uuid[16],
                       uint16_t *major, uint16_t *minor);

// FindMy offline-finding detection (M17/M135 requirement): Apple
// company data with type byte 0x12 — AirTag and FindMy accessories.
bool ble_is_findmy(const BleAdvert &adv);
