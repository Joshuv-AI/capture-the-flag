#pragma once
// Structured observation record — Lane 1B (follow-up to Lane 1 platform
// logging, adopted in full Dec 24 2026 4:36 AM ET). Beside LogRecord,
// NOT a replacement: LogRecord is the free-text log line; this is the
// typed record capture producers (Sentry/KARR/wardrive/cellular/M17)
// write against for learning/improvement corpora.
//
// Rules baked into the types (do not weaken in callers):
//  * RSSI / channel / peer-ID / score are TYPED fields with presence
//    flags — never smuggled through detail strings.
//  * Unknowns are data: an unclassified sighting keeps its
//    unknown_class verbatim; it is never dropped or coerced to a
//    known class. classification empty <=> unknown.
//  * Linkage honesty: a linkage is either kFact (same peer_id seen
//    again — exact identity) or kInferred (a guess). Inferred links
//    MUST carry confidence_milli in [0,999]; they are never stored,
//    parsed, or exported as facts. There is no API that promotes an
//    inferred link to a fact.
//  * Tiering: full records live ONLY on the SD tier (same SD-gated
//    honesty as LogStore: cardless = not-logging for this tier).
//    The internal ring holds ObservationSummary only — no peer_id,
//    no coordinates, no RSSI/channel, no raw detail.
//  * Retention: per-corpus caps are compile-time constants below,
//    enforced on every write (count AND age). M17 series and
//    wardrive tracks are days-to-weeks, never forever.
//  * Corpus export is a DISTINCT path from log_redact_copy():
//    patterns/hashes/counts only. It has no code path that can emit
//    coordinates or a raw peer_id (see observation_record.cpp).
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "features/platform/log_store.h"

namespace ctf {

enum class ObsCorpus : uint8_t {
  kGeneric = 0, kKarrUnknown, kSentryLabel, kM17Series, kWardrive,
  kDefPackUnknown, kCellularTower, kFlockTrend,
};
const char *obs_corpus_name(ObsCorpus c);
bool obs_corpus_parse(const char *s, ObsCorpus &out);

enum class ObsOutcome : uint8_t {
  kUnlabelled = 0, kConfirmed, kRejected, kNearMiss, kBenign, kMalicious,
};
const char *obs_outcome_name(ObsOutcome o);
bool obs_outcome_parse(const char *s, ObsOutcome &out);

// ---- Per-corpus retention caps: BUILD-TIME constants (days-to-weeks
// for longitudinal corpora per the adopted analysis). ----
struct RetentionPolicy { std::size_t max_records; uint32_t max_age_sec; };
constexpr uint32_t kDaySec = 86400;
constexpr RetentionPolicy kRetentionGeneric{2000, 7 * kDaySec};
constexpr RetentionPolicy kRetentionKarrUnknown{5000, 90 * kDaySec};
constexpr RetentionPolicy kRetentionSentryLabel{5000, 30 * kDaySec};
constexpr RetentionPolicy kRetentionM17Series{10000, 14 * kDaySec};   // 2 weeks
constexpr RetentionPolicy kRetentionWardrive{20000, 21 * kDaySec};    // 3 weeks
constexpr RetentionPolicy kRetentionDefPackUnknown{5000, 90 * kDaySec};
constexpr RetentionPolicy kRetentionCellularTower{10000, 28 * kDaySec};
constexpr RetentionPolicy kRetentionFlockTrend{5000, 14 * kDaySec};
constexpr RetentionPolicy retention_policy_for(ObsCorpus c) {
  switch (c) {
    case ObsCorpus::kKarrUnknown: return kRetentionKarrUnknown;
    case ObsCorpus::kSentryLabel: return kRetentionSentryLabel;
    case ObsCorpus::kM17Series: return kRetentionM17Series;
    case ObsCorpus::kWardrive: return kRetentionWardrive;
    case ObsCorpus::kDefPackUnknown: return kRetentionDefPackUnknown;
    case ObsCorpus::kCellularTower: return kRetentionCellularTower;
    case ObsCorpus::kFlockTrend: return kRetentionFlockTrend;
    default: return kRetentionGeneric;
  }
}

// A linkage between two sightings / a sighting and a series.
// kind==kInferred REQUIRES identity: confidence_milli in [0,999].
// kind==kFact is reserved for exact peer_id re-sightings and always
// carries confidence_milli==1000. The type keeps them distinct forever.
enum class LinkKind : uint8_t { kFact = 0, kInferred = 1 };
struct ObservationLink {
  LinkKind kind = LinkKind::kFact;
  uint16_t confidence_milli = 1000;  // 1000 iff kFact; 0..999 iff kInferred
  uint64_t other_seq = 0;            // seq linked to (0 = series only)
  std::string series_id;             // longitudinal series key (hashed in export)
  std::string basis;                 // e.g. "same_peer_id", "rssi+channel heuristic"
  bool inferred() const { return kind == LinkKind::kInferred; }
};
// Constructors that enforce the honesty invariant; no default-promote path.
ObservationLink make_fact_link(uint64_t other_seq, std::string series_id);
bool make_inferred_link(uint64_t other_seq, std::string series_id,
                        uint16_t confidence_milli, std::string basis,
                        ObservationLink &out);  // false if confidence >= 1000

struct ObservationRecord {
  uint64_t seq = 0;
  uint32_t ts = 0;
  ObsCorpus corpus = ObsCorpus::kGeneric;
  std::string source_feature;        // provenance, REQUIRED (as LogRecord)
  // Typed structured fields (presence-flagged; absent != zero):
  bool has_rssi = false; int16_t rssi_dbm = 0;
  bool has_channel = false; uint16_t channel = 0;
  std::string peer_id;               // raw, LOCAL ONLY — never corpus-exported
  bool has_score = false; uint16_t score_milli = 0;  // 0..1000 detector score
  // Classification: known class OR unknown (kept, never dropped):
  std::string classification;        // empty <=> unknown sighting
  std::string unknown_class;         // verbatim unknown descriptor, kept as-is
  bool is_unknown() const { return classification.empty(); }
  // Outcome / label:
  ObsOutcome outcome = ObsOutcome::kUnlabelled;
  std::string label;                 // free label, e.g. user/Sentry outcome label
  // Position: same honesty as LogRecord (only from a valid fix).
  bool has_position = false; double lat = 0, lon = 0, alt_m = 0;
  std::vector<ObservationLink> links;  // longitudinal linkages (typed above)
};
// Series key for exact-identity longitudinal linkage: corpus + peer_id.
// Empty peer_id => empty series (anonymous sightings do not link as fact).
std::string observation_series_id(const ObservationRecord &r);
void observation_stamp_position(ObservationRecord &r, const GpsFix &fix);

std::string observation_canonical(const ObservationRecord &r);  // OBS1 TSV, round-trippable
bool observation_parse(const std::string &line, ObservationRecord &out);
std::string observation_json(const ObservationRecord &r);  // local/full JSON (SD tier)

// Internal-tier summary: labels only. By construction it CANNOT carry
// peer_id, coordinates, RSSI, channel, score, or detail text.
struct ObservationSummary {
  uint64_t seq = 0; uint32_t ts = 0; ObsCorpus corpus = ObsCorpus::kGeneric;
  ObsOutcome outcome = ObsOutcome::kUnlabelled;
  std::string label; std::string unknown_class; std::string series_id;
  bool has_inferred_link = false; uint16_t inferred_confidence_milli = 0;
};
ObservationSummary observation_summary_of(const ObservationRecord &r);
std::string observation_summary_canonical(const ObservationSummary &s);

// SD-gated store for full records + internal summary ring.
// Full records: appended to SD file via verified_write (via LogStore's
// storage layer conventions). Cardless: append() records ONLY the
// summary in the internal ring and reports detailed_not_recording.
constexpr const char *kObservationSdPath = "/logs/observations.log";
constexpr std::size_t kObservationSummaryCap = 512;  // summaries, count-capped ring
struct ObservationWriteResult {
  bool recorded = false;        // full record on SD
  bool summary_recorded = false;
  std::size_t evicted_retention = 0;  // dropped by per-corpus caps on this write
  StorageProblem problem = StorageProblem::kNone;
  std::string honesty_note;     // non-empty when full tier is NOT recording
  bool ok() const { return recorded && problem == StorageProblem::kNone; }
};
class ObservationStore {
 public:
  explicit ObservationStore(Storage &sd) : sd_(sd) {}
  ObservationWriteResult append(const ObservationRecord &in);
  // In-memory full-record view (host/tests + SD read-back population):
  const std::vector<ObservationRecord> &records() const { return records_; }
  const std::vector<ObservationSummary> &summaries() const { return summaries_; }
  bool read_sd_all(std::vector<ObservationRecord> &out);
  // All sightings of one series, seq order (longitudinal view).
  std::vector<ObservationRecord> series(const std::string &series_id) const;
  bool detailed_recording();  // SD present+writable right now
  std::string honesty_summary();
 private:
  Storage &sd_; uint64_t next_seq_ = 1;
  std::vector<ObservationRecord> records_;
  std::vector<ObservationSummary> summaries_;
  std::size_t enforce_retention(ObsCorpus c, uint32_t now_ts);
};

// ---- Corpus export: DISTINCT from log_redact_copy / Safe Export ----
// Aggregates to patterns/hashes/counts ONLY. Coordinates are dropped
// (no lat/lon/alt field exists in the output schema) and peer IDs are
// emitted only as salted SHA-256 hex (observation_peer_hash()).
// Output schema per pattern group:
//   {corpus, classification, unknown_class, outcome, channel,
//    peer_hash, series_hash, sightings, first_ts, last_ts,
//    mean_score_milli, inferred_links, fact_links}
// Raw peer_id / series_id strings and any position NEVER appear.
std::string observation_peer_hash(const std::string &peer_id);  // sha256 hex
std::string build_corpus_export(const std::vector<ObservationRecord> &recs);
std::string build_corpus_export(const ObservationStore &store);

// ---- Sentry label stats (DC-3 / G4, Decisions Closeout Dec 24 2026) ----
// Read-only aggregation over the SentryLabel corpus, computed on read —
// no new stored state. A record's label category comes from its label
// slot, the taxonomy of SPEC-LOCKED logging item 2 / brief FA-2:
//   "confirmed"                          -> confirmed
//   "false alarm" | "false_alarm" |
//   "FALSE_ALARM" (agent-run form)       -> false alarm
//   "expected-device" | "expected_device" |
//   "expected"                           -> expected-device
// with outcome fallbacks for records whose label slot uses the outcome
// enum instead: kConfirmed -> confirmed, kRejected -> false alarm,
// kBenign -> expected-device. Anything else is unlabeled — never
// guessed. The detection class is the record's classification, or its
// verbatim unknown_class when unclassified (unknowns are kept, never
// dropped — same rule as the record layer itself).
enum class SentryLabelKind : uint8_t {
  kUnlabelled = 0, kConfirmed, kFalseAlarm, kExpectedDevice,
};
SentryLabelKind sentry_label_kind_of(const ObservationRecord &r);

struct SentryLabelStats {
  std::string det_class;  // "" = all classes aggregated
  uint32_t confirmed = 0;
  uint32_t false_alarm = 0;
  uint32_t expected_device = 0;
  uint32_t unlabeled = 0;
  uint32_t window_days = 0;  // corpus retention window (kRetentionSentryLabel)
  uint32_t labeled() const { return confirmed + false_alarm + expected_device; }
  // False-alarm rate is shown ONLY at >= kLabelStatsMinLabeled labeled
  // records; below that has_rate is false and the panel must show
  // "not enough labels yet" — never an estimate.
  bool has_rate = false;
  uint32_t false_alarm_rate_milli = 0;  // false_alarm / labeled, 0..1000
};
constexpr uint32_t kLabelStatsMinLabeled = 10;
// Per-class stats, class-name order; empty corpus -> empty vector
// (stats are absent, never zero-filled).
std::vector<SentryLabelStats> sentry_label_stats(
    const std::vector<ObservationRecord> &recs);
// One scope: det_class "" aggregates every class. Returns false when
// the corpus holds no records in that scope (absent, not zero-filled).
bool sentry_label_stats_for(const std::vector<ObservationRecord> &recs,
                            const std::string &det_class,
                            SentryLabelStats &out);
std::vector<SentryLabelStats> sentry_label_stats(const ObservationStore &store);

}  // namespace ctf
