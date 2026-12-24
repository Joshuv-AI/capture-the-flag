#pragma once

#include <cstddef>
#include <cstdint>

// M21 RF Jam Detect — noise-floor history (Tier 2, adopted into
// scope Dec 24, 2026, 4:36 AM ET; this is the Sentry lane's M21
// half — M44 GPS C/N0 history is Lane 6's). The attack engine
// (attack.cpp) judges a single window; this module keeps the
// HISTORY the judgment needs context from: per-channel noise-floor
// samples over time, so a sudden floor rise (the jamming signature,
// Sentry detection 7) is measured against the channel's own normal,
// not a fixed line.
//
// Tiering: FULL-resolution samples are Tier 2 — SD-gated like the
// rest of the detailed tier (bound sink + card present). The
// internal tier keeps HOURLY SUMMARIES ONLY (per channel: sample
// count, mean, max). Cardless = full history is NOT logging, and
// noise_floor_full_logging() says so honestly.
// Credential-capture flows suppress this logging too (same rule as
// the observation records: no extra logging on those flows).

struct NoiseSample {
    uint32_t now_s;
    uint8_t channel;   // Wi-Fi channel 1-13 (0 = broadband summary)
    int8_t noise_dbm;  // measured floor, e.g. -95
    uint8_t busy_pct;  // channel busy % in the sample window
};

struct NoiseHourSummary {
    uint32_t hour;  // now_s / 3600
    uint8_t channel;
    uint16_t samples;
    int8_t mean_dbm;
    int8_t max_dbm;  // highest (worst) floor in the hour
};

using NoiseSinkFn = bool (*)(const NoiseSample &s);
void noise_floor_bind_sink(NoiseSinkFn fn);
void noise_floor_set_card_present(bool present);
bool noise_floor_full_logging();   // SD tier actually recording
uint32_t noise_floor_dropped_full();

void noise_floor_observe(const NoiseSample &s);

// Context for the jam judgment: the channel's normal floor (mean of
// its hourly summaries, 0 when no history) and the latest sample's
// rise above that normal. A rise at/above kJamRiseDb with high busy
// and no decodable frames is the M21 suspect pattern (attack.cpp
// owns the alert decision; this supplies the history it lacked).
constexpr int8_t kJamRiseDb = 15;
int8_t noise_floor_normal_dbm(uint8_t channel);
int8_t noise_floor_latest_rise_db(uint8_t channel);
bool noise_floor_hour_at(std::size_t i, NoiseHourSummary &out);  // oldest first
std::size_t noise_floor_hour_count();
void noise_floor_reset();
void noise_floor_wipe();
