#pragma once

// Silent clock sync on dashboard connect (FA-3 brief,
// ADOPTION-BRIEFS-2026-12-24.md on lane/four-additions-spec @
// 847e2dc; SPEC-LOCKED dashboard requirement 9). Plumbing, not a
// feature: no user action, no confirmation, no pop-up.
//
// Contract (FA-3, binding):
//   * The connect handshake carries ONE field: host_time_unix_ms,
//     the host clock at connect (POST /api/connect, sent silently by
//     the dashboard page on load — see web/dashboard.html).
//   * On receipt the device clock is set from it (through the clock
//     sink device glue binds; the host build records into memory).
//   * A sync-marker record is produced carrying the pre-sync device
//     time and the host time the clock was set to. The marker is the
//     ONLY place the correction is recorded.
//   * Re-sync happens on every connect. A later host time that would
//     step the clock backwards is applied the same way and marked
//     (backward_step) — records are never rewritten either way.
//   * NO retroactive rewrite: nothing here touches stored records.
//     Lane 1's monotonic sequence numbers remain the ordering of
//     record; pre-sync timestamps stay as the device's unsynced clock
//     wrote them, stated as-is.

#include <cstdint>
#include <string>

namespace ctf {
namespace dash {

// One clock-sync marker record (FA-3). `sequence` is the Lane 1
// monotonic sequence number the marker is written under by the sink
// that persists it; 0 until a sink assigns one.
struct ClockSyncMarker {
    uint64_t sequence = 0;
    uint32_t pre_sync_device_unix_s = 0;  // device clock before the step
    uint64_t host_time_unix_ms = 0;       // host time it was set to
    bool was_synced = false;   // device clock already synced before this
    bool backward_step = false;  // host time moved the clock backwards
};

// Device clock seam. Device glue binds a sink that sets the system
// clock (settimeofday on IDF); the default in-memory sink just
// records, which is what host tests and the stub build use.
class ClockSink {
public:
    virtual ~ClockSink() = default;
    virtual void set_clock_unix_ms(uint64_t host_time_unix_ms) = 0;
    virtual uint32_t now_unix_s() const = 0;
};

ClockSink &dash_clock_sink();
void dash_set_clock_sink(ClockSink *s);  // device glue / tests

// Applies one connect handshake. Returns false (and changes nothing)
// for an implausible host time (zero, or before 2020-01-01 — a host
// clock that wrong would corrupt more than it fixes; FA-3 says sync
// is silent, not uncritical). On success the marker is stored as the
// last-sync record and also handed to the marker listener when one
// is bound (device glue persists it into the log stream there).
bool dash_clock_sync_apply(uint64_t host_time_unix_ms,
                           ClockSyncMarker &out_marker);

// Optional persistence hook: called with each marker as it is made.
using ClockMarkerListener = void (*)(const ClockSyncMarker &);
void dash_set_clock_marker_listener(ClockMarkerListener fn);

bool dash_clock_synced();
const ClockSyncMarker &dash_clock_last_sync();  // valid when synced

// Parses the handshake field out of a connect body
// ({"host_time_unix_ms": 1234...}). Pure; host-tested. False when the
// field is absent or not a plain non-negative integer.
bool dash_parse_host_time_ms(const std::string &body, uint64_t &out_ms);

}  // namespace dash
}  // namespace ctf
