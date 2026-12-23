#pragma once

#include <cstddef>
#include <cstdint>

// Spectrum View (M24; flow-steps M248 mic spectrum and M534 on-chip
// FFT ride this surface) — Blue original per docs/CURATED-FEATURES.md
// Blue #7; no upstream winner.
//
// Spec: FT-57 with the Lane 6 DECIDED block (gap #16): the waterfall
// redraws once per completed channel sweep, at most every 2 s.
// RSSI-to-color scale (per channel, strongest AP on that channel):
// >= -50 dBm bright; -51..-70 mid; -71..-85 dim; < -85 or none =
// floor/background. The user's own network's channel is drawn in the
// accent color with the "YOUR WI-FI" marker. Count semantics: unique
// devices — distinct BSSIDs / distinct BLE addresses — seen within
// the last 60 s; sightings of the same device never double-count.
// (Mic spectrum / on-chip FFT data arrive from the audio/FFT paths;
// this engine owns the Wi-Fi/BLE aggregation the screen draws.)

constexpr uint32_t kSpectrumCountWindowS = 60;
constexpr uint32_t kSpectrumRedrawMinS = 2;

enum SpectrumBand : uint8_t {
    SPEC_FLOOR = 0,
    SPEC_DIM,
    SPEC_MID,
    SPEC_BRIGHT,
};

uint8_t spectrum_band(int8_t rssi);  // -128 = no signal -> SPEC_FLOOR

void spectrum_reset();
void spectrum_observe_wifi(const char *bssid, uint8_t channel, int8_t rssi,
                           uint32_t now_s, bool own_network);
void spectrum_observe_ble(const char *addr, uint32_t now_s);

// Strongest RSSI on a channel (1..13), or -128 when none seen.
int16_t spectrum_channel_rssi(uint8_t channel);
bool spectrum_channel_is_own(uint8_t channel);
uint16_t spectrum_network_count(uint32_t now_s);
uint16_t spectrum_ble_count(uint32_t now_s);

// Redraw rule: true once per completed sweep, at most every 2 s.
void spectrum_sweep_completed(uint32_t now_s);
bool spectrum_redraw_due(uint32_t now_s);

void spectrum_summary(char *buf, std::size_t n, uint32_t now_s);
