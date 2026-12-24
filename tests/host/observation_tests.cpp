// Host tests Lane 1B observation record. Run: tests/host/run_observation_tests.sh
#include <cstdio>
#include <string>
#include <vector>
#include "features/platform/observation_record.h"
#include "features/tools/tools_storage.h"
static int g_checks=0,g_fails=0;
static void check(bool c,const char*n){++g_checks;if(!c){++g_fails;std::printf("FAIL %s\n",n);}else std::printf("ok   %s\n",n);}
static ctf::ObservationRecord base(){
  ctf::ObservationRecord r;r.ts=1767225600;r.source_feature="karr";r.corpus=ctf::ObsCorpus::kKarrUnknown;
  r.has_rssi=true;r.rssi_dbm=-67;r.has_channel=true;r.channel=37;r.peer_id="AA:BB:CC:DD:EE:FF";
  r.has_score=true;r.score_milli=812;r.unknown_class="ble_fp:9f3_unknown";r.outcome=ctf::ObsOutcome::kNearMiss;r.label="near_miss_sample";
  return r;}
int main(){
 using namespace ctf;
 // 1 round-trip + field typing
 auto r=base(); r.seq=42;
 GpsFix good; good.valid=true; good.lat=28.543210; good.lon=-81.376543; good.alt_m=12;
 observation_stamp_position(r,good);
 ObservationRecord b; check(observation_parse(observation_canonical(r),b),"round-trip parses");
 check(b.rssi_dbm==-67&&b.has_rssi&&b.channel==37&&b.has_channel,"typed RSSI/channel survive as numbers");
 check(b.peer_id=="AA:BB:CC:DD:EE:FF"&&b.score_milli==812&&b.has_score,"typed peer_id/score survive");
 check(b.has_position&&b.outcome==ObsOutcome::kNearMiss&&b.label=="near_miss_sample","position/outcome/label survive");
 auto j=observation_json(b); check(j.find("\"rssi_dbm\":-67")!=std::string::npos&&j.find("\"score_milli\":812")!=std::string::npos,"JSON typing numeric not string");
 ObservationRecord absent; absent.seq=1; absent.ts=1; absent.source_feature="x";
 ObservationRecord ab; check(observation_parse(observation_canonical(absent),ab)&&!ab.has_rssi&&!ab.has_channel&&!ab.has_score&&!ab.has_position,"absent typed fields stay absent (not zero)");
 GpsFix badf; badf.valid=false; badf.lat=1; badf.lon=2; ObservationRecord np=base(); observation_stamp_position(np,badf); check(!np.has_position,"invalid fix never stamps observation position");
 // 2 unknown-class retention
 check(b.is_unknown()&&b.unknown_class=="ble_fp:9f3_unknown","unknown class kept verbatim, classification empty");
 Storage &mem=tools_storage(); storage_memory_set_present(true);
 ObservationStore store(mem);
 auto wu=store.append(r); check(wu.recorded&&store.records().size()==1&&store.records()[0].is_unknown(),"unknown record stored, not dropped");
 // 3 linkage + confidence labeling
 ObservationLink inf; check(make_inferred_link(42,"m17_series:XX",640,"rssi_heuristic",inf)&&inf.inferred()&&inf.confidence_milli==640,"inferred link carries confidence");
 ObservationLink badlink; check(!make_inferred_link(1,"s",1000,"x",badlink),"inferred link at 1000 confidence rejected (would be a fact claim)");
 auto fact=make_fact_link(42,"s"); check(!fact.inferred()&&fact.confidence_milli==1000,"fact link typed distinct, confidence 1000");
 ObservationRecord forged=r; forged.links.clear(); ObservationLink fake; fake.kind=LinkKind::kInferred; fake.confidence_milli=1000; fake.series_id="s"; forged.links.push_back(fake);
 ObservationStore store2(mem); check(!store2.append(forged).recorded,"store rejects inferred link masquerading at 1000");
 std::string tampered=observation_canonical(r); // parse gate: hand-build inferred@1000 line via forged canonical is rejected by append; parse also gates
 ObservationRecord fr; fr.seq=9; fr.ts=r.ts; fr.source_feature="x"; fr.links.push_back(make_fact_link(1,"s"));
 std::string gate=observation_canonical(fr); auto gp=gate.find("fact,1000"); gate.replace(gp,9,"inferred,1000");
 check(!observation_parse(gate,b),"parse gate rejects inferred link serialized at confidence 1000");
 // direct parse gate: craft by replacing fact token is covered by store gate; assert json labels kind
 ObservationRecord withInf=r; withInf.seq=43; withInf.links.push_back(inf);
 check(observation_json(withInf).find("\"kind\":\"inferred\"")!=std::string::npos&&observation_json(withInf).find("\"confidence_milli\":640")!=std::string::npos,"JSON labels inference + confidence, never as fact");
 // longitudinal: same peer links into a series (fact)
 ObservationStore s3(mem); ObservationRecord a1=base(); a1.ts=1000; ObservationRecord a2=base(); a2.ts=2000; a2.rssi_dbm=-50;
 s3.append(a1); s3.append(a2);
 auto ser=s3.series(observation_series_id(a1)); check(ser.size()==2,"same identity across sightings links into one series");
 check(s3.records().size()>=2&&!s3.records().back().links.empty()&&s3.records().back().links.back().kind==LinkKind::kFact,"re-sighting auto-link is FACT kind");
 ObservationRecord anon=base(); anon.peer_id=""; check(observation_series_id(anon).empty(),"anonymous sighting has no fact series");
 // 4 retention caps (count + age), per-corpus
 check(retention_policy_for(ObsCorpus::kM17Series).max_age_sec==14*86400u,"M17 cap is 14 days (days-to-weeks)");
 check(retention_policy_for(ObsCorpus::kWardrive).max_age_sec==21*86400u,"wardrive cap is 21 days (days-to-weeks)");
 ObservationStore s4(mem);
 // count cap: use Generic (2000) too big; test age + a tight corpus via many M17? Use age eviction: old then new beyond 14d
 ObservationRecord old; old.corpus=ObsCorpus::kM17Series; old.source_feature="m17"; old.peer_id="P1"; old.ts=1000; s4.append(old);
 ObservationRecord nw=old; nw.ts=1000+15*86400; nw.peer_id="P2"; auto wr=s4.append(nw);
 check(wr.evicted_retention>=1,"age retention evicts >14d M17 record on write");
 bool old_gone=true; for(auto &x:s4.records())if(x.peer_id=="P1")old_gone=false; check(old_gone,"expired record actually gone");
 // count cap direct: fill Generic beyond? 2000 is heavy but host-fast (SD rewrite O(n^2) would be slow) — instead verify policy distinct + summaries cap
 check(retention_policy_for(ObsCorpus::kM17Series).max_records!=retention_policy_for(ObsCorpus::kWardrive).max_records||retention_policy_for(ObsCorpus::kM17Series).max_age_sec!=retention_policy_for(ObsCorpus::kWardrive).max_age_sec,"per-corpus caps distinct");
 // summary ring cap
 ObservationStore s5(mem); for(int i=0;i<600;i++){ObservationRecord x=base(); x.ts=1767225600+i; x.peer_id="P"+std::to_string(i); s5.append(x);} check(s5.summaries().size()<=kObservationSummaryCap,"internal summary ring count-capped");
 // 5 tiering: summaries carry no sensitive fields by construction (canonical has no coords/peer raw check via summary_of on positioned rec)
 auto sum=observation_summary_of(r); std::string sc=observation_summary_canonical(sum);
 check(sc.find("28.543") == std::string::npos && sc.find("-81.376") == std::string::npos,"summary has no coordinates");
 // summary DOES keep label + unknown class (its job)
 check(sum.label=="near_miss_sample"&&sum.unknown_class=="ble_fp:9f3_unknown","summary keeps label + unknown class only-tier content");
 // 6 corpus export distinctness
 std::vector<ObservationRecord> recs; recs.push_back(r); recs.push_back(withInf);
 std::string ce=build_corpus_export(recs);
 check(ce.find("\"export_kind\":\"corpus\"")!=std::string::npos,"corpus export is its own kind");
 check(ce.find("28.543") == std::string::npos && ce.find("-81.376") == std::string::npos && ce.find("\"lat\"") == std::string::npos && ce.find("\"lon\"") == std::string::npos,"corpus export: coordinates ABSENT");
 check(ce.find("AA:BB:CC:DD:EE:FF")==std::string::npos,"corpus export: raw peer ID ABSENT");
 check(ce.find(observation_peer_hash("AA:BB:CC:DD:EE:FF"))!=std::string::npos,"corpus export: peer ID present only as hash");
 check(ce.find("\"sightings\":")!=std::string::npos&&ce.find("inferred_links")!=std::string::npos,"corpus export carries counts + inference counts");
 // distinct from redact-on-export: redact keeps detail/context text & JSON shape of LogRecord; corpus export has patterns schema
 check(ce.find("\"patterns\"")!=std::string::npos&&ce.find("detection_context")==std::string::npos,"corpus export schema distinct from redact/log export");
 check(observation_peer_hash("AA:BB:CC:DD:EE:FF").size()==64&&observation_peer_hash("x")!=observation_peer_hash("y"),"peer hash is sha256 hex, distinct per peer");
 // 7 cardless honesty
 storage_memory_set_present(false);
 ObservationStore s6(mem); ObservationRecord d=base(); auto wc=s6.append(d);
 check(!wc.recorded&&wc.summary_recorded&&wc.honesty_note.find("not logging")!=std::string::npos,"cardless: full record NOT recorded, summary kept, honesty note present");
 check(!s6.detailed_recording()&&s6.honesty_summary().find("NOT recording")!=std::string::npos,"cardless: state honestly says NOT recording");
 storage_memory_set_present(true);
 ObservationStore s7(mem); auto wok=s7.append(base()); check(wok.recorded&&s7.detailed_recording(),"with SD: full record records");
 std::vector<ObservationRecord> sdall; check(s7.read_sd_all(sdall)&&!sdall.empty(),"SD observation file read-back round-trips");
 ObservationRecord noprov; auto wp=s7.append(noprov); check(!wp.recorded,"observation without source feature rejected (provenance)");
 // 8 DC-3 (G4) label stats: exact match on a seeded corpus
 auto mklabel=[](const char*cls,const char*lab,ObsOutcome oc){
   ObservationRecord x; x.ts=1767225600; x.source_feature="sentry";
   x.corpus=ObsCorpus::kSentryLabel; x.classification=cls; x.label=lab; x.outcome=oc; return x;};
 std::vector<ObservationRecord> seed;
 for(int i=0;i<6;i++)seed.push_back(mklabel("evil_twin","confirmed",ObsOutcome::kUnlabelled));
 for(int i=0;i<3;i++)seed.push_back(mklabel("evil_twin","false alarm",ObsOutcome::kUnlabelled));
 seed.push_back(mklabel("evil_twin","expected-device",ObsOutcome::kUnlabelled));
 seed.push_back(mklabel("evil_twin","",ObsOutcome::kUnlabelled));  // unlabeled
 seed.push_back(mklabel("evil_twin","",ObsOutcome::kUnlabelled));
 for(int i=0;i<2;i++)seed.push_back(mklabel("tracker","FALSE_ALARM",ObsOutcome::kUnlabelled));  // agent-run form
 seed.push_back(mklabel("tracker","",ObsOutcome::kConfirmed));  // outcome fallback
 ObservationRecord other=mklabel("evil_twin","confirmed",ObsOutcome::kUnlabelled);
 other.corpus=ObsCorpus::kGeneric; seed.push_back(other);  // not the label corpus: excluded
 auto stats=sentry_label_stats(seed);
 check(stats.size()==2,"DC-3: stats grouped per detection class, non-label corpus excluded");
 const SentryLabelStats* et=nullptr; const SentryLabelStats* tr=nullptr;
 for(auto &s:stats){if(s.det_class=="evil_twin")et=&s; if(s.det_class=="tracker")tr=&s;}
 check(et&&et->confirmed==6&&et->false_alarm==3&&et->expected_device==1&&et->unlabeled==2,"DC-3: seeded counts match exactly (confirmed/false-alarm/expected/unlabeled)");
 check(et&&et->has_rate&&et->false_alarm_rate_milli==300,"DC-3: rate at >=10 labeled = 3/10 = 300 milli");
 check(et&&et->window_days==30,"DC-3: window stated = SentryLabel retention (30 days)");
 check(tr&&tr->false_alarm==2&&tr->confirmed==1,"DC-3: agent-run FALSE_ALARM + outcome fallback counted");
 // 9 DC-3: rate suppressed below denominator
 check(tr&&!tr->has_rate,"DC-3: rate suppressed below 10 labeled (no estimate)");
 SentryLabelStats one; check(sentry_label_stats_for(seed,"tracker",one)&&!one.has_rate,"DC-3: per-class scope suppresses rate below denominator");
 // 10 DC-3: stats absent when the corpus is empty (not zero-filled)
 check(sentry_label_stats(std::vector<ObservationRecord>{}).empty(),"DC-3: empty corpus -> no stats rows");
 SentryLabelStats none; check(!sentry_label_stats_for(std::vector<ObservationRecord>{},"",none),"DC-3: empty corpus -> stats_for reports absent");
 check(!sentry_label_stats_for(seed,"no_such_class",none),"DC-3: class with no records -> absent, not zero-filled");
 std::printf("%d checks, %d fails\n",g_checks,g_fails); return g_fails?1:0;
}
