#pragma once
// Platform logging & export architecture (SPEC-LOCKED, Dec 24 2026).
// Lane 1 (platform-logging). Builds ON tools_storage verified-write /
// SD-probe layer (PROVENANCE: Lane 4) — never bypasses it.
//  SD present  -> full log store on SD (/logs/platform.log)
//  No SD       -> Sentry tier only, internal capped rotation
//  Detailed tier is SD-gated and says so honestly (never fakes a record)
//  Every record: source feature + detection context + GPS iff a real
//  fix was supplied (absent otherwise, never estimated/fabricated)
//  Export primitives for the dashboard lane: JSON/JSONL/CSV/KML/PCAP/PCAPNG
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "features/tools/tools_storage.h"
#include "features/tools/tools_gps.h"
namespace ctf {
constexpr const char *kPlatformLogPath = "/logs/platform.log";
constexpr const char *kSentryInternalPath = "/internal/sentry.log";
constexpr std::size_t kDefaultInternalCapBytes = 32768; // 32 KiB ring/file cap
enum class LogTier : uint8_t { kSentryAlwaysOn = 0, kDetailedSdGated = 1 };
struct LogRecord {
    uint64_t seq = 0;
    uint32_t ts = 0;
    std::string source_feature;     // REQUIRED provenance, e.g. "sentry","ble_scan"
    std::string detection_context;  // what was detected / why, e.g. "evil_twin:AA:.."
    std::string detail;             // human-readable detail
    LogTier tier = LogTier::kDetailedSdGated;
    bool has_position = false;      // only true from a valid supplied fix
    double lat = 0, lon = 0, alt_m = 0; // valid only when has_position
};
// Stamp position ONLY from a valid fix; invalid/absent leaves it absent.
void log_stamp_position(LogRecord &r, const GpsFix &fix);
struct PositionSource { virtual ~PositionSource()=default; virtual bool current_fix(GpsFix &out)=0; };
void log_stamp_from_source(LogRecord &r, PositionSource *src); // null src = no position
std::string log_record_canonical(const LogRecord &r); // TSV, escaped, round-trippable
bool log_record_parse(const std::string &line, LogRecord &out);
std::string log_record_json(const LogRecord &r);
// Capped in-RAM ring: serialized bytes never exceed cap; oldest overwritten.
class SentryRing {
 public:
  explicit SentryRing(std::size_t cap_bytes = kDefaultInternalCapBytes): cap_(cap_bytes){}
  bool append(const LogRecord &r); // false only if single record > cap
  std::vector<LogRecord> records() const; // oldest first
  std::size_t bytes_used() const { return bytes_; }
  std::size_t cap_bytes() const { return cap_; }
  uint64_t overwritten() const { return overwritten_; }
  std::size_t size() const { return items_.size(); }
  void clear(){ items_.clear(); bytes_=0; }
 private:
  std::size_t cap_; std::vector<LogRecord> items_; std::size_t bytes_=0; uint64_t overwritten_=0;
};
// Capped rotating file on a Storage backend (internal flash backend on
// device, memory backend on host): append drops oldest lines until the
// new total fits cap, so it can never fill the device.
class RotatingFileLog {
 public:
  RotatingFileLog(Storage &st, std::string path, std::size_t cap_bytes);
  StorageProblem append(const LogRecord &r);
  bool read_all(std::vector<LogRecord> &out);
  uint64_t rotated_out() const { return rotated_out_; }
  std::size_t cap_bytes() const { return cap_; }
 private:
  Storage &st_; std::string path_; std::size_t cap_; uint64_t rotated_out_=0;
};
struct LoggingState {
  bool sd_present=false; bool sd_writable=false;
  bool sentry_logging=false;      // always-on tier actually recording
  bool detailed_logging=false;    // SD tier actually recording
  bool internal_rotating=false;
  uint64_t internal_overwritten=0; std::size_t internal_bytes=0, internal_cap=0;
  StorageProblem sd_problem=StorageProblem::kAbsent;
  std::string summary; // honest one-liner for notification pop-up / dashboard
};
struct LogWriteResult {
  bool recorded=false; bool on_sd=false; bool on_internal=false;
  StorageProblem problem=StorageProblem::kNone;
  std::string honesty_note; // non-empty when anything is NOT recording
  bool ok() const { return recorded && problem==StorageProblem::kNone; }
};
class LogStore {
 public:
  // sd and internal may be the same backend on host; on device sd is
  // tools_storage() and internal is a separate internal-flash backend
  // supplied by device glue (not built here — interface is the contract).
  LogStore(Storage &sd, Storage &internal, std::size_t internal_cap=kDefaultInternalCapBytes);
  LogWriteResult append(const LogRecord &r);
  LoggingState state();
  bool read_sd_all(std::vector<LogRecord> &out);
  bool read_internal_all(std::vector<LogRecord> &out);
  bool read_all_merged(std::vector<LogRecord> &out); // internal+SD, seq order, dedup by seq
  SentryRing &ring(){ return ring_; }
 private:
  Storage &sd_; RotatingFileLog internal_; SentryRing ring_; uint64_t next_seq_=1;
};
// ---- Export primitives (dashboard lane consumes these; no UI here) ----
struct CapturedFrame { uint32_t ts_sec=0, ts_usec=0; uint32_t linktype=127; std::vector<uint8_t> data; };
std::string build_log_json(const std::vector<LogRecord> &recs);
std::string build_log_jsonl(const std::vector<LogRecord> &recs);
std::string build_log_csv(const std::vector<LogRecord> &recs);
std::string build_log_kml(const std::vector<LogRecord> &recs); // points only w/ position; header counts unlocated
std::vector<uint8_t> build_pcap(const std::vector<CapturedFrame> &frames); // LINKTYPE per first frame / 127 default
std::vector<uint8_t> build_pcapng(const std::vector<CapturedFrame> &frames);
bool pcap_validate(const uint8_t *data, std::size_t n);
bool pcapng_validate(const uint8_t *data, std::size_t n);
// Redact-on-export hook (Safe Export): copies with location stripped and
// own identities removed from context/detail when listed.
struct RedactOptions { bool strip_location=true; std::vector<std::string> own_ids; };
std::vector<LogRecord> log_redact_copy(const std::vector<LogRecord> &recs, const RedactOptions &opt);
struct ExportFileResult2 { std::string name; StorageProblem problem=StorageProblem::kNone; uint64_t bytes=0; bool ok() const {return problem==StorageProblem::kNone;} };
// Writes one export file via verified_write; empty payload = kEmptyWrite failure.
ExportFileResult2 export_write(Storage &st, const std::string &path, const std::string &text);
ExportFileResult2 export_write(Storage &st, const std::string &path, const std::vector<uint8_t> &bytes);
// Hash manifest (M58 tie-in): "sha256  <hex>  <name>\n" per file content.
std::string build_export_manifest(const std::vector<std::pair<std::string,std::string>> &name_text);
} // namespace ctf
