#include "features/lighting/lighting_census.h"

#include <cstdio>
#include <cstring>

namespace {

bool contains(const char *hay, const char *needle) {
    return hay != nullptr && hay[0] != '\0' &&
           std::strstr(hay, needle) != nullptr;
}

LightRecord base(uint8_t cls, const char *id, int8_t rssi, uint32_t now_s) {
    LightRecord r{};
    r.light_class = cls;
    std::snprintf(r.id, sizeof(r.id), "%s", id);
    r.confidence = LCONF_REPORTED;
    r.fixtures_claimed = true;
    r.rssi = rssi;
    r.first_seen_s = r.last_seen_s = now_s;
    return r;
}

LightingLogFn g_log_sink = nullptr;

void log_line(const char *kind, const LightRecord &r) {
    if (g_log_sink == nullptr) return;
    char line[128];
    std::snprintf(line, sizeof(line), "lighting-census %s %s %s", kind, r.id,
                  light_class_name(r.light_class));
    g_log_sink(line);
}

}  // namespace

const char *light_class_name(uint8_t light_class) {
    switch (light_class) {
        case LIGHT_HUB: return "lighting hub";
        case LIGHT_WIFI_BULB: return "Wi-Fi bulb";
        case LIGHT_GATEWAY: return "lighting gateway";
        case LIGHT_ZIGBEE: return "Zigbee/Thread light";
        case LIGHT_BLE_CANDIDATE: return "BLE lighting (class-level)";
        default: return "not lighting";
    }
}

const char *light_confidence_name(uint8_t confidence) {
    switch (confidence) {
        case LCONF_REPORTED: return "reported";
        case LCONF_INFERRED: return "probable";
        default: return "";
    }
}

const char *lighting_limit_text() {
    return "Dumb fixtures with no radio or network presence cannot be "
           "detected. This census finds lighting devices and their "
           "controllers, never the mere presence of light.";
}

LightRecord lighting_classify_lan(const LanLightObs &obs, uint32_t now_s) {
    // Hub fingerprints (DOOR-SIGNATURES hub pattern): the hub is the
    // network-visible device; its lights are inferred, so the record
    // carries via_hub + INFERRED for the inferred lights.
    if (contains(obs.mdns_service, "_hue._tcp") ||
        contains(obs.ssdp_model, "Philips hue") ||
        contains(obs.hostname, "Philips-hue") ||
        contains(obs.hostname, "hue-bridge")) {
        LightRecord r = base(LIGHT_HUB, obs.id, obs.rssi, now_s);
        std::snprintf(r.make_model, sizeof(r.make_model),
                      "Philips Hue Bridge");
        r.via_hub = true;  // lights behind it are inferred, not seen
        return r;
    }
    if (contains(obs.hostname, "LIFX") || contains(obs.hostname, "lifx")) {
        LightRecord r = base(LIGHT_WIFI_BULB, obs.id, obs.rssi, now_s);
        std::snprintf(r.make_model, sizeof(r.make_model), "LIFX bulb");
        return r;
    }
    if (contains(obs.hostname, "nanoleaf") ||
        contains(obs.hostname, "Nanoleaf")) {
        LightRecord r = base(LIGHT_WIFI_BULB, obs.id, obs.rssi, now_s);
        std::snprintf(r.make_model, sizeof(r.make_model), "Nanoleaf");
        return r;
    }
    if (contains(obs.hostname, "yeelight") ||
        contains(obs.hostname, "Yeelight")) {
        LightRecord r = base(LIGHT_WIFI_BULB, obs.id, obs.rssi, now_s);
        std::snprintf(r.make_model, sizeof(r.make_model), "Yeelight");
        return r;
    }
    // Commercial gateways: LAN hosts only. A DALI gateway record
    // never claims fixtures (fixtures_claimed stays false).
    if (contains(obs.hostname, "dali") || contains(obs.hostname, "DALI") ||
        contains(obs.ssdp_model, "DALI")) {
        LightRecord r = base(LIGHT_GATEWAY, obs.id, obs.rssi, now_s);
        std::snprintf(r.make_model, sizeof(r.make_model),
                      "DALI gateway (host only)");
        r.fixtures_claimed = false;
        return r;
    }
    if (contains(obs.hostname, "lutron") ||
        contains(obs.hostname, "Lutron")) {
        LightRecord r = base(LIGHT_GATEWAY, obs.id, obs.rssi, now_s);
        std::snprintf(r.make_model, sizeof(r.make_model),
                      "Lutron bridge/processor (host only)");
        r.fixtures_claimed = false;
        return r;
    }
    LightRecord r{};
    r.light_class = LIGHT_NONE;
    return r;
}

LightRecord lighting_classify_ble(const BleLightObs &obs, uint32_t now_s) {
    // Class-level only. Vendor fingerprints are NOT built (no pooled
    // source); a mesh-shaped advert is honestly just a candidate.
    if (!obs.mesh_like && obs.name[0] == '\0') {
        LightRecord r{};
        r.light_class = LIGHT_NONE;
        return r;
    }
    LightRecord r = base(LIGHT_BLE_CANDIDATE, obs.id, obs.rssi, now_s);
    r.confidence = LCONF_NONE;  // class-level: no make/model asserted
    return r;
}

bool lighting_ble_vendor_hint(const BleLightObs &, char *, std::size_t) {
    return false;  // seam only — pack research item, nothing invented
}

LightRecord lighting_classify_zcl(const ZclLightObs &obs, uint32_t now_s) {
    bool has_onoff = false, has_level = false;
    for (std::size_t i = 0; i < obs.cluster_count; ++i) {
        if (obs.clusters[i] == 0x0006) has_onoff = true;
        if (obs.clusters[i] == 0x0008) has_level = true;
    }
    // The light tell is Level Control (0x0008); On/Off (0x0006) alone
    // is shared with switches/plugs and is NOT claimed as a light.
    if (!has_level) {
        LightRecord r{};
        r.light_class = LIGHT_NONE;
        (void)has_onoff;
        return r;
    }
    return base(LIGHT_ZIGBEE, obs.id, obs.rssi, now_s);
}

LightingGate lighting_gate(bool adapter_present) {
    LightingGate g{};
    g.adapter_present = adapter_present;
    g.zigbee_channel_enabled = adapter_present;
    g.zigbee_channel_grayed = !adapter_present;
    if (!adapter_present) {
        std::snprintf(g.label, sizeof(g.label),
                      "needs an 802.15.4 sensor");
    }
    return g;
}

bool lighting_census_add(LightingCensus &census, const LightRecord &rec) {
    if (rec.light_class == LIGHT_NONE) return false;
    for (std::size_t i = 0; i < census.count; ++i) {
        if (std::strcmp(census.records[i].id, rec.id) == 0) {
            census.records[i].light_class = rec.light_class;
            census.records[i].confidence = rec.confidence;
            census.records[i].rssi = rec.rssi;
            census.records[i].last_seen_s = rec.last_seen_s;
            return true;
        }
    }
    if (census.count >= kLightingCensusMax) return false;
    census.records[census.count++] = rec;
    return true;
}

const LightRecord *lighting_census_find(const LightingCensus &census,
                                        const char *id) {
    for (std::size_t i = 0; i < census.count; ++i) {
        if (std::strcmp(census.records[i].id, id) == 0)
            return &census.records[i];
    }
    return nullptr;
}

void lighting_set_log_sink(LightingLogFn fn) { g_log_sink = fn; }

LightingDiff lighting_census_diff(const LightingCensus &before,
                                  const LightingCensus &after) {
    LightingDiff d{};
    for (std::size_t i = 0; i < after.count; ++i) {
        const LightRecord *old = lighting_census_find(before, after.records[i].id);
        if (old == nullptr) {
            ++d.added;
            log_line("added", after.records[i]);
        } else if (old->light_class != after.records[i].light_class ||
                   old->confidence != after.records[i].confidence) {
            ++d.changed;
            log_line("changed", after.records[i]);
        }
    }
    for (std::size_t i = 0; i < before.count; ++i) {
        if (lighting_census_find(after, before.records[i].id) == nullptr) {
            ++d.removed;
            log_line("removed", before.records[i]);
        }
    }
    return d;
}
