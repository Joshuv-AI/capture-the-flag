#pragma once

#include <cstdint>

#include "core/scan_core.h"

// BLE scan producer — Lane 1. Port of the BLE discovery winner
// (parity M135 Bluetooth Sniffer, ESP32Marauder, MIT — MERGE) onto
// this tree's producer shape: a core-0 task runs passive BLE scan
// windows per the smart schedule (core/scan_schedule.h), classifies
// every advert through the fingerprint pack (features/scan/
// fingerprints.h — M298 classified-detection list, GhostESP Revival,
// GPL-3.0; M139 iBeacon, Marauder), and queues ScanResults the Live
// Feed drains via the feature registry. Same contract as
// scan_core_poll(): non-blocking pop, false when empty.
//
// The device implementation is ble_scan.cpp (Arduino BLE, core 3.x
// API). The host sim links scripted stubs with this same interface
// (tests/host/sim/scan_stubs.cpp) — stub shapes, not radio truth.

void ble_scan_start();
bool ble_scan_poll(ScanResult &out);

// BLE Observe data path (L1-11 / M135 flow steps M134/M139/M298):
// counters + last iBeacon seen, for the BLE Observe screen (Lane 2).
struct BleObserveStats {
    uint32_t adverts_seen;
    uint32_t distinct_devices;
    uint32_t classified;
    uint32_t ibeacon_seen;
    uint16_t last_ibeacon_major;
    uint16_t last_ibeacon_minor;
};
void ble_observe_stats(BleObserveStats &out);
