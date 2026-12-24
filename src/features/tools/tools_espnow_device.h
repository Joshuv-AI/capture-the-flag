#pragma once

// M259-M262 ESP-NOW radio glue — device side (Lane 7, Dec 24, 2026).
//
// tools_mesh_bus.cpp shipped the framing/state layer (EspNowSender /
// EspNowReceiver, CRC-checked frames); this is the radio half it was
// missing: esp_now init, a broadcast peer, send of encoded frames, and
// a receive callback that decodes into a bounded queue the UI core
// drains via espnow_device_poll(). The radio requires Wi-Fi STA mode
// (started by the caller, same contract as the WebUI task). On-air
// behavior is bench-owed; nothing here claims a transfer happened
// until a peer's ACK frame actually arrives through the queue.

#include <cstdint>

#include "tools_mesh_bus.h"

namespace ctf {

bool espnow_device_start();   // false on esp_now init failure
void espnow_device_stop();
bool espnow_device_running();
// Send one frame to the broadcast peer. False = radio down / too big.
bool espnow_device_send(const EspNowFrame &frame);
// Drain one decoded received frame. False = queue empty.
bool espnow_device_poll(EspNowFrame &out);
uint32_t espnow_device_dropped();  // corrupt or queue-overflow frames

} // namespace ctf
