#pragma once
// FA-4 — One-press Bug-Report Bundle (brief FA-4). A Safe Export-FAMILY
// action, its OWN action — distinct from Safe Export and Corpus Export.
// Built BY the Safe Export machinery: logs pass through redact_records()
// whole (same OwnSet, same strip rules, no second redactor) and the
// archive is dash_export's build_zip + hash_manifest (M58), unmodified.
// Contents: manifest.json, logs/ (redacted, JSON), state.json,
// screenshot.png (slot), versions.txt. A failed/absent screenshot is
// NAMED MISSING in manifest.json — never omitted silently, never faked.
#include <cstdint>
#include <string>
#include <vector>
#include "features/dashboard/dash_export.h"
#include "features/dashboard/dash_log.h"
#include "features/dashboard/dash_redact.h"
namespace ctf { namespace dash {
constexpr const char *kBugReportActionName = "Bug-Report Bundle";
struct BugReportState {
  std::string firmware_version, board;
  bool sd_present=false, sd_logging=false, internal_rotating=false;
  std::string active_tuning_profile; // name only
  std::string last_reset_reason;     // "" = none recorded (stated as such)
  std::vector<std::pair<std::string,std::string>> pack_versions; // name,version (verdict packs included)
};
struct ScreenshotSource {
  virtual ~ScreenshotSource()=default;
  virtual bool capture_png(std::vector<uint8_t>&out,std::string&why)=0; // agent/dashboard framebuffer path
};
void bugreport_set_screenshot_source(ScreenshotSource *s); // device glue / tests; null = unavailable
struct BugReportResult { bool ok=false; std::string zip; std::string manifest_json; std::string note; bool screenshot_included=false; };
// One press -> one archive. ok=false only when there is nothing honest
// to bundle (no state and no logs is still a bundle — state is required
// by the caller struct, so this builds whenever called).
BugReportResult build_bug_report(const std::vector<LogRecord>&records, const OwnSet&own, const BugReportState&state);
std::string bugreport_state_json(const BugReportState&st);
std::string bugreport_versions_text(const BugReportState&st);
}} // namespace ctf::dash
