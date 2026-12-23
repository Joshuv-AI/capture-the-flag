#pragma once

// Adversarial producer controls (adv_stubs.cpp). These extend the
// harness control surface in ../stubs.h with fault-injection modes.
// Mode can also be selected with environment variables, read lazily on
// first use so the EXISTING sim_main phases run unmodified:
//   ADV_SCAN_MODE  (default 0)
//   ADV_FPV_MODE   (default: unset = follow sim_fpv_set_mode, initial 0)
//
// Scan modes:
//   0 NORMAL     — mirrors stubs.cpp behavior (10-AP table, 8 s refill)
//   1 FLOOD      — refill to 512 every time advance; every result has a
//                  unique BSSID/SSID (thousands of distinct networks)
//   2 EMPTY      — scan_core_poll never returns a result
//   3 MALFORMED  — hostile field content: invalid UTF-8, control chars,
//                  format-string text, RSSI/channel extremes, empty and
//                  shared BSSIDs (dedupe collisions)
//   4 CHURN      — fixed 24-AP set, order rotated and ~half the set
//                  swapped each refill, RSSI jittered (dedupe/LRU churn)
//
// FPV modes 0..3 mirror stubs.cpp; adv adds:
//   4 LOCKFLOOD  — snapshot always full (max_out locks), values mutate
//                  every call, so the UI rebuild signature changes on
//                  every 500 ms poll
//   5 FLICKER    — snapshot alternates 0 / full locks per call
void adv_scan_set_mode(int mode);
int adv_scan_mode();
void adv_fpv_set_mode(int mode);
int adv_fpv_mode();
