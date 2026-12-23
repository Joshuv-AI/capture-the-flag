#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "features/camera_census.h"

// Camera Census network runner (Lane 3, device side). The pure logic
// (probe/parse/window/grade) lives in camera_census.*; this runner owns
// the sockets and the FreeRTOS task, following the scan_core / fpv_watch
// producer pattern: work happens on core 0, the UI polls snapshots.
//
// Census: WS-Discovery multicast probe to 239.255.255.250:3702 at the
// DECIDED cadence (t = 0/1/2 s), collection per CensusCollector (10 s
// window, one 5 s extension, 15 s hard cap, dedupe by MAC else UUID).
// Posture (per camera, started from the posture screen behind
// hold-to-confirm + inventory confirmation): RTSP DESCRIBE without
// credentials, ONVIF GetProfiles / GetDeviceInformation /
// GetSystemDateAndTime without credentials, SSDP M-SEARCH exposure,
// stream URIs exactly as reported. Default-credential attempts follow
// the credentials-tried-once rule: each built-in credential is tried
// AT MOST once per device per boot, enforced by the attempt ledger
// below — no retries, no expansion, no dictionary.
//
// The host sim links tests/host/sim/stubs.cpp instead of the .cpp.

enum class CameraNetState : uint8_t {
    kIdle,        // no run yet, or snapshot consumed and cleared
    kRunning,     // census or posture task active
    kDone,        // results ready via the snapshot accessors
    kNoWifi,      // run refused: not joined to a network
};

// Start a census run. No-op when a run is active.
void camera_net_start_census();
CameraNetState camera_net_state();
// Snapshot of the last completed census (empty while running/idle).
std::vector<CensusCamera> camera_net_cameras();

// Start the posture probe set for cameras()[idx]. Only meaningful
// after a completed census. The caller (posture screen) is
// responsible for the hold-to-confirm + inventory gates; the runner
// additionally refuses when the target is not in the last census.
bool camera_net_start_posture(std::size_t idx);
// When state returns to kDone after a posture run, these hold its
// results: the posture input for grade_camera_posture(), the exposed
// device info ({} when not exposed), and the stream URIs the device
// itself reported.
PostureInput camera_net_posture_input();
OnvifDeviceInfo camera_net_posture_info();

// Default-credential check (credentials-tried-once), asynchronous
// like the other runners: start it, then read the outcome when the
// state returns to kDone. Tries each built-in credential at most once
// against cameras()[idx] across the whole boot; outcome is kFail when
// one was accepted, kPass when every credential was refused over an
// auth mechanism we speak (HTTP Basic on the ONVIF endpoint),
// kNotChecked when the device could not be asked (unreachable /
// digest-only). An acceptance is remembered for the whole boot.
bool camera_net_start_creds(std::size_t idx);
CheckOutcome camera_net_creds_outcome();
