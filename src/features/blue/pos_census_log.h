#pragma once
#include <cstddef>
#include <cstdint>
#include "features/blue/pos_census.h"
#include "features/platform/log_store.h"
// M674 Tier-2 census-diff logging via the platform LogStore seam
// (M54/M55 pattern: snapshots diffed over time). Detailed tier, so
// cardless = honestly not recorded (LogStore reports it).
namespace ctf {
// Appends one LogRecord per appeared/disappeared MAC. Returns records
// actually recorded on the detailed tier.
std::size_t pos_census_log_diff(LogStore &store, const PosDiff &diff, uint32_t ts_s);
}  // namespace ctf
