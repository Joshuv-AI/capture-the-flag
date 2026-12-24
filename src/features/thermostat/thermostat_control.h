#pragma once

#include <cstddef>
#include <cstdint>

#include "features/thermostat/thermostat_census.h"

// Thermostat Control (M681) — control of the user's OWN thermostats,
// local channels only. Spec: docs/ADOPTION-BRIEFS-2026-12-24.md
// (lane/thermostat-garage-prep @ 6c4970a, M681 section).
//
// SCOPE, enforced in code (not just stated):
//  - Targets come ONLY from the M680 census: apply() refuses any
//    target id that is not a census record (TC_ERR_NOT_IN_CENSUS),
//    and refuses a BACnet building device whose own object list did
//    not claim a thermostat (TC_ERR_BAD_TARGET).
//  - Bounds are read from the device, never hard-coded: when the
//    device has published bounds (ThermDeviceInfo.bounds_known) a
//    write outside them is refused (TC_ERR_OUT_OF_BOUNDS); when it
//    has not, no limit is invented.
//  - Every write is VERIFIED BY READ-BACK: apply() reads the state
//    back and compares. A write that does not read back as applied
//    returns TC_FAILED_READBACK and is never shown as applied.
//  - BACnet writes are never blind: the writable object/property must
//    have been read live from the device first (BacnetReadProof for
//    THIS device and target), or the write is refused
//    (TC_ERR_TARGET_NOT_READ).
//
// Channel models are original implementations from the pooled
// sources' documented models (no upstream code copied):
//  - Venstar local REST per venstar_colortouch (MIT): POST /control,
//    form body. The pooled code's legal-operation rules are enforced:
//    fan alone; heattemp+cooltemp together; a mode write MUST also
//    carry heattemp+cooltemp; in auto mode heattemp+setpointdelta
//    must not exceed cooltemp. Posture: the local API is
//    unauthenticated plaintext HTTP by default (optional PIN/digest
//    where the device is configured for it — credential seam below).
//  - HomeKit HAP per aiohomekit (Apache-2.0) + ecobee-local (MIT,
//    Ecobee over HAP application proof): writes on the Thermostat
//    service characteristics — TargetHeatingCoolingState 0x0033,
//    TargetTemperature 0x0035, HeatingThresholdTemperature 0x0012,
//    CoolingThresholdTemperature 0x000D. Limits surfaced honestly
//    (thermostat_hap_limits_text()): single-controller pairing (pair
//    here unpairs Apple Home), no scheduling over HAP except
//    characteristics the thermostat itself publishes. The Thermostat
//    service publishes NO fan characteristic in this model, so a fan
//    write on this channel is TC_ERR_UNSUPPORTED_ON_CHANNEL, never
//    faked. Pairing is a pair-once seam: apply() refuses an unpaired
//    target (TC_ERR_NOT_PAIRED); the on-device setup code is entered
//    by the user on the thermostat, never stored here.
//  - Zigbee ZCL Thermostat 0x0201 per zigpy (GPL-3.0) hvac.py
//    attribute access flags: occupied_cooling_setpoint 0x0011 (rws),
//    occupied_heating_setpoint 0x0012 (rws), system_mode 0x001C
//    (rws); setpoints are int16 hundredths of a degree C (ZCL type
//    0x29), system_mode is enum8 (ZCL type 0x30). Own Zigbee
//    network/key only (M677 rule) and adapter-gated. Fan is the Fan
//    Control cluster 0x0202, NOT the Thermostat cluster — not part
//    of this channel, TC_ERR_UNSUPPORTED_ON_CHANNEL.
//  - BACnet per bacnet-stack (GPL-2.0 w/ GCC exception) apps
//    writeprop/readprop: WriteProperty on the target read live from
//    the device first (see above). BACnet/IP = LAN; MS/TP is
//    adapter-gated.
//
// NOT BUILT, named plainly (thermostat_not_built()): Nest SDM API,
// Ecobee vendor cloud API, Honeywell/Resideo Lyric cloud API
// (REFERENCE-ONLY — no cloud path ships); Heatcraft intelliGen, KE2
// Therm (DOCS-ONLY); Radio Thermostat local HTTP (NOT POOLED).

enum ThermChannel : uint8_t {
    TCH_VENSTAR = 0,
    TCH_HOMEKIT,
    TCH_ZIGBEE,
    TCH_BACNET,
};

enum ThermResult : uint8_t {
    TC_APPLIED = 0,         // written AND read back as applied (or: built)
    TC_FAILED_READBACK,     // written, read-back disagrees — NOT applied
    TC_FAILED_SEND,
    TC_ERR_NOT_IN_CENSUS,   // scope refusal: not the user's own census
    TC_ERR_BAD_TARGET,      // census record has no thermostat control channel
    TC_ERR_NOT_PAIRED,      // HomeKit pair-once seam not filled
    TC_ERR_NO_CREDENTIAL,   // channel credential seam not filled
    TC_ERR_ADAPTER_ABSENT,  // gated adapter missing (channel grayed)
    TC_ERR_TARGET_NOT_READ, // BACnet: target object not read live first
    TC_ERR_OUT_OF_BOUNDS,   // outside the device's own published bounds
    TC_ERR_SETPOINTS_REQUIRED,  // channel rule needs setpoints we do not have
    TC_ERR_DELTA,           // Venstar auto-mode setpoint-delta rule violated
    TC_ERR_UNSUPPORTED_ON_CHANNEL,  // e.g. fan over HAP Thermostat / ZCL 0x0201
    TC_ERR_NOT_BUILT,       // named not-built path (see header)
};

enum ThermMode : uint8_t {
    TMODE_OFF = 0,
    TMODE_HEAT = 1,
    TMODE_COOL = 2,
    TMODE_AUTO = 3,
    TMODE_FAN_ONLY = 4,
    TMODE_EMERGENCY_HEAT = 5,
};

enum ThermFan : uint8_t { TFAN_AUTO = 0, TFAN_ON = 1 };

// Canonical state: setpoints in hundredths of a degree Celsius
// (the ZCL native unit; other channels convert at build time).
struct ThermState {
    bool has_mode;
    uint8_t mode;  // ThermMode
    bool has_heat;
    int16_t heat_centi_c;
    bool has_cool;
    int16_t cool_centi_c;
    bool has_fan;
    uint8_t fan;  // ThermFan
};

// Facts read live from the target device (never hard-coded here).
struct ThermDeviceInfo {
    // Venstar: device temp units as /query/info reports them, and the
    // auto-mode setpoint delta as the device states it (0 = unstated,
    // delta rule then cannot be enforced and is not invented).
    bool venstar_units_fahrenheit;
    int16_t venstar_setpoint_delta_centi_c;
    bool venstar_requires_auth;  // device answers 401 without PIN/digest
    // Device-published setpoint bounds (ZCL attrs 0x0015..0x0018,
    // Venstar sp_min/sp_max, HAP min/max where published).
    bool bounds_known;
    int16_t min_heat_centi_c;
    int16_t max_heat_centi_c;
    int16_t min_cool_centi_c;
    int16_t max_cool_centi_c;
};

// Credential seams. Values live in platform credential storage; this
// engine only checks presence, never stores or logs the values.
struct ThermostatCredentials {
    bool has_hap_pairing;         // pair-once completed for the target
    bool has_zigbee_network_key;  // the user's own network key
    bool has_venstar_auth;        // PIN/digest, only where configured
};

// One HAP characteristic write (aiohomekit put_characteristics model).
struct HapWrite {
    uint16_t char_type;  // characteristic short UUID
    char value[24];      // value as decimal text ("1", "21.5")
};

// One ZCL Write Attributes entry (zigpy Thermostat cluster model).
struct ZclWrite {
    uint16_t cluster;    // 0x0201
    uint16_t attr;       // attribute id
    uint8_t data_type;   // ZCL type: 0x29 int16, 0x30 enum8
    uint8_t bytes[2];    // little-endian payload
    std::size_t len;
};

// BACnet object/property address (bacnet-stack model: object type +
// instance + property identifier; present-value is property 85).
struct BacnetTarget {
    uint16_t object_type;
    uint32_t object_instance;
    uint32_t property_id;
};
constexpr uint32_t kBacnetPresentValue = 85;

// Proof that a BACnet target was read live from THIS device before
// any write is offered (M678 data-table discipline).
struct BacnetReadProof {
    bool read_done;
    char device_id[40];  // census id the read came from
    BacnetTarget target;
    double current_value;
};

// A fully-built channel command (pure, host-testable).
struct ThermCommand {
    uint8_t channel;  // ThermChannel
    // Venstar: HTTP method + path + form body (POST /control).
    char method[8];
    char path[32];
    char body[160];
    // HomeKit: characteristic writes.
    HapWrite hap[4];
    std::size_t hap_count;
    // Zigbee: attribute writes on cluster 0x0201.
    ZclWrite zcl[3];
    std::size_t zcl_count;
    // BACnet: WriteProperty target + value.
    BacnetTarget bacnet_target;
    double bacnet_value;
};

// Transport seam: the platform binds real sockets/radios; host tests
// bind fakes (including a lying device). send() transmits a built
// command to the census target; read_state() reads its state back;
// bacnet_read_property() reads one BACnet property back.
struct ThermostatTransport {
    bool (*send)(const ThermRecord &target, const ThermCommand &cmd);
    bool (*read_state)(const ThermRecord &target, ThermState &out);
    bool (*bacnet_read_property)(const ThermRecord &target,
                                 const BacnetTarget &t, double &out);
};

const char *therm_result_name(uint8_t result);
const char *thermostat_hap_limits_text();  // shown on the screen

// Channel for a census record; false when the record has none
// (THERM_NONE / THERM_BACNET_DEVICE).
bool thermostat_channel_for_record(const ThermRecord &rec, uint8_t &channel);

// --- Command builders (pure; TC_APPLIED means "built") ---
// Venstar may build TWO commands (a fan write is a separate legal
// operation from a mode/setpoint write in the pooled model).
ThermResult thermostat_build_venstar(const ThermState &want,
                                     const ThermState &current,
                                     const ThermDeviceInfo &info,
                                     ThermCommand *cmds, std::size_t max_cmds,
                                     std::size_t &count);
ThermResult thermostat_build_homekit(const ThermState &want,
                                     const ThermState &current,
                                     ThermCommand &out);
ThermResult thermostat_build_zigbee(const ThermState &want, ThermCommand &out);
ThermResult thermostat_build_bacnet(const BacnetReadProof &proof, double value,
                                    ThermCommand &out);

// --- Named not-built paths (always TC_ERR_NOT_BUILT) ---
enum ThermNotBuilt : uint8_t {
    TNB_NEST_SDM = 0,     // REFERENCE-ONLY: vendor cloud, no local API
    TNB_ECOBEE_CLOUD,     // REFERENCE-ONLY: cloud (local path is HAP)
    TNB_LYRIC_CLOUD,      // REFERENCE-ONLY: Honeywell/Resideo cloud
    TNB_INTELLIGEN,       // DOCS-ONLY: published maps, zero code
    TNB_KE2_THERM,        // DOCS-ONLY: no map, no code
    TNB_RADIO_THERMOSTAT, // NOT POOLED: no verified code-level source
};
const char *thermostat_not_built_name(uint8_t which);
ThermResult thermostat_not_built(uint8_t which);

// The one entry point. Scope + pairing/credential + adapter + bounds
// checks run before any send; BACnet additionally requires the live
// read proof; read-back verification runs after every send.
ThermResult thermostat_control_apply(
    const ThermostatCensus &own_census, const char *target_id,
    const ThermState &want, const ThermState &current,
    const ThermDeviceInfo &info, const BacnetReadProof *proof,
    double bacnet_value, const ThermostatCredentials &creds,
    bool zigbee_adapter_present, bool mstp_adapter_present,
    const ThermostatTransport &transport);
