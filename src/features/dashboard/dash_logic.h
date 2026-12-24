#pragma once

// Pure dashboard logic: timeline filtering, the wipe press-and-hold
// state machine, and update version handling. No Arduino, no LVGL —
// host-tested in tests/host/dashboard_tests.cpp.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "features/dashboard/dash_log.h"

namespace ctf {
namespace dash {

// ---- Unified timeline filtering (requirement 3) ---------------------

struct TimelineFilter {
    std::string feature;   // empty = all features
    std::string type;      // empty = all types; else rec_type_name() value
    std::string subject;   // empty = all devices/networks
    bool matches(const LogRecord &r) const;
};

// Applies the filter over a newest-first page, preserving order.
void timeline_filter(const std::vector<LogRecord> &in,
                     const TimelineFilter &f,
                     std::vector<LogRecord> &out);

// ---- Wipe press-and-hold (requirement 8) ----------------------------
// Hold for kWipeHoldMs to arm; releasing early drains the fill back to
// zero and cancels. Time is supplied by the caller (monotonic ms) so
// the machine is host-testable and the web UI mirrors the same numbers.

constexpr uint32_t kWipeHoldMs = 3000;

class WipeHold {
public:
    void press(uint32_t now_ms);
    void release(uint32_t now_ms);
    // 0..1000 fill while holding; 1000 = wipe fires (latched until
    // reset() — the caller runs the wipe once on the rising edge).
    uint32_t fill_permille(uint32_t now_ms);
    bool fired() const { return fired_; }
    void reset();

private:
    bool holding_ = false;
    bool fired_ = false;
    uint32_t press_ms_ = 0;
    uint32_t drain_from_ = 0;   // fill captured at release, for the drain
    uint32_t release_ms_ = 0;
};

// ---- Update handling (requirement 7) --------------------------------
// Versions are dotted numeric ("0.9.4"); anything else compares as
// older than any dotted version. An update is offered only when the
// candidate is strictly newer AND its image verified — verification
// itself lives in dash_update.cpp (Ed25519 over the image hash).

int version_compare(const char *a, const char *b);  // <0, 0, >0

struct UpdateCandidate {
    char kind[16] = "";        // "firmware" | "definitions"
    char version[24] = "";     // candidate version
    char notes[128] = "";      // one-line summary (badge / panel header)
    // DC-4 (G7): multi-line release notes from the candidate's signed
    // manifest, up to kReleaseNotesMaxBytes. Carried only on verified
    // candidates — dash_evaluate_updates never copies notes from a
    // candidate that failed verification, so unverified notes are
    // never rendered as fact.
    std::string release_notes;
    uint32_t size_bytes = 0;
    bool verified = false;     // set only after signature check passes
};

struct UpdateStatus {
    bool any_available = false;
    // Only verified candidates are listed; an unverified candidate is
    // reported via unverified_count and never offered for install.
    std::vector<UpdateCandidate> available;
    uint32_t unverified_count = 0;
};

} // namespace dash
} // namespace ctf
