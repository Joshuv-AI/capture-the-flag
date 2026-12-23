#pragma once

#include <cstddef>
#include <cstdint>

// Locate Mode (M18) + RING IT (M19, detail element inside the Locate
// target view) — Blue original per docs/CURATED-FEATURES.md Blue #4;
// no upstream winner.
//
// Spec: FT-55/FT-56 with the Lane 6 DECIDED block (gap #10):
// beep-rate mapping (stepwise, on the latest RSSI): >= -50 dBm ->
// 8 beeps/s; -55 -> 6/s; -60 -> 4/s; -65 -> 3/s; -70 -> 2/s; -75 ->
// 1.5/s; -80 -> 1/s; -85 -> 1 per 1.5 s; -90 -> 1 per 2 s; below -90
// -> 1 per 3 s (floor, while any advertisement is heard at all).
// RING IT scope: shown ONLY for ecosystems whose play-sound command
// the device can issue — Apple FindMy accessories and Tile; for every
// other tracker type the control is absent (not greyed, not stubbed).
// The play-sound transmission itself is the BLE stack's job; this
// engine decides eligibility and UI state. Target goes silent: after
// 30 s with no advertisement, beeping stops and the screen shows
// "Signal lost — last seen <time>, last RSSI <value>"; homing resumes
// automatically on the next sighting.

constexpr uint32_t kLocateSilenceS = 30;

enum LocateEcosystem : uint8_t {
    ECO_APPLE_FINDMY = 0,
    ECO_TILE,
    ECO_SAMSUNG_SMARTTAG,
    ECO_GENERIC_BLE,
    ECO_WIFI_DEVICE,
};

uint32_t locate_beep_interval_ms(int8_t rssi);
bool locate_ring_eligible(uint8_t ecosystem);

void locate_reset();
void locate_set_target(const char *id, uint8_t ecosystem);
void locate_sighting(int8_t rssi, uint32_t now_s);
bool locate_signal_lost(uint32_t now_s);
int8_t locate_last_rssi();
uint32_t locate_last_seen_s();
bool locate_ring_eligible_for_target();

void locate_summary(char *buf, std::size_t n, uint32_t now_s);
