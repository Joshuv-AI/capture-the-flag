#include "features/thermostat/thermostat_log.h"
namespace ctf {
std::size_t thermostat_log_diff(LogStore &store, const ThermostatDiff &diff,
                                const ThermostatCensus &after, uint32_t ts_s) {
  std::size_t recorded = 0;
  auto emit = [&](const char *kind, const std::string &id) {
    LogRecord r; r.ts = ts_s; r.source_feature = "thermostat_census";
    r.detection_context = std::string("thermostat_diff:") + kind;
    r.detail = std::string(kind) + " " + id;
    const ThermRecord *rec = thermostat_census_find(after, id.c_str());
    if (rec != nullptr) {
      r.detail += " ";
      r.detail += therm_class_name(rec->therm_class);
      r.detail += " section=";
      r.detail += therm_section_name(rec->section);
    }
    r.tier = LogTier::kDetailedSdGated;
    if (store.append(r).recorded) ++recorded;
  };
  for (auto &m : diff.appeared) emit("appeared", m);
  for (auto &m : diff.disappeared) emit("disappeared", m);
  for (auto &m : diff.changed) emit("changed", m);
  return recorded;
}
}  // namespace ctf
