#include "features/lighting/lighting_control.h"

#include <cstdio>
#include <cstring>

namespace {

void put_u16le(uint8_t *p, uint16_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFF);
    p[1] = static_cast<uint8_t>(v >> 8);
}
void put_u32le(uint8_t *p, uint32_t v) {
    p[0] = static_cast<uint8_t>(v & 0xFF);
    p[1] = static_cast<uint8_t>((v >> 8) & 0xFF);
    p[2] = static_cast<uint8_t>((v >> 16) & 0xFF);
    p[3] = static_cast<uint8_t>(v >> 24);
}

uint16_t kelvin_to_mired(uint16_t kelvin) {
    if (kelvin == 0) return 0;
    uint32_t m = 1000000u / kelvin;
    if (m < 153) m = 153;   // phue model: ct range 154..500, clamped
    if (m > 500) m = 500;
    return static_cast<uint16_t>(m);
}

// LIFX frame per lifxlan message.py: 36-byte header — size u16,
// protocol 1024 in the flags word (origin/tagged/addressable bits +
// protocol 1024), source u32, target u64, reserved u48, flags byte
// (ack/resp bits), sequence u8, reserved u64, type u16, reserved u16.
std::size_t lifx_header(uint8_t *f, uint32_t source, uint8_t seq,
                        uint16_t type, std::size_t payload_len) {
    std::memset(f, 0, 36);
    put_u16le(f + 0, static_cast<uint16_t>(36 + payload_len));
    put_u16le(f + 2, 1024 | (1u << 13));  // protocol + addressable
    put_u32le(f + 4, source);
    // target left 0 = broadcast (unicast target is the platform's
    // socket concern; the census id maps to it outside this engine)
    f[22] = 0x02;  // ack_required
    f[23] = seq;
    put_u16le(f + 32, type);
    return 36;
}

bool close_pct(uint8_t a, uint8_t b) {
    int d = static_cast<int>(a) - static_cast<int>(b);
    return d >= -2 && d <= 2;
}

}  // namespace

LightCommand lighting_build_hue(const char *token, const char *light_id,
                                const LightState &want) {
    LightCommand c{};
    c.channel = CH_HUE;
    std::snprintf(c.method, sizeof(c.method), "PUT");
    std::snprintf(c.path, sizeof(c.path), "/api/%s/lights/%s/state",
                  token != nullptr ? token : "", light_id);
    // phue set_light model: bri is 1..254 (0 is not a valid "on"
    // brightness); ct is mireds.
    unsigned bri = (static_cast<unsigned>(want.brightness_pct) * 254) / 100;
    if (want.on && bri == 0) bri = 1;
    if (want.kelvin > 0) {
        std::snprintf(c.body, sizeof(c.body),
                      "{\"on\":%s,\"bri\":%u,\"ct\":%u}",
                      want.on ? "true" : "false", bri,
                      kelvin_to_mired(want.kelvin));
    } else {
        std::snprintf(c.body, sizeof(c.body), "{\"on\":%s,\"bri\":%u}",
                      want.on ? "true" : "false", bri);
    }
    return c;
}

LightCommand lighting_build_lifx_power(uint32_t source_id, uint8_t seq,
                                       bool on) {
    LightCommand c{};
    c.channel = CH_LIFX;
    std::size_t h = lifx_header(c.frame, source_id, seq, 117, 6);
    put_u16le(c.frame + h, on ? 65535 : 0);  // lifxlan set_power levels
    put_u32le(c.frame + h + 2, 0);           // duration ms
    c.frame_len = h + 6;
    return c;
}

LightCommand lighting_build_lifx_color(uint32_t source_id, uint8_t seq,
                                       uint16_t hue16, uint16_t sat16,
                                       uint16_t bri16, uint16_t kelvin,
                                       uint32_t duration_ms) {
    LightCommand c{};
    c.channel = CH_LIFX;
    std::size_t h = lifx_header(c.frame, source_id, seq, 102, 13);
    c.frame[h] = 0;  // reserved
    put_u16le(c.frame + h + 1, hue16);
    put_u16le(c.frame + h + 3, sat16);
    put_u16le(c.frame + h + 5, bri16);
    put_u16le(c.frame + h + 7, kelvin);
    put_u32le(c.frame + h + 9, duration_ms);
    c.frame_len = h + 13;
    return c;
}

LightCommand lighting_build_zcl_onoff(bool on) {
    LightCommand c{};
    c.channel = CH_ZIGBEE;
    c.zcl_cluster = 0x0006;
    c.zcl_command = on ? 0x01 : 0x00;  // zigpy OnOff: off 0x00, on 0x01
    c.frame[0] = c.zcl_command;
    c.frame_len = 1;
    return c;
}

LightCommand lighting_build_zcl_level(uint8_t brightness_pct) {
    LightCommand c{};
    c.channel = CH_ZIGBEE;
    c.zcl_cluster = 0x0008;
    c.zcl_command = 0x04;  // move_to_level_with_on_off
    unsigned level = (static_cast<unsigned>(brightness_pct) * 254) / 100;
    c.frame[0] = static_cast<uint8_t>(level);
    put_u16le(c.frame + 1, 0);  // transition time, 1/10s
    c.frame_len = 3;
    return c;
}

LightCommand lighting_build_zcl_colortemp(uint16_t kelvin) {
    LightCommand c{};
    c.channel = CH_ZIGBEE;
    c.zcl_cluster = 0x0300;
    c.zcl_command = 0x0A;  // move_to_color_temp (zigpy Color defs)
    put_u16le(c.frame, kelvin_to_mired(kelvin));
    put_u16le(c.frame + 2, 0);  // transition time
    c.frame_len = 4;
    return c;
}

LightCommand lighting_build_mesh_onoff(bool on, uint8_t tid) {
    LightCommand c{};
    c.channel = CH_BLE_MESH;
    c.mesh_opcode = 0x8202;  // OP_GEN_ONOFF_SET (mynewt-nimble mesh_priv.h)
    c.frame[0] = on ? 1 : 0;
    c.frame[1] = tid;
    c.frame_len = 2;
    return c;
}

LightCommand lighting_build_mesh_level(uint8_t brightness_pct, uint8_t tid) {
    LightCommand c{};
    c.channel = CH_BLE_MESH;
    c.mesh_opcode = 0x8206;  // OP_GEN_LEVEL_SET
    // Generic Level is int16, -32768..32767 mapped over 0..100%.
    int32_t level = (static_cast<int32_t>(brightness_pct) * 65535) / 100 - 32768;
    put_u16le(c.frame, static_cast<uint16_t>(static_cast<int16_t>(level)));
    c.frame[2] = tid;
    c.frame_len = 3;
    return c;
}

LightResult lighting_mesh_lightness_not_built() { return LC_ERR_NOT_BUILT; }

LightingControlGate lighting_control_gate(bool adapter_present) {
    LightingGate g = lighting_gate(adapter_present);
    LightingControlGate out{};
    out.zigbee_enabled = g.zigbee_channel_enabled;
    out.zigbee_grayed = g.zigbee_channel_grayed;
    std::snprintf(out.label, sizeof(out.label), "%s", g.label);
    return out;
}

LightResult lighting_control_apply(const LightingCensus &own_census,
                                   const char *target_id,
                                   const LightState &want,
                                   const LightingCredentials &creds,
                                   bool adapter_present,
                                   const LightingTransport &transport) {
    // SCOPE: targets come from the user's own M675 census only.
    const LightRecord *target = lighting_census_find(own_census, target_id);
    if (target == nullptr) return LC_ERR_NOT_IN_CENSUS;
    if (transport.send == nullptr || transport.read_state == nullptr)
        return LC_FAILED_SEND;

    LightCommand cmd{};
    switch (target->light_class) {
        case LIGHT_HUB: {  // Hue bridge: drive via its bridge channel
            if (!creds.has_hue_token) return LC_ERR_NO_CREDENTIAL;
            // Token value never enters this engine (presence seam
            // only): the platform transport substitutes the stored
            // bridge token into the path's token slot before sending.
            cmd = lighting_build_hue("", target->id, want);
            break;
        }
        case LIGHT_WIFI_BULB:
            cmd = lighting_build_lifx_power(0x4C465800u, 0, want.on);
            break;
        case LIGHT_ZIGBEE: {
            if (!adapter_present) return LC_ERR_ADAPTER_ABSENT;
            if (!creds.has_zigbee_network_key) return LC_ERR_NO_CREDENTIAL;
            cmd = want.brightness_pct > 0 && want.on
                      ? lighting_build_zcl_level(want.brightness_pct)
                      : lighting_build_zcl_onoff(want.on);
            break;
        }
        case LIGHT_BLE_CANDIDATE: {
            if (!creds.has_mesh_appkey) return LC_ERR_NO_CREDENTIAL;
            cmd = lighting_build_mesh_onoff(want.on, 0);
            break;
        }
        default:
            return LC_ERR_BAD_TARGET;  // gateways: hosts, not fixtures
    }

    if (!transport.send(*target, cmd)) return LC_FAILED_SEND;

    // VERIFY BY READ-BACK: never report applied on the write alone.
    LightState got{};
    if (!transport.read_state(*target, got)) return LC_FAILED_READBACK;
    if (got.on != want.on) return LC_FAILED_READBACK;
    if (want.on && want.brightness_pct > 0 &&
        target->light_class != LIGHT_BLE_CANDIDATE &&
        !close_pct(got.brightness_pct, want.brightness_pct))
        return LC_FAILED_READBACK;
    return LC_APPLIED;
}
