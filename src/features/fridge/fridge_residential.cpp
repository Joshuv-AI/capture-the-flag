#include "fridge_residential.h"
#include <cstdio>
namespace fridge {
static std::string num(double v){ char b[32]; std::snprintf(b,sizeof b,"%g",v); return b; }
WStatus samsung_setpoint_cmd(const SamsungModel& m, Comp c, double t, Cmd& out){
 if(!m.paired) return WStatus::kNeedsSetup;
 const Bounds& b = c==Comp::kCooler ? m.cooler_f : m.freezer_f;
 if(!b.known) return WStatus::kBoundsUnknown; if(!b.contains(t)) return WStatus::kOutOfBounds;
 out.target = c==Comp::kCooler ? "/temperature/desired/cooler/0" : "/temperature/desired/freezer/0";
 out.payload = "{\"temperature\":"+num(t)+"}"; return WStatus::kOk; }
WStatus samsung_rapid_cmd(const SamsungModel& m, bool freezer, bool on, Cmd& out){
 if(!m.paired) return WStatus::kNeedsSetup;
 out.target="/refrigeration/vs/0";
 out.payload = std::string("{\"x.com.samsung.da.") + (freezer?"rapidFreezing":"rapidFridge") + "\":" + (on?"true":"false") + "}";
 return WStatus::kOk; }
const char* kHcSetpointFridge="Refrigeration.Common.Setting.Refrigerator.SetpointTemperature";
const char* kHcSetpointFreezer="Refrigeration.Common.Setting.Freezer.SetpointTemperature";
const char* kHcSuperFridge="Refrigeration.Common.Setting.Refrigerator.SuperMode";
const char* kHcSuperFreezer="Refrigeration.Common.Setting.Freezer.SuperMode";
WStatus hc_setpoint_cmd(const HcProfile& p, Comp c, double t, Cmd& out){
 if(!p.key_fetched) return WStatus::kNeedsSetup;
 const Bounds& b = c==Comp::kCooler ? p.fridge_c : p.freezer_c;
 if(!b.known) return WStatus::kBoundsUnknown; if(!b.contains(t)) return WStatus::kOutOfBounds;
 out.target = c==Comp::kCooler ? kHcSetpointFridge : kHcSetpointFreezer;
 out.payload = "{\"uid\":\""+out.target+"\",\"value\":"+num(t)+"}"; return WStatus::kOk; }
WStatus hc_super_cmd(const HcProfile& p, Comp c, bool on, Cmd& out){
 if(!p.key_fetched) return WStatus::kNeedsSetup;
 out.target = c==Comp::kCooler ? kHcSuperFridge : kHcSuperFreezer;
 out.payload = "{\"uid\":\""+out.target+"\",\"value\":"+(on?"true":"false")+"}"; return WStatus::kOk; }
const char* hc_setup_state(const HcProfile& p){ return p.key_fetched ? "local" : "needs one-time profile/key fetch"; }
bool gea_setpoint_write_claimed(){ return false; }
WStatus gea_command_features_cmd(const GeaGate& g, uint8_t mask, Cmd& out){
 if(!g.live()) return WStatus::kAdapterAbsent;
 out.target="gea:erd/0x1002"; out.frame={0x1002>>8, 0x1002&0xFF, mask}; return WStatus::kOk; }
WStatus gea_dispense_cmd(const GeaGate& g, Dispense d, Cmd& out){
 if(!g.live()) return WStatus::kAdapterAbsent;
 out.target="gea:doorboard/0x03"; out.frame={kGeaDoorBoardAddr, kGeaCmdDispense, (uint8_t)d, 0x00, 0x00}; return WStatus::kOk; }
} // namespace fridge
