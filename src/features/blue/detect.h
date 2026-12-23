#pragma once

#include <cstddef>
#include <cstdint>

// Threat Watch detectors — Lane 2 residual build (Dec 23, 2026).
//
// Tiles: M25 Camera & Mic Hunt, M26 Pentest-hardware detection,
// M109 Drone Watch, M137 AirTag Sniff. Flow-steps rendered as rows on
// those tiles' screens: M64 LoRaWAN NetID attribution (M25 flow),
// M100 Pwngrid peer detection + M296 Flipper finder/RSSI (M26 flow),
// M107 Flock/ALPR + M141 Flock Wardrive + M142 Meta Detect + M466
// SKIMMER + M467 RAVEN (M25 flow), M299 aerial threat classification
// (M109 flow). M138 AirTag Monitor is deduped into M137 per the
// parity matrix: the ongoing form is the persistence verdict here.
//
// Provenance (docs/PROVENANCE.md, same commit): M25/M26 winners are
// SquachWatch-CYD design-only specs (GPL-3.0, MERGE) — no upstream
// code exists to port; these engines are original implementations of
// the named detections, classified by Lane 1's fingerprint pack
// (src/features/scan/fingerprints.*, the M562/M10 data surface).
// M109 winner Sky-Spy (MIT, MERGE) — upstream sources are not
// vendored in this repo; the Remote-ID classification behavior is
// reimplemented against the pack's ASTM F3411 service-UUID entry.
// M137 winner ESP32Marauder AirTag Sniff (MIT, MERGE) — same
// vendoring caveat; detection consumes the pack's FindMy entry.
//
// Observations arrive through detect_observe() from the scan
// producers' classified output (device fan-out is Lane 1's surface;
// the host sim feeds the same struct). Pure logic: no LVGL, no
// Arduino. Every detector's real-radio half is bench-owed.

struct DetectObs {
    char id[18];        // BSSID / BLE address
    char name[32];      // advertised name / SSID
    char display[32];   // fingerprint display name ("" = unclassified)
    uint8_t category;   // FpCategory (features/scan/fingerprints.h)
    uint8_t confidence; // 0..100
    int8_t rssi;
    uint8_t radio;      // ScanRadio
    bool findmy;        // BLE FindMy offline-finding advert (M137)
    bool has_netid;     // LoRaWAN frame: netid field valid (M64)
    uint32_t netid;     // LoRaWAN NetID (21-bit)
    uint32_t now_s;
};

void detect_reset();
void detect_observe(const DetectObs &o);

// ---- M25 Camera & Mic Hunt (+ M107/M141/M142/M466/M467/M64) ----
struct HuntStats {
    uint32_t cameras;      // FP_CAMERA sightings (distinct ids)
    uint32_t bodycams;     // FP_BODYCAM
    uint32_t flock;        // M107: Flock/ALPR-class cameras
    uint32_t glasses;      // M142: Meta-class smart glasses
    uint32_t skimmers;     // M466: FP_SKIMMER
    uint32_t raven;        // M467: RAVEN mic-array name hits
    uint32_t lorawan;      // M64: LoRaWAN frames attributed
    char last_netid_op[24];  // M64 operator for the latest NetID
};
void hunt_stats(HuntStats &out);
void hunt_summary(char *buf, std::size_t n);

// M64: LoRaWAN NetID attribution. Decodes the NetID type from the
// DevAddr's leading bits per the LoRaWAN spec (type = count of
// leading 1-bits before the first 0, 0..7) and looks the NetID up in
// the built-in operator table (Definition Updates extend it later).
// Returns the operator name, or "unknown operator".
const char *lorawan_netid_operator(uint32_t netid, uint8_t *type_out);

// ---- M26 Pentest hardware (+ M100 Pwngrid, M296 Flipper finder) ----
struct PentestStats {
    uint32_t flipper;      // distinct Flipper-class ids
    uint32_t pwnagotchi;   // distinct Pwnagotchi ids
    uint32_t pwngrid;      // M100: pwngrid peer beacons among them
    uint32_t pineapple;    // Pineapple-class APs
    int8_t flipper_best_rssi;  // M296: strongest Flipper RSSI seen
    int8_t flipper_last_rssi;  // M296: latest Flipper RSSI (homing)
    bool flipper_nearer;       // M296: last reading stronger than prev
};
void pentest_stats(PentestStats &out);
void pentest_summary(char *buf, std::size_t n);

// ---- M109 Drone Watch (+ M299 threat classification) ----
// M299 classes, by Remote-ID presence + proximity (RSSI):
//   0 NONE, 1 IDENTIFIED-FAR (Remote ID, RSSI < -75),
//   2 IDENTIFIED-NEAR (-75..-55), 3 IDENTIFIED-CLOSE (> -55),
//   4 UNIDENTIFIED-PROXIMATE (drone-class signal, no Remote ID
//   service data, RSSI > -70) — the only class that alerts.
uint8_t drone_threat_class(bool remote_id, int8_t rssi);
const char *drone_threat_name(uint8_t cls);
struct DroneStats {
    uint32_t drones;       // distinct drone-class ids
    uint8_t worst_class;   // highest M299 class seen
    int8_t nearest_rssi;
};
void drone_stats(DroneStats &out);
void drone_summary(char *buf, std::size_t n);

// ---- M137 AirTag Sniff (incl. M138 ongoing-monitor form) ----
// Following verdict: one tracker id sighted in >= kTrackerEpochs
// distinct 10-minute epochs spanning >= kTrackerSpanS seconds while
// its owner is not co-located (FindMy adverts rotate addresses, so
// the sim/device feed keys on the classified tracker identity the
// producer supplies). Verdict text is plain-language, never certain.
constexpr uint8_t kTrackerEpochs = 3;
constexpr uint32_t kTrackerSpanS = 1800;
struct TrackerStats {
    uint32_t trackers;     // distinct tracker ids
    uint32_t findmy;       // FindMy adverts seen
    bool following;        // any tracker meets the persistence rule
    char following_id[18];
};
void tracker_stats(TrackerStats &out);
void tracker_summary(char *buf, std::size_t n);
