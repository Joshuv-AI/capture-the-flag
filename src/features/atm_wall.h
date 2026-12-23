#pragma once

#include <cstddef>

// ATM Malware Wall — Red Team intel library (data pack v1).
// Family profiles curated from the Global ATM Malware Wall
// (cybercrime-tracker.net); see data/atm_malware_wall.json for the full
// pack and docs/ATM-MALWARE-WALL.md for the update pipeline.
// Reference data only: names, dates, behavior tags, summaries.
// No samples, no code, nothing executable — by design.
struct AtmFamily {
    const char *name;
    const char *first_seen;  // ISO date of the family's earliest wall entry
    const char *tag;         // primary behavior tag, short label
    const char *summary;     // one-to-two sentence family profile
};

extern const AtmFamily kAtmFamilies[];
extern const std::size_t kAtmFamilyCount;
extern const int kAtmWallSampleRecords;  // sample indicators on the source wall
