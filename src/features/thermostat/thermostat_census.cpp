#include "features/thermostat/thermostat_census.h"

#include <cstdio>
#include <cstring>

namespace {

ThermRecord base(uint8_t cls, uint8_t section, const char *id, int8_t rssi,
                 uint32_t now_s) {
    ThermRecord r{};
    r.therm_class = cls;
    r.section = section;
    std::snprintf(r.id, sizeof(r.id), "%s", id);
    r.confidence = TCONF_REPORTED;
    r.thermostat_claimed = true;
    r.transport = BACNET_IP;
    r.rssi = rssi;
    r.first_seen_s = r.last_seen_s = now_s;
    return r;
}

bool has_u16(const uint16_t *vals, std::size_t n, uint16_t want) {
    for (std::size_t i = 0; i < n; ++i)
        if (vals[i] == want) return true;
    return false;
}

}  // namespace

const char *therm_class_name(uint8_t therm_class) {
    switch (therm_class) {
        case THERM_HOMEKIT: return "HomeKit thermostat";
        case THERM_VENSTAR: return "Venstar ColorTouch";
        case THERM_ZIGBEE: return "Zigbee thermostat";
        case THERM_BACNET: return "BACnet thermostat";
        case THERM_BACNET_DEVICE: return "BACnet building device";
        default: return "not a thermostat";
    }
}

const char *therm_section_name(uint8_t section) {
    return section == TSECTION_BUILDING ? "building" : "home";
}

const char *thermostat_limit_text() {
    return "Unpaired HomeKit census shows presence and the service "
           "model only. A BACnet device is called a thermostat only "
           "when its own object list says so. Thermostats reachable "
           "only through a vendor cloud (Nest, Ecobee cloud, Lyric "
           "cloud) are not censused — no cloud path ships.";
}

// Required characteristic short UUIDs of the HAP Thermostat service,
// per aiohomekit model/services/data.py (THERMOSTAT entry) resolved
// through model/characteristics/data.py:
//   0x000F CurrentHeatingCoolingState, 0x0033 TargetHeatingCoolingState,
//   0x0011 CurrentTemperature, 0x0035 TargetTemperature,
//   0x0036 TemperatureDisplayUnits.
bool hap_thermostat_service_complete(const HapThermObs &obs) {
    if (!has_u16(obs.services, obs.service_count, kHapThermostatService))
        return false;
    static const uint16_t kRequired[] = {0x000F, 0x0033, 0x0011, 0x0035, 0x0036};
    for (uint16_t c : kRequired)
        if (!has_u16(obs.thermostat_chars, obs.thermostat_char_count, c))
            return false;
    return true;
}

ThermRecord thermostat_classify_hap(const HapThermObs &obs, uint32_t now_s) {
    if (!hap_thermostat_service_complete(obs)) {
        ThermRecord r{};
        r.therm_class = THERM_NONE;
        return r;
    }
    ThermRecord r = base(THERM_HOMEKIT, TSECTION_HOME, obs.id, obs.rssi, now_s);
    // Make/model only from the accessory-information fields the
    // accessory itself publishes; empty stays a class-level label.
    if (obs.manufacturer[0] != '\0' && obs.model[0] != '\0')
        std::snprintf(r.make_model, sizeof(r.make_model), "%s %s",
                      obs.manufacturer, obs.model);
    else if (obs.model[0] != '\0')
        std::snprintf(r.make_model, sizeof(r.make_model), "%s", obs.model);
    return r;
}

ThermRecord thermostat_classify_venstar(const VenstarObs &obs, uint32_t now_s) {
    // The fingerprint IS the API surface: /query/info must have
    // answered. Anything less is not claimed as a Venstar.
    if (!obs.info_answered) {
        ThermRecord r{};
        r.therm_class = THERM_NONE;
        return r;
    }
    ThermRecord r = base(THERM_VENSTAR, TSECTION_HOME, obs.id, obs.rssi, now_s);
    if (obs.model[0] != '\0')
        std::snprintf(r.make_model, sizeof(r.make_model), "Venstar %s", obs.model);
    else
        std::snprintf(r.make_model, sizeof(r.make_model), "Venstar ColorTouch");
    if (obs.firmware[0] != '\0')
        std::snprintf(r.identifier, sizeof(r.identifier), "fw %s", obs.firmware);
    return r;
}

ThermRecord thermostat_classify_zcl(const ZclThermObs &obs, uint32_t now_s) {
    if (!has_u16(obs.clusters, obs.cluster_count, kZclThermostatCluster)) {
        ThermRecord r{};
        r.therm_class = THERM_NONE;
        return r;
    }
    // Class-level only: the cluster tell names no make/model.
    return base(THERM_ZIGBEE, TSECTION_HOME, obs.id, obs.rssi, now_s);
}

ThermRecord thermostat_classify_bacnet(const BacnetObs &obs, uint32_t now_s) {
    ThermRecord r = base(obs.object_list_says_thermostat ? THERM_BACNET
                                                         : THERM_BACNET_DEVICE,
                         TSECTION_BUILDING, obs.id, obs.rssi, now_s);
    r.thermostat_claimed = obs.object_list_says_thermostat;
    r.transport = obs.transport;
    if (obs.vendor_name[0] != '\0' && obs.model_name[0] != '\0')
        std::snprintf(r.make_model, sizeof(r.make_model), "%s %s",
                      obs.vendor_name, obs.model_name);
    else if (obs.model_name[0] != '\0')
        std::snprintf(r.make_model, sizeof(r.make_model), "%s", obs.model_name);
    std::snprintf(r.identifier, sizeof(r.identifier), "device %u",
                  static_cast<unsigned>(obs.device_instance));
    return r;
}

ThermostatGate thermostat_gate(bool zigbee_adapter_present,
                               bool mstp_adapter_present) {
    ThermostatGate g{};
    g.zigbee_enabled = zigbee_adapter_present;
    g.zigbee_grayed = !zigbee_adapter_present;
    if (g.zigbee_grayed)
        std::snprintf(g.zigbee_label, sizeof(g.zigbee_label),
                      "needs an 802.15.4 sensor");
    g.bacnet_mstp_enabled = mstp_adapter_present;
    g.bacnet_mstp_grayed = !mstp_adapter_present;
    if (g.bacnet_mstp_grayed)
        std::snprintf(g.bacnet_mstp_label, sizeof(g.bacnet_mstp_label),
                      "needs a serial building-bus sensor");
    g.bacnet_ip_enabled = true;  // BACnet/IP rides the LAN
    return g;
}

bool thermostat_census_add(ThermostatCensus &census, const ThermRecord &rec) {
    if (rec.therm_class == THERM_NONE) return false;
    for (std::size_t i = 0; i < census.count; ++i) {
        if (std::strcmp(census.records[i].id, rec.id) == 0) {
            uint32_t first = census.records[i].first_seen_s;
            census.records[i] = rec;
            census.records[i].first_seen_s = first;
            return true;
        }
    }
    if (census.count >= kThermostatCensusMax) return false;
    census.records[census.count++] = rec;
    return true;
}

const ThermRecord *thermostat_census_find(const ThermostatCensus &census,
                                          const char *id) {
    for (std::size_t i = 0; i < census.count; ++i)
        if (std::strcmp(census.records[i].id, id) == 0) return &census.records[i];
    return nullptr;
}

ThermostatDiff thermostat_census_diff(const ThermostatCensus &before,
                                      const ThermostatCensus &after) {
    ThermostatDiff d;
    for (std::size_t i = 0; i < after.count; ++i) {
        const ThermRecord *old = thermostat_census_find(before, after.records[i].id);
        if (old == nullptr)
            d.appeared.push_back(after.records[i].id);
        else if (old->therm_class != after.records[i].therm_class ||
                 old->section != after.records[i].section)
            d.changed.push_back(after.records[i].id);
    }
    for (std::size_t i = 0; i < before.count; ++i)
        if (thermostat_census_find(after, before.records[i].id) == nullptr)
            d.disappeared.push_back(before.records[i].id);
    return d;
}
