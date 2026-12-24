// Host tests for M675 Lighting Census + M677 Lighting Control.
// Plain asserts via CHECK; run_lighting_tests.sh builds with ASan/UBSan.
#include <cstdio>
#include <cstring>

#include "features/lighting/lighting_census.h"
#include "features/lighting/lighting_control.h"

static int g_checks = 0, g_fails = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_fails; \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); } } while (0)

namespace {

LanLightObs lan(const char *id, const char *host, const char *mdns,
                const char *ssdp) {
    LanLightObs o{};
    std::snprintf(o.id, sizeof(o.id), "%s", id);
    std::snprintf(o.hostname, sizeof(o.hostname), "%s", host);
    std::snprintf(o.mdns_service, sizeof(o.mdns_service), "%s", mdns);
    std::snprintf(o.ssdp_model, sizeof(o.ssdp_model), "%s", ssdp);
    return o;
}

// Fake transport: honest device applies the write; lying device
// reports a different state on read-back.
LightState g_device{false, 0, 0};
bool g_lie = false;
bool fake_send(const LightRecord &, const LightCommand &cmd) {
    if (cmd.channel == CH_HUE) g_device.on = std::strstr(cmd.body, "\"on\":true") != nullptr;
    if (cmd.channel == CH_LIFX) g_device.on = cmd.frame[36 + 1] != 0 || cmd.frame[36] != 0;
    if (cmd.channel == CH_ZIGBEE) g_device.on = cmd.frame[0] != 0;
    if (cmd.channel == CH_BLE_MESH) g_device.on = cmd.frame[0] != 0;
    g_device.brightness_pct = 80;
    return true;
}
bool fake_read(const LightRecord &, LightState &out) {
    out = g_device;
    if (g_lie) out.on = !g_device.on;
    return true;
}
int g_log_lines = 0;
void count_log(const char *) { ++g_log_lines; }

}  // namespace

int main() {
    // --- M675: LAN classification per class ---
    LightRecord hue = lighting_classify_lan(
        lan("aa:1", "Philips-hue", "_hue._tcp", ""), 100);
    CHECK(hue.light_class == LIGHT_HUB);
    CHECK(hue.via_hub);  // hub visible, lights inferred
    CHECK(std::strstr(hue.make_model, "Hue") != nullptr);

    LightRecord lifx = lighting_classify_lan(lan("aa:2", "LIFX A19 1A2B", "", ""), 100);
    CHECK(lifx.light_class == LIGHT_WIFI_BULB);
    CHECK(!lifx.via_hub);

    LightRecord dali = lighting_classify_lan(lan("aa:3", "dali-gw-1", "", ""), 100);
    CHECK(dali.light_class == LIGHT_GATEWAY);
    CHECK(!dali.fixtures_claimed);  // gateways only, fixtures not claimed

    LightRecord plain = lighting_classify_lan(lan("aa:4", "printer", "", ""), 100);
    CHECK(plain.light_class == LIGHT_NONE);

    // --- M675: Zigbee cluster tell ---
    ZclLightObs z{}; std::snprintf(z.id, sizeof(z.id), "zb:1");
    z.clusters[0] = 0x0006; z.clusters[1] = 0x0008; z.cluster_count = 2;
    CHECK(lighting_classify_zcl(z, 100).light_class == LIGHT_ZIGBEE);
    ZclLightObs plug{}; std::snprintf(plug.id, sizeof(plug.id), "zb:2");
    plug.clusters[0] = 0x0006; plug.cluster_count = 1;  // OnOff alone: a plug can carry it
    CHECK(lighting_classify_zcl(plug, 100).light_class == LIGHT_NONE);

    // --- M675: BLE class-level only, vendor seam empty ---
    BleLightObs ble{}; std::snprintf(ble.id, sizeof(ble.id), "ble:1");
    ble.mesh_like = true;
    LightRecord b = lighting_classify_ble(ble, 100);
    CHECK(b.light_class == LIGHT_BLE_CANDIDATE);
    CHECK(b.make_model[0] == '\0');
    char mm[40] = "x";
    CHECK(!lighting_ble_vendor_hint(ble, mm, sizeof(mm)));

    // --- M675: adapter gate ---
    LightingGate off = lighting_gate(false);
    CHECK(!off.zigbee_channel_enabled && off.zigbee_channel_grayed);
    CHECK(std::strcmp(off.label, "needs an 802.15.4 sensor") == 0);
    LightingGate on = lighting_gate(true);
    CHECK(on.zigbee_channel_enabled && !on.zigbee_channel_grayed);

    // --- M675: census store + diff logging ---
    LightingCensus c1{}, c2{};
    CHECK(lighting_census_add(c1, hue));
    CHECK(lighting_census_add(c1, lifx));
    CHECK(lighting_census_add(c2, hue));
    lighting_set_log_sink(count_log);
    LightingDiff d = lighting_census_diff(c1, c2);
    CHECK(d.removed == 1 && d.added == 0);
    CHECK(g_log_lines == 1);
    CHECK(std::strstr(lighting_limit_text(), "cannot be") != nullptr);

    // --- M677: Hue command construction (phue model) ---
    LightState want{true, 50, 3000};
    LightCommand h = lighting_build_hue("tok123", "3", want);
    CHECK(std::strcmp(h.method, "PUT") == 0);
    CHECK(std::strcmp(h.path, "/api/tok123/lights/3/state") == 0);
    CHECK(std::strstr(h.body, "\"on\":true") != nullptr);
    CHECK(std::strstr(h.body, "\"bri\":127") != nullptr);   // 50% of 254
    CHECK(std::strstr(h.body, "\"ct\":333") != nullptr);    // 1e6/3000 mired

    // --- M677: LIFX construction (lifxlan model) ---
    LightCommand lp = lighting_build_lifx_power(7, 1, true);
    CHECK(lp.frame_len == 42);
    CHECK(lp.frame[0] == 42 && lp.frame[1] == 0);          // size
    CHECK(lp.frame[32] == 117 && lp.frame[33] == 0);       // LightSetPower
    CHECK(lp.frame[36] == 0xFF && lp.frame[37] == 0xFF);   // 65535 = on
    LightCommand lc = lighting_build_lifx_color(7, 2, 1000, 2000, 3000, 3500, 0);
    CHECK(lc.frame_len == 49);
    CHECK(lc.frame[32] == 102);                            // LightSetColor
    CHECK(lc.frame[36 + 7] == (3500 & 0xFF));              // kelvin LE

    // --- M677: ZCL construction (zigpy defs) ---
    LightCommand zo = lighting_build_zcl_onoff(true);
    CHECK(zo.zcl_cluster == 0x0006 && zo.zcl_command == 0x01);
    LightCommand zl = lighting_build_zcl_level(100);
    CHECK(zl.zcl_cluster == 0x0008 && zl.zcl_command == 0x04 && zl.frame[0] == 254);
    LightCommand zc = lighting_build_zcl_colortemp(3000);
    CHECK(zc.zcl_cluster == 0x0300 && zc.zcl_command == 0x0A);

    // --- M677: BLE Mesh construction (nimble model_cli) ---
    LightCommand mo = lighting_build_mesh_onoff(true, 5);
    CHECK(mo.mesh_opcode == 0x8202 && mo.frame[0] == 1 && mo.frame[1] == 5);
    LightCommand ml = lighting_build_mesh_level(100, 5);
    CHECK(ml.mesh_opcode == 0x8206);
    CHECK(ml.frame[0] == 0xFF && ml.frame[1] == 0x7F);     // 32767
    CHECK(lighting_mesh_lightness_not_built() == LC_ERR_NOT_BUILT);

    // --- M677: apply — scope, credentials, gate, read-back ---
    LightingCensus own{};
    lighting_census_add(own, lifx);
    lighting_census_add(own, hue);
    ZclLightObs zb{}; std::snprintf(zb.id, sizeof(zb.id), "zb:1");
    zb.clusters[0] = 0x0006; zb.clusters[1] = 0x0008; zb.cluster_count = 2;
    lighting_census_add(own, lighting_classify_zcl(zb, 100));
    LightingCredentials creds{true, true, true};
    LightingTransport tp{fake_send, fake_read};
    LightState on80{true, 80, 0};

    g_lie = false;
    CHECK(lighting_control_apply(own, "aa:2", on80, creds, false, tp) == LC_APPLIED);
    // Scope refusal: target not in own census.
    CHECK(lighting_control_apply(own, "ff:foreign", on80, creds, false, tp) ==
          LC_ERR_NOT_IN_CENSUS);
    // Lying device: read-back disagrees -> failed, never applied.
    g_lie = true;
    CHECK(lighting_control_apply(own, "aa:2", on80, creds, false, tp) ==
          LC_FAILED_READBACK);
    g_lie = false;
    // Hue without token -> credential refusal.
    LightingCredentials no_tok{false, true, true};
    CHECK(lighting_control_apply(own, "aa:1", on80, no_tok, false, tp) ==
          LC_ERR_NO_CREDENTIAL);
    // Zigbee without adapter -> adapter refusal; with adapter -> applied.
    CHECK(lighting_control_apply(own, "zb:1", on80, creds, false, tp) ==
          LC_ERR_ADAPTER_ABSENT);
    CHECK(lighting_control_apply(own, "zb:1", on80, creds, true, tp) == LC_APPLIED);
    // Gateway record: not a controllable fixture.
    LightingCensus own2{}; lighting_census_add(own2, dali);
    CHECK(lighting_control_apply(own2, "aa:3", on80, creds, true, tp) ==
          LC_ERR_BAD_TARGET);
    LightingControlGate cg = lighting_control_gate(false);
    CHECK(cg.zigbee_grayed && !cg.zigbee_enabled);

    std::printf("lighting: %d checks, %d failures\n", g_checks, g_fails);
    return g_fails == 0 ? 0 : 1;
}
