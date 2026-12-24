#include "pos_census_log.h"
namespace ctf {
std::size_t pos_census_log_diff(LogStore &store, const PosDiff &diff, uint32_t ts_s) {
  std::size_t recorded = 0;
  auto emit = [&](const char *kind, const std::string &mac) {
    LogRecord r; r.ts = ts_s; r.source_feature = "pos_census";
    r.detection_context = std::string("pos_diff:") + kind;
    r.detail = std::string(kind) + " " + mac;
    r.tier = LogTier::kDetailedSdGated;
    if (store.append(r).recorded) ++recorded;
  };
  for (auto &m : diff.appeared) emit("appeared", m);
  for (auto &m : diff.disappeared) emit("disappeared", m);
  return recorded;
}
}  // namespace ctf
