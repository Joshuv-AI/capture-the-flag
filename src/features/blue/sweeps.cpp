#include "sweeps.h"

#include <cstdio>

namespace {

const char *const kHotel[] = {
    "Scan for cameras and recorders", "Check for unknown APs / evil twins",
    "Check the door lock class", "Sweep BLE for trackers", "Review findings",
};
const char *const kNewHome[] = {
    "Baseline the RF environment", "Census doors and locks", "Find cameras",
    "Check for leftover trackers", "Start Know Your Normal learning",
};
const char *const kCar[] = {
    "Scan for trackers on the car", "Check keyless-entry class",
    "Look for unknown BLE beacons", "Review findings",
};
const char *const kFollowed[] = {
    "Start follower detection watch", "Log fingerprints at this place",
    "Compare across places (3 places / 24 h rule)", "Review flags",
};
const char *const kPrivacy[] = {
    "Probe-request self-check", "List what your phone announces",
    "Check your trackers' visibility", "Review findings",
};

struct Table {
    const char *name;
    const char *const *steps;
    std::size_t count;
};
const Table kTables[SWEEP_COUNT] = {
    {"Hotel / Airbnb", kHotel, sizeof(kHotel) / sizeof(kHotel[0])},
    {"New Home", kNewHome, sizeof(kNewHome) / sizeof(kNewHome[0])},
    {"Car Check", kCar, sizeof(kCar) / sizeof(kCar[0])},
    {"Am I Being Followed", kFollowed, sizeof(kFollowed) / sizeof(kFollowed[0])},
    {"Privacy Checkup", kPrivacy, sizeof(kPrivacy) / sizeof(kPrivacy[0])},
};

uint8_t g_scenario = SWEEP_HOTEL;
uint8_t g_states[8] = {};
uint16_t g_own_announced = 0;

}  // namespace

std::size_t sweeps_step_count(uint8_t scenario) {
    return scenario < SWEEP_COUNT ? kTables[scenario].count : 0;
}

const char *sweeps_step_name(uint8_t scenario, std::size_t step) {
    if (scenario >= SWEEP_COUNT || step >= kTables[scenario].count) return "";
    return kTables[scenario].steps[step];
}

const char *sweeps_scenario_name(uint8_t scenario) {
    return scenario < SWEEP_COUNT ? kTables[scenario].name : "";
}

void sweeps_begin(uint8_t scenario) {
    if (scenario >= SWEEP_COUNT) return;
    g_scenario = scenario;
    for (auto &s : g_states) s = STEP_PENDING;
}

void sweeps_set_step(std::size_t step, uint8_t state) {
    if (step < sizeof(g_states)) g_states[step] = state;
}

uint8_t sweeps_verdict() {
    bool all_pass = true;
    for (std::size_t i = 0; i < sweeps_step_count(g_scenario); ++i) {
        if (g_states[i] == STEP_FLAG) return VERDICT_NOT_CLEAN;
        if (g_states[i] != STEP_PASS) all_pass = false;
    }
    return all_pass ? VERDICT_CLEAN : VERDICT_IN_PROGRESS;
}

uint8_t sweeps_current_scenario() { return g_scenario; }
void sweeps_set_own_announced(uint16_t ssid_count) { g_own_announced = ssid_count; }
uint16_t sweeps_own_announced() { return g_own_announced; }

void sweeps_summary(char *buf, std::size_t n) {
    const char *verdict = sweeps_verdict() == VERDICT_CLEAN
                              ? "CLEAN"
                              : (sweeps_verdict() == VERDICT_NOT_CLEAN ? "NOT CLEAN" : "IN PROGRESS");
    std::snprintf(buf, n, "Scenario: %s\nVerdict: %s\nSteps: %u\nOwn phone announces:\n%u SSIDs to strangers",
                  sweeps_scenario_name(g_scenario), verdict,
                  static_cast<unsigned>(sweeps_step_count(g_scenario)), g_own_announced);
}
