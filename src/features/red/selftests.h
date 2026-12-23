#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Self-test logic — Lane 3 originals (Dec 23, 2026). Pure logic +
// result data structures; the results SCREENS are Lane 5's (S33/S34/
// S35) and consume the structs below. Radio execution lives in the
// owning lanes' runners; this file owns the verdict computation and
// the safety gates, and is host-tested in tests/host/selftests_logic.cpp.
//
// SAFETY LINES (SPEC-LOCKED, enforced here, not by convention):
// - Every self-test runs ONLY against the user's own inventoried
//   devices: each entry point takes an InventoryGate and refuses
//   (kRefusedNotInventoried) before any probe is even described.
// - Threshold Lab is REFUSAL-TESTS ONLY: its probe set contains only
//   requests a correct device must refuse. There is deliberately no
//   code path here that constructs an unlock/open command — pass means
//   the device refused.
// - Blind Spot Test drop is exactly 10 s (DECIDED, FT-37 block).

// The confirmed-inventory gate. A device is inventoried when the user
// confirmed it as their own on the inventory screen (the census / door
// lanes own the persistent list; this struct is the hand-off shape).
struct InventoryGate {
    std::vector<std::string> device_keys;  // dedupe keys (mac:/uuid:)
    bool contains(const std::string &key) const;
};

enum class SelfTestStatus : uint8_t {
    kOk,                     // ran; verdict fields are meaningful
    kRefusedNotInventoried,  // safety gate: device not in inventory
    kRefusedBadInput,        // malformed parameters
};

// ---------------------------------------------------------------------
// Blind Spot Test (M33, flow-step of Camera Census). DECIDED (FT-37):
// "brief" = a 10-second link drop, counted from the deauth burst to
// link restoration, timed and logged by Overwatch. Result = exactly
// three outputs: seconds of blindness, the local-buffer verdict, and
// the alert verdict. No grade is computed.
// ---------------------------------------------------------------------

constexpr uint32_t kBlindSpotDropSeconds = 10;

struct BlindSpotObservation {
    uint32_t drop_started_ms = 0;    // deauth burst time (Overwatch log)
    uint32_t link_restored_ms = 0;   // camera rejoined / link back
    bool local_recording_kept = false;  // camera kept recording locally
    bool local_recording_known = false; // false -> verdict "unknown"
    bool alert_sent = false;
    bool alert_known = false;
};

struct BlindSpotResult {
    SelfTestStatus status = SelfTestStatus::kRefusedBadInput;
    std::string device_key;
    uint32_t blind_seconds = 0;
    bool kept_recording_locally = false;
    bool local_verdict_known = false;
    bool alert_sent = false;
    bool alert_verdict_known = false;
    // Verdict rows exactly as the results screen (S33) renders them.
    std::string row_blind() const;    // "Blind for <N> seconds"
    std::string row_buffer() const;   // "Kept recording locally" / ...
    std::string row_alert() const;    // "Alert sent" / "No alert"
    // One-line Overwatch witness log entry for the run.
    std::string overwatch_log_line() const;
};

BlindSpotResult evaluate_blind_spot(const InventoryGate &inv,
                                    const std::string &device_key,
                                    const BlindSpotObservation &obs);

// ---------------------------------------------------------------------
// Replay Lab (M52, Red pair to Echo Guard / Replay Watch). DECIDED
// tolerances (FT-58/FT-59 block, gap #11): identical frame twice
// within 60 s from a once-per-event device flags the second arrival;
// a bit-identical frame whose RSSI is >= 15 dB from the enrolled
// median, or that arrives in an hour block where the enrolled signal
// was active in fewer than 1 in 20 observations, is a replay flag.
// Enrollment completes after 3 captures of the identical frame.
// Runs only against the user's own inventoried devices.
// ---------------------------------------------------------------------

struct ReplayEnrollment {
    bool enrolled = false;
    std::string device_key;
    uint64_t frame_hash = 0;
    int median_rssi = 0;
    std::string place;
    // Active-hour histogram from enrollment observations (24 blocks).
    unsigned hour_counts[24] = {};
    unsigned total_observations = 0;
    bool once_per_event = false;  // enrolled as a once-per-event device
};

class ReplayEnroller {
public:
    static constexpr unsigned kCapturesNeeded = 3;
    // Feed one capture of the legitimate device's frame. Enrollment
    // completes on the 3rd capture of the IDENTICAL frame; a different
    // frame restarts the count (stated on screen as "not enrolled").
    bool add_capture(uint64_t frame_hash, int rssi, unsigned hour_of_day);
    unsigned matching_captures() const { return matching_; }
    ReplayEnrollment finish(const std::string &device_key,
                            const std::string &place, bool once_per_event) const;
private:
    uint64_t hash_ = 0;
    unsigned matching_ = 0;
    std::vector<int> rssis_;
    unsigned hours_[24] = {};
};

struct ReplayArrival {
    uint64_t frame_hash = 0;
    int rssi = 0;
    unsigned hour_of_day = 0;
    uint32_t arrived_ms = 0;
};

enum class ReplayVerdict : uint8_t {
    kNoMatch,        // not the enrolled frame
    kExpected,       // matches and is geometrically/temporally plausible
    kReplayFlagged,  // bit-identical frame, implausible arrival
};

struct ReplayEvaluation {
    ReplayVerdict verdict = ReplayVerdict::kNoMatch;
    bool rssi_mismatch = false;    // >= 15 dB from enrolled median
    bool hour_mismatch = false;    // active in < 1/20 enrolled observations
    bool rapid_repeat = false;     // second arrival within 60 s (once-per-event)
    // Plain-language fix, required by FT-60 — never a bare "detected".
    std::string fix_text() const;
};

// `previous_arrival_ms` = when this identical frame last arrived
// (0 = never / not tracked). Gate: the enrolled device must be in the
// user's inventory, else the evaluation refuses.
SelfTestStatus replay_gate(const InventoryGate &inv,
                           const ReplayEnrollment &enrollment);
ReplayEvaluation evaluate_replay(const ReplayEnrollment &enrollment,
                                 const ReplayArrival &arrival,
                                 uint32_t previous_arrival_ms);

// FNV-1a 64 over a captured frame — the enrollment frame identity.
uint64_t replay_frame_hash(const uint8_t *data, std::size_t len);

// ---------------------------------------------------------------------
// Threshold Lab (M56, Red pair to Door Census). REFUSAL-TESTS ONLY:
// the probe set is fixed to requests a correct lock must refuse. A
// probe outcome of "accepted" is a FAIL (the device did something it
// must never do); "refused" is a PASS. There is no unlock command in
// this file by design — the probes are identified by id and described
// in words; the door lane's runner performs the radio exchange and
// reports the outcome enum back here for the verdict.
// ---------------------------------------------------------------------

enum class ThresholdProbe : uint8_t {
    kUnauthenticatedUnlockRequest = 0,  // unlock with no credential at all
    kReplayedCredential,                // a captured credential frame, replayed
    kMalformedAuthFrame,                // truncated/garbled auth frame
    kWrongKeyCredential,                // well-formed frame, wrong key
    kExpiredRollingCode,                // a previously valid code, reused late
    kCount
};

// Human description of what the probe asks and what must happen.
const char *threshold_probe_description(ThresholdProbe p);

enum class ThresholdOutcome : uint8_t {
    kRefused,      // device refused — the only passing outcome
    kAccepted,     // device acted — FAIL
    kNoResponse,   // device silent — NOT a pass (unproven refusal)
    kNotRun
};

struct ThresholdLabResult {
    SelfTestStatus status = SelfTestStatus::kRefusedBadInput;
    std::string device_key;
    ThresholdOutcome outcome[static_cast<std::size_t>(ThresholdProbe::kCount)] = {};
    unsigned refused = 0, accepted = 0, unproven = 0;
    // Pass = every probe ran and every one was refused.
    bool passed() const;
    std::string summary_line() const;
    ThresholdLabResult() {
        for (auto &o : outcome) o = ThresholdOutcome::kNotRun;
    }
};

// Verdict computation. The gate runs first: a non-inventoried device
// yields kRefusedNotInventoried and NO probe is described or scored.
ThresholdLabResult evaluate_threshold_lab(
    const InventoryGate &inv, const std::string &device_key,
    const ThresholdOutcome outcomes[static_cast<std::size_t>(ThresholdProbe::kCount)]);
