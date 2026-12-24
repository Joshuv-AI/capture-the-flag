// Host tests for Lane 1 platform logging (log_store). Run: tests/host/run_logstore_tests.sh
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "features/platform/log_store.h"
#include "features/tools/tools_storage.h"
static int g_checks=0,g_fails=0;
static void check(bool c,const char*n){ ++g_checks; if(!c){++g_fails; std::printf("FAIL %s\n",n);} else std::printf("ok   %s\n",n); }
int main(){
 using namespace ctf;
 // provenance round-trip + position honesty
 LogRecord r; r.seq=7; r.ts=1767225600; r.source_feature="sentry"; r.detection_context="evil_twin:AA:BB"; r.detail="rogue AP, \"quoted\""; r.tier=LogTier::kSentryAlwaysOn;
 LogRecord back; check(log_record_parse(log_record_canonical(r),back)&&back.source_feature=="sentry"&&!back.has_position,"canonical round-trip, no position stays absent");
 GpsFix bad; bad.valid=false; bad.lat=28.5; bad.lon=-81.3; log_stamp_position(r,bad); check(!r.has_position,"invalid fix never stamps position");
 GpsFix good; good.valid=true; good.lat=28.5; good.lon=-81.3; good.alt_m=10; log_stamp_position(r,good); check(r.has_position&&r.lat==28.5,"valid fix stamps position");
 check(log_record_parse(log_record_canonical(r),back)&&back.has_position,"position round-trips");
 // ring cap never exceeded, oldest overwritten
 SentryRing ring(200); for(int i=0;i<50;i++){ LogRecord x; x.seq=i+1; x.ts=1000+i; x.source_feature="sentry"; x.detection_context="ctx"+std::to_string(i); x.detail="d"; x.tier=LogTier::kSentryAlwaysOn; ring.append(x);} check(ring.bytes_used()<=200,"ring bytes never exceed cap"); check(ring.overwritten()>0,"ring overwrites oldest"); check(ring.records().front().seq>1,"ring dropped earliest");
 // rotating file cap
 Storage &mem=tools_storage(); storage_memory_set_present(true);
 RotatingFileLog rot(mem,"/internal/sentry.log",300); for(int i=0;i<50;i++){ LogRecord x; x.seq=i+1; x.ts=1000+i; x.source_feature="sentry"; x.detection_context="c"+std::to_string(i); x.detail="detail"; x.tier=LogTier::kSentryAlwaysOn; rot.append(x);} std::vector<uint8_t> raw; mem.read_file("/internal/sentry.log",raw); check(raw.size()<=300,"rotating file never exceeds cap"); check(rot.rotated_out()>0,"rotating file rotated oldest out"); std::vector<LogRecord> rr; check(rot.read_all(rr)&&!rr.empty()&&rr.front().seq>1,"rotating file keeps newest");
 // LogStore: detailed SD-gated honesty
 Storage &sd=tools_storage(); // same memory backend, toggle present
 LogStore store(sd,sd,512);
 storage_memory_set_present(false);
 LogRecord det; det.source_feature="ble_scan"; det.detection_context="tracker"; det.detail="x"; det.tier=LogTier::kDetailedSdGated;
 auto w1=store.append(det); check(!w1.recorded&&w1.problem==StorageProblem::kAbsent&&w1.honesty_note.find("not logging")!=std::string::npos,"detailed tier honestly not recording without SD");
 LogRecord sen; sen.source_feature="sentry"; sen.detection_context="new_ap"; sen.detail="y"; sen.tier=LogTier::kSentryAlwaysOn;
 // internal backend is same mem storage; present=false blocks writes there too on host memory backend, so sentry file write fails - ring still records in RAM.
 auto w2=store.append(sen); check(store.ring().size()>=1,"sentry ring records even when file backend absent (RAM tier)");
 auto st=store.state(); check(!st.detailed_logging&&st.sentry_logging&&st.summary.find("NOT recording")!=std::string::npos,"state() honest summary without SD");
 storage_memory_set_present(true);
 auto w3=store.append(det); check(w3.recorded&&w3.on_sd,"detailed tier records to SD when present");
 std::vector<LogRecord> all; check(store.read_sd_all(all)&&!all.empty(),"SD log readable");
 LogRecord noprov; noprov.detail="x"; auto w4=store.append(noprov); check(!w4.recorded,"record without source feature rejected (provenance)");
 // exports
 std::vector<LogRecord> recs; recs.push_back(r); LogRecord r2; r2.seq=8; r2.ts=1767225700; r2.source_feature="wifi"; r2.detection_context="ap:AA:BB, x"; r2.detail="seen"; recs.push_back(r2);
 std::string js=build_log_json(recs); check(js.find("\"source_feature\":\"sentry\"")!=std::string::npos&&js.find("\"lat\":28.500000")!=std::string::npos&&js.find("\"lat\":null")!=std::string::npos,"JSON carries provenance + position-or-null");
 std::string csv=build_log_csv(recs); check(csv.rfind("seq,ts,source_feature",0)==0&&csv.find("\"ap:AA:BB, x\"")!=std::string::npos,"CSV header + quoting");
 std::string kml=build_log_kml(recs); check(kml.find("<Point>")!=std::string::npos&&kml.find("unlocated records omitted: 1")!=std::string::npos,"KML only located points, counts unlocated");
 auto red=log_redact_copy(recs,RedactOptions{true,{"AA:BB"}}); check(!red[0].has_position&&red[1].detection_context.find("AA:BB")==std::string::npos,"redact strips location + own ids");
 // pcap / pcapng
 CapturedFrame fr; fr.ts_sec=1; fr.ts_usec=2; fr.linktype=127; fr.data={1,2,3,4};
 auto pc=build_pcap({fr}); check(pcap_validate(pc.data(),pc.size())&&pc.size()==24+16+4,"PCAP magic + size");
 auto png=build_pcapng({fr}); check(pcapng_validate(png.data(),png.size()),"PCAPNG SHB magic"); // verify block total lengths parse
 bool png_ok=true; std::size_t off=0; while(off+12<=png.size()){ uint32_t tot=png[off+4]|png[off+5]<<8|png[off+6]<<16|(uint32_t)png[off+7]<<24; if(tot<12||off+tot>png.size()){png_ok=false;break;} uint32_t tail=png[off+tot-4]|png[off+tot-3]<<8|png[off+tot-2]<<16|(uint32_t)png[off+tot-1]<<24; if(tail!=tot)png_ok=false; off+=tot; } check(png_ok&&off==png.size(),"PCAPNG block lengths consistent");
 // export_write verified + empty is failure
 auto e1=export_write(sd,"/exports/test.json",js); check(e1.ok(),"export_write verified ok");
 auto e2=export_write(sd,"/exports/empty.json",std::string("")); check(!e2.ok()&&e2.problem==StorageProblem::kEmptyWrite,"empty export is failure, not success");
 std::string man=build_export_manifest({{"a.json",js}}); check(man.size()>64&&man.find("a.json")!=std::string::npos,"manifest has sha256 + name");
 std::printf("%d checks, %d fails\n",g_checks,g_fails); return g_fails?1:0;
}
