#pragma once
// FA-2 adapter: AgentRunLabel -> Lane 1B ObservationRecord (label slot).
// Compiled only where Lane 1B's header is in the tree (integration /
// host overlay, following Lane 6R's obs_adapter pattern — not vendored).
// Mapping (brief FA-2): ground truth CONFIRMED -> ObsOutcome::kConfirmed;
// FALSE_ALARM -> ObsOutcome::kRejected (Lane 1B's enum has no false-alarm
// value; the exact ground truth rides verbatim in label_text(), so no
// information is lost). Corpus is always kSentryLabel; source_feature
// names the producer ("agent_control").
#include "features/dashboard/dash_agent_labels.h"
#include "features/platform/observation_record.h"
namespace ctf { namespace dash {
inline ObservationRecord obs_from_agent_label(const AgentRunLabel &l) {
  ObservationRecord r; r.ts = l.ts; r.corpus = ObsCorpus::kSentryLabel;
  r.source_feature = "agent_control";
  r.classification = l.det_class ? ("sentry_class_" + std::to_string(l.det_class)) : l.detector_id;
  r.outcome = (l.ground_truth == AgentGroundTruth::kConfirmed) ? ObsOutcome::kConfirmed : ObsOutcome::kRejected;
  r.label = l.label_text(); return r; }
}} // namespace ctf::dash
