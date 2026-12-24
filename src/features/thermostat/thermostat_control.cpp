#include "features/thermostat/thermostat_control.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

// Format a temperature the way the Venstar form body carries it:
// the pooled client urlencodes round(x, 2) — up to two decimals,
// trailing zeros trimmed ("72", "72.5", "21.25").
void fmt_temp(char *buf, std::size_t n, double v) {
    std::snprintf(buf, n, "%.2f", v);
    std::size_t len = std::strlen(buf);
    while (len > 0 && buf[len - 1] == '0') buf[--len] = '\0';
    if (len > 0 && buf[len - 1] == '.') buf[--len] = '\0';
}

// Canonical centi-C -> the device's own units (Venstar /query/info
// tempunits: the pooled client treats API-v5 US models as Fahrenheit).
double to_device_units(int16_t centi_c, bool fahrenheit) {
    double c = static_cast<double>(centi_c) / 100.0;
    return fahrenheit ? c * 9.0 / 5.0 + 32.0 : c;
}

// Venstar mode codes (venstarcolortouch.py): MODE_OFF 0, MODE_HEAT 1,
// MODE_COOL 2, MODE_AUTO 3. Fan-only / emergency-heat have no Venstar
// mode code in the pooled model.
bool venstar_mode_code(uint8_t mode, int &code) {
    switch (mode) {
        case TMODE_OFF: code = 0; return true;
        case TMODE_HEAT: code = 1; return true;
        case TMODE_COOL: code = 2; return true;
        case TMODE_AUTO: code = 3; return true;
        default: return false;
    }
}

// HAP TargetHeatingCoolingState values (aiohomekit characteristics
// data.py): Off 0, Heat 1, Cool 2, Auto 3.
bool hap_mode_value(uint8_t mode, int &value) {
    switch (mode) {
        case TMODE_OFF: value = 0; return true;
        case TMODE_HEAT: value = 1; return true;
        case TMODE_COOL: value = 2; return true;
        case TMODE_AUTO: value = 3; return true;
        default: return false;
    }
}

// ZCL SystemMode values (zigpy hvac.py SystemMode): Off 0x00,
// Auto 0x01, Cool 0x03, Heat 0x04, Emergency_Heating 0x05,
// Fan_only 0x07.
bool zcl_mode_value(uint8_t mode, uint8_t &value) {
    switch (mode) {
        case TMODE_OFF: value = 0x00; return true;
        case TMODE_AUTO: value = 0x01; return true;
        case TMODE_COOL: value = 0x03; return true;
        case TMODE_HEAT: value = 0x04; return true;
        case TMODE_EMERGENCY_HEAT: value = 0x05; return true;
        case TMODE_FAN_ONLY: value = 0x07; return true;
        default: return false;
    }
}

bool close_centi(int16_t a, int16_t b) {
    int d = static_cast<int>(a) - static_cast<int>(b);
    return d >= -50 && d <= 50;  // half a degree read-back tolerance
}

// Read-back comparison over exactly the fields the write carried.
bool states_match(const ThermState &want, const ThermState &got) {
    if (want.has_mode && (!got.has_mode || got.mode != want.mode)) return false;
    if (want.has_heat && (!got.has_heat || !close_centi(got.heat_centi_c, want.heat_centi_c)))
        return false;
    if (want.has_cool && (!got.has_cool || !close_centi(got.cool_centi_c, want.cool_centi_c)))
        return false;
    if (want.has_fan && (!got.has_fan || got.fan != want.fan)) return false;
    return true;
}

void zcl_put_int16(ZclWrite &w, uint16_t attr, int16_t v) {
    w.cluster = kZclThermostatCluster;
    w.attr = attr;
    w.data_type = 0x29;  // ZCL int16
    uint16_t u = static_cast<uint16_t>(v);
    w.bytes[0] = static_cast<uint8_t>(u & 0xFF);
    w.bytes[1] = static_cast<uint8_t>(u >> 8);
    w.len = 2;
}

}  // namespace

const char *therm_result_name(uint8_t result) {
    switch (result) {
        case TC_APPLIED: return "applied (read back)";
        case TC_FAILED_READBACK: return "failed: read-back disagrees";
        case TC_FAILED_SEND: return "failed: send";
        case TC_ERR_NOT_IN_CENSUS: return "refused: not in own census";
        case TC_ERR_BAD_TARGET: return "refused: no thermostat channel";
        case TC_ERR_NOT_PAIRED: return "refused: HomeKit not paired";
        case TC_ERR_NO_CREDENTIAL: return "refused: credential missing";
        case TC_ERR_ADAPTER_ABSENT: return "refused: adapter absent";
        case TC_ERR_TARGET_NOT_READ: return "refused: BACnet target not read first";
        case TC_ERR_OUT_OF_BOUNDS: return "refused: outside device bounds";
        case TC_ERR_SETPOINTS_REQUIRED: return "refused: setpoints required";
        case TC_ERR_DELTA: return "refused: auto-mode setpoint delta";
        case TC_ERR_UNSUPPORTED_ON_CHANNEL: return "refused: not on this channel";
        case TC_ERR_NOT_BUILT: return "not built";
        default: return "unknown";
    }
}

const char *thermostat_hap_limits_text() {
    return "HomeKit limits: pairing here takes the thermostat's single "
           "controller slot (it unpairs Apple Home), and scheduling is "
           "not available over HomeKit except through characteristics "
           "the thermostat itself publishes. Air-quality data some "
           "models publish only to their own app is not available here.";
}

bool thermostat_channel_for_record(const ThermRecord &rec, uint8_t &channel) {
    switch (rec.therm_class) {
        case THERM_VENSTAR: channel = TCH_VENSTAR; return true;
        case THERM_HOMEKIT: channel = TCH_HOMEKIT; return true;
        case THERM_ZIGBEE: channel = TCH_ZIGBEE; return true;
        case THERM_BACNET: channel = TCH_BACNET; return true;
        default: return false;  // THERM_NONE / THERM_BACNET_DEVICE
    }
}

ThermResult thermostat_build_venstar(const ThermState &want,
                                     const ThermState &current,
                                     const ThermDeviceInfo &info,
                                     ThermCommand *cmds, std::size_t max_cmds,
                                     std::size_t &count) {
    count = 0;
    // Effective setpoints: the write's own, else the device's current
    // ones as read. The pooled model's rules need both for any
    // setpoint or mode write.
    bool have_heat = want.has_heat || current.has_heat;
    bool have_cool = want.has_cool || current.has_cool;
    int16_t heat = want.has_heat ? want.heat_centi_c : current.heat_centi_c;
    int16_t cool = want.has_cool ? want.cool_centi_c : current.cool_centi_c;
    bool setpoints_touched = want.has_heat || want.has_cool;

    if (want.has_mode || setpoints_touched) {
        if (!have_heat || !have_cool) return TC_ERR_SETPOINTS_REQUIRED;
        // Auto-mode delta rule (pooled set_setpoints): in auto mode
        // heattemp + setpointdelta must not exceed cooltemp.
        uint8_t eff_mode = want.has_mode ? want.mode
                             : current.has_mode ? current.mode
                                                : static_cast<uint8_t>(TMODE_OFF);
        if (eff_mode == TMODE_AUTO && info.venstar_setpoint_delta_centi_c > 0 &&
            static_cast<int>(heat) + info.venstar_setpoint_delta_centi_c > cool)
            return TC_ERR_DELTA;
        if (count >= max_cmds) return TC_ERR_SETPOINTS_REQUIRED;
        ThermCommand &c = cmds[count];
        c = ThermCommand{};
        c.channel = TCH_VENSTAR;
        std::snprintf(c.method, sizeof(c.method), "POST");
        std::snprintf(c.path, sizeof(c.path), "/control");
        char h[16], cl[16];
        fmt_temp(h, sizeof(h), to_device_units(heat, info.venstar_units_fahrenheit));
        fmt_temp(cl, sizeof(cl), to_device_units(cool, info.venstar_units_fahrenheit));
        if (want.has_mode) {
            int code;
            if (!venstar_mode_code(want.mode, code))
                return TC_ERR_UNSUPPORTED_ON_CHANNEL;
            // A mode write MUST also carry heattemp+cooltemp.
            std::snprintf(c.body, sizeof(c.body),
                          "mode=%d&heattemp=%s&cooltemp=%s", code, h, cl);
        } else {
            std::snprintf(c.body, sizeof(c.body), "heattemp=%s&cooltemp=%s", h, cl);
        }
        ++count;
    }
    if (want.has_fan) {
        // Fan is its own legal operation in the pooled model: fan only.
        if (count >= max_cmds) return TC_ERR_SETPOINTS_REQUIRED;
        ThermCommand &c = cmds[count];
        c = ThermCommand{};
        c.channel = TCH_VENSTAR;
        std::snprintf(c.method, sizeof(c.method), "POST");
        std::snprintf(c.path, sizeof(c.path), "/control");
        std::snprintf(c.body, sizeof(c.body), "fan=%d",
                      want.fan == TFAN_ON ? 1 : 0);  // FAN_AUTO 0, FAN_ON 1
        ++count;
    }
    return count > 0 ? TC_APPLIED : TC_ERR_SETPOINTS_REQUIRED;
}

ThermResult thermostat_build_homekit(const ThermState &want,
                                     const ThermState &current,
                                     ThermCommand &out) {
    out = ThermCommand{};
    out.channel = TCH_HOMEKIT;
    if (want.has_fan) return TC_ERR_UNSUPPORTED_ON_CHANNEL;
    uint8_t eff_mode = want.has_mode ? want.mode
                       : current.has_mode ? current.mode
                                          : static_cast<uint8_t>(TMODE_OFF);
    if (want.has_mode) {
        int v;
        if (!hap_mode_value(want.mode, v)) return TC_ERR_UNSUPPORTED_ON_CHANNEL;
        HapWrite &w = out.hap[out.hap_count++];
        w.char_type = 0x0033;  // TargetHeatingCoolingState
        std::snprintf(w.value, sizeof(w.value), "%d", v);
    }
    if (eff_mode == TMODE_AUTO) {
        // Auto carries both thresholds (0x0012 heat / 0x000D cool).
        if (want.has_heat) {
            HapWrite &w = out.hap[out.hap_count++];
            w.char_type = 0x0012;  // HeatingThresholdTemperature
            std::snprintf(w.value, sizeof(w.value), "%.1f",
                          want.heat_centi_c / 100.0);
        }
        if (want.has_cool) {
            HapWrite &w = out.hap[out.hap_count++];
            w.char_type = 0x000D;  // CoolingThresholdTemperature
            std::snprintf(w.value, sizeof(w.value), "%.1f",
                          want.cool_centi_c / 100.0);
        }
    } else {
        // Single-target modes carry TargetTemperature 0x0035.
        bool have = false;
        int16_t target = 0;
        if (eff_mode == TMODE_HEAT && want.has_heat) { target = want.heat_centi_c; have = true; }
        if (eff_mode == TMODE_COOL && want.has_cool) { target = want.cool_centi_c; have = true; }
        if (have) {
            HapWrite &w = out.hap[out.hap_count++];
            w.char_type = 0x0035;  // TargetTemperature
            std::snprintf(w.value, sizeof(w.value), "%.1f", target / 100.0);
        }
    }
    return out.hap_count > 0 ? TC_APPLIED : TC_ERR_SETPOINTS_REQUIRED;
}

ThermResult thermostat_build_zigbee(const ThermState &want, ThermCommand &out) {
    out = ThermCommand{};
    out.channel = TCH_ZIGBEE;
    if (want.has_fan) return TC_ERR_UNSUPPORTED_ON_CHANNEL;
    if (want.has_cool)  // occupied_cooling_setpoint 0x0011, rws
        zcl_put_int16(out.zcl[out.zcl_count++], 0x0011, want.cool_centi_c);
    if (want.has_heat)  // occupied_heating_setpoint 0x0012, rws
        zcl_put_int16(out.zcl[out.zcl_count++], 0x0012, want.heat_centi_c);
    if (want.has_mode) {
        uint8_t v;
        if (!zcl_mode_value(want.mode, v)) return TC_ERR_UNSUPPORTED_ON_CHANNEL;
        ZclWrite &w = out.zcl[out.zcl_count++];
        w.cluster = kZclThermostatCluster;
        w.attr = 0x001C;      // system_mode, rws
        w.data_type = 0x30;   // ZCL enum8
        w.bytes[0] = v;
        w.len = 1;
    }
    return out.zcl_count > 0 ? TC_APPLIED : TC_ERR_SETPOINTS_REQUIRED;
}

ThermResult thermostat_build_bacnet(const BacnetReadProof &proof, double value,
                                    ThermCommand &out) {
    // No blind writes: the target must have been read live from the
    // device first; the write goes to exactly the target that was read.
    if (!proof.read_done) return TC_ERR_TARGET_NOT_READ;
    out = ThermCommand{};
    out.channel = TCH_BACNET;
    out.bacnet_target = proof.target;
    out.bacnet_value = value;
    return TC_APPLIED;
}

const char *thermostat_not_built_name(uint8_t which) {
    switch (which) {
        case TNB_NEST_SDM: return "Nest SDM API (reference-only, cloud)";
        case TNB_ECOBEE_CLOUD: return "Ecobee vendor cloud API (reference-only)";
        case TNB_LYRIC_CLOUD: return "Honeywell Lyric cloud API (reference-only)";
        case TNB_INTELLIGEN: return "Heatcraft intelliGen (docs-only)";
        case TNB_KE2_THERM: return "KE2 Therm (docs-only)";
        case TNB_RADIO_THERMOSTAT: return "Radio Thermostat local HTTP (not pooled)";
        default: return "unknown";
    }
}

ThermResult thermostat_not_built(uint8_t) { return TC_ERR_NOT_BUILT; }

ThermResult thermostat_control_apply(
    const ThermostatCensus &own_census, const char *target_id,
    const ThermState &want, const ThermState &current,
    const ThermDeviceInfo &info, const BacnetReadProof *proof,
    double bacnet_value, const ThermostatCredentials &creds,
    bool zigbee_adapter_present, bool mstp_adapter_present,
    const ThermostatTransport &transport) {
    const ThermRecord *rec = thermostat_census_find(own_census, target_id);
    if (rec == nullptr) return TC_ERR_NOT_IN_CENSUS;
    uint8_t channel;
    if (!thermostat_channel_for_record(*rec, channel)) return TC_ERR_BAD_TARGET;

    // Adapter gates (grayed channels refuse, they do not silently send).
    if (channel == TCH_ZIGBEE && !zigbee_adapter_present)
        return TC_ERR_ADAPTER_ABSENT;
    if (channel == TCH_BACNET && rec->transport == BACNET_MSTP &&
        !mstp_adapter_present)
        return TC_ERR_ADAPTER_ABSENT;

    // Pairing / credential seams.
    if (channel == TCH_HOMEKIT && !creds.has_hap_pairing)
        return TC_ERR_NOT_PAIRED;
    if (channel == TCH_ZIGBEE && !creds.has_zigbee_network_key)
        return TC_ERR_NO_CREDENTIAL;
    if (channel == TCH_VENSTAR && info.venstar_requires_auth &&
        !creds.has_venstar_auth)
        return TC_ERR_NO_CREDENTIAL;

    // Device-published bounds only; nothing is invented when unknown.
    if (info.bounds_known) {
        if (want.has_heat && (want.heat_centi_c < info.min_heat_centi_c ||
                              want.heat_centi_c > info.max_heat_centi_c))
            return TC_ERR_OUT_OF_BOUNDS;
        if (want.has_cool && (want.cool_centi_c < info.min_cool_centi_c ||
                              want.cool_centi_c > info.max_cool_centi_c))
            return TC_ERR_OUT_OF_BOUNDS;
    }

    // Build.
    ThermCommand cmds[2];
    std::size_t count = 0;
    ThermResult built;
    switch (channel) {
        case TCH_VENSTAR:
            built = thermostat_build_venstar(want, current, info, cmds, 2, count);
            break;
        case TCH_HOMEKIT:
            built = thermostat_build_homekit(want, current, cmds[0]);
            count = built == TC_APPLIED ? 1 : 0;
            break;
        case TCH_ZIGBEE:
            built = thermostat_build_zigbee(want, cmds[0]);
            count = built == TC_APPLIED ? 1 : 0;
            break;
        case TCH_BACNET: {
            if (proof == nullptr || !proof->read_done ||
                std::strcmp(proof->device_id, target_id) != 0)
                return TC_ERR_TARGET_NOT_READ;
            built = thermostat_build_bacnet(*proof, bacnet_value, cmds[0]);
            count = built == TC_APPLIED ? 1 : 0;
            break;
        }
        default:
            return TC_ERR_BAD_TARGET;
    }
    if (built != TC_APPLIED) return built;

    // Send.
    if (transport.send == nullptr) return TC_FAILED_SEND;
    for (std::size_t i = 0; i < count; ++i)
        if (!transport.send(*rec, cmds[i])) return TC_FAILED_SEND;

    // Read-back verification: a write that does not read back as
    // applied is reported failed, never shown applied.
    if (channel == TCH_BACNET) {
        if (transport.bacnet_read_property == nullptr) return TC_FAILED_READBACK;
        double got = 0;
        if (!transport.bacnet_read_property(*rec, cmds[0].bacnet_target, got))
            return TC_FAILED_READBACK;
        if (std::fabs(got - cmds[0].bacnet_value) > 0.01)
            return TC_FAILED_READBACK;
        return TC_APPLIED;
    }
    if (transport.read_state == nullptr) return TC_FAILED_READBACK;
    ThermState got{};
    if (!transport.read_state(*rec, got)) return TC_FAILED_READBACK;
    // Fan-only Venstar writes verify on the fan field alone (already
    // covered by states_match over `want`).
    return states_match(want, got) ? TC_APPLIED : TC_FAILED_READBACK;
}
