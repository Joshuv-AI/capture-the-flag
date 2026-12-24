#pragma once
#include <cstddef>
#include <cstdint>
#include "features/thermostat/thermostat_census.h"
#include "features/platform/log_store.h"
// M680 census-diff logging via the platform LogStore seam (M54/M55
// pattern: snapshots diffed over time). Detailed tier, so cardless =
// honestly not recorded (LogStore reports it).
namespace ctf {
// Appends one LogRecord per appeared/disappeared/changed census id.
// Returns records actually recorded on the detailed tier.
std::size_t thermostat_log_diff(LogStore &store, const ThermostatDiff &diff,
                                const ThermostatCensus &after, uint32_t ts_s);
}  // namespace ctf
