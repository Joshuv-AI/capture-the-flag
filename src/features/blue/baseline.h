#pragma once

#include <cstddef>
#include <cstdint>

#include "blue_types.h"

// Baseline Learning — "Know Your Normal" (M14, Blue original per
// docs/CURATED-FEATURES.md Blue #1; no upstream winner — genuine
// original, Konan build).
//
// Spec: docs/FUNCTIONAL-TEST-CASES.md FT-48/FT-49 with the Lane 6
// DECIDED block (gap #9): learning period = 7 days AND >= 20 scan
// sessions at the place, whichever completes later; until both are met
// the place shows "learning" and produces NO change reports.
// Persistent = seen in >= 3 separate sessions on >= 2 different days.
// Missing = a persistent device absent from 3 consecutive sessions at
// the place spanning >= 24 h. Wrong-hour = a baselined device
// appearing in an hour block where it was present in fewer than 1 in
// 20 baseline sessions. Baselines are per-place. A new door-class
// device is its own alert category (FT-49).

constexpr uint16_t kBaselineLearnDays = 7;
constexpr uint16_t kBaselineLearnSessions = 20;
constexpr uint16_t kBaselinePersistentSessions = 3;
constexpr uint16_t kBaselinePersistentDays = 2;
constexpr uint16_t kBaselineMissingSessions = 3;
constexpr uint32_t kBaselineMissingSpanS = 86400;

enum BaselineChangeType : uint8_t {
    BLC_NEW_PERSISTENT = 0,
    BLC_NEW_DOOR,
    BLC_MISSING,
    BLC_WRONG_HOUR,
};

struct BaselineChange {
    uint8_t type;
    char id[18];
    uint8_t kind;
};

void baseline_reset_all();

// Session lifecycle for one place (places are created on first use,
// up to 4). begin -> observe* -> end. Session hour is the hour of the
// session start; wrong-hour uses each observation's own hour.
bool baseline_begin_session(const char *place, uint16_t day, uint32_t now_s);
void baseline_observe(const char *place, const BlueObs &obs, uint8_t hour);
void baseline_end_session(const char *place, uint32_t now_s);

// Management surface (Baseline screen): Train/Extend adds sessions
// without resetting (that is the normal session flow above); Reset
// clears that place only (hold-to-confirm lives in the UI layer).
void baseline_reset_place(const char *place);

bool baseline_learning_complete(const char *place);
uint16_t baseline_sessions(const char *place);
uint16_t baseline_device_count(const char *place);
// Persistent infrastructure count — the Outage Sentinel's input set.
uint16_t baseline_infrastructure_count(const char *place);
bool baseline_is_persistent(const char *place, const char *id);

// Change reports (change-only reporting, FT-48: silence while nothing
// changes). Non-blocking pop; false when empty.
bool baseline_poll_change(BaselineChange &out);

void baseline_summary(const char *place, char *buf, std::size_t n);
