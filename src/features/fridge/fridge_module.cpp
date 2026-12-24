// M676/M678/M679 module adapter. Nav (lane/nav-home-category):
//   M676 Red -> Home -> Fridge tile; M678 = commercial-section flow-step
//   on that same Fridge screen (no own tile); M679 Blue -> Home -> Fridge
//   (commercial section of the detection half).
// INTEGRATION NOTE: this base (lane/merge-staging @967ff5e) has no
// FEATURE_GRID_HOME yet - the Home category is built by the sibling
// nav-home lane. Tiles below register on RED/BLUE grids (their team
// sides) in the family location; rewire = point them at the Home grid
// when FEATURE_GRID_HOME lands. Screen ids: "fridge" (Red control),
// "fridge_census" (Blue detection).
#include <lvgl.h>
#include <cstdio>
#include <string>
#include "app/feature_registry.h"
#include "fridge_common.h"
#include "fridge_modbus.h"
#include "fridge_residential.h"
#include "fridge_supervisor.h"
namespace {
lv_obj_t *scr_ctrl, *scr_census;
void style(lv_obj_t* s){ lv_obj_set_style_bg_color(s,lv_color_hex(0x10141B),0); lv_obj_set_style_bg_opa(s,LV_OPA_COVER,0); lv_obj_set_style_text_color(s,lv_color_hex(0xE8ECF1),0); lv_obj_set_style_border_width(s,0,0); lv_obj_set_style_pad_all(s,0,0); }
lv_obj_t* label(lv_obj_t* s,const char* t,int y,bool gray=false){ lv_obj_t* l=lv_label_create(s); lv_label_set_text(l,t); lv_obj_set_width(l,228); lv_label_set_long_mode(l,LV_LABEL_LONG_WRAP); lv_obj_set_pos(l,6,y); lv_obj_set_style_text_font(l,&lv_font_montserrat_12,0); if(gray) lv_obj_set_style_text_color(l,lv_color_hex(0x5A6472),0); return l; }
void title(lv_obj_t* s,const char* t){ lv_obj_t* b=lv_obj_create(s); lv_obj_set_size(b,lv_pct(100),36); lv_obj_set_style_bg_color(b,lv_color_hex(0x0D1117),0); lv_obj_set_style_bg_opa(b,LV_OPA_COVER,0); lv_obj_set_style_border_width(b,0,0); lv_obj_t* l=lv_label_create(b); lv_label_set_text(l,t); lv_obj_set_style_text_font(l,&lv_font_montserrat_14,0); }
bool gea_present(){ return false; }   // adapter detection seam (bench wiring)
bool rs485_present(){ return false; } // adapter detection seam (bench wiring)
void build_ctrl(){
 scr_ctrl=lv_obj_create(nullptr); style(scr_ctrl); title(scr_ctrl,"Fridge (M676)");
 label(scr_ctrl,"Residential - local channels: Samsung OCF/CoAP, Home Connect Local WebSocket.",44);
 fridge::GeaGate gg; gg.present=gea_present();
 char buf[256]; std::snprintf(buf,sizeof buf,"GE wired GEA bus%s", gg.live()?"":" (needs a wired appliance-bus adapter)");
 label(scr_ctrl,buf,92,!gg.live());
 label(scr_ctrl,"GE OEM setpoint: read-only in the source plugin - not claimed here.",128);
 label(scr_ctrl,"Not built: GE SmartHQ cloud, LG ThinQ cloud (reference-only).",164);
 // M678 commercial section (flow-step of this screen)
 fridge::Rs485Gate rg; rg.present=rs485_present();
 std::snprintf(buf,sizeof buf,"Commercial (M678): Danfoss / Eliwell / Carel Modbus%s", rg.live()?"":" (needs an RS-485 serial adapter)");
 label(scr_ctrl,buf,208,!rg.live());
 label(scr_ctrl,"Not built: Dixell XR, Heatcraft, KE2, Danfoss AK-PC (docs-only).",244);
}
void build_census(){
 scr_census=lv_obj_create(nullptr); style(scr_census); title(scr_census,"Fridge Census (M679)");
 label(scr_census,"Commercial supervisors - detection only: Danfoss AK-SM 800A, Dixell XWEB fingerprinting; Emerson presence only.",44);
 label(scr_census,"This screen never writes to a supervisor.",104);
}
void go(const char* id){ lv_obj_t* s=feature_screen(id); if(s) lv_scr_load(s); }
void ctrl_cb(lv_event_t*){ go("fridge"); }
void census_cb(lv_event_t*){ go("fridge_census"); }
// FINAL CONSOLIDATION (Dec 24, 2026): NO family-grid tiles — M676/
// M678's canonical home is Red -> Home -> Fridge and M679's is Blue
// -> Home -> Fridge (NAVIGATION-ASSIGNMENTS); the Home thing screens
// link these screens.
const FeatureTile kTiles[] = {};
const ScreenDef kScreens[] = {{"fridge",&scr_ctrl,build_ctrl},{"fridge_census",&scr_census,build_census}};
const FeatureModule kModule = {"fridge",kTiles,CTF_ARRAY_LEN(kTiles),kScreens,CTF_ARRAY_LEN(kScreens),nullptr,0,nullptr,0,nullptr,0};
CTF_REGISTER_MODULE(kModule);
} // namespace
