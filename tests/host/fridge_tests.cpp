#include <cstdio>
#include <cstring>
#include <cmath>
#include <fstream>
#include <sstream>
#include "features/fridge/fridge_common.h"
#include "features/fridge/fridge_residential.h"
#include "features/fridge/fridge_modbus.h"
#include "features/fridge/fridge_supervisor.h"
static int n=0,f=0;
#define CHECK(c) do{n++; if(!(c)){f++; std::printf("FAIL %d: %s\n",__LINE__,#c);}}while(0)
using namespace fridge;
int main(){
 // Samsung: bounds from fixture model (cooler 34..44F, freezer -8..5F)
 SamsungModel sm; sm.paired=true; sm.cooler_f={true,34,44,1}; sm.freezer_f={true,-8,5,1}; Cmd c;
 CHECK(samsung_setpoint_cmd(sm,Comp::kCooler,38,c)==WStatus::kOk && c.target=="/temperature/desired/cooler/0" && c.payload.find("38")!=std::string::npos);
 CHECK(samsung_setpoint_cmd(sm,Comp::kFreezer,-2,c)==WStatus::kOk && c.target=="/temperature/desired/freezer/0");
 CHECK(samsung_setpoint_cmd(sm,Comp::kCooler,50,c)==WStatus::kOutOfBounds);
 CHECK(samsung_setpoint_cmd(sm,Comp::kFreezer,-20,c)==WStatus::kOutOfBounds);
 SamsungModel un; un.cooler_f={true,34,44,1}; CHECK(samsung_setpoint_cmd(un,Comp::kCooler,38,c)==WStatus::kNeedsSetup); // unpaired
 SamsungModel nb; nb.paired=true; CHECK(samsung_setpoint_cmd(nb,Comp::kCooler,38,c)==WStatus::kBoundsUnknown); // bounds unknown refused
 CHECK(samsung_rapid_cmd(sm,false,true,c)==WStatus::kOk && c.payload.find("rapidFridge")!=std::string::npos);
 CHECK(samsung_rapid_cmd(sm,true,true,c)==WStatus::kOk && c.payload.find("rapidFreezing")!=std::string::npos);
 // Home Connect
 HcProfile hp; hp.fridge_c={true,2,8,1}; hp.freezer_c={true,-24,-16,1};
 CHECK(hc_setpoint_cmd(hp,Comp::kCooler,4,c)==WStatus::kNeedsSetup); // one-time fetch seam first
 hp.key_fetched=true;
 CHECK(hc_setpoint_cmd(hp,Comp::kCooler,4,c)==WStatus::kOk && c.target==kHcSetpointFridge);
 CHECK(hc_setpoint_cmd(hp,Comp::kFreezer,-30,c)==WStatus::kOutOfBounds);
 CHECK(hc_super_cmd(hp,Comp::kFreezer,true,c)==WStatus::kOk && c.target==kHcSuperFreezer);
 CHECK(std::string(hc_setup_state(hp))=="local");
 // GEA gate both ways + setpoint not claimed
 GeaGate gg; CHECK(gea_dispense_cmd(gg,Dispense::kCubed,c)==WStatus::kAdapterAbsent && std::string(gg.label())=="needs a wired appliance-bus adapter");
 gg.present=true; CHECK(gea_dispense_cmd(gg,Dispense::kCubed,c)==WStatus::kOk && c.frame.size()==5 && c.frame[0]==0x03 && c.frame[1]==0x70 && c.frame[2]==0x02);
 CHECK(gea_command_features_cmd(gg,0x05,c)==WStatus::kOk && c.frame[2]==0x05);
 CHECK(!gea_setpoint_write_claimed());
 // Modbus CRC known vector: 01 03 00 00 00 0A -> CRC C5 CD (standard Modbus example)
 uint8_t vec[]={0x01,0x03,0x00,0x00,0x00,0x0A}; CHECK(modbus_crc16(vec,6)==0xCDC5);
 auto fr=mb_read(1,99,1); CHECK(fr.size()==8 && fr[0]==1 && fr[1]==0x03 && fr[3]==99);
 uint16_t crc=modbus_crc16(fr.data(),6); CHECK(fr[6]==(crc&0xFF) && fr[7]==(crc>>8));
 auto ws=mb_write_single(1,99,40); CHECK(ws.size()==8 && ws[1]==0x06 && ws[5]==40);
 auto wm=mb_write_multi(1,32769,{40,20}); CHECK(wm.size()==13 && wm[1]==0x10 && wm[6]==4 && wm[7]==0 && wm[8]==40);
 // parse read response + CRC failure case
 std::vector<uint8_t> resp={1,0x03,0x02,0x00,0x28}; uint16_t cc=modbus_crc16(resp.data(),resp.size()); resp.push_back(cc&0xFF); resp.push_back(cc>>8);
 std::vector<uint16_t> out; CHECK(mb_parse_read(resp,1,out) && out.size()==1 && out[0]==40);
 resp[3]^=0xFF; CHECK(!mb_parse_read(resp,1,out));
 // Families / tables
 const Family* d=family_find("danfoss-ekc"); CHECK(d && d->write_fc==6);
 CHECK(reg_find(*d,"r00_setpoint")->reg==99); CHECK(reg_find(*d,"defrost_trigger_pnu1013")->reg==1012);
 CHECK(reg_find(*d,"r12_main_switch")->reg==116); CHECK(reg_find(*d,"d03_defrost_interval_h")->reg==1001);
 const Family* e=family_find("eliwell-idnext"); CHECK(e && e->write_fc==16 && reg_find(*e,"SEt_setpoint")->reg==0x8001 && reg_find(*e,"Pb1")->reg==4109);
 const Family* ca=family_find("carel-ir33"); CHECK(ca && reg_find(*ca,"setpoint")->reg==404);
 CHECK(family_find("ak-pc")==nullptr && family_find("dixell-xr")==nullptr && family_find("heatcraft")==nullptr && family_find("ke2")==nullptr);
 // Verified Modbus write: ok, mismatch, bounds, gate
 Rs485Gate rg; std::vector<uint8_t> sent; uint16_t store=0;
 auto send=[&](const std::vector<uint8_t>& x){ sent=x; return true; };
 auto rd=[&](uint16_t, uint16_t& v){ v=store; return true; };
 CHECK(mb_write_verified(rg,*d,"r00_setpoint",4.0,send,rd)==WStatus::kAdapterAbsent);
 rg.present=true;
 auto send_ok=[&](const std::vector<uint8_t>& x){ sent=x; store=(x[4]<<8)|x[5]; return true; };
 CHECK(mb_write_verified(rg,*d,"r00_setpoint",4.0,send_ok,rd)==WStatus::kOk && sent[1]==0x06);
 CHECK(mb_write_verified(rg,*d,"r00_setpoint",99.0,send_ok,rd)==WStatus::kOutOfBounds);
 CHECK(mb_write_verified(rg,*d,"air_temp",4.0,send_ok,rd)==WStatus::kNotClaimed); // read-only reg
 store=999; auto send_bad=[&](const std::vector<uint8_t>&){ return true; };
 CHECK(mb_write_verified(rg,*d,"r00_setpoint",4.0,send_bad,rd)==WStatus::kReadbackMismatch);
 // Eliwell FC16 frame shape through verified write
 auto send16=[&](const std::vector<uint8_t>& x){ sent=x; store=(x[7]<<8)|x[8]; return true; };
 CHECK(mb_write_verified(rg,*e,"SEt_setpoint",4.0,send16,rd)==WStatus::kOk && sent[1]==0x10 && ((sent[2]<<8)|sent[3])==0x8001);
 // Generic verified_write failure case (residential path)
 CHECK(verified_write([]{return true;},[](double& v){v=5;return true;},4,0.01)==WStatus::kReadbackMismatch);
 CHECK(verified_write([]{return true;},[](double& v){v=4;return true;},4,0.01)==WStatus::kOk);
 // M679 classification
 SupervisorObs o; o.snmp_5136=true; o.snmp_sys_object_id="1.3.6.1.4.1.9615.1"; o.path_xml_cgi=true; o.path_storeview=true; o.port_1041=true; o.server_header="nginx/1.26.0";
 auto h=classify_supervisor(o); CHECK(h.kind==SupervisorKind::kDanfossAkSm800A && h.confidence>=40);
 SupervisorObs x; x.path_login_lua=true; x.title="XWEB 500"; CHECK(classify_supervisor(x).kind==SupervisorKind::kDixellXweb);
 SupervisorObs em; em.emerson_surface=true; auto eh=classify_supervisor(em); CHECK(eh.kind==SupervisorKind::kEmersonPresence && eh.confidence<=20);
 CHECK(classify_supervisor(SupervisorObs{}).kind==SupervisorKind::kUnknown);
 // M679 no-write-path invariant: supervisor header declares no write/login op
 std::ifstream in("src/features/fridge/fridge_supervisor.h"); std::stringstream ss; ss<<in.rdbuf(); std::string hdr=ss.str();
 CHECK(!hdr.empty() && hdr.find("_write(")==std::string::npos && hdr.find("login(")==std::string::npos && hdr.find("mb_write")==std::string::npos);
 std::printf("fridge_tests: %d checks, %d failures\n",n,f); return f?1:0;
}
