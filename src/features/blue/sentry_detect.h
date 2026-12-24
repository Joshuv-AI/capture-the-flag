#pragma once

#include <cstddef>
#include <cstdint>

// The two flagged Sentry detection gaps, built as new work
// (SPEC-LOCKED.md Sentry block, mapping notes 3 and 8; new matrix
// rows M672 / M673):
//
// M672 — BLE pairing-attempt detector. Detection 3 (Bluetooth
// pairing or connection attempts aimed at the device or nearby
// assets) was recorded on the M20 family with an explicit GAP: no
// dedicated pairing/connection-attempt detector existed (M73 covers
// BLE spam storms, not pairing). This is that detector: fed pairing
// requests, connection attempts and auth failures observed by the
// BLE stack / sniffer feed. A single attempt is itself the event
// (it stays live in Mobile posture per the spec); repeats inside
// the window escalate to a repeat flag.
//
// M673 — Live door-sensor trigger alerts. Detection 8: M54/M55 are
// census/posture, not live trigger alerting. This detector takes
// trigger events from attached premises/door sensors and raises
// them live. ADAPTER-GATED per the Adapter Detection & Gray-Out
// Rule: with no sensor attached the sub-feature stays visible but
// grayed, labelled in general words ("needs a door sensor"), and
// the baseline Sentry coverage keeps working without it.

// ---- M672 pairing-attempt detector ----
enum PairingEventKind : uint8_t {
    PAIR_REQUEST = 0,     // SMP pairing request seen
    PAIR_CONNECT = 1,     // connection attempt to a guarded asset
    PAIR_AUTH_FAIL = 2,   // pairing/auth failure (probe signature)
};

constexpr uint8_t kPairingRepeatCount = 3;
constexpr uint32_t kPairingRepeatWindowS = 60;

struct PairingAlert {
    char target[18];
    uint8_t kind;
    uint8_t attempts;   // attempts from this source inside the window
    bool repeat;        // attempts >= kPairingRepeatCount
    uint32_t now_s;
};

void pairing_reset();
void pairing_observe(const char *source_id, uint8_t kind, uint32_t now_s);
bool pairing_poll_alert(PairingAlert &out);
uint32_t pairing_alert_total();

// ---- repeated probing (detection 4 feed, M20 family) ----
constexpr uint8_t kProbingKnockCount = 5;
constexpr uint32_t kProbingWindowS = 120;

struct ProbingAlert {
    char source[18];
    uint8_t knocks;
    uint32_t now_s;
};

void probing_reset();
void probing_observe(const char *source_id, uint32_t now_s);
bool probing_poll_alert(ProbingAlert &out);

// ---- M673 live door-sensor triggers (adapter-gated) ----
void door_trigger_reset();
// Auto-detection input: the platform/adapter lane reports whether a
// door sensor is actually attached. The detector gates on this
// sensed state, never on a user toggle.
void door_sensor_set_present(bool present);
bool door_sensor_present();
// Gray-out surface (Adapter Detection & Gray-Out Rule): true when
// the sub-feature is live; when false, label_out carries the
// general-words label for the grayed state.
bool door_trigger_live(char *label_out, std::size_t label_n);
// A trigger event from an attached sensor. Ignored (and counted) when
// no sensor is present — a trigger cannot arrive from hardware that
// is not there; the count keeps the state honest in tests/logs.
void door_observe_trigger(const char *door_id, uint32_t now_s);
bool door_poll_trigger(char *door_id_out, std::size_t n, uint32_t &now_s_out);
uint32_t door_trigger_total();
uint32_t door_trigger_ignored();  // triggers seen with no sensor present
