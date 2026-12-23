#pragma once

#include <cstddef>
#include <cstdint>

// Door Census (M54) + Door Posture (M55) — Blue originals per
// docs/DOOR-CENSUS.md; signature data shape follows
// docs/DOOR-SIGNATURES.md (confidence carried by pack and UI).
// Threshold Lab (M56) is the Red pair, self-test only, Lane 3's
// surface; its probe outcome feeds posture as a check input here.
//
// SAFETY LINE (absolute): this feature is detection, classification,
// and posture grading only. NO unlock/open/state-change command
// exists in this feature, against any door, including the user's
// own. There is deliberately no transmit API in this header.
//
// Spec: FT-65..FT-69 with the Lane 6 DECIDED rubric (gap #2, in
// docs/DOOR-CENSUS.md): doors use the camera A-F ladder — F: C>=2, or
// C=1 with J>=1, or J>=3 · D: C=1 or J=2 · C: J=1 or N>=3 · B: N=1-2 ·
// A: no FAILs. A NOT CHECKED Critical check caps the grade at B,
// shown "(partial - N checks not run)". Hubbed doors: the census
// record is the hub's; inferred doors are child rows labeled
// "via <hub name>" with confidence inferred ("probable"); door-level
// checks unobservable through the hub are NOT CHECKED on the child
// and the partial cap applies.

enum DoorClass : uint8_t {
    DOOR_SMART_LOCK = 0,   // smart deadbolt / knob lock
    DOOR_VIDEO_DOORBELL,
    DOOR_GARAGE_OPENER,
    DOOR_RFID_DOOR,
    DOOR_ACCESS_CONTROL,
    DOOR_GATE_OPENER,
    DOOR_CAR_KEYLESS,
    DOOR_UNKNOWN,
};

enum DoorConfidence : uint8_t {
    CONF_NONE = 0,  // class-level only ("unknown smart lock")
    CONF_INFERRED,  // displayed "probable"
    CONF_REPORTED,
    CONF_VERIFIED,
};

// What an advertisement honestly supports. Filled from Lane 1's
// fingerprint tables (company id / service UUIDs / name); this engine
// never guesses beyond them (FT-66).
struct DoorAdv {
    char name[24];
    uint16_t company_id;
    bool lock_service;      // BLE lock-control service advertised
    bool doorbell_service;  // doorbell-class service advertised
    bool garage_service;
    char via_hub[24];  // non-empty: inferred through this hub
};

struct DoorRecord {
    uint8_t door_class;
    char make_model[32];  // "" when unsupported -> class-level label
    uint8_t confidence;
    char via_hub[24];
    int8_t rssi;
    uint32_t first_seen_s;
    uint32_t last_seen_s;
};

const char *door_class_name(uint8_t door_class);
const char *door_confidence_name(uint8_t confidence);  // inferred -> "probable"
DoorRecord door_classify(const DoorAdv &adv, int8_t rssi, uint32_t now_s);

// Shared A-F ladder (cameras and doors, per the two DECIDED rubrics).
// Returns 'A'..'F'; sets *partial when a Critical check was not run
// (grade capped at B) and *not_checked to the count.
char blue_posture_grade(int crit_fails, int major_fails, int minor_fails,
                        int crit_not_checked, bool *partial, int *not_checked);

enum TriState : uint8_t { TRI_UNKNOWN = 0, TRI_PASS, TRI_FAIL };
enum EncKind : uint8_t { ENC_UNKNOWN = 0, ENC_SECURE, ENC_LEGACY, ENC_NONE };
enum FobKind : uint8_t { FOB_UNKNOWN = 0, FOB_ROLLING, FOB_STATIC };
enum VulnKind : uint8_t { VULN_UNKNOWN = 0, VULN_NONE, VULN_LOW, VULN_MEDIUM, VULN_HIGH };

struct DoorChecks {
    TriState auth_before_change;   // Critical when FAIL
    uint8_t encryption;            // EncKind: NONE=Critical, LEGACY=Major
    uint8_t fob;                   // FobKind: STATIC=Major
    int8_t fw_behind;              // -1 unknown, 1=Minor, >=2=Major
    uint8_t vuln;                  // VulnKind: HIGH=Critical, MEDIUM=Major, LOW=Minor
    TriState lab_probe_answered;   // Critical when PASS(answered) i.e. door responded
    // Doorbell-only (TRI_UNKNOWN on non-doorbells = not applicable,
    // NOT "not checked"):
    TriState bell_stream_e2e;      // Critical when FAIL
    TriState bell_lan_exposed;     // Critical when PASS(exposed)
    bool bell_announces_lan;       // NOTE only — never affects grade
};

struct DoorGrade {
    char grade;
    bool partial;
    int not_checked;
    int crit, major, minor;
};

DoorGrade door_grade(const DoorChecks &checks, bool is_doorbell);

void door_summary(char *buf, std::size_t n);

// M374 (flow-step of this hub, Lane 2 residual): camera motion
// detection with SD snapshot capture + Discord webhook alerts. The
// motion/snapshot bookkeeping is pure and host-tested here; the SD
// write and the webhook send are platform surfaces — this engine
// records that a snapshot was captured and that an alert is queued,
// and the counts are what the screen shows. The real camera-motion
// source (ONVIF events / frame diff on a paired camera) is
// bench-owed. No door command of any kind is added by this step.
void door_motion_reset();
void door_motion_event(uint32_t now_s);  // one motion event + snapshot
uint32_t door_motion_events();
uint32_t door_motion_snapshots();
uint32_t door_motion_alerts_queued();
uint32_t door_motion_last_s();
void door_motion_summary(char *buf, std::size_t n);
