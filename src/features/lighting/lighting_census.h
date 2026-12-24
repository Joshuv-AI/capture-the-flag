#pragma once

#include <cstddef>
#include <cstdint>

// Lighting Census (M675) — detection/classification ONLY.
// Spec: lane/lighting-detection-spec @ ca1cb01 (docs/PARITY-MATRIX.md
// M675 row). This engine classifies observations produced by the
// existing machinery — M149 ARP + M282 mDNS/SSDP/banner (LAN hosts),
// M5/M135 BLE advertisements, M74/M527 802.15.4 (Zigbee/Thread) — it
// does not re-implement any of that machinery and has NO transmit or
// control API (control is M677, in lighting_control.h).
//
// Grounding rules carried from the spec:
//  - LAN bridges/gateways/Wi-Fi bulbs are LAN hosts, classified by
//    hostname / mDNS / SSDP fingerprints (the DOOR-SIGNATURES.md hub
//    pattern). A hubbed system's HUB is the network-visible device;
//    its lights are INFERRED (confidence "probable"), never reported
//    as directly seen.
//  - Zigbee/Thread tell: ZCL Level Control cluster 0x0008 presence
//    (with On/Off 0x0006) is the standards-level "this is a light"
//    tell, the same pattern as the Door Lock cluster 0x0101 tell.
//    On/Off alone is NOT enough (switches/plugs carry it too) and is
//    not claimed as a light.
//  - BLE vendor fingerprints are NOT built: no lighting code was in
//    the sources pool, so vendor service-UUID / manufacturer-data
//    tables would be invented. BLE adverts classify class-level
//    only; the vendor seam (lighting_ble_vendor_hint) returns none.
//    Pack research item on the M57 pipe.
//  - DALI fixtures are NOT claimed: DALI is a wired bus, a fixture
//    emits nothing hearable. A DALI *gateway* is detectable only as
//    a class-(1) LAN host, and is recorded as a gateway, never as
//    fixtures.
//  - HONEST LIMIT: a dumb fixture (no radio, no network presence) is
//    UNDETECTABLE. lighting_limit_text() states it on the screen.

enum LightClass : uint8_t {
    LIGHT_NONE = 0,        // observation is not lighting (not recorded)
    LIGHT_HUB,             // bridge/gateway: lights inferred through it
    LIGHT_WIFI_BULB,       // direct Wi-Fi bulb / fixture (LAN host)
    LIGHT_GATEWAY,         // commercial gateway/controller as LAN host
    LIGHT_ZIGBEE,          // Zigbee/Thread light (cluster tell)
    LIGHT_BLE_CANDIDATE,   // BLE advertiser, class-level only
};

enum LightConfidence : uint8_t {
    LCONF_NONE = 0,
    LCONF_INFERRED,  // "probable" — inferred through a hub
    LCONF_REPORTED,  // the device itself announced the signals
};

// One LAN host observation, as M149/M282 produce it.
struct LanLightObs {
    char id[40];          // stable census id (MAC string)
    char hostname[48];
    char mdns_service[32];  // e.g. "_hue._tcp", "" if none seen
    char ssdp_model[48];    // SSDP/UPnP modelDescription, "" if none
    int8_t rssi;            // 0 for wired hosts
};

// One BLE advertisement observation, as M5/M135 produce it. Vendor
// fields are deliberately absent: see the header note.
struct BleLightObs {
    char id[40];
    char name[32];
    bool mesh_like;  // advert carries mesh-provisioning shape (class-level)
    int8_t rssi;
};

// One 802.15.4 endpoint observation, as M74/M527 produce it.
struct ZclLightObs {
    char id[40];
    uint16_t clusters[8];  // ZCL server cluster ids announced
    std::size_t cluster_count;
    int8_t rssi;
};

struct LightRecord {
    uint8_t light_class;  // LightClass
    char id[40];
    char make_model[40];  // "" -> class-level label only, never a guess
    uint8_t confidence;   // LightConfidence
    bool via_hub;         // lights inferred through a hub record
    bool fixtures_claimed;  // false for gateways (DALI): hosts only
    int8_t rssi;
    uint32_t first_seen_s;
    uint32_t last_seen_s;
};

const char *light_class_name(uint8_t light_class);
const char *light_confidence_name(uint8_t confidence);
const char *lighting_limit_text();  // honest dumb-fixture limit

LightRecord lighting_classify_lan(const LanLightObs &obs, uint32_t now_s);
LightRecord lighting_classify_ble(const BleLightObs &obs, uint32_t now_s);
// Vendor BLE fingerprint seam: NOT built (ungrounded, see header).
// Always returns false / writes nothing; pack research item.
bool lighting_ble_vendor_hint(const BleLightObs &obs, char *make_model,
                              std::size_t n);
LightRecord lighting_classify_zcl(const ZclLightObs &obs, uint32_t now_s);

// --- 802.15.4 channel gate (Adapter Detection & Gray-Out Rule) ---
// When the adapter is absent the Zigbee/Thread sub-channel stays
// visible but grayed, labeled in general words only.
struct LightingGate {
    bool adapter_present;
    bool zigbee_channel_enabled;  // false when adapter absent
    bool zigbee_channel_grayed;   // true when adapter absent
    char label[48];               // "" when enabled
};
LightingGate lighting_gate(bool adapter_present);

// --- Census store + snapshot diff (M35/M54 census format) ---
constexpr std::size_t kLightingCensusMax = 64;

struct LightingCensus {
    LightRecord records[kLightingCensusMax];
    std::size_t count;
};

// Add or refresh (by id). Returns false when full or class==LIGHT_NONE.
bool lighting_census_add(LightingCensus &census, const LightRecord &rec);
const LightRecord *lighting_census_find(const LightingCensus &census,
                                        const char *id);

struct LightingDiff {
    int added;
    int removed;
    int changed;  // same id, class/confidence/last-seen moved
};
// Census-diff logging seam (platform log sink; M58-family pattern).
// The platform binds a sink; unbound = diffs computed but not logged.
using LightingLogFn = void (*)(const char *line);
void lighting_set_log_sink(LightingLogFn fn);
LightingDiff lighting_census_diff(const LightingCensus &before,
                                  const LightingCensus &after);
