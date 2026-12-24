// Host tests: FA-T1..T8, FA-T12..T15 (FUNCTIONAL-TEST-CASES, four
// locked additions). FA-T9..T11 are W2-A's; FA-T16/T17 bench/transport.
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "features/dashboard/dash_agent_labels.h"
#include "features/dashboard/dash_bugreport.h"
#include "features/dashboard/dash_corpus.h"
#include "features/dashboard/dash_packs.h"
#include "features/tools/ctf_crypto.h"
using namespace ctf::dash;
static int g_fail=0,g_n=0;
#define CHECK(cond,msg) do{g_n++; if(!(cond)){g_fail++; std::printf("FAIL %s:%d %s\n",__FILE__,__LINE__,msg);}}while(0)
static const char *kPayload1=R"({"dataset":"karr_verdicts","records":[{"fingerprint_id":"tesla-vcsec-phonekey","channel":"ble","fingerprint":{"confidence":"high"},"verdict":"relay-exposed","confidence":"high","prevalence_weight":1,"source_refs":["NCC 2022"]}]})";
static const char *kPayload2=R"({"dataset":"karr_verdicts","records":[{"fingerprint_id":"tesla-vcsec-phonekey","channel":"ble","fingerprint":{"confidence":"high"},"verdict":"relay-resistant","confidence":"high","prevalence_weight":1,"source_refs":["lab 2026"]},{"fingerprint_id":"new-fp","channel":"subghz","fingerprint":{},"verdict":"unknown","source_refs":[]}]})";
int main(){
  uint8_t seed[32]={}; for(int i=0;i<32;i++) seed[i]=(uint8_t)(i+7);
  uint8_t pub[32]; ctf::ed25519_pubkey(seed,pub);
  uint8_t seed2[32]={}; for(int i=0;i<32;i++) seed2[i]=(uint8_t)(200-i);
  // FA-T2 (unbound first): nothing loads with no verifier bound.
  { VerdictPackStore st; std::vector<uint8_t> pk; verdict_pack_build(kPayload1,1,seed,pk); std::string why;
    CHECK(st.apply(pk.data(),pk.size(),why)==VerdictApplyResult::kRejectUnverified,"FA-T2 unbound verifier loads nothing");
    CHECK(!st.current().loaded,"FA-T2 unbound: DB stays empty/honest"); }
  verdict_packs_bind_verifier(verdict_pack_verify_adapter,pub);
  // FA-T1: signed pack applies atomically; verdicts change, no firmware change involved.
  { VerdictPackStore st; std::vector<uint8_t> pk; verdict_pack_build(kPayload1,1,seed,pk); std::string why;
    CHECK(st.apply(pk.data(),pk.size(),why)==VerdictApplyResult::kApplied,"FA-T1 signed verdict pack applies");
    auto *r=st.current().find("tesla-vcsec-phonekey"); CHECK(r&&r->verdict=="relay-exposed"&&r->channel=="ble","FA-T1 verdict readable");
    std::vector<uint8_t> pk2; verdict_pack_build(kPayload2,2,seed,pk2);
    CHECK(st.apply(pk2.data(),pk2.size(),why)==VerdictApplyResult::kApplied,"FA-T1 v2 applies");
    r=st.current().find("tesla-vcsec-phonekey"); CHECK(r&&r->verdict=="relay-resistant","FA-T1 verdict changed by pack alone");
    CHECK(st.current().records.size()==2,"FA-T1 v2 record count");
    // FA-T3 rollback: retained previous is the target; failed apply keeps current.
    std::vector<uint8_t> bad; verdict_pack_build(kPayload1,3,seed2,bad); // wrong signer
    CHECK(st.apply(bad.data(),bad.size(),why)==VerdictApplyResult::kRejectUnverified,"FA-T2 bad signature not loaded");
    r=st.current().find("tesla-vcsec-phonekey"); CHECK(r&&r->verdict=="relay-resistant","FA-T3 failed apply leaves current in force");
    CHECK(st.rollback(why),"FA-T3 rollback succeeds"); r=st.current().find("tesla-vcsec-phonekey");
    CHECK(r&&r->verdict=="relay-exposed"&&st.current().version==1,"FA-T3 rolled back to previous verified pack");
    CHECK(!st.rollback(why),"FA-T3 second rollback has no target, refused"); }
  // FA-T1/T2 on the real research payload (repo data file shape).
  { std::string payload; FILE*f=std::fopen("data/karr_verdicts.json","rb"); if(!f) f=std::fopen("../../data/karr_verdicts.json","rb");
    CHECK(f!=nullptr,"data payload present"); if(f){ char buf[8192]; std::size_t n; while((n=std::fread(buf,1,sizeof(buf),f))>0) payload.append(buf,n); std::fclose(f);
      std::vector<KarrVerdictRecord> recs; std::string why; CHECK(karr_verdicts_parse(payload,recs,why),"real karr_verdicts.json parses");
      CHECK(recs.size()==11,"real payload has 11 records"); const KarrVerdictRecord *t=nullptr; for(auto&r:recs) if(r.fingerprint_id=="tesla-vcsec-phonekey") t=&r;
      CHECK(t&&t->verdict=="relay-exposed"&&!t->source_refs.empty(),"real payload: tesla verdict + sources mapped");
      VerdictPackStore st; std::vector<uint8_t> pk; verdict_pack_build(payload,1,seed,pk);
      CHECK(st.apply(pk.data(),pk.size(),why)==VerdictApplyResult::kApplied,"real payload rides pack pipe"); } }
  // FA-T4: capture -> Corpus Export (hashed, no coords) -> reviewed pack -> second device.
  { LogRecord cap; cap.id=1; cap.feature="karr"; cap.subject="AA:BB:CC:DD:EE:FF"; cap.type=RecType::kCapture; cap.has_coords=true; cap.lat=28.4; cap.lon=-81.3; cap.summary="unknown fp";
    auto entries=corpus_build({cap}); std::string cj=corpus_to_json(entries);
    CHECK(cj.find("AA:BB")==std::string::npos&&cj.find("28.4")==std::string::npos,"FA-T4 corpus: peer hashed, coordinates absent");
    VerdictPackStore device2; std::vector<uint8_t> pk; verdict_pack_build(kPayload2,5,seed,pk); std::string why;
    CHECK(device2.apply(pk.data(),pk.size(),why)==VerdictApplyResult::kApplied&&device2.current().find("new-fp")!=nullptr,"FA-T4 second device shows new verdict from reviewed pack"); }
  // FA-T5/T6/T8: agent labels.
  { AgentLabelCorpus c; std::string why; AgentRunLabel l; l.run_id="run-9"; l.sequence_ref="evil-twin.seq:3"; l.checkpoint_ref="cp-12"; l.det_class=4; l.ts=1000;
    l.ground_truth=AgentGroundTruth::kConfirmed; l.outcome=AgentRunOutcome::kPass;
    CHECK(c.write(l,why),"FA-T5 CONFIRMED label written"); CHECK(c.labels()[0].label_text().find("CONFIRMED")!=std::string::npos&&c.labels()[0].label_text().find("run-9")!=std::string::npos,"FA-T5 refs carried");
    l.ground_truth=AgentGroundTruth::kFalseAlarm; CHECK(c.write(l,why)&&c.labels()[1].label_text().find("FALSE_ALARM")!=std::string::npos,"FA-T6 FALSE_ALARM label");
    for(auto o:{AgentRunOutcome::kPass,AgentRunOutcome::kFail,AgentRunOutcome::kCrash,AgentRunOutcome::kAssertFail}){ AgentRunLabel x=l; x.outcome=o; x.checkpoint_ref=std::string("cp-")+agent_run_outcome_name(o); CHECK(c.write(x,why),"FA-T8 outcome written"); }
    CHECK(c.labels().size()==6,"FA-T8 outcomes recorded distinctly (trace refs differ)");
    AgentRunLabel bad=l; bad.run_id=""; CHECK(!c.write(bad,why),"FA-T5 unauditable label (no run_id) refused"); }
  // FA-T7: 250 deliberate labels, all written, cap charge zero.
  { AgentLabelCorpus c; std::string why; for(int i=0;i<250;i++){ AgentRunLabel l; l.run_id="r"+std::to_string(i); l.sequence_ref="s:1"; l.checkpoint_ref="cp"; l.det_class=1; l.ts=2000+i; if(!c.write(l,why)){CHECK(false,"FA-T7 write dropped"); break;} }
    CHECK(c.size()==250,"FA-T7 all 250 agent labels written (not sampled)"); CHECK(agent_labels_near_miss_charge(250)==0,"FA-T7 near-miss cap unaffected"); }
  // FA-T12..T15: bug-report bundle.
  { OwnSet own; own.macs.push_back("AA:BB:CC:DD:EE:FF"); own.ssids.push_back("HomeNet");
    LogRecord mine; mine.id=1; mine.feature="wifi"; mine.subject="AA:BB:CC:DD:EE:FF"; mine.summary="own device seen"; mine.has_coords=true; mine.lat=28.4; mine.lon=-81.3;
    LogRecord other; other.id=2; other.feature="sentry"; other.subject="evil-twin-ap"; other.summary="rogue AP"; other.has_coords=true; other.lat=28.5; other.lon=-81.4;
    BugReportState st; st.firmware_version="1.2.3"; st.board="CYD-2432S028"; st.sd_present=true; st.sd_logging=true; st.last_reset_reason="watchdog"; st.pack_versions={{kVerdictPackId,"2"}};
    struct FailShot: ScreenshotSource { bool capture_png(std::vector<uint8_t>&,std::string&w) override { w="frame transfer failed (simulated)"; return false; } } fail_shot;
    bugreport_set_screenshot_source(&fail_shot);
    auto r=build_bug_report({mine,other},own,st);
    CHECK(r.ok&&!r.zip.empty(),"FA-T12 bundle archive built");
    CHECK(r.manifest_json.find("state.json")!=std::string::npos&&r.manifest_json.find("versions.txt")!=std::string::npos,"FA-T12 manifest lists state+versions");
    CHECK(r.manifest_json.find("karr-verdicts")!=std::string::npos||bugreport_versions_text(st).find("karr-verdicts")!=std::string::npos,"FA-T12 versions include verdict pack");
    // FA-T13: redaction inheritance — bundle zip must not contain own MAC/SSID/coords of own record; compare with Safe Export of same data.
    auto safe=redact_records({mine,other},own); std::string safe_json=records_to_json(safe.records);
    CHECK(safe_json.find("AA:BB")==std::string::npos,"FA-T13 safe export strips own device (reference)");
    CHECK(r.zip.find("AA:BB")==std::string::npos&&r.zip.find("HomeNet")==std::string::npos,"FA-T13 bundle strips own devices/networks");
    CHECK(r.zip.find("28.400000")==std::string::npos&&r.zip.find("28.500000")==std::string::npos,"FA-T13 bundle strips all coordinates (Safe Export rule)");
    // FA-T14 distinctness is UI/API naming: action name + route are separate (checked in dashboard suite + html).
    CHECK(std::string(kBugReportActionName)=="Bug-Report Bundle","FA-T14 bundle has its own action name");
    // FA-T15: failed screenshot named missing, bundle still completes, no fake frame.
    CHECK(!r.screenshot_included&&r.manifest_json.find("screenshot.png")!=std::string::npos&&r.manifest_json.find("missing")!=std::string::npos,"FA-T15 screenshot named missing in manifest");
    struct OkShot: ScreenshotSource { bool capture_png(std::vector<uint8_t>&o,std::string&) override { o={0x89,'P','N','G',1,2,3}; return true; } } ok_shot;
    bugreport_set_screenshot_source(&ok_shot); auto r2=build_bug_report({other},own,st);
    CHECK(r2.screenshot_included&&r2.zip.find("screenshot.png")!=std::string::npos,"FA-T12 screenshot included when transfer succeeds");
    bugreport_set_screenshot_source(nullptr); }
  std::printf("four_connections: %d checks, %d failures\n",g_n,g_fail); return g_fail?1:0; }
