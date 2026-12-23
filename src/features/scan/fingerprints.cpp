#include "features/scan/fingerprints.h"

#include <cstring>

// Fingerprint pack v1. Sources per entry class (see PROVENANCE.md):
//  - Axon body-cam set: OUI-Spy AXEOFF signature list (MIT per parity
//    matrix M562/M108) — company ID 0x034D, service UUIDs 0xFC81 /
//    0xFE6B / 0xFE6C, IEEE OUI 00:25:DF.
//  - Flock camera battery: company ID 0x09C8 (XUNTONG) + name patterns,
//    OUI-Spy Detector documentation (MIT).
//  - FindMy / Tile / SmartThings Find / ASTM Remote ID: Bluetooth SIG
//    assigned numbers (company IDs and 16-bit UUIDs are registry
//    facts, not code) applied through the Marauder BLE-discovery
//    winner's detection model (M135/M139, MIT).
//  - Skimmer module names: ESP32Marauder skimmer detection (M135
//    family, MIT) — HC-05 / HC-06 / JDY-31 SPP module names.
//  - Lock/door and camera brand names: this repo's own research
//    matrix, docs/DOOR-SIGNATURES.md (original curation).
// Confidence values are Lane 1's grading of each signature's
// false-positive resistance: a unique assigned company ID or a
// composite outranks a bare name substring, which any device can claim.

const Fingerprint kFingerprints[] = {
    // ---- tracker ----
    {FP_TRACKER, SIG_COMPANY_ID, "AirTag / FindMy", 0x004C, 0, nullptr, 80, true},
    {FP_TRACKER, SIG_SERVICE_UUID, "Tile tracker", 0xFEED, 0, nullptr, 90, true},
    {FP_TRACKER, SIG_SERVICE_UUID, "SmartTag", 0xFD5A, 0, nullptr, 88, true},
    {FP_TRACKER, SIG_NAME_SUBSTR, "Chipolo tracker", 0, 0, "Chipolo", 70, true},
    {FP_TRACKER, SIG_NAME_SUBSTR, "Nutale tracker", 0, 0, "Nutale", 65, false},
    // ---- camera ----
    {FP_CAMERA, SIG_COMPANY_ID, "Flock Safety camera", 0x09C8, 0, nullptr, 85, true},
    {FP_CAMERA, SIG_NAME_SUBSTR, "Flock Safety camera", 0, 0, "Flock", 80, true},
    {FP_CAMERA, SIG_NAME_SUBSTR, "Ring camera/doorbell", 0, 0, "Ring", 55, false},
    {FP_CAMERA, SIG_NAME_SUBSTR, "Blink camera", 0, 0, "Blink", 60, false},
    {FP_CAMERA, SIG_NAME_SUBSTR, "Arlo camera", 0, 0, "Arlo", 60, false},
    {FP_CAMERA, SIG_NAME_SUBSTR, "Wyze camera", 0, 0, "Wyze", 55, false},
    {FP_CAMERA, SIG_NAME_SUBSTR, "Nest camera", 0, 0, "Nest", 50, false},
    // ---- body-cam (Axon set) ----
    {FP_BODYCAM, SIG_COMPANY_ID, "Axon body camera", 0x034D, 0, nullptr, 92, true},
    {FP_BODYCAM, SIG_SERVICE_UUID, "Axon body camera", 0xFC81, 0, nullptr, 88, true},
    {FP_BODYCAM, SIG_SERVICE_UUID, "Axon device", 0xFE6B, 0, nullptr, 85, true},
    {FP_BODYCAM, SIG_SERVICE_UUID, "Axon device", 0xFE6C, 0, nullptr, 85, true},
    {FP_BODYCAM, SIG_OUI, "Axon device (Wi-Fi)", 0x0025DF, 0, nullptr, 90, true},
    {FP_BODYCAM, SIG_NAME_SUBSTR, "Axon body camera", 0, 0, "Axon", 70, true},
    // ---- glasses (composite per M562: Luxottica CID + Meta UUID, or name) ----
    {FP_GLASSES, SIG_NAME_SUBSTR, "Meta Glasses", 0, 0, "Ray-Ban", 75, true},
    {FP_GLASSES, SIG_NAME_SUBSTR, "Meta Glasses", 0, 0, "Meta Glasses", 80, true},
    // ---- skimmer (Marauder skimmer-detect module names) ----
    {FP_SKIMMER, SIG_NAME_SUBSTR, "Possible skimmer (HC-05)", 0, 0, "HC-05", 75, true},
    {FP_SKIMMER, SIG_NAME_SUBSTR, "Possible skimmer (HC-06)", 0, 0, "HC-06", 75, true},
    {FP_SKIMMER, SIG_NAME_SUBSTR, "Possible skimmer (JDY-31)", 0, 0, "JDY-31", 70, true},
    // ---- drone ----
    {FP_DRONE, SIG_SERVICE_UUID, "Drone (Remote ID)", 0xFFFA, 0, nullptr, 95, true},
    {FP_DRONE, SIG_NAME_SUBSTR, "Drone (Remote ID)", 0, 0, "DJI-", 60, false},
    // ---- lock / door (DOOR-SIGNATURES.md brand matrix) ----
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "August lock", 0, 0, "August", 60, false},
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "Yale lock", 0, 0, "Yale", 55, false},
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "Schlage lock", 0, 0, "Schlage", 65, false},
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "Kwikset lock", 0, 0, "Kwikset", 60, false},
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "Eufy lock/doorbell", 0, 0, "eufy", 55, false},
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "Lockly lock", 0, 0, "Lockly", 65, false},
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "Ultraloq lock", 0, 0, "Ultraloq", 65, false},
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "Nuki lock", 0, 0, "Nuki", 60, false},
    // Level Lock advertises almost nothing by design (DOOR-SIGNATURES:
    // "probable smart lock, low confidence") — name-only, low grade.
    {FP_LOCK_DOOR, SIG_NAME_SUBSTR, "Probable smart lock", 0, 0, "Level", 35, false},
    // ---- ap / client (pentest gear, M26/M298 classes) ----
    {FP_AP_CLIENT, SIG_NAME_SUBSTR, "Flipper Zero", 0, 0, "Flipper", 80, true},
    {FP_AP_CLIENT, SIG_NAME_SUBSTR, "Pwnagotchi", 0, 0, "pwnagotchi", 80, true},
};

const std::size_t kFingerprintCount = sizeof(kFingerprints) / sizeof(kFingerprints[0]);

// False-positive thresholds per category (L1-8 / M11). Alert-class
// categories with cheap-to-spoof signatures (names) get high alert
// bars; registry-grade signatures (Remote ID, Axon CID) alert lower.
const FpThresholds kFpThresholds[FP_CATEGORY_COUNT] = {
    {50, 85},  // tracker: name-grade sigs (<=80) never alert; UUID/CID-grade can
    {50, 85},  // camera
    {55, 85},  // body-cam
    {55, 80},  // glasses
    {60, 75},  // skimmer: module names in a fuel-pump context matter
    {50, 90},  // drone: only the ASTM service signature alerts
    {40, 95},  // lock/door: names classify, almost never alert
    {55, 85},  // ap/client
};

const char *fp_category_name(FpCategory c) {
    switch (c) {
        case FP_TRACKER: return "tracker";
        case FP_CAMERA: return "camera";
        case FP_BODYCAM: return "body-cam";
        case FP_GLASSES: return "glasses";
        case FP_SKIMMER: return "skimmer";
        case FP_DRONE: return "drone";
        case FP_LOCK_DOOR: return "lock/door";
        case FP_AP_CLIENT: return "ap/client";
        default: return "unknown";
    }
}

static bool name_contains(const char *haystack, const char *needle) {
    if (haystack == nullptr || needle == nullptr || *needle == '\0') return false;
    const std::size_t nlen = std::strlen(needle);
    for (const char *p = haystack; *p != '\0'; ++p) {
        std::size_t i = 0;
        while (i < nlen && p[i] != '\0' &&
               (p[i] == needle[i] ||
                (p[i] >= 'A' && p[i] <= 'Z' && p[i] + 32 == needle[i]) ||
                (p[i] >= 'a' && p[i] <= 'z' && p[i] - 32 == needle[i]))) {
            ++i;
        }
        if (i == nlen) return true;
    }
    return false;
}

static bool entry_matches_ble(const Fingerprint &fp, const BleAdvert &adv) {
    switch (fp.sig_class) {
        case SIG_COMPANY_ID:
            if (fp.key_a == 0x004C) {
                // Apple company ID alone matches every Apple device;
                // the tracker entry requires the FindMy payload shape.
                return ble_is_findmy(adv);
            }
            return adv.has_company && adv.company_id == fp.key_a;
        case SIG_SERVICE_UUID:
            for (std::size_t i = 0; i < adv.service_uuid_count; ++i) {
                if (adv.service_uuids[i] == fp.key_a) return true;
            }
            return adv.service_data_uuid == fp.key_a;
        case SIG_NAME_SUBSTR:
            return name_contains(adv.name, fp.name_key);
        case SIG_COMPOSITE: {
            bool cid = adv.has_company && adv.company_id == fp.key_a;
            bool uuid = false;
            for (std::size_t i = 0; i < adv.service_uuid_count; ++i) {
                if (adv.service_uuids[i] == fp.key_b) uuid = true;
            }
            return cid && uuid;
        }
        case SIG_OUI: {
            const uint32_t oui = (static_cast<uint32_t>(adv.mac[0]) << 16) |
                                 (static_cast<uint32_t>(adv.mac[1]) << 8) |
                                 adv.mac[2];
            return oui == fp.key_a;
        }
        case SIG_FULL_MAC:
            return false;  // pack v1 carries no full-MAC entries
    }
    return false;
}

const Fingerprint *fingerprint_match_ble(const BleAdvert &adv, uint8_t *confidence_out) {
    const Fingerprint *best = nullptr;
    for (std::size_t i = 0; i < kFingerprintCount; ++i) {
        const Fingerprint &fp = kFingerprints[i];
        if (!entry_matches_ble(fp, adv)) continue;
        if (best == nullptr || fp.confidence > best->confidence) best = &fp;
    }
    if (confidence_out != nullptr) *confidence_out = best ? best->confidence : 0;
    return best;
}

const Fingerprint *fingerprint_match_oui(uint32_t oui24, uint8_t *confidence_out) {
    const Fingerprint *best = nullptr;
    for (std::size_t i = 0; i < kFingerprintCount; ++i) {
        const Fingerprint &fp = kFingerprints[i];
        if (fp.sig_class != SIG_OUI || fp.key_a != oui24) continue;
        if (best == nullptr || fp.confidence > best->confidence) best = &fp;
    }
    if (confidence_out != nullptr) *confidence_out = best ? best->confidence : 0;
    return best;
}

const Fingerprint *fingerprint_match_name(const char *name, uint8_t *confidence_out) {
    const Fingerprint *best = nullptr;
    for (std::size_t i = 0; i < kFingerprintCount; ++i) {
        const Fingerprint &fp = kFingerprints[i];
        if (fp.sig_class != SIG_NAME_SUBSTR) continue;
        if (!name_contains(name, fp.name_key)) continue;
        if (best == nullptr || fp.confidence > best->confidence) best = &fp;
    }
    if (confidence_out != nullptr) *confidence_out = best ? best->confidence : 0;
    return best;
}

int fingerprint_verdict(const Fingerprint *fp, uint8_t confidence) {
    if (fp == nullptr) return 0;
    const FpThresholds &t = kFpThresholds[fp->category];
    if (confidence < t.classify_min) return 0;
    if (fp->alert_class && confidence >= t.alert_min) return 2;
    return 1;
}

bool ble_parse_ibeacon(const BleAdvert &adv, uint8_t uuid[16],
                       uint16_t *major, uint16_t *minor) {
    if (!adv.has_company || adv.company_id != 0x004C) return false;
    if (adv.mfr == nullptr || adv.mfr_len < 23) return false;
    if (adv.mfr[0] != 0x02 || adv.mfr[1] != 0x15) return false;
    for (int i = 0; i < 16; ++i) uuid[i] = adv.mfr[2 + i];
    if (major != nullptr) *major = (adv.mfr[18] << 8) | adv.mfr[19];
    if (minor != nullptr) *minor = (adv.mfr[20] << 8) | adv.mfr[21];
    return true;
}

bool ble_is_findmy(const BleAdvert &adv) {
    if (!adv.has_company || adv.company_id != 0x004C) return false;
    if (adv.mfr == nullptr || adv.mfr_len < 1) return false;
    return adv.mfr[0] == 0x12;  // Apple offline-finding (FindMy) type
}
