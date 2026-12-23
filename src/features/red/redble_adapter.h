#pragma once
// BLE radio/peer adapter for the Red BLE lane. On-device BLE paths use
// the stack APIs guarded here; today detection honestly reports the
// sim fake / bench-owed state (never a fake positive). Host sim gets a
// settable fake advertiser/peer so executing flows are exercised
// through their gates against a scripted own/inventoried target.
#include <cstddef>
#include <cstdint>
#include "features/red/ble_attacks.h"

namespace redble_adapter {

struct BleRequest {
    char kind[24] = {};   // "spam","spoof","gatt_write","fuzz","hid","honeypot"
    uint32_t arg = 0;     // mode index / payload count, per kind
    uint32_t bytes = 0;   // payload bytes queued
};

class BleQueue {
public:
    static constexpr std::size_t kCapacity = 8;
    bool push(const BleRequest &req);
    bool pop(BleRequest &out);
    std::size_t size() const { return count_; }
    unsigned dropped() const { return dropped_; }
private:
    BleRequest buf_[kCapacity];
    std::size_t head_ = 0, count_ = 0;
    unsigned dropped_ = 0;
};

// True when a BLE advertiser/peer path is available. Device: false
// (bench-owed, never faked). Host sim: settable fake below.
bool ble_available();
// Scripted peer profile (own/inventoried target) for GATT flows.
bool peer_present();
redble::GattProfile peer_profile();

#ifdef CTF_HOST_TEST
void sim_set_ble_available(bool present);
void sim_set_peer(const char *gatt_dump_text);  // nullptr clears
#endif

}  // namespace redble_adapter
