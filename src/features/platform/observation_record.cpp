#include "features/platform/observation_record.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <tuple>
#include "features/tools/ctf_crypto.h"
namespace ctf {
namespace {
std::string esc(const std::string &s){std::string o;for(char c:s){if(c=='\\')o+="\\\\";else if(c=='\t')o+="\\t";else if(c=='\n')o+="\\n";else if(c=='\r')o+="\\r";else o+=c;}return o;}
bool unesc(const std::string &s,std::string &o){o.clear();for(std::size_t i=0;i<s.size();++i){if(s[i]=='\\'){if(++i>=s.size())return false;if(s[i]=='t')o+='\t';else if(s[i]=='n')o+='\n';else if(s[i]=='r')o+='\r';else if(s[i]=='\\')o+='\\';else return false;}else o+=s[i];}return true;}
std::string fmt(double v){char b[32];std::snprintf(b,sizeof(b),"%.6f",v);return b;}
std::string jesc(const std::string &s){std::string o;for(unsigned char c:s){if(c=='"')o+="\\\"";else if(c=='\\')o+="\\\\";else if(c=='\n')o+="\\n";else if(c=='\r')o+="\\r";else if(c=='\t')o+="\\t";else if(c<0x20){char b[8];std::snprintf(b,sizeof(b),"\\u%04x",c);o+=b;}else o+=(char)c;}return o;}
std::string hexhash(const std::string &s){uint8_t h[32];sha256((const uint8_t*)s.data(),s.size(),h);char o[65];for(int i=0;i<32;i++)std::snprintf(o+i*2,3,"%02x",h[i]);return std::string(o,64);}
std::vector<std::string> split(const std::string &line){std::vector<std::string> f;std::string cur;for(std::size_t i=0;i<=line.size();++i){if(i==line.size()||line[i]=='\t'){f.push_back(cur);cur.clear();}else cur+=line[i];}return f;}
bool read_text(Storage &st,const std::string &p,std::string &t){std::vector<uint8_t> b;if(!st.read_file(p,b))return false;t.assign((const char*)b.data(),b.size());return true;}
}  // namespace
const char *obs_corpus_name(ObsCorpus c){switch(c){case ObsCorpus::kKarrUnknown:return "karr_unknown";case ObsCorpus::kSentryLabel:return "sentry_label";case ObsCorpus::kM17Series:return "m17_series";case ObsCorpus::kWardrive:return "wardrive";case ObsCorpus::kDefPackUnknown:return "defpack_unknown";case ObsCorpus::kCellularTower:return "cellular_tower";case ObsCorpus::kFlockTrend:return "flock_trend";default:return "generic";}}
bool obs_corpus_parse(const char *s,ObsCorpus &o){std::string v=s?s:"";for(int i=0;i<8;i++){ObsCorpus c=(ObsCorpus)i;if(v==obs_corpus_name(c)){o=c;return true;}}return false;}
const char *obs_outcome_name(ObsOutcome o){switch(o){case ObsOutcome::kConfirmed:return "confirmed";case ObsOutcome::kRejected:return "rejected";case ObsOutcome::kNearMiss:return "near_miss";case ObsOutcome::kBenign:return "benign";case ObsOutcome::kMalicious:return "malicious";default:return "unlabelled";}}
bool obs_outcome_parse(const char *s,ObsOutcome &o){std::string v=s?s:"";for(int i=0;i<6;i++){ObsOutcome x=(ObsOutcome)i;if(v==obs_outcome_name(x)){o=x;return true;}}return false;}
ObservationLink make_fact_link(uint64_t other,std::string series){ObservationLink l;l.kind=LinkKind::kFact;l.confidence_milli=1000;l.other_seq=other;l.series_id=std::move(series);l.basis="same_peer_id";return l;}
bool make_inferred_link(uint64_t other,std::string series,uint16_t conf,std::string basis,ObservationLink &out){if(conf>=1000)return false;out.kind=LinkKind::kInferred;out.confidence_milli=conf;out.other_seq=other;out.series_id=std::move(series);out.basis=std::move(basis);return true;}
std::string observation_series_id(const ObservationRecord &r){if(r.peer_id.empty())return "";return std::string(obs_corpus_name(r.corpus))+":"+r.peer_id;}
void observation_stamp_position(ObservationRecord &r,const GpsFix &fix){if(!fix.valid)return;if(!std::isfinite(fix.lat)||!std::isfinite(fix.lon))return;if(fix.lat<-90||fix.lat>90||fix.lon<-180||fix.lon>180)return;r.has_position=true;r.lat=fix.lat;r.lon=fix.lon;r.alt_m=fix.alt_m;}
// Canonical: OBS1, seq, ts, corpus, source, rssi|-, channel|-, peer,
// score|-, classification, unknown_class, outcome, label, pos, links
// link := kind,confidence,other_seq,series,basis  (';'-joined, escaped fields)
std::string observation_canonical(const ObservationRecord &r){
  std::string s="OBS1";s+='\t';s+=std::to_string(r.seq);s+='\t';s+=std::to_string(r.ts);s+='\t';s+=obs_corpus_name(r.corpus);s+='\t';s+=esc(r.source_feature);s+='\t';
  s+=r.has_rssi?std::to_string(r.rssi_dbm):"-";s+='\t';s+=r.has_channel?std::to_string(r.channel):"-";s+='\t';s+=esc(r.peer_id);s+='\t';s+=r.has_score?std::to_string(r.score_milli):"-";s+='\t';
  s+=esc(r.classification);s+='\t';s+=esc(r.unknown_class);s+='\t';s+=obs_outcome_name(r.outcome);s+='\t';s+=esc(r.label);s+='\t';
  if(r.has_position){s+=fmt(r.lat);s+=',';s+=fmt(r.lon);s+=',';s+=fmt(r.alt_m);}else s+="nopos";s+='\t';
  for(std::size_t i=0;i<r.links.size();++i){if(i)s+=';';auto &l=r.links[i];s+=(l.kind==LinkKind::kFact?"fact":"inferred");s+=',';s+=std::to_string(l.confidence_milli);s+=',';s+=std::to_string(l.other_seq);s+=',';s+=esc(l.series_id);s+=',';s+=esc(l.basis);}
  return s;}
bool observation_parse(const std::string &line,ObservationRecord &out){
  auto f=split(line);if(f.size()!=15||f[0]!="OBS1")return false;
  try{out.seq=std::stoull(f[1]);out.ts=(uint32_t)std::stoul(f[2]);}catch(...){return false;}
  if(!obs_corpus_parse(f[3].c_str(),out.corpus))return false;
  if(!unesc(f[4],out.source_feature))return false;
  if(f[5]=="-"){out.has_rssi=false;}else{try{out.rssi_dbm=(int16_t)std::stoi(f[5]);}catch(...){return false;}out.has_rssi=true;}
  if(f[6]=="-"){out.has_channel=false;}else{try{out.channel=(uint16_t)std::stoul(f[6]);}catch(...){return false;}out.has_channel=true;}
  if(!unesc(f[7],out.peer_id))return false;
  if(f[8]=="-"){out.has_score=false;}else{try{long v=std::stol(f[8]);if(v<0||v>1000)return false;out.score_milli=(uint16_t)v;}catch(...){return false;}out.has_score=true;}
  if(!unesc(f[9],out.classification)||!unesc(f[10],out.unknown_class))return false;
  if(!obs_outcome_parse(f[11].c_str(),out.outcome))return false;
  if(!unesc(f[12],out.label))return false;
  if(f[13]=="nopos"){out.has_position=false;}else{auto c1=f[13].find(',');auto c2=f[13].find(',',c1+1);if(c1==std::string::npos||c2==std::string::npos)return false;out.lat=std::strtod(f[13].substr(0,c1).c_str(),nullptr);out.lon=std::strtod(f[13].substr(c1+1,c2-c1-1).c_str(),nullptr);out.alt_m=std::strtod(f[13].substr(c2+1).c_str(),nullptr);out.has_position=true;}
  out.links.clear();
  if(!f[14].empty()){std::size_t pos=0;while(true){auto semi=f[14].find(';',pos);std::string item=f[14].substr(pos,semi==std::string::npos?semi:semi-pos);
    // fields contain no raw commas (series/basis escaped for tab/nl only; commas in them are rejected at this layer by splitting — producers use comma-free basis/series)
    std::vector<std::string> p;std::string cur;for(std::size_t i=0;i<=item.size();++i){if(i==item.size()||item[i]==','){p.push_back(cur);cur.clear();}else cur+=item[i];}
    if(p.size()!=5)return false;ObservationLink l;
    if(p[0]=="fact"){l.kind=LinkKind::kFact;}else if(p[0]=="inferred"){l.kind=LinkKind::kInferred;}else return false;
    try{l.confidence_milli=(uint16_t)std::stoul(p[1]);l.other_seq=std::stoull(p[2]);}catch(...){return false;}
    // HONESTY GATE: inferred must be <1000, fact must be exactly 1000.
    if(l.kind==LinkKind::kInferred&&l.confidence_milli>=1000)return false;
    if(l.kind==LinkKind::kFact&&l.confidence_milli!=1000)return false;
    if(!unesc(p[3],l.series_id)||!unesc(p[4],l.basis))return false;
    out.links.push_back(l);
    if(semi==std::string::npos)break;pos=semi+1;}}
  return true;}
std::string observation_json(const ObservationRecord &r){
  std::string s="{\"seq\":"+std::to_string(r.seq)+",\"ts\":"+std::to_string(r.ts)+",\"corpus\":\""+obs_corpus_name(r.corpus)+"\",\"source_feature\":\""+jesc(r.source_feature)+"\"";
  s+=",\"rssi_dbm\":";s+=r.has_rssi?std::to_string(r.rssi_dbm):"null";s+=",\"channel\":";s+=r.has_channel?std::to_string(r.channel):"null";
  s+=",\"peer_id\":\""+jesc(r.peer_id)+"\",\"score_milli\":";s+=r.has_score?std::to_string(r.score_milli):"null";
  s+=",\"classification\":\""+jesc(r.classification)+"\",\"unknown_class\":\""+jesc(r.unknown_class)+"\",\"is_unknown\":";s+=r.is_unknown()?"true":"false";
  s+=",\"outcome\":\""+std::string(obs_outcome_name(r.outcome))+"\",\"label\":\""+jesc(r.label)+"\"";
  if(r.has_position)s+=",\"lat\":"+fmt(r.lat)+",\"lon\":"+fmt(r.lon)+",\"alt_m\":"+fmt(r.alt_m);else s+=",\"lat\":null,\"lon\":null,\"alt_m\":null";
  s+=",\"links\":[";for(std::size_t i=0;i<r.links.size();++i){if(i)s+=",";auto &l=r.links[i];s+="{\"kind\":\"";s+=(l.kind==LinkKind::kFact?"fact":"inferred");s+="\",\"confidence_milli\":"+std::to_string(l.confidence_milli)+",\"other_seq\":"+std::to_string(l.other_seq)+",\"series_id\":\""+jesc(l.series_id)+"\",\"basis\":\""+jesc(l.basis)+"\"}";}s+="]}";return s;}
ObservationSummary observation_summary_of(const ObservationRecord &r){ObservationSummary s;s.seq=r.seq;s.ts=r.ts;s.corpus=r.corpus;s.outcome=r.outcome;s.label=r.label;s.unknown_class=r.unknown_class;s.series_id=observation_series_id(r);for(auto &l:r.links)if(l.inferred()){s.has_inferred_link=true;s.inferred_confidence_milli=l.confidence_milli;}return s;}
std::string observation_summary_canonical(const ObservationSummary &s){std::string o="OBSS";o+='\t';o+=std::to_string(s.seq);o+='\t';o+=std::to_string(s.ts);o+='\t';o+=obs_corpus_name(s.corpus);o+='\t';o+=obs_outcome_name(s.outcome);o+='\t';o+=esc(s.label);o+='\t';o+=esc(s.unknown_class);o+='\t';o+=esc(s.series_id);o+='\t';o+=s.has_inferred_link?("inferred:"+std::to_string(s.inferred_confidence_milli)):"-";return o;}
bool ObservationStore::detailed_recording(){auto p=sd_.probe();return p.present&&p.writable;}
std::size_t ObservationStore::enforce_retention(ObsCorpus c,uint32_t now){
  auto pol=retention_policy_for(c);std::size_t before=records_.size();
  records_.erase(std::remove_if(records_.begin(),records_.end(),[&](const ObservationRecord &r){return r.corpus==c&&pol.max_age_sec>0&&now>=r.ts&&(now-r.ts)>pol.max_age_sec;}),records_.end());
  std::size_t count=0;for(auto &r:records_)if(r.corpus==c)count++;
  while(count>pol.max_records){for(auto it=records_.begin();it!=records_.end();++it)if(it->corpus==c){records_.erase(it);count--;break;}}
  return before-records_.size();}
ObservationWriteResult ObservationStore::append(const ObservationRecord &in){
  ObservationWriteResult res;
  if(in.source_feature.empty()){res.problem=StorageProblem::kIoError;res.honesty_note="not logging: observation has no source feature (provenance required)";return res;}
  if(in.has_score&&in.score_milli>1000){res.problem=StorageProblem::kIoError;res.honesty_note="not logging: score_milli out of range";return res;}
  for(auto &l:in.links)if((l.inferred()&&l.confidence_milli>=1000)||(!l.inferred()&&l.confidence_milli!=1000)){res.problem=StorageProblem::kIoError;res.honesty_note="not logging: linkage confidence violates fact/inference typing";return res;}
  ObservationRecord r=in;if(r.seq==0)r.seq=next_seq_;next_seq_=std::max<uint64_t>(next_seq_,r.seq+1);
  // Longitudinal fact linkage: exact peer re-sighting auto-links (fact).
  if(!r.peer_id.empty()){for(auto &prev:records_)if(prev.corpus==r.corpus&&prev.peer_id==r.peer_id){bool dup=false;for(auto &l:r.links)if(l.other_seq==prev.seq&&l.kind==LinkKind::kFact)dup=true;if(!dup)r.links.push_back(make_fact_link(prev.seq,observation_series_id(r)));break;}}
  // Internal tier ALWAYS gets the summary only (even when SD present).
  summaries_.push_back(observation_summary_of(r));if(summaries_.size()>kObservationSummaryCap)summaries_.erase(summaries_.begin());res.summary_recorded=true;
  if(!detailed_recording()){auto p=sd_.probe();res.problem=p.problem==StorageProblem::kNone?StorageProblem::kAbsent:p.problem;res.honesty_note="not logging: full observation records need an SD card and none is usable ("+std::string(storage_problem_text(res.problem))+"); summary/label kept in internal ring only";return res;}
  records_.push_back(r);
  res.evicted_retention=enforce_retention(r.corpus,r.ts);
  std::string text;read_text(sd_,kObservationSdPath,text);if(!text.empty()&&text.back()!='\n')text+='\n';
  // Rewrite SD file from retained records_ for this corpus-consistency (host-scale; device glue may append+compact)
  text.clear();for(auto &x:records_){text+=observation_canonical(x);text+='\n';}
  auto vp=verified_write(sd_,kObservationSdPath,text);res.problem=vp;res.recorded=(vp==StorageProblem::kNone);
  if(!res.recorded)res.honesty_note="not logging: SD observation write did not verify ("+std::string(storage_problem_text(vp))+")";
  return res;}
bool ObservationStore::read_sd_all(std::vector<ObservationRecord> &out){out.clear();std::string t;if(!read_text(sd_,kObservationSdPath,t))return false;std::size_t pos=0;while(pos<t.size()){auto nl=t.find('\n',pos);std::string l=t.substr(pos,nl==std::string::npos?nl:nl-pos);if(!l.empty()){ObservationRecord r;if(observation_parse(l,r))out.push_back(r);}if(nl==std::string::npos)break;pos=nl+1;}return true;}
std::vector<ObservationRecord> ObservationStore::series(const std::string &sid) const{std::vector<ObservationRecord> o;for(auto &r:records_)if(observation_series_id(r)==sid)o.push_back(r);std::sort(o.begin(),o.end(),[](const ObservationRecord&a,const ObservationRecord&b){return a.seq<b.seq;});return o;}
std::string ObservationStore::honesty_summary(){return detailed_recording()?"Observations: full records to SD; summaries/labels in internal ring":"Observations: full records NOT recording - no SD card; summaries/labels only in internal ring (capped)";}
std::string observation_peer_hash(const std::string &peer){return hexhash("ctf-corpus-v1:"+peer);}
std::string build_corpus_export(const std::vector<ObservationRecord> &recs){
  struct Agg{uint64_t n=0,score_sum=0,score_n=0,inferred=0,fact=0;uint32_t first=0,last=0;};
  // Key deliberately excludes every raw identifier/coordinate: hashed peer + pattern fields only.
  using Key=std::tuple<std::string,std::string,std::string,std::string,std::string,std::string,std::string>;
  std::map<Key,Agg> m;
  for(auto &r:recs){Key k{obs_corpus_name(r.corpus),r.classification,r.unknown_class,obs_outcome_name(r.outcome),r.has_channel?std::to_string(r.channel):"",r.peer_id.empty()?"":observation_peer_hash(r.peer_id),r.peer_id.empty()?"":hexhash("ctf-series-v1:"+observation_series_id(r))};
    auto &a=m[k];a.n++;if(a.first==0||r.ts<a.first)a.first=r.ts;if(r.ts>a.last)a.last=r.ts;if(r.has_score){a.score_sum+=r.score_milli;a.score_n++;}
    for(auto &l:r.links){if(l.inferred())a.inferred++;else a.fact++;}}
  std::string s="{\"export_kind\":\"corpus\",\"fields\":[\"corpus\",\"classification\",\"unknown_class\",\"outcome\",\"channel\",\"peer_hash\",\"series_hash\",\"sightings\",\"first_ts\",\"last_ts\",\"mean_score_milli\",\"inferred_links\",\"fact_links\"],\"patterns\":[";
  bool first=true;for(auto &kv:m){if(!first)s+=",";first=false;auto &a=kv.second;
    s+="{\"corpus\":\""+jesc(std::get<0>(kv.first))+"\",\"classification\":\""+jesc(std::get<1>(kv.first))+"\",\"unknown_class\":\""+jesc(std::get<2>(kv.first))+"\",\"outcome\":\""+jesc(std::get<3>(kv.first))+"\",\"channel\":"+(std::get<4>(kv.first).empty()?"null":std::get<4>(kv.first));
    s+=",\"peer_hash\":";s+=std::get<5>(kv.first).empty()?"null":("\""+std::get<5>(kv.first)+"\"");s+=",\"series_hash\":";s+=std::get<6>(kv.first).empty()?"null":("\""+std::get<6>(kv.first)+"\"");
    s+=",\"sightings\":"+std::to_string(a.n)+",\"first_ts\":"+std::to_string(a.first)+",\"last_ts\":"+std::to_string(a.last)+",\"mean_score_milli\":"+(a.score_n?std::to_string(a.score_sum/a.score_n):"null")+",\"inferred_links\":"+std::to_string(a.inferred)+",\"fact_links\":"+std::to_string(a.fact)+"}";}
  s+="]}";return s;}
std::string build_corpus_export(const ObservationStore &store){return build_corpus_export(store.records());}
SentryLabelKind sentry_label_kind_of(const ObservationRecord &r){
  const std::string &l=r.label;
  if(l=="confirmed")return SentryLabelKind::kConfirmed;
  if(l=="false alarm"||l=="false_alarm"||l=="FALSE_ALARM")return SentryLabelKind::kFalseAlarm;
  if(l=="expected-device"||l=="expected_device"||l=="expected")return SentryLabelKind::kExpectedDevice;
  switch(r.outcome){
    case ObsOutcome::kConfirmed:return SentryLabelKind::kConfirmed;
    case ObsOutcome::kRejected:return SentryLabelKind::kFalseAlarm;
    case ObsOutcome::kBenign:return SentryLabelKind::kExpectedDevice;
    default:return SentryLabelKind::kUnlabelled;
  }}
static SentryLabelStats finish_label_stats(SentryLabelStats s){
  s.window_days=kRetentionSentryLabel.max_age_sec/kDaySec;
  uint32_t lab=s.labeled();
  s.has_rate=lab>=kLabelStatsMinLabeled;
  s.false_alarm_rate_milli=s.has_rate?(uint32_t)((uint64_t)s.false_alarm*1000/lab):0;
  return s;}
std::vector<SentryLabelStats> sentry_label_stats(const std::vector<ObservationRecord> &recs){
  std::map<std::string,SentryLabelStats> m;
  for(auto &r:recs){if(r.corpus!=ObsCorpus::kSentryLabel)continue;
    std::string cls=r.classification.empty()?r.unknown_class:r.classification;
    auto &s=m[cls];s.det_class=cls;
    switch(sentry_label_kind_of(r)){
      case SentryLabelKind::kConfirmed:s.confirmed++;break;
      case SentryLabelKind::kFalseAlarm:s.false_alarm++;break;
      case SentryLabelKind::kExpectedDevice:s.expected_device++;break;
      default:s.unlabeled++;break;}}
  std::vector<SentryLabelStats> out;for(auto &kv:m)out.push_back(finish_label_stats(kv.second));return out;}
bool sentry_label_stats_for(const std::vector<ObservationRecord> &recs,const std::string &det_class,SentryLabelStats &out){
  SentryLabelStats s;s.det_class=det_class;bool any=false;
  for(auto &r:recs){if(r.corpus!=ObsCorpus::kSentryLabel)continue;
    if(!det_class.empty()){std::string cls=r.classification.empty()?r.unknown_class:r.classification;if(cls!=det_class)continue;}
    any=true;
    switch(sentry_label_kind_of(r)){
      case SentryLabelKind::kConfirmed:s.confirmed++;break;
      case SentryLabelKind::kFalseAlarm:s.false_alarm++;break;
      case SentryLabelKind::kExpectedDevice:s.expected_device++;break;
      default:s.unlabeled++;break;}}
  if(!any)return false;out=finish_label_stats(s);return true;}
std::vector<SentryLabelStats> sentry_label_stats(const ObservationStore &store){return sentry_label_stats(store.records());}
}  // namespace ctf
