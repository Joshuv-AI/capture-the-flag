#pragma once
#include <cstdint>
#include <string>
// M679 Supervisor Census - DETECTION ONLY. Boundary: this header declares
// fingerprint/presence classification from LAN census observations only.
// It declares no control, login, or bus-write operation of any kind.
// Sources: coldframe (MIT) AK-SM 800A + XWEB 500 personas; danfoss-ak-sm-decoy
// (MIT) AK-SM fingerprint; CVE-2025-41450 PoC is reference-only, never used.
namespace fridge {
struct SupervisorObs {
 std::string server_header; std::string title; bool https=false;
 bool path_xml_cgi=false;      // AK-SM XML interface presence (observed, never called with a write action)
 bool path_storeview=false; bool path_login_lua=false; // XWEB /cgi-bin/login.lua surface
 bool port_1041=false;         // AK-SM Service Tool port presence
 bool snmp_5136=false; std::string snmp_sys_object_id; // 1.3.6.1.4.1.9615 = Danfoss
 bool emerson_surface=false;   // presence-level only (weakest-grounded)
};
enum class SupervisorKind { kUnknown, kDanfossAkSm800A, kDixellXweb, kEmersonPresence };
struct SupervisorHit { SupervisorKind kind=SupervisorKind::kUnknown; int confidence=0; std::string evidence; };
SupervisorHit classify_supervisor(const SupervisorObs& o);
const char* supervisor_kind_name(SupervisorKind k);
} // namespace fridge
