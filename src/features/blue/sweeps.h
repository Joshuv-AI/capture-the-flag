#pragma once

#include <cstddef>
#include <cstdint>

// Guided Scenario Sweeps (M22) + Privacy Checkup (M23, flow-step
// inside the sweeps) — Blue originals per docs/CURATED-FEATURES.md
// Blue #6; no upstream winner. One-tap flows — Hotel/Airbnb, New
// Home, Car Check, Am I Being Followed — plain steps, clean /
// not-clean verdict. The Privacy Checkup includes the probe-request
// self-check: "here's what your own phone is announcing to
// strangers" — fed by the user's own announced-SSID list.

enum SweepScenario : uint8_t {
    SWEEP_HOTEL = 0,
    SWEEP_NEW_HOME,
    SWEEP_CAR_CHECK,
    SWEEP_FOLLOWED,
    SWEEP_PRIVACY_CHECKUP,
    SWEEP_COUNT,
};

enum SweepStepState : uint8_t { STEP_PENDING = 0, STEP_PASS, STEP_FLAG };

enum SweepVerdict : uint8_t { VERDICT_IN_PROGRESS = 0, VERDICT_CLEAN, VERDICT_NOT_CLEAN };

std::size_t sweeps_step_count(uint8_t scenario);
const char *sweeps_step_name(uint8_t scenario, std::size_t step);
const char *sweeps_scenario_name(uint8_t scenario);

void sweeps_begin(uint8_t scenario);
void sweeps_set_step(std::size_t step, uint8_t state);
uint8_t sweeps_verdict();
uint8_t sweeps_current_scenario();

// Probe-request self-check: how many distinct SSIDs the user's own
// phone is announcing (0 = announcing nothing).
void sweeps_set_own_announced(uint16_t ssid_count);
uint16_t sweeps_own_announced();

void sweeps_summary(char *buf, std::size_t n);
