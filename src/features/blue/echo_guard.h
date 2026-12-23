#pragma once

#include <cstddef>
#include <cstdint>

// Echo Guard hub (M46) — Blue original per docs/ECHO-GUARD.md.
// DEFENSIVE SIDE ONLY: detection, scoring, verdicts. There is no
// DRFM transmission anywhere in this feature, ever (SPEC-LOCKED).
// Members:
//   M47 Mesh Anti-Replay — sequence-window check for our own mesh.
//   M48 Meaconing Guard — GPS replay detection.
//   M49 Replay Watch — static-frame replay detection (FT-58/59/60).
//   M50 Signal Integrity score — detail element in every device view.
//   M52 Replay Lab entry lives on the Replay Watch detail (Red pair;
//        the Lab itself is Lane 3's surface — this engine only
//        exposes the enrollment/verdict data it needs).
//
// Spec: FT-58/FT-59/FT-60 with the Lane 6 DECIDED block (gap #11):
// window = 60 s — the identical frame arriving twice within 60 s from
// a device enrolled as once-per-event flags the second arrival.
// Geometry tolerance: an arrival mismatches its owner when its RSSI
// is >= 15 dB below OR >= 15 dB above the enrolled median RSSI at
// that place, or it arrives in an hour block where the enrolled
// signal was active in fewer than 1 in 20 enrolled observations.
// Enrollment: "Enroll this signal" capture completes after 3 captures
// of the identical frame, recording frame hash, median RSSI, place,
// and active hours; fewer than 3 matching captures = not enrolled.

constexpr uint32_t kReplayWindowS = 60;
constexpr int8_t kReplayGeometryDb = 15;
constexpr uint8_t kEnrollCaptures = 3;

enum ReplayVerdict : uint8_t {
    REPLAY_OK = 0,
    REPLAY_NOT_ENROLLED,
    REPLAY_DUP_WINDOW,
    REPLAY_GEOMETRY,
    REPLAY_WRONG_HOUR,
};

void echo_reset();

// --- Replay Watch enrollment + check (M49) ---
// Returns captures so far; enrollment completes at kEnrollCaptures
// identical hashes.
uint8_t echo_enroll_capture(uint32_t frame_hash, int8_t rssi, uint8_t hour);
bool echo_enrolled();
uint8_t echo_check(uint32_t frame_hash, int8_t rssi, uint8_t hour, uint32_t now_s,
                   bool once_per_event);
// Plain-language fix that must accompany every verdict (FT-60).
const char *echo_fix_text(uint8_t verdict, bool static_code_device);

// --- Mesh Anti-Replay (M47): sliding-window sequence check ---
// Returns true when the frame is fresh (accept), false on replay /
// too-old sequence.
bool mesh_anti_replay_accept(uint8_t sender, uint32_t seq);
void mesh_anti_replay_reset();

// --- Meaconing Guard (M48) ---
enum MeaconFlag : uint8_t {
    MEACON_NONE = 0,
    MEACON_CLOCK_DRIFT = 1 << 0,   // GPS clock vs RTC beyond drift bounds
    MEACON_SAT_COLLAPSE = 1 << 1,  // satellite count collapse
    MEACON_TELEPORT = 1 << 2,      // implied speed impossible
};
uint8_t meacon_check(int64_t gps_minus_rtc_s, uint8_t sats_now, uint8_t sats_prev,
                     uint32_t implied_speed_mps);
constexpr int64_t kMeaconDriftBoundS = 2;
constexpr uint32_t kMeaconTeleportMps = 300;

// --- Signal Integrity score (M50): 0..100, higher = more trustworthy
int echo_integrity_score(int rssi_deviation_db, bool hour_matches, bool duplicate_seen);

void echo_summary(char *buf, std::size_t n);
