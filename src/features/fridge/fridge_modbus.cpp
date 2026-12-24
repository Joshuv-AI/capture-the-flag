#include "fridge_modbus.h"
#include <cmath>
#include <cstring>
namespace fridge {
uint16_t modbus_crc16(const uint8_t* d, size_t n){ uint16_t c=0xFFFF; for(size_t i=0;i<n;i++){ c^=d[i]; for(int b=0;b<8;b++) c=(c&1)?(c>>1)^0xA001:(c>>1);} return c; }
static void app_crc(std::vector<uint8_t>& f){ uint16_t c=modbus_crc16(f.data(),f.size()); f.push_back(c&0xFF); f.push_back(c>>8); }
std::vector<uint8_t> mb_read(uint8_t a,uint16_t r,uint16_t n){ std::vector<uint8_t> f={a,0x03,(uint8_t)(r>>8),(uint8_t)r,(uint8_t)(n>>8),(uint8_t)n}; app_crc(f); return f; }
std::vector<uint8_t> mb_write_single(uint8_t a,uint16_t r,uint16_t v){ std::vector<uint8_t> f={a,0x06,(uint8_t)(r>>8),(uint8_t)r,(uint8_t)(v>>8),(uint8_t)v}; app_crc(f); return f; }
std::vector<uint8_t> mb_write_multi(uint8_t a,uint16_t r,const std::vector<uint16_t>& vs){ std::vector<uint8_t> f={a,0x10,(uint8_t)(r>>8),(uint8_t)r,(uint8_t)(vs.size()>>8),(uint8_t)vs.size(),(uint8_t)(vs.size()*2)}; for(uint16_t v:vs){f.push_back(v>>8);f.push_back(v&0xFF);} app_crc(f); return f; }
bool mb_parse_read(const std::vector<uint8_t>& f,uint8_t a,std::vector<uint16_t>& out){
 if(f.size()<5||f[0]!=a||f[1]!=0x03) return false; uint16_t c=modbus_crc16(f.data(),f.size()-2);
 if(f[f.size()-2]!=(c&0xFF)||f[f.size()-1]!=(c>>8)) return false; uint8_t bc=f[2]; if(f.size()!=3u+bc+2||bc%2) return false;
 out.clear(); for(size_t i=0;i<bc;i+=2) out.push_back((f[3+i]<<8)|f[4+i]); return true; }
// Danfoss EKC 202B template (config-danfoss-ekc-202b.json): channel/parameter
// addresses are PNU-1 as printed in the template.
static const RegDef kDanfoss[] = {
 {"r00_setpoint",99,0.1,-50,50,true,"wb config-danfoss-ekc-202b.json ch 'Temperature Setpoint' addr 99; brief r00 -50..+50"},
 {"r01_differential",100,0.1,0.1,20,true,"wb ekc-202b param r01 addr 100"},
 {"r02_setpoint_max",101,0.1,-49,50,true,"wb ekc-202b param r02 addr 101"},
 {"r03_setpoint_min",102,0.1,-50,49,true,"wb ekc-202b param r03 addr 102"},
 {"r12_main_switch",116,1,-1,1,true,"wb ekc-202b ch 'Controller Start' addr 116; brief r12 1/0/-1"},
 {"defrost_trigger_pnu1013",1012,1,1,1,true,"wb ekc-202b ch 'Defrost Start' addr 1012 (=PNU 1013-1); write 1"},
 {"d01_defrost_method",999,1,0,2,true,"wb ekc-202b param d01 addr 999"},
 {"d02_defrost_stop_temp",1000,0.1,0,25,true,"wb ekc-202b param d02 addr 1000"},
 {"d03_defrost_interval_h",1001,1,0,48,true,"wb ekc-202b param d03 addr 1001"},
 {"d04_defrost_max_min",1002,1,0,180,true,"wb ekc-202b param d04 addr 1002"},
 {"d05_defrost_displacement_min",1003,1,0,240,true,"wb ekc-202b param d05 addr 1003"},
 {"d06_drip_off_min",1004,1,0,60,true,"wb ekc-202b param d06 addr 1004"},
 {"t01_defrost1_hour",1200,1,0,23,true,"wb ekc-202b param t01 addr 1200 (defrost schedule)"},
 {"t11_defrost1_minute",1210,1,0,59,true,"wb ekc-202b param t11 addr 1210 (defrost schedule)"},
 {"A13_high_alarm",10018,0.1,-50,50,true,"wb ekc-202b param A13 addr 10018"},
 {"A14_low_alarm",10019,0.1,-50,50,true,"wb ekc-202b param A14 addr 10019"},
 {"air_temp",2575,0.1,0,0,false,"wb ekc-202b ch 'Displayed Air Temperature' addr 2575"},
 {"alarm_bits_pnu20000",19999,1,0,0,false,"wb ekc-202b ch addr 19999 (=PNU 20000-1) alarm bits"},
};
// Eliwell: brief/IDNext manual SEt @ 0x8001=32769, writes FC16. IDPlus template
// (config-eliwell-idplus-9xx.json) supplies diF/HSE/LSE + probe/status addrs.
static const RegDef kEliwell[] = {
 {"SEt_setpoint",32769,0.1,-58,302,true,"brief/IDNext manual: SEt @ 0x8001, FC16 writes"},
 {"diF_differential",32770,0.1,0.1,30,true,"brief: diF at 32770 (SEt+1)"},
 {"idplus_setpoint_inuse",16416,0.1,-58,302,true,"wb config-eliwell-idplus-9xx.json ch 'Temperature Setpoint' addr 16416"},
 {"idplus_diF",16386,0.1,0.1,30,true,"wb idplus-9xx param diF addr 16386"},
 {"idplus_HSE_max",16418,0.1,0,302,true,"wb idplus-9xx param HSE addr 16418"},
 {"idplus_LSE_min",16420,0.1,-58,0,true,"wb idplus-9xx param LSE addr 16420"},
 {"Pb1",4109,0.1,0,0,false,"brief: probes Pb1/Pb2/Pb3 at 4109/4110/4111 x0.1"},
 {"Pb2",4110,0.1,0,0,false,"brief: Pb2 at 4110"},
 {"Pb3",4111,0.1,0,0,false,"brief: Pb3 at 4111"},
 {"setpoint_in_use",4114,0.1,0,0,false,"brief: live setpoint-in-use at 4114"},
 {"status_word",4115,1,0,0,false,"brief: status word 4115"},
 {"outputs_word",4120,1,0,0,false,"brief: outputs word 4120"},
 {"alarm_word",4121,1,0,0,false,"brief: alarm word 4121"},
 {"compressor_runtime",4171,1,0,0,false,"brief: compressor runtime 4171"},
};
// Carel ir33 template (config-carel-ir33.json): setpoint channel addr 404
// (analogue var), params are holding addrs as printed; coils separate.
static const RegDef kCarel[] = {
 {"setpoint",404,0.1,-50,200,true,"wb config-carel-ir33.json ch 'Temperature Set Point' addr 404"},
 {"rd_differential",421,0.1,0,20,true,"wb carel-ir33 param rd addr 421"},
 {"r1_min_setpoint",425,0.1,-50,200,true,"wb carel-ir33 param r1 addr 425"},
 {"r2_max_setpoint",422,0.1,-50,200,true,"wb carel-ir33 param r2 addr 422"},
 {"AH_high_alarm",416,0.1,-50,200,true,"wb carel-ir33 param AH addr 416"},
 {"AL_low_alarm",429,0.1,-50,200,true,"wb carel-ir33 param AL addr 429"},
 {"dt1_defrost_end_temp",430,0.1,-50,200,true,"wb carel-ir33 param dt1 addr 430"},
 {"dI_defrost_interval",464,1,0,250,true,"wb carel-ir33 param dI addr 464"},
 {"probe1",403,0.1,0,0,false,"wb carel-ir33 ch 'Probe 1 Reading' addr 403 (input)"},
};
static const Family kFams[] = {{"danfoss-ekc",kDanfoss,sizeof(kDanfoss)/sizeof(kDanfoss[0]),6},
 {"eliwell-idnext",kEliwell,sizeof(kEliwell)/sizeof(kEliwell[0]),16},
 {"carel-ir33",kCarel,sizeof(kCarel)/sizeof(kCarel[0]),16}};
const Family* family_find(const char* id){ for(auto&f:kFams) if(!std::strcmp(f.id,id)) return &f; return nullptr; }
const RegDef* reg_find(const Family& f,const char* n){ for(size_t i=0;i<f.count;i++) if(!std::strcmp(f.regs[i].name,n)) return &f.regs[i]; return nullptr; }
WStatus mb_write_verified(const Rs485Gate& g,const Family& f,const char* name,double value,
  const std::function<bool(const std::vector<uint8_t>&)>& send, const std::function<bool(uint16_t,uint16_t&)>& read_reg){
 if(!g.live()) return WStatus::kAdapterAbsent; const RegDef* r=reg_find(f,name); if(!r||!r->writable) return WStatus::kNotClaimed;
 if(value<r->lo||value>r->hi) return WStatus::kOutOfBounds;
 int16_t raw=(int16_t)std::lround(value/r->scale); const uint8_t addr=1; // bus address is a device parameter (Danfoss o03 / Carel H0); runner supplies it in production wiring
 auto frame = f.write_fc==16 ? mb_write_multi(addr,r->reg,{(uint16_t)raw}) : mb_write_single(addr,r->reg,(uint16_t)raw);
 if(!send||!send(frame)) return WStatus::kTransportFail; uint16_t back=0; if(!read_reg||!read_reg(r->reg,back)) return WStatus::kTransportFail;
 return (int16_t)back==raw ? WStatus::kOk : WStatus::kReadbackMismatch; }
} // namespace fridge
