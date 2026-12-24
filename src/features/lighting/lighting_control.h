#pragma once

#include <cstddef>
#include <cstdint>

#include "features/lighting/lighting_census.h"

// Lighting Control (M677) — control of the user's OWN lights only.
// Spec: lane/lighting-control-spec @ 590e35f (docs/PARITY-MATRIX.md
// M677 row); nav re-homed by lane/nav-home-category @ 120624b to
// Red -> Home -> Lights.
//
// SCOPE, enforced in code (not just stated):
//  - Targets come ONLY from the M675 census of the user's own
//    network: lighting_control_apply() refuses any target id that is
//    not a census record (LC_ERR_NOT_IN_CENSUS).
//  - Every write is credentialed where the channel has a credential:
//    Hue bridge token, Zigbee network key, BLE Mesh AppKey (seams in
//    LightingCredentials). LIFX LAN has no credential by design of
//    the pooled lifxlan model — being on the user's own LAN plus the
//    census scope check is its gate.
//  - Every write is VERIFIED BY READ-BACK: the transport reads the
//    state back and apply() compares. A write that does not read
//    back as applied returns LC_FAILED_READBACK and is never shown
//    as applied.
//
// Channel models are original implementations from the pooled
// sources' documented models (no upstream code copied):
//  - Hue local bridge REST per phue (MIT): Bridge.set_light ->
//    PUT /api/<token>/lights/<id>/state {on, bri 1..254, ct mired}.
//  - LIFX LAN UDP per lifxlan (MIT): 36-byte header, protocol 1024,
//    LightSetColor=102, LightGetPower=116, LightSetPower=117;
//    power level 0/65535, HSBK fields uint16.
//  - Zigbee ZCL per zigpy (GPL-3.0) cluster definitions: OnOff
//    0x0006 (off 0x00 / on 0x01), Level Control 0x0008
//    (move_to_level_with_on_off 0x04), Color Control 0x0300
//    (move_to_color_temp 0x0A, mireds). Sent over the M74/M527
//    adapter path — adapter-gated, grayed when absent.
//  - BLE Mesh per mynewt-nimble (Apache-2.0) model_cli.c: Generic
//    OnOff Set opcode 0x8202, Generic Level Set opcode 0x8206.
// NOT BUILT, named plainly (no pooled client code):
//  - BLE Mesh Light Lightness / CTL / HSL clients -> LC_ERR_NOT_BUILT.
//  - Direct vendor BLE (non-mesh) bulb control, DALI direct control,
//    Lutron Clear Connect direct control — no source, not claimed.

enum LightChannel : uint8_t {
    CH_HUE = 0,
    CH_LIFX,
    CH_ZIGBEE,
    CH_BLE_MESH,
};

enum LightResult : uint8_t {
    LC_APPLIED = 0,        // written AND read back as applied
    LC_FAILED_READBACK,    // written, read-back disagrees — NOT applied
    LC_FAILED_SEND,
    LC_ERR_NOT_IN_CENSUS,  // scope refusal: not the user's own census
    LC_ERR_NO_CREDENTIAL,  // channel credential seam not filled
    LC_ERR_ADAPTER_ABSENT, // Zigbee adapter missing (channel grayed)
    LC_ERR_NOT_BUILT,      // named not-built channel/model (see header)
    LC_ERR_BAD_TARGET,     // census record has no control channel
};

struct LightState {
    bool on;
    uint8_t brightness_pct;  // 0..100
    uint16_t kelvin;         // 0 = unset / channel does not carry it
};

// Credential seams. Values live in platform credential storage; this
// engine only checks presence, never stores or logs the values.
struct LightingCredentials {
    bool has_hue_token;
    bool has_zigbee_network_key;
    bool has_mesh_appkey;
};

// A fully-built channel command (pure, host-testable).
struct LightCommand {
    uint8_t channel;  // LightChannel
    // Hue: HTTP method + path + JSON body.
    char method[8];
    char path[96];
    char body[96];
    // LIFX / ZCL / BLE Mesh: raw frame bytes.
    uint8_t frame[64];
    std::size_t frame_len;
    uint16_t zcl_cluster;  // ZCL only
    uint8_t zcl_command;   // ZCL only
    uint16_t mesh_opcode;  // BLE Mesh only
};

// Transport seam: the platform binds real sockets/radios; host tests
// bind fakes (including a lying device). send() transmits a built
// command to the census target; read_state() reads its state back.
struct LightingTransport {
    bool (*send)(const LightRecord &target, const LightCommand &cmd);
    bool (*read_state)(const LightRecord &target, LightState &out);
};

LightCommand lighting_build_hue(const char *token, const char *light_id,
                                const LightState &want);
LightCommand lighting_build_lifx_power(uint32_t source_id, uint8_t seq,
                                       bool on);
LightCommand lighting_build_lifx_color(uint32_t source_id, uint8_t seq,
                                       uint16_t hue16, uint16_t sat16,
                                       uint16_t bri16, uint16_t kelvin,
                                       uint32_t duration_ms);
LightCommand lighting_build_zcl_onoff(bool on);
LightCommand lighting_build_zcl_level(uint8_t brightness_pct);
LightCommand lighting_build_zcl_colortemp(uint16_t kelvin);
LightCommand lighting_build_mesh_onoff(bool on, uint8_t tid);
LightCommand lighting_build_mesh_level(uint8_t brightness_pct, uint8_t tid);
// Named not-built: Lightness/CTL/HSL mesh clients have no pooled
// client code. Returns LC_ERR_NOT_BUILT, always.
LightResult lighting_mesh_lightness_not_built();

// Channel gate for the control screen (same gray-out rule as M675).
struct LightingControlGate {
    bool zigbee_enabled;
    bool zigbee_grayed;
    char label[48];
};
LightingControlGate lighting_control_gate(bool adapter_present);

// The one entry point. Scope + credential + adapter checks run
// before any send; read-back verification runs after.
LightResult lighting_control_apply(const LightingCensus &own_census,
                                   const char *target_id,
                                   const LightState &want,
                                   const LightingCredentials &creds,
                                   bool adapter_present,
                                   const LightingTransport &transport);
