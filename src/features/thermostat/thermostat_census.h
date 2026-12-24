#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Thermostat Census (M680) — detection/classification ONLY.
// Spec: docs/ADOPTION-BRIEFS-2026-12-24.md, thermostat+garage code-prep
// brief (lane/thermostat-garage-prep @ 6c4970a). This engine classifies
// observations produced by the existing machinery — M149/M282 LAN
// census (mDNS + local-API surfaces), M74/M527 802.15.4 (Zigbee), and
// the BACnet/IP discovery path — it does not re-implement any of that
// machinery and has NO control API (control is M681, in
// thermostat_control.h).
//
// The four grounded classes, each code-read in the pooled sources:
//  1. HomeKit (HAP) thermostats — mDNS `_hap._tcp` accessory whose
//     service model carries the Thermostat service (short UUID 0x004A)
//     with its full required characteristic set, per aiohomekit
//     (Apache-2.0) model/services/data.py + model/characteristics/
//     data.py. Unpaired census = presence + service model only; the
//     make/model is taken only from the accessory-information fields
//     the accessory itself publishes in that model, never guessed.
//  2. Venstar ColorTouch — the local API surface itself is the
//     fingerprint: /query/info answered (model/firmware), per
//     venstar_colortouch (MIT) venstarcolortouch.py. A host that does
//     not answer /query/info is NOT claimed as a Venstar.
//  3. Zigbee thermostats — ZCL Thermostat cluster 0x0201 tell, per
//     zigpy (GPL-3.0) zcl/clusters/hvac.py `class Thermostat`
//     (cluster_id 0x0201). Rides the M74/M527 adapter path:
//     adapter-gated, grayed + general-words label when absent.
//  4. Commercial/building BACnet — Who-Is + ReadProperty of the Device
//     object, per bacnet-stack (GPL-2.0 w/ GCC exception) apps
//     whois/readprop/epics. "Thermostat" is claimed ONLY where the
//     device's own object list says so; any other BACnet device is
//     recorded as a building device with thermostat_claimed=false.
//     BACnet/IP = LAN; MS/TP = serial adapter-gated.
//
// NOT BUILT, named plainly (Confidence Rule — docs-only / not pooled):
//  - Heatcraft intelliGen, KE2 Therm: docs-only, no census class.
//  - Radio Thermostat / CT50-class local HTTP: NOT POOLED (attempted
//    clone did not exist); no class is claimed for it.
//  - Nest / Ecobee cloud / Honeywell Lyric cloud: cloud-only, no local
//    census class ships (Ecobee hardware is found via class 1, HAP).

enum ThermClass : uint8_t {
    THERM_NONE = 0,      // observation is not a thermostat (not recorded)
    THERM_HOMEKIT,       // HAP accessory, Thermostat service model complete
    THERM_VENSTAR,       // Venstar ColorTouch local API surface answered
    THERM_ZIGBEE,        // ZCL Thermostat cluster 0x0201 present
    THERM_BACNET,        // BACnet device whose object list says thermostat
    THERM_BACNET_DEVICE, // BACnet device, thermostat NOT claimed by its objects
};

enum ThermSection : uint8_t {
    TSECTION_HOME = 0,     // residential section of the Thermostat screen
    TSECTION_BUILDING = 1, // commercial/building section (BACnet)
};

enum ThermConfidence : uint8_t {
    TCONF_NONE = 0,
    TCONF_REPORTED,  // the device itself announced the signals
};

// --- Observations (values produced by existing machinery) ---

// One HAP accessory observation, as the mDNS/HAP census produces it:
// the accessory's service model reduced to short (16-bit) UUIDs.
struct HapThermObs {
    char id[40];            // stable census id (MAC string)
    char name[48];          // accessory name as published, "" if none
    char manufacturer[32];  // accessory-information model fields,
    char model[32];         //   "" when the accessory does not publish them
    uint16_t services[8];   // service short UUIDs announced (0x004A = Thermostat)
    std::size_t service_count;
    uint16_t thermostat_chars[12];  // characteristic short UUIDs on the
    std::size_t thermostat_char_count;  // Thermostat service (0 if no such service)
    int8_t rssi;            // 0 for wired hosts
};

// One Venstar probe result, as the LAN census produces it after the
// platform's /query/info + /query/sensors reads of a candidate host.
struct VenstarObs {
    char id[40];
    bool info_answered;     // /query/info returned a Venstar info object
    char model[24];         // "model" field of /query/info, "" if absent
    char firmware[16];      // firmware field, "" if absent
    bool sensors_answered;  // /query/sensors answered too
    int8_t rssi;
};

// One 802.15.4 endpoint observation, as M74/M527 produce it.
struct ZclThermObs {
    char id[40];
    uint16_t clusters[8];  // ZCL server cluster ids announced
    std::size_t cluster_count;
    int8_t rssi;
};

enum BacnetTransport : uint8_t {
    BACNET_IP = 0,   // BACnet/IP on the LAN
    BACNET_MSTP = 1, // MS/TP over a serial adapter (adapter-gated)
};

// One BACnet device observation, as the Who-Is + Device-object read
// produces it (bacnet-stack whois/readprop/epics model).
struct BacnetObs {
    char id[40];
    uint32_t device_instance;   // Device object instance
    char vendor_name[32];       // Device object vendor-name, "" if unread
    char model_name[32];        // Device object model-name, "" if unread
    bool object_list_says_thermostat;  // the device's OWN object list
                                       // carries a thermostat object
    uint8_t transport;  // BacnetTransport
    int8_t rssi;
};

struct ThermRecord {
    uint8_t therm_class;  // ThermClass
    uint8_t section;      // ThermSection
    char id[40];
    char make_model[48];   // "" -> class-level label only, never a guess
    char identifier[40];   // serial / device instance as published, "" if none
    uint8_t confidence;    // ThermConfidence
    bool thermostat_claimed;  // false for THERM_BACNET_DEVICE records
    uint8_t transport;     // BacnetTransport (BACnet classes only)
    int8_t rssi;
    uint32_t first_seen_s;
    uint32_t last_seen_s;
};

const char *therm_class_name(uint8_t therm_class);
const char *therm_section_name(uint8_t section);
const char *thermostat_limit_text();  // honest limits, shown on the screen

ThermRecord thermostat_classify_hap(const HapThermObs &obs, uint32_t now_s);
ThermRecord thermostat_classify_venstar(const VenstarObs &obs, uint32_t now_s);
ThermRecord thermostat_classify_zcl(const ZclThermObs &obs, uint32_t now_s);
ThermRecord thermostat_classify_bacnet(const BacnetObs &obs, uint32_t now_s);

// HAP Thermostat service model (aiohomekit data.py): service short
// UUID and the required characteristic short UUIDs a census record
// must show before the class is claimed.
constexpr uint16_t kHapThermostatService = 0x004A;
bool hap_thermostat_service_complete(const HapThermObs &obs);

// ZCL Thermostat cluster tell (zigpy hvac.py Thermostat.cluster_id).
constexpr uint16_t kZclThermostatCluster = 0x0201;

// --- Adapter gates (Adapter Detection & Gray-Out Rule) ---
// A gated sub-channel stays visible but grayed when its adapter is
// absent, labeled in general words only (never a model/part number).
struct ThermostatGate {
    bool zigbee_enabled;   // 802.15.4 census + ZCL control path
    bool zigbee_grayed;
    char zigbee_label[48];   // "" when enabled
    bool bacnet_mstp_enabled;  // MS/TP census + control path
    bool bacnet_mstp_grayed;
    char bacnet_mstp_label[48];  // "" when enabled
    bool bacnet_ip_enabled;      // BACnet/IP is LAN: always enabled
};
ThermostatGate thermostat_gate(bool zigbee_adapter_present,
                               bool mstp_adapter_present);

// --- Census store + snapshot diff (M54/M680 census family format) ---
constexpr std::size_t kThermostatCensusMax = 64;

struct ThermostatCensus {
    ThermRecord records[kThermostatCensusMax];
    std::size_t count;
};

// Add or refresh (by id). Returns false when full or class==THERM_NONE.
bool thermostat_census_add(ThermostatCensus &census, const ThermRecord &rec);
const ThermRecord *thermostat_census_find(const ThermostatCensus &census,
                                          const char *id);

struct ThermostatDiff {
    std::vector<std::string> appeared;
    std::vector<std::string> disappeared;
    std::vector<std::string> changed;  // same id, class/section moved
};
ThermostatDiff thermostat_census_diff(const ThermostatCensus &before,
                                      const ThermostatCensus &after);
