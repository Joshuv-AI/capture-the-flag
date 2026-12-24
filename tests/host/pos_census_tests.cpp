// Host tests for M674 POS Census. Run: tests/host/run_pos_census_tests.sh
#include <cstdio>
#include <cstring>
#include <string>
#include "features/blue/pos_census.h"
#include "features/blue/pos_census_log.h"
#include "features/tools/tools_storage.h"
static int g_checks=0,g_fails=0;
#define CHECK(c,n) do{++g_checks;if(!(c)){++g_fails;std::printf("FAIL %s\n",n);}else std::printf("ok   %s\n",n);}while(0)
static PosLanHost host(const char*mac){PosLanHost h;h.mac=mac;h.ips={"192.168.1.50"};return h;}
int main(){
  // OUI classification
  auto v=pos_classify_host(host("00:0B:4F:00:00:01")); CHECK(v.pos_verdict&&v.vendor=="Verifone"&&v.cls==POS_PAYMENT_TERMINAL,"Verifone MA-L");
  auto v28=pos_classify_host(host("50:FA:CB:80:00:01")); CHECK(v28.pos_verdict&&v28.vendor=="Verifone"&&(v28.signals&POS_SIG_OUI28)&&!v28.caveat.empty(),"Verifone 28-bit + caveat");
  auto v28n=pos_classify_host(host("50:FA:CB:70:00:01")); CHECK(!v28n.pos_verdict,"Verifone 28-bit boundary: other nibble no match");
  auto ing=pos_classify_host(host("54:7F:54:00:00:01")); CHECK(ing.pos_verdict&&ing.vendor=="Ingenico","Ingenico MA-L");
  auto ing2=pos_classify_host(host("00:03:81:00:00:01")); CHECK(ing2.pos_verdict&&ing2.vendor=="Ingenico","Ingenico 00:03:81");
  auto ep=pos_classify_host(host("00:00:48:00:00:01")); CHECK(ep.pos_verdict&&ep.vendor=="Epson"&&ep.cls==POS_RECEIPT_PRINTER,"Epson 00:00:48 printer");
  auto tec=pos_classify_host(host("C8:3A:1B:00:00:01")); CHECK(tec.pos_verdict&&tec.vendor=="Toshiba TEC","Toshiba TEC C8:3A:1B");
  auto tosh=pos_classify_host(host("00:00:39:00:00:01")); CHECK(!tosh.pos_verdict&&tosh.vendor.empty(),"plain-Toshiba legacy OUI NOT POS evidence");
  auto rnd=pos_classify_host(host("AA:BB:CC:00:00:01")); CHECK(!rnd.pos_verdict&&!rnd.square_indicated,"random MAC no verdict");
  // Square OUI
  auto sq=pos_classify_host(host("44:59:25:00:00:01")); CHECK(sq.pos_verdict&&sq.square_indicated&&sq.square_signal=="square_oui"&&sq.vendor=="Square","Square dedicated OUI 44:59:25");
  auto sq28=pos_classify_host(host("2C:D1:41:D0:00:01")); CHECK(sq28.square_indicated&&sq28.square_signal=="square_oui"&&(sq28.signals&POS_SIG_OUI28),"Square older 28-bit partial");
  // Corroboration never verdict
  auto c1=host("AA:BB:CC:00:00:02"); c1.open_ports={9100}; auto cc=pos_classify_host(c1);
  CHECK(!cc.pos_verdict&&cc.corroboration_only&&(cc.signals&POS_SIG_PORT9100),"9100 alone: corroboration, never verdict");
  auto c2=host("AA:BB:CC:00:00:03"); c2.services={"epos"}; auto ce=pos_classify_host(c2);
  CHECK(!ce.pos_verdict&&ce.corroboration_only&&(ce.signals&POS_SIG_EPOS),"ePOS alone: corroboration, never verdict");
  auto c3=host("00:00:48:00:00:09"); c3.open_ports={9100}; auto cb=pos_classify_host(c3);
  CHECK(cb.pos_verdict&&(cb.signals&POS_SIG_PORT9100)&&!cb.corroboration_only,"9100 corroborates an OUI verdict");
  // Collector excludes corroboration-only hosts
  PosCensusCollector col; PosSnapshot s1; s1.now_s=100; s1.hosts={c1,host("00:0B:4F:00:00:01")};
  CHECK(col.consume(s1)==1&&col.records().size()==1,"collector: corroboration-only host not a record");
  // Square BLE name pattern
  CHECK(pos_is_square_reader_name("Square Reader 1182"),"BLE name Square Reader NNNN");
  CHECK(!pos_is_square_reader_name("Square Reader 118"),"BLE name 3 digits rejected");
  CHECK(!pos_is_square_reader_name("Square Reader 11822"),"BLE name 5 digits rejected");
  CHECK(!pos_is_square_reader_name("Square Reader ABCD"),"BLE name non-digits rejected");
  CHECK(!pos_is_square_reader_name("Square Reader"),"BLE name bare rejected");
  // Square server inference + attribution
  CHECK(pos_is_square_domain("api.squareup.com"),"domain api.squareup.com");
  CHECK(pos_is_square_domain("squareup.com"),"domain squareup.com");
  CHECK(pos_is_square_domain("foo.squarecdn.com"),"domain subdomain squarecdn");
  CHECK(!pos_is_square_domain("notsquareup.com"),"domain lookalike rejected");
  CHECK(!pos_is_square_domain("squareup.com.evil.example"),"domain suffix-spoof rejected");
  CHECK(pos_ip_in_square_ranges("74.122.185.9"),"Square IP range US /21");
  CHECK(!pos_ip_in_square_ranges("74.122.192.9"),"outside Square IP range");
  auto t1=host("3C:22:FB:00:00:01"); t1.sni_names={"api.squareup.com"}; auto tc=pos_classify_host(t1);
  CHECK(!tc.pos_verdict&&tc.square_indicated&&tc.square_signal=="square_server","tablet host: Square indicated via server, not verdict");
  // Collector: Square records carry signal attribution; dedupe/first-last
  PosCensusCollector col2; PosSnapshot a; a.now_s=10; a.hosts={t1};
  PosBleObs ble; ble.mac="11:22:33:44:55:66"; ble.name="Square Reader 1182"; a.ble={ble};
  col2.consume(a); CHECK(col2.records().size()==2,"collector: server host + BLE reader = 2 records");
  bool saw_ble=false,saw_srv=false; for(auto&r:col2.records()){if(r.square_signal=="square_ble_name")saw_ble=true;if(r.square_signal=="square_server")saw_srv=true;}
  CHECK(saw_ble&&saw_srv,"records carry which Square signal fired");
  PosSnapshot b=a; b.now_s=25; col2.consume(b);
  CHECK(col2.records().size()==2&&col2.records()[0].first_seen_s==10&&col2.records()[0].last_seen_s==25&&col2.records()[0].sightings==2,"dedupe by MAC, first/last seen");
  std::string sum=col2.records()[0].summary(); CHECK(sum.find("Square indicated")!=std::string::npos,"summary reports 'Square indicated'");
  // Pack parse (M57 payload updates)
  std::vector<PosPackEntry> extra; std::string pack="oui24|112233|AcmePOS|register\noui28|4455667|AcmePOS|payment_terminal\n# comment\nbad line\n";
  CHECK(pos_pack_parse(pack,extra)==2&&extra.size()==2,"M57 pack parse accepts 2, skips bad");
  auto custom=pos_classify_host(host("11:22:33:00:00:01"),extra); CHECK(custom.pos_verdict&&custom.vendor=="AcmePOS","pack entry classifies");
  // Census diff + LogStore logging (Tier-2)
  std::vector<PosRecord> prev=col2.records(); PosCensusCollector col3; PosSnapshot only; only.now_s=30; only.hosts={host("00:0B:4F:00:00:01")}; col3.consume(only);
  PosDiff d=pos_census_diff(prev,col3.records());
  CHECK(d.appeared.size()==1&&d.disappeared.size()==2,"diff: 1 appeared, 2 disappeared");
  using namespace ctf; Storage &sd=tools_storage(); storage_memory_set_present(true);
  LogStore store(sd,sd,4096); std::size_t logged=pos_census_log_diff(store,d,1000);
  CHECK(logged==3,"diff logging recorded 3 records");
  std::vector<LogRecord> all; CHECK(store.read_sd_all(all)&&all.size()>=3,"diff records readable from LogStore");
  bool prov=false; for(auto&r:all)if(r.source_feature=="pos_census"&&r.detection_context.find("pos_diff:")!=std::string::npos)prov=true;
  CHECK(prov,"diff records carry pos_census provenance");
  std::printf("%d checks, %d fails\n",g_checks,g_fails); return g_fails?1:0;
}
