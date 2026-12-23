#pragma once

#include <Arduino.h>

// FPV Watch — passive analog FPV downlink detection via an RX5808-class
// 5.8 GHz receiver module (docs/FPV-WATCH.md). The module is a dumb tuner:
// this code sweeps the standardized VTX channel grid, reads RSSI per
// channel, and classifies locks. Receive-only; nothing here can transmit.
//
// The sweep runs on its own task (core 0). The UI reads snapshots through
// fpv_watch_poll() — same producer/consumer pattern as the scan core.

struct FpvChannel {
    uint16_t freq_mhz;
    char band;        // 'A', 'B', 'E', 'F', 'R'
    uint8_t index;    // 1..8 within the band
};

struct FpvLock {
    FpvChannel channel;
    uint8_t rssi_pct;      // strongest RSSI seen this sweep, 0..100
    int8_t trend;          // RSSI delta vs previous sweep: >0 approaching
    bool confirmed;        // held above threshold across a full dwell
};

extern const FpvChannel kFpvChannels[];
extern const std::size_t kFpvChannelCount;

// Start/stop the sweep task. Start is idempotent.
void fpv_watch_start();
void fpv_watch_stop();

// Copy out the current lock list (strongest first). Returns the count.
std::size_t fpv_watch_snapshot(FpvLock *out, std::size_t max_out);

// True once at least one full sweep has completed.
bool fpv_watch_sweep_done();
