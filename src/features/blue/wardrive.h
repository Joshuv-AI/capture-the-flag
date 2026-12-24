#pragma once

#include <cstddef>
#include <cstdint>

// Wardriving rig (M86) + Recon missions (M169) — Lane 2 residual
// build (Dec 23, 2026).
//
// M86 flow-steps: M113 dedicated dual-ESP32 wardriving rig, M114
// dual-band wardriving via C5 slave nodes (5 GHz), M136 Bluetooth
// Wardrive. The rig state is reported honestly: this firmware is
// the master; a slave is "paired" only when the slave link layer
// (Lane 1/platform surface) reports one — until then the screen
// says single-node and the log still runs. Offline-map wardriving
// renders from the same log; the map cache itself is Lane 4's
// M570/M571 surface (built-unverified there), not claimed here.
//
// M169 Recon — Start WiFi is the anchor tile of the Recon missions
// flow; M170 Recon — Start BLE is its flow-step (second mission
// button on the Recon screen). A mission is a bounded collection
// run with a plain-language report at the end: observe -> classify
// -> report, progress counted in classified observations.
//
// Log lines are GPS-tagged via observe.h's gps_tag_format (M59):
// coordinates when a fix is held, "gps=no-fix" otherwise.
//
// Provenance (docs/PROVENANCE.md, same commit): M86 winner
// Evil-M5Project (MIT, MERGE); M113 winner Wardriver rev3 (license
// to confirm in-repo — MERGE pending confirmation, so NO Wardriver
// code is used; behavior only); M169/M170 winner ESP32Marauder
// (MIT, MERGE). Upstream sources are not vendored in this repo;
// behavior is reimplemented against Lane 1's producers. Pure logic:
// no LVGL, no Arduino. Real-radio/GPS halves bench-owed.

// ---- M86 wardrive log ----
struct WardriveEntry {
    char id[18];
    char name[32];
    uint8_t radio;      // ScanRadio
    uint8_t channel;
    int8_t rssi;
    bool has_fix;
    int32_t lat_e7, lon_e7;
};

void wardrive_reset();
void wardrive_slave_set(bool paired);  // slave link layer reports
bool wardrive_slave_paired();
void wardrive_log(const WardriveEntry &e);
std::size_t wardrive_count();
std::size_t wardrive_ble_count();      // M136 Bluetooth Wardrive rows
bool wardrive_at(std::size_t i, WardriveEntry &out);
// One log line incl. its M59 GPS tag.
void wardrive_line(std::size_t i, char *buf, std::size_t n);
void wardrive_summary(char *buf, std::size_t n);

// ---- M169/M170 Recon missions ----
enum ReconState : uint8_t {
    RECON_IDLE = 0,
    RECON_RUNNING,
    RECON_DONE,
};
constexpr uint32_t kReconGoal = 20;  // classified observations to complete

void recon_mission_reset();  // renamed: companion_radio owns recon_reset() (M630 recon DB)
void recon_start_wifi();  // M169
void recon_start_ble();   // M170
uint8_t recon_state();
bool recon_running_wifi();  // which mission is/was running
void recon_observe(bool classified);
uint32_t recon_progress();  // classified observations so far
void recon_summary(char *buf, std::size_t n);
