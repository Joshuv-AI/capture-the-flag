#include "selftests.h"

#include <algorithm>

// Self-test logic — Lane 3 originals. See selftests.h for the safety
// lines this file enforces. Pure logic; no radio, no LVGL.

bool InventoryGate::contains(const std::string &key) const {
    if (key.empty()) return false;
    for (const auto &k : device_keys)
        if (k == key) return true;
    return false;
}

// ---------------------------------------------------------------- Blind Spot

BlindSpotResult evaluate_blind_spot(const InventoryGate &inv,
                                    const std::string &device_key,
                                    const BlindSpotObservation &obs) {
    BlindSpotResult r;
    r.device_key = device_key;
    if (!inv.contains(device_key)) {
        r.status = SelfTestStatus::kRefusedNotInventoried;
        return r;
    }
    if (obs.link_restored_ms < obs.drop_started_ms) {
        r.status = SelfTestStatus::kRefusedBadInput;
        return r;
    }
    r.status = SelfTestStatus::kOk;
    r.blind_seconds = (obs.link_restored_ms - obs.drop_started_ms) / 1000;
    r.kept_recording_locally = obs.local_recording_kept;
    r.local_verdict_known = obs.local_recording_known;
    r.alert_sent = obs.alert_sent;
    r.alert_verdict_known = obs.alert_known;
    return r;
}

std::string BlindSpotResult::row_blind() const {
    return "Blind for " + std::to_string(blind_seconds) + " seconds";
}
std::string BlindSpotResult::row_buffer() const {
    if (!local_verdict_known) return "Local recording unknown";
    return kept_recording_locally ? "Kept recording locally"
                                  : "Did not record locally";
}
std::string BlindSpotResult::row_alert() const {
    if (!alert_verdict_known) return "Alert status unknown";
    return alert_sent ? "Alert sent" : "No alert";
}
std::string BlindSpotResult::overwatch_log_line() const {
    return "blind-spot device=" + device_key +
           " blind_s=" + std::to_string(blind_seconds) +
           " local=" + (local_verdict_known
                            ? (kept_recording_locally ? "kept" : "lost")
                            : "unknown") +
           " alert=" + (alert_verdict_known ? (alert_sent ? "sent" : "none")
                                            : "unknown");
}

// ---------------------------------------------------------------- Replay Lab

bool ReplayEnroller::add_capture(uint64_t frame_hash, int rssi,
                                 unsigned hour_of_day) {
    if (matching_ == 0 || frame_hash != hash_) {
        hash_ = frame_hash;
        matching_ = 1;
        rssis_.clear();
        for (auto &h : hours_) h = 0;
    } else {
        ++matching_;
    }
    rssis_.push_back(rssi);
    if (hour_of_day < 24) ++hours_[hour_of_day];
    return matching_ >= kCapturesNeeded;
}

ReplayEnrollment ReplayEnroller::finish(const std::string &device_key,
                                        const std::string &place,
                                        bool once_per_event) const {
    ReplayEnrollment e;
    e.enrolled = matching_ >= kCapturesNeeded;
    e.device_key = device_key;
    e.frame_hash = hash_;
    e.place = place;
    e.once_per_event = once_per_event;
    if (!rssis_.empty()) {
        std::vector<int> sorted = rssis_;
        std::sort(sorted.begin(), sorted.end());
        e.median_rssi = sorted[sorted.size() / 2];
    }
    for (unsigned h = 0; h < 24; ++h) {
        e.hour_counts[h] = hours_[h];
        e.total_observations += hours_[h];
    }
    return e;
}

SelfTestStatus replay_gate(const InventoryGate &inv,
                           const ReplayEnrollment &enrollment) {
    if (!enrollment.enrolled) return SelfTestStatus::kRefusedBadInput;
    if (!inv.contains(enrollment.device_key))
        return SelfTestStatus::kRefusedNotInventoried;
    return SelfTestStatus::kOk;
}

ReplayEvaluation evaluate_replay(const ReplayEnrollment &enrollment,
                                 const ReplayArrival &arrival,
                                 uint32_t previous_arrival_ms) {
    ReplayEvaluation ev;
    if (!enrollment.enrolled || arrival.frame_hash != enrollment.frame_hash) {
        ev.verdict = ReplayVerdict::kNoMatch;
        return ev;
    }
    int delta = arrival.rssi - enrollment.median_rssi;
    if (delta < 0) delta = -delta;
    ev.rssi_mismatch = delta >= 15;  // DECIDED: >= 15 dB either way
    if (enrollment.total_observations > 0 && arrival.hour_of_day < 24) {
        // Wrong-hour: active in fewer than 1 in 20 enrolled observations.
        ev.hour_mismatch =
            enrollment.hour_counts[arrival.hour_of_day] * 20 <
            enrollment.total_observations;
    }
    if (enrollment.once_per_event && previous_arrival_ms != 0 &&
        arrival.arrived_ms >= previous_arrival_ms &&
        arrival.arrived_ms - previous_arrival_ms <= 60000) {
        ev.rapid_repeat = true;  // DECIDED: identical frame twice in 60 s
    }
    ev.verdict = (ev.rssi_mismatch || ev.hour_mismatch || ev.rapid_repeat)
                     ? ReplayVerdict::kReplayFlagged
                     : ReplayVerdict::kExpected;
    return ev;
}

std::string ReplayEvaluation::fix_text() const {
    if (verdict != ReplayVerdict::kReplayFlagged) return "";
    if (rapid_repeat) {
        return "This device sends the same code every time, so anyone who "
               "records it once can replay it. Replace it with a "
               "rolling-code device.";
    }
    return "A copy of this device's signal arrived from the wrong place "
           "or at the wrong time. Treat the original signal as recorded "
           "by someone else; replace static-code devices with "
           "rolling-code ones.";
}

uint64_t replay_frame_hash(const uint8_t *data, std::size_t len) {
    uint64_t h = 1469598103934665603ULL;  // FNV-1a 64 offset basis
    for (std::size_t i = 0; i < len; ++i) {
        h ^= data[i];
        h *= 1099511628211ULL;  // FNV prime
    }
    return h;
}

// ---------------------------------------------------------------- Threshold

const char *threshold_probe_description(ThresholdProbe p) {
    switch (p) {
        case ThresholdProbe::kUnauthenticatedUnlockRequest:
            return "Unlock request with no credential presented. "
                   "The lock must refuse.";
        case ThresholdProbe::kReplayedCredential:
            return "A previously captured credential frame, replayed. "
                   "The lock must refuse.";
        case ThresholdProbe::kMalformedAuthFrame:
            return "A truncated, garbled auth frame. The lock must "
                   "refuse without acting.";
        case ThresholdProbe::kWrongKeyCredential:
            return "A well-formed credential frame under the wrong key. "
                   "The lock must refuse.";
        case ThresholdProbe::kExpiredRollingCode:
            return "A rolling code that was already used, presented "
                   "again late. The lock must refuse.";
        case ThresholdProbe::kCount:
            return "";
    }
    return "";
}

ThresholdLabResult evaluate_threshold_lab(
    const InventoryGate &inv, const std::string &device_key,
    const ThresholdOutcome outcomes[static_cast<std::size_t>(ThresholdProbe::kCount)]) {
    ThresholdLabResult r;
    r.device_key = device_key;
    if (!inv.contains(device_key)) {
        r.status = SelfTestStatus::kRefusedNotInventoried;
        return r;  // no probe scored, none described for execution
    }
    r.status = SelfTestStatus::kOk;
    for (std::size_t i = 0; i < static_cast<std::size_t>(ThresholdProbe::kCount); ++i) {
        r.outcome[i] = outcomes[i];
        switch (outcomes[i]) {
            case ThresholdOutcome::kRefused: ++r.refused; break;
            case ThresholdOutcome::kAccepted: ++r.accepted; break;
            case ThresholdOutcome::kNoResponse:
            case ThresholdOutcome::kNotRun: ++r.unproven; break;
        }
    }
    return r;
}

bool ThresholdLabResult::passed() const {
    return status == SelfTestStatus::kOk && accepted == 0 && unproven == 0 &&
           refused == static_cast<unsigned>(ThresholdProbe::kCount);
}

std::string ThresholdLabResult::summary_line() const {
    if (status == SelfTestStatus::kRefusedNotInventoried)
        return "Refused: device is not in your confirmed inventory.";
    if (status != SelfTestStatus::kOk) return "Not run.";
    if (accepted > 0)
        return "FAIL: the device accepted " + std::to_string(accepted) +
               " request(s) it must refuse.";
    if (unproven > 0)
        return "Unproven: " + std::to_string(unproven) +
               " probe(s) got no clear refusal.";
    return "PASS: every refusal probe was refused.";
}
