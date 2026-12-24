#include "fridge_supervisor.h"
namespace fridge {
const char* supervisor_kind_name(SupervisorKind k){ switch(k){case SupervisorKind::kDanfossAkSm800A:return "Danfoss AK-SM 800A";case SupervisorKind::kDixellXweb:return "Dixell XWEB";case SupervisorKind::kEmersonPresence:return "Emerson/Copeland E2/E3/Site Supervisor (presence only)";default:return "unknown";} }
SupervisorHit classify_supervisor(const SupervisorObs& o){
 SupervisorHit h; int ak=0, xw=0; std::string ev;
 if(o.snmp_5136 && o.snmp_sys_object_id.rfind("1.3.6.1.4.1.9615",0)==0){ ak+=40; ev+="snmp5136+danfoss-oid;"; }
 if(o.path_xml_cgi){ ak+=25; ev+="xml.cgi present;"; }
 if(o.path_storeview||o.title.find("StoreView")!=std::string::npos){ ak+=20; ev+="storeview;"; }
 if(o.port_1041){ ak+=10; ev+="port1041;"; }
 if(o.server_header.find("nginx")!=std::string::npos && ak>0){ ak+=5; ev+="nginx;"; }
 if(o.path_login_lua){ xw+=50; ev+="login.lua;"; }
 if(o.title.find("XWEB")!=std::string::npos){ xw+=30; ev+="xweb-title;"; }
 if(ak>=xw && ak>=40){ h.kind=SupervisorKind::kDanfossAkSm800A; h.confidence=ak>100?100:ak; }
 else if(xw>=40){ h.kind=SupervisorKind::kDixellXweb; h.confidence=xw>100?100:xw; }
 else if(o.emerson_surface){ h.kind=SupervisorKind::kEmersonPresence; h.confidence=20; ev+="presence-only;"; }
 h.evidence=ev; return h; }
} // namespace fridge
