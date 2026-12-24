// Host tests for M680 Thermostat Census + M681 Thermostat Control.
// Plain asserts via CHECK; run_thermostat_tests.sh builds with
// ASan/UBSan, like run_lighting_tests.sh / run_pos_census_tests.sh.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "features/platform/log_store.h"
#include "features/thermostat/thermostat_census.h"
#include "features/thermostat/thermostat_control.h"
#include "features/thermostat/thermostat_log.h"
#include "features/tools/tools_storage.h"

static int g_checks = 0, g_fails = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_fails; \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); } } while (0)

namespace {

HapThermObs hap(const char *id, bool complete) {
    HapThermObs o{};
    std::snprintf(o.id, sizeof(o.id), "%s", id);
    std::snprintf(o.manufacturer, sizeof(o.manufacturer), "ecobee");
    std::snprintf(o.model, sizeof(o.model), "Smart Premium");
    o.services[0] = 0x003E;  // accessory information
    o.services[1] = 0x004A;  // thermostat
    o.service_count = 2;
    o.thermostat_chars[0] = 0x000F;
    o.thermostat_chars[1] = 0x0033;
    o.thermostat_chars[2] = 0x0011;
    o.thermostat_chars[3] = 0x0035;
    o.thermostat_char_count = 4;
    if (complete) o.thermostat_chars[o.thermostat_char_count++] = 0x0036;
    return o;
}

VenstarObs venstar(const char *id, bool answered) {
    VenstarObs o{};
    std::snprintf(o.id, sizeof(o.id), "%s", id);
    o.info_answered = answered;
    std::snprintf(o.model, sizeof(o.model), "T7900");
    std::snprintf(o.firmware, sizeof(o.firmware), "5.28");
    o.sensors_answered = answered;
    return o;
}

// --- Fake transport: an honest device applies writes; a lying one
// reports a different state on read-back. ---
ThermState g_dev{};
bool g_lie = false;
bool g_send_fail = false;
double g_bacnet_value = 0;
bool g_bacnet_lie = false;

int16_t f_to_centi(double f) {
    return static_cast<int16_t>(std::lround((f - 32.0) * 5.0 / 9.0 * 100.0));
}

bool fake_send(const ThermRecord &, const ThermCommand &cmd) {
    if (g_send_fail) return false;
    if (cmd.channel == TCH_VENSTAR) {
        const char *b = cmd.body;
        const char *p;
        if ((p = std::strstr(b, "mode=")) != nullptr) {
            int code = std::atoi(p + 5);
            g_dev.has_mode = true;
            g_dev.mode = code == 1 ? TMODE_HEAT : code == 2 ? TMODE_COOL
                         : code == 3 ? TMODE_AUTO : TMODE_OFF;
        }
        if ((p = std::strstr(b, "heattemp=")) != nullptr) {
            g_dev.has_heat = true;
            g_dev.heat_centi_c = f_to_centi(std::atof(p + 9));
        }
        if ((p = std::strstr(b, "cooltemp=")) != nullptr) {
            g_dev.has_cool = true;
            g_dev.cool_centi_c = f_to_centi(std::atof(p + 9));
        }
        if ((p = std::strstr(b, "fan=")) != nullptr) {
            g_dev.has_fan = true;
            g_dev.fan = std::atoi(p + 4) == 1 ? TFAN_ON : TFAN_AUTO;
        }
    }
    if (cmd.channel == TCH_HOMEKIT) {
        for (std::size_t i = 0; i < cmd.hap_count; ++i) {
            double v = std::atof(cmd.hap[i].value);
            if (cmd.hap[i].char_type == 0x0033) {
                g_dev.has_mode = true;
                int iv = static_cast<int>(v);
                g_dev.mode = iv == 1 ? TMODE_HEAT : iv == 2 ? TMODE_COOL
                             : iv == 3 ? TMODE_AUTO : TMODE_OFF;
            } else if (cmd.hap[i].char_type == 0x0035) {
                g_dev.has_heat = g_dev.has_cool = true;
                g_dev.heat_centi_c = g_dev.cool_centi_c =
                    static_cast<int16_t>(std::lround(v * 100));
            } else if (cmd.hap[i].char_type == 0x0012) {
                g_dev.has_heat = true;
                g_dev.heat_centi_c = static_cast<int16_t>(std::lround(v * 100));
            } else if (cmd.hap[i].char_type == 0x000D) {
                g_dev.has_cool = true;
                g_dev.cool_centi_c = static_cast<int16_t>(std::lround(v * 100));
            }
        }
    }
    if (cmd.channel == TCH_ZIGBEE) {
        for (std::size_t i = 0; i < cmd.zcl_count; ++i) {
            const ZclWrite &w = cmd.zcl[i];
            int16_t sv = static_cast<int16_t>(
                static_cast<uint16_t>(w.bytes[0]) |
                (w.len > 1 ? (static_cast<uint16_t>(w.bytes[1]) << 8) : 0));
            if (w.attr == 0x0011) { g_dev.has_cool = true; g_dev.cool_centi_c = sv; }
            if (w.attr == 0x0012) { g_dev.has_heat = true; g_dev.heat_centi_c = sv; }
            if (w.attr == 0x001C) {
                g_dev.has_mode = true;
                uint8_t v = w.bytes[0];
                g_dev.mode = v == 0x01 ? TMODE_AUTO : v == 0x03 ? TMODE_COOL
                             : v == 0x04 ? TMODE_HEAT : v == 0x05 ? TMODE_EMERGENCY_HEAT
                             : v == 0x07 ? TMODE_FAN_ONLY : TMODE_OFF;
            }
        }
    }
    if (cmd.channel == TCH_BACNET) g_bacnet_value = cmd.bacnet_value;
    return true;
}

bool fake_read(const ThermRecord &, ThermState &out) {
    out = g_dev;
    if (g_lie) { out.has_mode = true; out.mode = TMODE_OFF; }
    return true;
}

bool fake_bacnet_read(const ThermRecord &, const BacnetTarget &, double &out) {
    out = g_bacnet_lie ? g_bacnet_value + 5.0 : g_bacnet_value;
    return true;
}

ThermostatTransport transport() {
    ThermostatTransport t{};
    t.send = fake_send;
    t.read_state = fake_read;
    t.bacnet_read_property = fake_bacnet_read;
    return t;
}

ThermState want_mode_setpoints(uint8_t mode, int16_t heat, int16_t cool) {
    ThermState w{};
    w.has_mode = true; w.mode = mode;
    w.has_heat = true; w.heat_centi_c = heat;
    w.has_cool = true; w.cool_centi_c = cool;
    return w;
}

}  // namespace

int main() {
    // ============ M680: per-class census classification ============
    ThermRecord hk = thermostat_classify_hap(hap("aa:1", true), 100);
    CHECK(hk.therm_class == THERM_HOMEKIT);
    CHECK(hk.section == TSECTION_HOME);
    CHECK(std::strstr(hk.make_model, "ecobee") != nullptr);
    CHECK(std::strstr(hk.make_model, "Smart Premium") != nullptr);

    // Service present but required characteristic set incomplete:
    // presence alone is NOT claimed as a thermostat.
    CHECK(thermostat_classify_hap(hap("aa:2", false), 100).therm_class == THERM_NONE);
    HapThermObs no_svc = hap("aa:3", true);
    no_svc.service_count = 1;  // accessory-information only
    CHECK(thermostat_classify_hap(no_svc, 100).therm_class == THERM_NONE);

    ThermRecord vs = thermostat_classify_venstar(venstar("bb:1", true), 100);
    CHECK(vs.therm_class == THERM_VENSTAR);
    CHECK(std::strcmp(vs.make_model, "Venstar T7900") == 0);
    CHECK(std::strcmp(vs.identifier, "fw 5.28") == 0);
    // The API surface is the fingerprint: no /query/info answer, no claim.
    CHECK(thermostat_classify_venstar(venstar("bb:2", false), 100).therm_class == THERM_NONE);

    ZclThermObs z{}; std::snprintf(z.id, sizeof(z.id), "zb:1");
    z.clusters[0] = 0x0006; z.clusters[1] = 0x0201; z.cluster_count = 2;
    ThermRecord zb = thermostat_classify_zcl(z, 100);
    CHECK(zb.therm_class == THERM_ZIGBEE);
    CHECK(zb.make_model[0] == '\0');  // cluster tell names no make/model
    ZclThermObs plug{}; std::snprintf(plug.id, sizeof(plug.id), "zb:2");
    plug.clusters[0] = 0x0006; plug.cluster_count = 1;
    CHECK(thermostat_classify_zcl(plug, 100).therm_class == THERM_NONE);

    BacnetObs bn{}; std::snprintf(bn.id, sizeof(bn.id), "bn:1");
    bn.device_instance = 1234;
    std::snprintf(bn.vendor_name, sizeof(bn.vendor_name), "Acme Controls");
    std::snprintf(bn.model_name, sizeof(bn.model_name), "STAT-9");
    bn.object_list_says_thermostat = true;
    bn.transport = BACNET_IP;
    ThermRecord br = thermostat_classify_bacnet(bn, 100);
    CHECK(br.therm_class == THERM_BACNET);
    CHECK(br.section == TSECTION_BUILDING);
    CHECK(br.thermostat_claimed);
    CHECK(std::strcmp(br.identifier, "device 1234") == 0);

    bn.object_list_says_thermostat = false;
    std::snprintf(bn.id, sizeof(bn.id), "bn:2");
    ThermRecord bd = thermostat_classify_bacnet(bn, 100);
    CHECK(bd.therm_class == THERM_BACNET_DEVICE);
    CHECK(!bd.thermostat_claimed);  // device's own objects did not say so

    // ============ M680: adapter gates, both ways ============
    ThermostatGate g_on = thermostat_gate(true, true);
    CHECK(g_on.zigbee_enabled && !g_on.zigbee_grayed && g_on.zigbee_label[0] == '\0');
    CHECK(g_on.bacnet_mstp_enabled && !g_on.bacnet_mstp_grayed);
    CHECK(g_on.bacnet_ip_enabled);
    ThermostatGate g_off = thermostat_gate(false, false);
    CHECK(!g_off.zigbee_enabled && g_off.zigbee_grayed);
    CHECK(std::strstr(g_off.zigbee_label, "802.15.4 sensor") != nullptr);
    CHECK(!g_off.bacnet_mstp_enabled && g_off.bacnet_mstp_grayed);
    CHECK(std::strstr(g_off.bacnet_mstp_label, "serial") != nullptr);
    CHECK(g_off.bacnet_ip_enabled);  // IP never adapter-gated

    // ============ M680: census store + diff + LogStore seam ============
    ThermostatCensus before{}, after{};
    CHECK(thermostat_census_add(before, hk));
    CHECK(thermostat_census_add(before, vs));
    CHECK(thermostat_census_add(after, hk));
    CHECK(thermostat_census_add(after, zb));
    CHECK(thermostat_census_find(after, "zb:1") != nullptr);
    CHECK(thermostat_census_find(after, "bb:1") == nullptr);
    ThermostatDiff diff = thermostat_census_diff(before, after);
    CHECK(diff.appeared.size() == 1 && diff.appeared[0] == "zb:1");
    CHECK(diff.disappeared.size() == 1 && diff.disappeared[0] == "bb:1");
    CHECK(diff.changed.empty());

    using namespace ctf;
    Storage &sd = tools_storage();
    storage_memory_set_present(true);
    LogStore store(sd, sd, 8192);
    std::size_t logged = thermostat_log_diff(store, diff, after, 1000);
    CHECK(logged == 2);
    std::vector<LogRecord> all;
    CHECK(store.read_sd_all(all) && all.size() >= 2);
    bool prov = false;
    for (auto &r : all)
        if (r.source_feature == "thermostat_census" &&
            r.detection_context.find("thermostat_diff:") != std::string::npos)
            prov = true;
    CHECK(prov);

    // ============ M681: Venstar command construction ============
    ThermDeviceInfo info_f{};
    info_f.venstar_units_fahrenheit = true;
    ThermState cur{};
    cur.has_mode = true; cur.mode = TMODE_HEAT;
    cur.has_heat = true; cur.heat_centi_c = 2000;
    cur.has_cool = true; cur.cool_centi_c = 2600;
    ThermCommand cmds[2];
    std::size_t n = 0;

    ThermState fan_only{};
    fan_only.has_fan = true; fan_only.fan = TFAN_ON;
    CHECK(thermostat_build_venstar(fan_only, cur, info_f, cmds, 2, n) == TC_APPLIED);
    CHECK(n == 1);
    CHECK(std::strcmp(cmds[0].method, "POST") == 0);
    CHECK(std::strcmp(cmds[0].path, "/control") == 0);
    CHECK(std::strcmp(cmds[0].body, "fan=1") == 0);  // fan alone, per the model

    ThermState sp{};
    sp.has_heat = true; sp.heat_centi_c = 2100;   // 21.00 C = 69.8 F
    sp.has_cool = true; sp.cool_centi_c = 2400;   // 24.00 C = 75.2 F
    CHECK(thermostat_build_venstar(sp, cur, info_f, cmds, 2, n) == TC_APPLIED);
    CHECK(n == 1);
    CHECK(std::strcmp(cmds[0].body, "heattemp=69.8&cooltemp=75.2") == 0);

    ThermState mode_cool{};
    mode_cool.has_mode = true; mode_cool.mode = TMODE_COOL;
    CHECK(thermostat_build_venstar(mode_cool, cur, info_f, cmds, 2, n) == TC_APPLIED);
    CHECK(n == 1);
    // A mode write MUST also carry heattemp+cooltemp (device's current).
    CHECK(std::strcmp(cmds[0].body, "mode=2&heattemp=68&cooltemp=78.8") == 0);

    ThermState empty_cur{};
    CHECK(thermostat_build_venstar(mode_cool, empty_cur, info_f, cmds, 2, n) ==
          TC_ERR_SETPOINTS_REQUIRED);

    // Mode + fan are two legal operations in the pooled model.
    ThermState mode_fan = mode_cool;
    mode_fan.has_fan = true; mode_fan.fan = TFAN_ON;
    CHECK(thermostat_build_venstar(mode_fan, cur, info_f, cmds, 2, n) == TC_APPLIED);
    CHECK(n == 2);
    CHECK(std::strcmp(cmds[1].body, "fan=1") == 0);

    // Auto-mode delta rule: heat + delta > cool is refused.
    ThermDeviceInfo info_delta = info_f;
    info_delta.venstar_setpoint_delta_centi_c = 300;
    ThermState auto_bad = want_mode_setpoints(TMODE_AUTO, 2200, 2400);
    CHECK(thermostat_build_venstar(auto_bad, cur, info_delta, cmds, 2, n) == TC_ERR_DELTA);
    ThermState auto_ok = want_mode_setpoints(TMODE_AUTO, 2000, 2400);
    CHECK(thermostat_build_venstar(auto_ok, cur, info_delta, cmds, 2, n) == TC_APPLIED);

    ThermState fan_only_mode{};
    fan_only_mode.has_mode = true; fan_only_mode.mode = TMODE_FAN_ONLY;
    CHECK(thermostat_build_venstar(fan_only_mode, cur, info_f, cmds, 2, n) ==
          TC_ERR_UNSUPPORTED_ON_CHANNEL);

    // ============ M681: HomeKit command construction ============
    ThermCommand hc{};
    ThermState hk_want = want_mode_setpoints(TMODE_HEAT, 2100, 2400);
    CHECK(thermostat_build_homekit(hk_want, cur, hc) == TC_APPLIED);
    CHECK(hc.hap_count == 2);
    CHECK(hc.hap[0].char_type == 0x0033 && std::strcmp(hc.hap[0].value, "1") == 0);
    CHECK(hc.hap[1].char_type == 0x0035 && std::strcmp(hc.hap[1].value, "21.0") == 0);

    ThermState hk_auto = want_mode_setpoints(TMODE_AUTO, 2000, 2500);
    CHECK(thermostat_build_homekit(hk_auto, cur, hc) == TC_APPLIED);
    CHECK(hc.hap_count == 3);
    CHECK(hc.hap[1].char_type == 0x0012 && std::strcmp(hc.hap[1].value, "20.0") == 0);
    CHECK(hc.hap[2].char_type == 0x000D && std::strcmp(hc.hap[2].value, "25.0") == 0);

    // The Thermostat service publishes no fan characteristic: refused,
    // never faked.
    CHECK(thermostat_build_homekit(fan_only, cur, hc) == TC_ERR_UNSUPPORTED_ON_CHANNEL);
    CHECK(thermostat_hap_limits_text()[0] != '\0');

    // ============ M681: Zigbee command construction ============
    ThermCommand zc{};
    ThermState zb_want = want_mode_setpoints(TMODE_HEAT, 2100, 2400);
    CHECK(thermostat_build_zigbee(zb_want, zc) == TC_APPLIED);
    CHECK(zc.zcl_count == 3);
    CHECK(zc.zcl[0].cluster == 0x0201 && zc.zcl[0].attr == 0x0011);
    CHECK(zc.zcl[0].data_type == 0x29);
    CHECK(zc.zcl[0].bytes[0] == 0x60 && zc.zcl[0].bytes[1] == 0x09);  // 2400 LE
    CHECK(zc.zcl[1].attr == 0x0012);
    CHECK(zc.zcl[1].bytes[0] == 0x34 && zc.zcl[1].bytes[1] == 0x08);  // 2100 LE
    CHECK(zc.zcl[2].attr == 0x001C && zc.zcl[2].data_type == 0x30);
    CHECK(zc.zcl[2].bytes[0] == 0x04);  // SystemMode Heat
    CHECK(thermostat_build_zigbee(fan_only, zc) == TC_ERR_UNSUPPORTED_ON_CHANNEL);

    // ============ M681: BACnet target-read-before-write ============
    ThermCommand bc{};
    BacnetReadProof proof{};
    CHECK(thermostat_build_bacnet(proof, 22.0, bc) == TC_ERR_TARGET_NOT_READ);
    proof.read_done = true;
    std::snprintf(proof.device_id, sizeof(proof.device_id), "bn:1");
    proof.target = BacnetTarget{2, 7, kBacnetPresentValue};
    proof.current_value = 20.0;
    CHECK(thermostat_build_bacnet(proof, 22.0, bc) == TC_APPLIED);
    CHECK(bc.bacnet_target.object_type == 2 && bc.bacnet_target.object_instance == 7);
    CHECK(bc.bacnet_target.property_id == 85 && bc.bacnet_value == 22.0);

    // ============ M681: apply() — scope, gates, read-back ============
    ThermostatCensus own{};
    thermostat_census_add(own, vs);   // bb:1 Venstar
    thermostat_census_add(own, hk);   // aa:1 HomeKit
    thermostat_census_add(own, zb);   // zb:1 Zigbee
    thermostat_census_add(own, br);   // bn:1 BACnet thermostat (IP)
    thermostat_census_add(own, bd);   // bn:2 BACnet device, not claimed
    ThermostatCredentials creds{};
    ThermDeviceInfo info{};
    info.venstar_units_fahrenheit = true;
    ThermostatTransport tp = transport();

    // Scope: unknown id refused before anything is sent.
    CHECK(thermostat_control_apply(own, "zz:9", sp, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_ERR_NOT_IN_CENSUS);
    // A BACnet device that did not claim a thermostat has no channel.
    CHECK(thermostat_control_apply(own, "bn:2", sp, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_ERR_BAD_TARGET);

    // Venstar happy path, then lying read-back, then send failure.
    g_dev = ThermState{}; g_lie = false; g_send_fail = false;
    CHECK(thermostat_control_apply(own, "bb:1", sp, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_APPLIED);
    g_lie = true;
    ThermState mode_want{};
    mode_want.has_mode = true; mode_want.mode = TMODE_COOL;
    CHECK(thermostat_control_apply(own, "bb:1", mode_want, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_FAILED_READBACK);
    g_lie = false; g_send_fail = true;
    CHECK(thermostat_control_apply(own, "bb:1", sp, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_FAILED_SEND);
    g_send_fail = false;

    // Device-published bounds enforced; unknown bounds invent nothing.
    ThermDeviceInfo bounded = info;
    bounded.bounds_known = true;
    bounded.min_heat_centi_c = 1000; bounded.max_heat_centi_c = 3000;
    bounded.min_cool_centi_c = 1000; bounded.max_cool_centi_c = 3200;
    ThermState too_hot{};
    too_hot.has_heat = true; too_hot.heat_centi_c = 3500;
    too_hot.has_cool = true; too_hot.cool_centi_c = 2400;
    CHECK(thermostat_control_apply(own, "bb:1", too_hot, cur, bounded, nullptr, 0,
                                   creds, true, true, tp) == TC_ERR_OUT_OF_BOUNDS);

    // HomeKit: pair-once seam enforced, then applied. (Heat mode
    // carries the single TargetTemperature, so the request is
    // mode+heat only — the cool setpoint is not HAP-writable here.)
    ThermState hk_apply{};
    hk_apply.has_mode = true; hk_apply.mode = TMODE_HEAT;
    hk_apply.has_heat = true; hk_apply.heat_centi_c = 2100;
    CHECK(thermostat_control_apply(own, "aa:1", hk_apply, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_ERR_NOT_PAIRED);
    creds.has_hap_pairing = true;
    g_dev = ThermState{};
    CHECK(thermostat_control_apply(own, "aa:1", hk_apply, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_APPLIED);
    creds.has_hap_pairing = false;

    // Zigbee: adapter gate both ways, then key gate, then applied.
    CHECK(thermostat_control_apply(own, "zb:1", zb_want, cur, info, nullptr, 0,
                                   creds, false, true, tp) == TC_ERR_ADAPTER_ABSENT);
    CHECK(thermostat_control_apply(own, "zb:1", zb_want, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_ERR_NO_CREDENTIAL);
    creds.has_zigbee_network_key = true;
    g_dev = ThermState{};
    CHECK(thermostat_control_apply(own, "zb:1", zb_want, cur, info, nullptr, 0,
                                   creds, true, true, tp) == TC_APPLIED);
    creds.has_zigbee_network_key = false;

    // BACnet: no proof / proof for another device refused; proof +
    // matching read-back applied; disagreeing read-back failed.
    CHECK(thermostat_control_apply(own, "bn:1", ThermState{}, cur, info, nullptr,
                                   22.0, creds, true, true, tp) ==
          TC_ERR_TARGET_NOT_READ);
    BacnetReadProof wrong_dev = proof;
    std::snprintf(wrong_dev.device_id, sizeof(wrong_dev.device_id), "bn:99");
    CHECK(thermostat_control_apply(own, "bn:1", ThermState{}, cur, info, &wrong_dev,
                                   22.0, creds, true, true, tp) ==
          TC_ERR_TARGET_NOT_READ);
    g_bacnet_lie = false;
    CHECK(thermostat_control_apply(own, "bn:1", ThermState{}, cur, info, &proof,
                                   22.0, creds, true, true, tp) == TC_APPLIED);
    g_bacnet_lie = true;
    CHECK(thermostat_control_apply(own, "bn:1", ThermState{}, cur, info, &proof,
                                   23.0, creds, true, true, tp) == TC_FAILED_READBACK);
    g_bacnet_lie = false;

    // BACnet MS/TP record: adapter gate applies to control too.
    BacnetObs mstp = bn;
    std::snprintf(mstp.id, sizeof(mstp.id), "bn:3");
    mstp.object_list_says_thermostat = true;
    mstp.transport = BACNET_MSTP;
    ThermostatCensus own2{};
    thermostat_census_add(own2, thermostat_classify_bacnet(mstp, 100));
    BacnetReadProof mstp_proof = proof;
    std::snprintf(mstp_proof.device_id, sizeof(mstp_proof.device_id), "bn:3");
    CHECK(thermostat_control_apply(own2, "bn:3", ThermState{}, cur, info, &mstp_proof,
                                   22.0, creds, true, false, tp) ==
          TC_ERR_ADAPTER_ABSENT);
    CHECK(thermostat_control_apply(own2, "bn:3", ThermState{}, cur, info, &mstp_proof,
                                   22.0, creds, true, true, tp) == TC_APPLIED);

    // ============ Named not-built paths ============
    for (uint8_t nb = TNB_NEST_SDM; nb <= TNB_RADIO_THERMOSTAT; ++nb) {
        CHECK(thermostat_not_built(nb) == TC_ERR_NOT_BUILT);
        CHECK(thermostat_not_built_name(nb)[0] != '\0');
    }

    std::printf("%d checks, %d fails\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
