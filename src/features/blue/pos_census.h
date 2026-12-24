#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
// M674 Register/POS Census (DETECTION ONLY) -- Blue census family.
// Spec: docs/POS-CENSUS.md (lane/pos-detection-spec @ f55c66f +
// Square refinement lane/pos-square-refine @ 6410279).
//
// DETECTION-ONLY BOUNDARY, IN CODE: this module has NO connect, print,
// probe, socket, session or transmit API at all. Its only input is a
// PosSnapshot VALUE already observed by other platform machinery
// (OUI engine M108/M562/M563, LAN census M35/M282 outputs, passive BLE
// advertisements, M370 SNI/DNS observations). It consumes snapshots;
// it cannot reach a register. There is deliberately no posture grade
// (grading would require probing).
//
// Vendor fingerprints ship as data: data/pos_vendors.json is the M57
// definition-pack payload (KARR FA-1 pipe precedent); the built-in
// table below mirrors it and pos_pack_parse() accepts M57 pack text
// updates in the "oui24|oui28" line format documented in pos_census.cpp.

enum PosClass : uint8_t {
  POS_UNKNOWN = 0, POS_REGISTER, POS_PAYMENT_TERMINAL, POS_RECEIPT_PRINTER,
  POS_DEVICE_UNKNOWN,  // vendor is a POS vendor, exact device kind unstated
  POS_PERIPHERAL,      // e.g. Square Reader (peripheral, not a register)
};
enum PosSignal : uint32_t {
  POS_SIG_NONE = 0,
  POS_SIG_OUI24 = 1u << 0,        // MA-L 24-bit vendor OUI
  POS_SIG_OUI28 = 1u << 1,        // MA-M / partial 28-bit block (caveat)
  POS_SIG_PORT9100 = 1u << 2,     // CORROBORATION ONLY, never a verdict
  POS_SIG_EPOS = 1u << 3,         // CORROBORATION ONLY, never a verdict
  POS_SIG_SQUARE_BLE_NAME = 1u << 4,   // "Square Reader NNNN"
  POS_SIG_SQUARE_SERVER = 1u << 5,     // DNS/SNI/dest-IP to Square family
  POS_SIG_SQUARE_OUI = 1u << 6,        // 44:59:25 dedicated hardware
};
// One already-observed LAN host (M35/M282 census output). Ports,
// services, DNS names, SNI names and destination IPs are fields the
// LAN census already recorded -- this module never queries them.
struct PosLanHost {
  std::string mac;  // "AA:BB:CC:DD:EE:FF" (any case)
  std::vector<std::string> ips;
  std::vector<uint16_t> open_ports;       // as observed by LAN census
  std::vector<std::string> services;      // e.g. "epos" when already observed
  std::vector<std::string> dns_names;     // names this host was seen resolving
  std::vector<std::string> sni_names;     // TLS SNI destinations already captured
  std::vector<std::string> dest_ips;      // outbound destination IPs already seen
};
struct PosBleObs { std::string mac; std::string name; int8_t rssi = 0; };
// The collector's ONLY input type: a snapshot value. No callbacks, no
// handles, no network capability can be passed in.
struct PosSnapshot {
  uint32_t now_s = 0;
  std::vector<PosLanHost> hosts;
  std::vector<PosBleObs> ble;
};
struct PosPackEntry {
  bool is_28bit = false;
  uint32_t prefix = 0;  // 24-bit OUI, or 28-bit prefix (top 28 bits of MAC)
  std::string vendor; PosClass cls = POS_UNKNOWN;
  bool shared_allocation = false;  // 28-bit caveat
  bool square_dedicated = false;
};
std::vector<PosPackEntry> pos_pack_default();
// M57 pack text: lines "oui24|AABBCC|Vendor|class" or
// "oui28|AABBCCn|Vendor|class" ('#' comments; class in
// register|payment_terminal|receipt_printer|pos_device|peripheral).
// Returns entries accepted; malformed lines are skipped, never guessed.
std::size_t pos_pack_parse(const std::string &text, std::vector<PosPackEntry> &out);

struct PosClassification {
  std::string vendor; PosClass cls = POS_UNKNOWN; uint32_t signals = POS_SIG_NONE;
  bool pos_verdict = false;       // OUI-grade POS evidence fired
  bool corroboration_only = false;// only 9100/ePOS fired (NOT a verdict)
  bool square_indicated = false;
  std::string square_signal;      // "square_oui"|"square_ble_name"|"square_server"|""
  std::string caveat;             // e.g. 28-bit shared-allocation caveat
};
PosClassification pos_classify_host(const PosLanHost &h,
                                    const std::vector<PosPackEntry> &pack);
PosClassification pos_classify_host(const PosLanHost &h);  // default pack
bool pos_is_square_reader_name(const std::string &name);  // ^Square Reader [0-9]{4}$
bool pos_is_square_domain(const std::string &name);       // squareup.com family
bool pos_ip_in_square_ranges(const std::string &ip);      // Square published ranges
const char *pos_class_name(PosClass c);
std::string pos_signals_name(uint32_t signals);

struct PosRecord {
  std::string mac; std::vector<std::string> ips;
  std::string type;    // family format: pos class name / "square_reader" / "square_indicated"
  std::string vendor;  // "" when not honestly supported
  PosClass cls = POS_UNKNOWN; uint32_t signals = POS_SIG_NONE;
  bool pos_verdict = false; bool square_indicated = false;
  std::string square_signal; std::string caveat;
  uint32_t first_seen_s = 0, last_seen_s = 0; unsigned sightings = 0;
  std::string summary() const;  // "Square indicated (square_ble_name)" etc.
};
// Passive collector: consumes snapshots only, dedupes by MAC.
class PosCensusCollector {
 public:
  explicit PosCensusCollector(std::vector<PosPackEntry> pack = pos_pack_default())
      : pack_(std::move(pack)) {}
  // Returns number of NEW records created by this snapshot.
  std::size_t consume(const PosSnapshot &snap);
  const std::vector<PosRecord> &records() const { return records_; }
 private:
  std::vector<PosPackEntry> pack_; std::vector<PosRecord> records_;
  PosRecord *find(const std::string &mac);
};
// Census-diff (M54/M55 Tier-2 pattern): appeared/disappeared by MAC.
struct PosDiff { std::vector<std::string> appeared, disappeared; };
PosDiff pos_census_diff(const std::vector<PosRecord> &prev,
                        const std::vector<PosRecord> &curr);
void pos_summary(char *buf, std::size_t n, const std::vector<PosRecord> &recs);
// Home thing-screen render (FINAL CONSOLIDATION): summary of the live
// collector owned by blue_module, for the Blue -> Home -> Registers
// inline render (pos_census is a Blue return-stack screen, so the
// Home screen renders its summary instead of button-linking it).
void pos_census_home_summary(char *buf, std::size_t n);
