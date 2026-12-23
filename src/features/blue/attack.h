#pragma once

#include <cstddef>
#include <cstdint>

// Attack-Against-You Detection (M20) — Blue original per
// docs/CURATED-FEATURES.md Blue #5; no upstream winner. Family:
//   M21  RF Jam Detect (sub-GHz carrier + broadband 2.4 GHz)
//   M73  BLE spam-flood Hunter — ADOPTED Dec 23, 2026 as its own
//        detector in this family: an original build, features only,
//        never NEMO code (CURATED-FEATURES, parity matrix M73).
//   M284 PineAP detection
//   M285 WPS detection
// Detected, named, logged, alerted — detection only; nothing in this
// engine transmits.
//
// Thresholds are Konan defaults (Joshua can override), stated here so
// the tests pin them: deauth flood = >= 50 deauth frames against one
// BSSID inside 10 s; BLE spam flood = >= 30 spam-signature adverts
// inside 10 s; jam suspect = channel busy >= 90% with zero decodable
// frames across a full window; PineAP = one BSSID answering probe
// requests for >= 3 distinct SSIDs it never beaconed.

constexpr uint16_t kDeauthFloodCount = 50;
constexpr uint32_t kDeauthFloodWindowS = 10;
constexpr uint16_t kBleSpamFloodCount = 30;
constexpr uint32_t kBleSpamWindowS = 10;
constexpr uint8_t kJamBusyPct = 90;
constexpr uint8_t kPineApSsids = 3;

enum AttackType : uint8_t {
    ATK_DEAUTH_FLOOD = 0,
    ATK_EVIL_TWIN,
    ATK_BLE_SPAM_FLOOD,
    ATK_RF_JAM,
    ATK_PINEAP,
    ATK_WPS_ENABLED,
};

struct AttackAlert {
    uint8_t type;
    char subject[33];  // BSSID or SSID the alert is about
    uint32_t now_s;
};

void attack_reset();

// Frame-statistic inputs (fed from the scan core's promiscuous
// counters; this engine never touches the radio itself).
void attack_observe_deauth(const char *bssid, uint32_t now_s);
void attack_observe_beacon(const char *ssid, const char *bssid, bool open_network,
                           bool wps_enabled, uint32_t now_s);
void attack_observe_ble_spam(uint32_t now_s);
void attack_observe_noise(uint8_t busy_pct, uint16_t decodable_frames, uint32_t now_s);
void attack_observe_probe_response(const char *bssid, const char *ssid, uint32_t now_s);

bool attack_poll_alert(AttackAlert &out);
uint32_t attack_alert_total();  // alerts raised since reset (non-consuming)
const char *attack_type_name(uint8_t type);

void attack_summary(char *buf, std::size_t n);
