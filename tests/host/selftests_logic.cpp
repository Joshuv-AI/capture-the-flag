// Host tests for the Lane 3 self-test logic (Blind Spot / Replay Lab /
// Threshold Lab), including the mandatory safety-line tests:
//  - non-inventoried device -> every self-test refuses, nothing scored;
//  - Threshold Lab pass requires actual refusals (silence is unproven,
//    acceptance is a FAIL); the probe set contains refusal probes only.
// Build & run:
//   g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
//       -Isrc/features tests/host/selftests_logic.cpp \
//       src/features/red/selftests.cpp -o /tmp/selftests_logic && /tmp/selftests_logic
#include "red/selftests.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
static void expect(bool cond, const char *what) {
    if (!cond) { std::printf("FAIL: %s\n", what); ++failures; }
    else std::printf("ok: %s\n", what);
}

int main() {
    InventoryGate inv;
    inv.device_keys = {"mac:AA:BB:CC:00:00:01", "uuid:urn:uuid:door-1"};

    // ---- Blind Spot: gate + DECIDED outputs
    {
        BlindSpotObservation obs;
        obs.drop_started_ms = 1000;
        obs.link_restored_ms = 11000;  // the DECIDED 10 s drop
        obs.local_recording_kept = true;
        obs.local_recording_known = true;
        obs.alert_sent = false;
        obs.alert_known = true;
        auto r = evaluate_blind_spot(inv, "mac:AA:BB:CC:00:00:99", obs);
        expect(r.status == SelfTestStatus::kRefusedNotInventoried,
               "SAFETY: blind spot refuses non-inventoried camera");
        r = evaluate_blind_spot(inv, "mac:AA:BB:CC:00:00:01", obs);
        expect(r.status == SelfTestStatus::kOk, "blind spot runs on own camera");
        expect(r.blind_seconds == kBlindSpotDropSeconds, "blind seconds = 10");
        expect(r.row_blind() == "Blind for 10 seconds", "row: blind");
        expect(r.row_buffer() == "Kept recording locally", "row: buffer");
        expect(r.row_alert() == "No alert", "row: alert");
        expect(r.overwatch_log_line().find("blind_s=10") != std::string::npos,
               "overwatch log line carries the timing");
        BlindSpotObservation bad = obs;
        bad.link_restored_ms = 500;
        expect(evaluate_blind_spot(inv, "mac:AA:BB:CC:00:00:01", bad).status ==
                   SelfTestStatus::kRefusedBadInput,
               "restored-before-drop rejected");
    }
    // ---- Replay Lab: enrollment (3 identical captures) + DECIDED tolerances
    {
        ReplayEnroller e;
        expect(!e.add_capture(0xABC, -50, 10), "1 capture: not enrolled");
        expect(!e.add_capture(0xABC, -52, 10), "2 captures: not enrolled");
        expect(e.add_capture(0xABC, -48, 11), "3 identical captures: enrolled");
        auto enr = e.finish("mac:AA:BB:CC:00:00:01", "driveway", true);
        expect(enr.enrolled && enr.median_rssi == -50, "enrollment median RSSI");
        InventoryGate empty;
        expect(replay_gate(empty, enr) == SelfTestStatus::kRefusedNotInventoried,
               "SAFETY: replay lab refuses non-inventoried device");
        expect(replay_gate(inv, enr) == SelfTestStatus::kOk,
               "replay lab gate passes for own device");

        ReplayArrival a;
        a.frame_hash = 0xABC; a.rssi = -50; a.hour_of_day = 10; a.arrived_ms = 100000;
        auto ev = evaluate_replay(enr, a, 0);
        expect(ev.verdict == ReplayVerdict::kExpected, "plausible arrival expected");
        a.rssi = -80;  // 30 dB below median
        ev = evaluate_replay(enr, a, 0);
        expect(ev.verdict == ReplayVerdict::kReplayFlagged && ev.rssi_mismatch,
               "RSSI >=15 dB off median flags replay");
        expect(ev.fix_text().find("rolling-code") != std::string::npos,
               "FT-60: verdict carries the plain-language fix");
        a.rssi = -50; a.hour_of_day = 3;  // never active at 3 AM in enrollment
        ev = evaluate_replay(enr, a, 0);
        expect(ev.verdict == ReplayVerdict::kReplayFlagged && ev.hour_mismatch,
               "wrong-hour arrival flags replay");
        a.hour_of_day = 10; a.arrived_ms = 130000;  // 30 s after previous
        ev = evaluate_replay(enr, a, 100000);
        expect(ev.verdict == ReplayVerdict::kReplayFlagged && ev.rapid_repeat,
               "once-per-event frame twice within 60 s flags replay");
        a.arrived_ms = 200000;  // 100 s later: outside the window
        ev = evaluate_replay(enr, a, 100000);
        expect(ev.verdict == ReplayVerdict::kExpected, "outside 60 s window is fine");
        a.frame_hash = 0xDEF;
        expect(evaluate_replay(enr, a, 0).verdict == ReplayVerdict::kNoMatch,
               "different frame is no match");
        // A different frame mid-enrollment restarts the count.
        ReplayEnroller e2;
        e2.add_capture(1, -40, 9);
        e2.add_capture(1, -40, 9);
        e2.add_capture(2, -40, 9);
        expect(e2.matching_captures() == 1, "frame change restarts enrollment");
        const uint8_t frame[] = {0x01, 0x02, 0x03};
        expect(replay_frame_hash(frame, 3) != replay_frame_hash(frame, 2),
               "frame hash is content-sensitive");
    }
    // ---- Threshold Lab: refusal-only verdicts + gate
    {
        constexpr std::size_t N = static_cast<std::size_t>(ThresholdProbe::kCount);
        ThresholdOutcome all_refused[N];
        for (auto &o : all_refused) o = ThresholdOutcome::kRefused;
        auto r = evaluate_threshold_lab(inv, "uuid:urn:uuid:door-1", all_refused);
        expect(r.status == SelfTestStatus::kOk && r.passed(),
               "all probes refused -> PASS");
        ThresholdOutcome one_accepted[N];
        for (auto &o : one_accepted) o = ThresholdOutcome::kRefused;
        one_accepted[0] = ThresholdOutcome::kAccepted;
        r = evaluate_threshold_lab(inv, "uuid:urn:uuid:door-1", one_accepted);
        expect(!r.passed() && r.accepted == 1 &&
                   r.summary_line().find("FAIL") == 0,
               "an accepted probe is a FAIL");
        ThresholdOutcome silent[N];
        for (auto &o : silent) o = ThresholdOutcome::kNoResponse;
        r = evaluate_threshold_lab(inv, "uuid:urn:uuid:door-1", silent);
        expect(!r.passed() && r.unproven == static_cast<unsigned>(N),
               "silence is unproven, never a pass");
        r = evaluate_threshold_lab(inv, "uuid:urn:uuid:stranger", all_refused);
        expect(r.status == SelfTestStatus::kRefusedNotInventoried &&
                   r.refused == 0,
               "SAFETY: threshold lab refuses + scores nothing for strangers");
        // The probe set itself: every description demands refusal.
        bool all_refusal = true;
        for (std::size_t i = 0; i < N; ++i) {
            const char *d = threshold_probe_description(
                static_cast<ThresholdProbe>(i));
            if (std::strstr(d, "must refuse") == nullptr) all_refusal = false;
        }
        expect(all_refusal, "SAFETY: every threshold probe is a refusal probe");
    }

    std::printf(failures ? "SELFTESTS LOGIC: %d FAILURES\n"
                         : "SELFTESTS LOGIC: ALL OK\n", failures);
    return failures ? 1 : 0;
}
