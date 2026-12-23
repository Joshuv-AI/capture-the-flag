#pragma once

#include <cstdint>

#include "core/scan_core.h"

// Shell screens owned by Lane 5 (UI/screens integration): everything in
// docs/BUILDOUT-TEST-PLAN.md §3.3 that is shell, not a feature lane —
// dashboard, device detail, Settings + Definition Updates, Overwatch,
// self-test results, Duress PIN, Grid-Down member shells, log viewer,
// export flow, search, gated explainer, favorites/recents, wizard.
// Implemented as one feature-registry module in shell_screens.cpp so
// the screens build through the same registry path as feature lanes.
// Cross-screen entry points used by ui.cpp live here.

// Dashboard (S8) — refreshes its live counts, then loads.
void shell_show_dashboard();
// Red dashboard (S42) — Overwatch toggle + witness log entry point.
void shell_show_red_dashboard();
// Settings root (S30).
void shell_show_settings();
// Search (S44).
void shell_show_search();
void shell_show_tools();

// Tap-a-device detail (S9): ui.cpp's feed calls this on a row tap.
// `is_new` is the feed's badge state (first sighting this session).
void shell_device_detail_show(const ScanResult &result, bool is_new);

// Session / witness logging. Every event lands in the session log
// (S40 log viewer); events that occur while Overwatch is enabled also
// land in the witness log (S32). In-memory only in this build — the
// signed on-device log is Lane 2/4's data layer; these viewers render
// whatever this buffer holds and say so when it is empty.
void shell_log_event(const char *kind, const char *detail);
bool shell_overwatch_enabled();

// Self-test result injection (S33/S34/S35, pattern S47): Lane 3's
// result structures land here when its headers arrive; until then the
// screens render the DECIDED verdict-row formats with "not run" state.
// which: 0 = Blind Spot Test, 1 = Replay Lab, 2 = Threshold Lab.
void shell_set_selftest_result(int which, const char *row1, const char *row2,
                               const char *row3);

// Lane 3 adapters (landed Dec 23, 2026: src/features/red/selftests.h).
// Defined in shell_screens.cpp; declared here after the Lane 3 types.
struct BlindSpotResult;
struct ReplayEvaluation;
struct ThresholdLabResult;
void shell_set_blindspot_result(const BlindSpotResult &r);
void shell_set_replay_result(const ReplayEvaluation &r, bool flagged);
void shell_set_threshold_result(const ThresholdLabResult &r);

// Duress state (S36), exposed for the sim gate: true after the duress
// PIN (or 10 wrong entries) silently wiped the in-memory shell state.
bool shell_duress_wiped();

// Settings store, exposed for the sim gate: shell_setting_value() is
// the get() of the toggle/cycle Settings entry with this exact label
// (-1 when the entry has no value). shell_settings_reinit() reloads
// every live value from the persisted copy and re-renders the entries
// — a simulated settings-store re-init. The persisted copy is
// in-memory in this build; persistence across a real reboot (NVS) is
// bench-owed and not claimed by either function.
int shell_setting_value(const char *label);
void shell_settings_reinit();
