#include "features/dashboard/dash_agent_labels.h"
#include <algorithm>
namespace ctf { namespace dash {
const char *agent_run_outcome_name(AgentRunOutcome o){switch(o){case AgentRunOutcome::kFail:return "FAIL";case AgentRunOutcome::kCrash:return "CRASH";case AgentRunOutcome::kAssertFail:return "ASSERT_FAIL";default:return "PASS";}}
bool agent_run_outcome_parse(const char *s,AgentRunOutcome &out){std::string v=s?s:"";for(int i=0;i<4;i++){AgentRunOutcome x=(AgentRunOutcome)i;if(v==agent_run_outcome_name(x)){out=x;return true;}}return false;}
const char *agent_ground_truth_name(AgentGroundTruth g){return g==AgentGroundTruth::kConfirmed?"CONFIRMED":"FALSE_ALARM";}
bool AgentRunLabel::valid(std::string &why) const {
  if(run_id.empty()){why="agent label refused: no run_id (not auditable to a run)";return false;}
  if(sequence_ref.empty()){why="agent label refused: no sequence_ref";return false;}
  if(checkpoint_ref.empty()){why="agent label refused: no checkpoint_ref";return false;}
  if(det_class>12){why="agent label refused: det_class out of range (1..12, or 0 with detector_id)";return false;}
  if(det_class==0&&detector_id.empty()){why="agent label refused: no det_class and no detector_id";return false;}
  return true; }
std::string AgentRunLabel::label_text() const {
  std::string s="agent-run:"; s+=agent_ground_truth_name(ground_truth); s+=" outcome="; s+=agent_run_outcome_name(outcome);
  s+=" run="; s+=run_id; s+=" seq="; s+=sequence_ref; s+=" checkpoint="; s+=checkpoint_ref;
  s+=" det="; s+= det_class? std::to_string(det_class) : detector_id; return s; }
bool AgentLabelCorpus::write(const AgentRunLabel &l,std::string &why){
  if(!l.valid(why)) return false;
  // Retention only: age out (by the newest label's ts as clock proxy on
  // host; device glue passes real ts) + count cap, oldest first. NO
  // sampling, NO daily cap — deliberate labels are written in full.
  labels_.push_back(l);
  if(l.ts){ labels_.erase(std::remove_if(labels_.begin(),labels_.end(),[&](const AgentRunLabel&x){return x.ts && l.ts>=x.ts && (l.ts-x.ts)>kMaxAgeSec;}),labels_.end()); }
  while(labels_.size()>kMaxLabels) labels_.erase(labels_.begin());
  return true; }
AgentLabelCorpus &agent_label_corpus(){ static AgentLabelCorpus c; return c; }
const char *agent_labels_note_cap_interplay(){ return "agent-run labels are deliberate ground truth: never sampled, never dropped by the near-miss sampler, never counted against the ~200/day near-miss cap"; }
}} // namespace ctf::dash
