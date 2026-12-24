#pragma once
// FA-2 — Agent-run bench labels for Sentry outcomes (brief FA-2).
// Producer = the agent-control/dashboard layer (dash_agent), NOT the
// Sentry detectors and NOT the user. Labels are DELIBERATE ground truth
// for the run that established it: written in full, never sampled, never
// dropped by the near-miss sampler, never counted against the ~200/day
// near-miss cap (that cap samples near-miss RECORDS; see
// agent_labels_note_cap_interplay()). Retention = Sentry-labels corpus
// policy (Lane 1B kRetentionSentryLabel: 30 d / 5,000), enforced here.
// The Sentry-side acceptance of these labels is Lane 2's half; this is
// the producer + the Lane 1B record-format conversion (adapter header).
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
namespace ctf { namespace dash {
enum class AgentRunOutcome : uint8_t { kPass=0, kFail, kCrash, kAssertFail };
const char *agent_run_outcome_name(AgentRunOutcome o);
bool agent_run_outcome_parse(const char *s, AgentRunOutcome &out);
enum class AgentGroundTruth : uint8_t { kConfirmed=0, kFalseAlarm };
const char *agent_ground_truth_name(AgentGroundTruth g); // "CONFIRMED" | "FALSE_ALARM"
struct AgentRunLabel {
  AgentRunOutcome outcome = AgentRunOutcome::kPass;
  AgentGroundTruth ground_truth = AgentGroundTruth::kConfirmed;
  std::string run_id;         // agent-control run / sequence id
  std::string sequence_ref;   // sequence file id + step index, e.g. "seq42:7"
  std::string checkpoint_ref; // checkpoint id in the run trace
  uint8_t det_class = 0;      // Sentry detection class 1..12, or 0 + feature id below
  std::string detector_id;    // feature/detector id when det_class==0
  uint32_t ts = 0;
  bool valid(std::string &why) const; // refs required: a label without run/sequence/checkpoint refs is not auditable and is refused
  // Lane 1B label-slot encoding: outcome + ground truth + refs in one
  // auditable string stored in ObservationRecord.label.
  std::string label_text() const;
};
// Deliberate-label corpus (SentryLabel): count+age retention only.
// There is deliberately NO sampler and NO daily cap in this class.
class AgentLabelCorpus {
 public:
  static constexpr std::size_t kMaxLabels = 5000;      // = Lane 1B kRetentionSentryLabel.max_records
  static constexpr uint32_t kMaxAgeSec = 30u * 86400u; // = Lane 1B kRetentionSentryLabel.max_age_sec
  bool write(const AgentRunLabel &l, std::string &why); // false only on invalid label
  const std::vector<AgentRunLabel> &labels() const { return labels_; }
  std::size_t size() const { return labels_.size(); }
  void clear() { labels_.clear(); }
 private:
  std::vector<AgentRunLabel> labels_;
};
AgentLabelCorpus &agent_label_corpus();
// Near-miss sampler interplay, as a testable function: agent labels do
// not consume near-miss budget, ever.
constexpr uint32_t kNearMissDailyCap = 200;
inline uint32_t agent_labels_near_miss_charge(std::size_t /*agent_label_count*/) { return 0; }
const char *agent_labels_note_cap_interplay();
}} // namespace ctf::dash
