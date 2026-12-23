#pragma once

// Harness control surface for the deterministic stubs in stubs.cpp.
// These functions exist only in the simulation build; the device links
// the real scan_core.cpp / fpv_watch.cpp instead.

// --- fake scan core (models src/core/scan_core.cpp) ---
// The real core refills a 32-entry queue from a WiFi sweep every 8 s.
// The stub mirrors that shape: results become available in batches on
// simulated time, never an infinite instant drain (feed_poll_cb drains
// in a while loop, so an always-ready stub would hang it — the real
// queue cannot do that either).
void sim_time_advance(unsigned ms);   // harness pumps simulated time here
void sim_feed_set_budget(long total); // total results ever emitted; -1 = unlimited
void sim_feed_set_flood(bool on);     // accelerated refill (250 ms) for the flood probe
long sim_feed_emitted();

// --- fake FPV watch ---
// mode 0: sweep never completes        mode 1: done, zero locks
// mode 2: done, 3 static locks          mode 3: done, locks mutate per snapshot
void sim_fpv_set_mode(int mode);
int sim_fpv_start_calls();
int sim_fpv_stop_calls();

// --- fake camera census runner (Lane 3) ---
// mode 0: census finds no cameras     mode 1: census finds 2 cameras
// Posture for camera 0 is scripted to the rubric: unauthenticated RTSP
// FAIL (Critical), everything else PASS or NOT CHECKED -> grade D,
// partial until the scripted creds run (PASS) folds in.
void sim_camera_set_mode(int mode);
int sim_camera_census_starts();
int sim_camera_posture_starts();
int sim_camera_creds_starts();
