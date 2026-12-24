#include "features/home/home_nav.h"
#include <cctype>
#include <cstdio>
#include <cstring>
namespace {
const HomeThing kThings[] = {
    // Blue (detection/posture)
    {"fridge", "Fridge", HOME_BLUE, "home_blue_fridge", 3},
    {"thermostat", "Thermostat", HOME_BLUE, "home_blue_thermostat", 3},
    {"lights", "Lights", HOME_BLUE, "home_blue_lights", 3},
    {"garage", "Garage", HOME_BLUE, "home_blue_garage", 3},
    {"locks_doors", "Locks & Doors", HOME_BLUE, "home_blue_locks_doors", 3},
    {"cameras", "Cameras", HOME_BLUE, "home_blue_cameras", 3},
    {"remotes", "Remotes", HOME_BLUE, "home_blue_remotes", 3},
    {"registers", "Registers", HOME_BLUE, "home_blue_registers", 3},
    // Red (own-device control)
    {"fridge", "Fridge", HOME_RED, "home_red_fridge", 3},
    {"thermostat", "Thermostat", HOME_RED, "home_red_thermostat", 3},
    {"lights", "Lights", HOME_RED, "home_red_lights", 3},
    {"garage", "Garage", HOME_RED, "home_red_garage", 3},
    {"locks_doors", "Locks & Doors", HOME_RED, "home_red_locks_doors", 3},
    {"cameras", "Cameras", HOME_RED, "home_red_cameras", 3},
    {"remotes", "Remotes", HOME_RED, "home_red_remotes", 3},
    {"registers", "Registers", HOME_RED, "home_red_registers", 3},
};
// Aliases = upstream/source names grounded in the sibling spec lanes
// (fridge @162d111/ac0d360, lighting @ca1cb01/590e35f, POS @f55c66f,
// door census docs on this base). Search only; no capability claim.
const HomeRow kRows[] = {
    {"M54", "Door Census", "Door Lock cluster;Zigbee Door Lock;smart lock census",
     "locks_doors", HOME_BLUE, HOME_TILE, nullptr, "home", "door_census", "working"},
    {"M55", "Door Posture", "Door Posture grade;A-F posture ladder",
     "locks_doors", HOME_BLUE, HOME_FLOWSTEP, "M54", "home", "door_census", "working"},
    {"M56", "Threshold Lab", "Threshold Lab self-test;door probe self-test",
     "locks_doors", HOME_BLUE, HOME_FLOWSTEP, "M54", "home", "threshold_lab", "working"},
    {"M675", "Lighting Census", "Lighting Census;Zigbee lighting;ZCL On/Off;Level Control;Lutron;DALI gateway;Signify",
     "lights", HOME_BLUE, HOME_TILE, nullptr, "home", "lights", "working"},
    {"M674", "Register / POS Census", "POS Census;cash register;Verifone;Ingenico;Epson;Toshiba TEC;receipt printer",
     "registers", HOME_BLUE, HOME_TILE, nullptr, "commercial", "pos_census", "working"},
    {"M679", "Commercial Refrigeration Supervisor Census", "Danfoss AK-SM;AK-SM 800A;Dixell XWEB;Emerson E2;Site Supervisor;coldframe",
     "fridge", HOME_BLUE, HOME_TILE, nullptr, "commercial", "fridge_census", "working"},
    {"M676", "Refrigerator Control", "Samsung OCF;SmartThings Local;Home Connect Local;GE GEA;GE ERD;LG ThinQ",
     "fridge", HOME_RED, HOME_TILE, nullptr, "residential", "fridge", "working"},
    {"M678", "Commercial Refrigeration Control", "Modbus RTU;Danfoss EKC;Danfoss AK-CC;Eliwell IDPlus;Carel ir33;wb-mqtt-serial",
     "fridge", HOME_RED, HOME_FLOWSTEP, "M676", "commercial", "fridge", "working"},
    {"M677", "Lighting Control", "Philips Hue;Hue bridge;phue;LIFX;zigpy;Zigbee ZCL;BLE Mesh lighting",
     "lights", HOME_RED, HOME_TILE, nullptr, "home", "lights", "working"},
    {"M680", "Thermostat Census", "HomeKit HAP;Venstar;Zigbee ZCL Thermostat;BACnet thermostat",
     "thermostat", HOME_BLUE, HOME_TILE, nullptr, "home", "thermostat", "working"},
    {"M681", "Thermostat Control", "Venstar local API;HomeKit HAP write;ZCL thermostat write;BACnet WriteProperty",
     "thermostat", HOME_RED, HOME_TILE, nullptr, "home", "thermostat", "working"},
    {"M682", "Garage Door Control", "ratgdo;Security+ 2.0;Security+ 1.0;OpenGarage;dry contact opener",
     "garage", HOME_RED, HOME_TILE, nullptr, "home", "garage", "working"},
};
bool contains_ci(const char *hay, const char *needle) {
    if (!hay || !needle || !*needle) return false;
    for (const char *h = hay; *h; ++h) {
        const char *a = h, *b = needle;
        while (*a && *b && std::tolower((unsigned char)*a) == std::tolower((unsigned char)*b)) { ++a; ++b; }
        if (!*b) return true;
    }
    return false;
}
}  // namespace
std::size_t home_thing_count(HomeSide side) {
    std::size_t n = 0; for (auto &t : kThings) if (t.side == side) ++n; return n;
}
const HomeThing *home_thing_at(HomeSide side, std::size_t i) {
    for (auto &t : kThings) {
        if (t.side == side && i-- == 0) return &t;
    }
    return nullptr;
}
const HomeThing *home_thing_find(HomeSide side, const char *thing_id) {
    for (auto &t : kThings) {
        if (t.side == side && std::strcmp(t.id, thing_id) == 0) return &t;
    }
    return nullptr;
}
std::size_t home_row_count() { return sizeof(kRows) / sizeof(kRows[0]); }
const HomeRow *home_row_at(std::size_t i) { return i < home_row_count() ? &kRows[i] : nullptr; }
const HomeRow *home_row_find(const char *row_id) {
    for (auto &r : kRows) {
        if (std::strcmp(r.id, row_id) == 0) return &r;
    }
    return nullptr;
}
std::size_t home_rows_for_thing(HomeSide side, const char *thing_id, const HomeRow **out, std::size_t cap) {
    std::size_t n = 0;
    for (auto &r : kRows) if (r.side == side && std::strcmp(r.thing_id, thing_id) == 0) { if (out && n < cap) out[n] = &r; ++n; }
    return n;
}
std::size_t home_search(const char *query, const HomeRow **out, std::size_t cap) {
    if (!query || !*query) return 0;
    std::size_t n = 0;
    for (auto &r : kRows) {
        const HomeThing *t = home_thing_find(r.side, r.thing_id);
        if (contains_ci(r.name, query) || contains_ci(r.aliases, query) ||
            contains_ci(r.id, query) || (t && contains_ci(t->name, query))) {
            if (out && n < cap) out[n] = &r;
            ++n;
        }
    }
    return n;
}
bool home_search_hits(const char *query, const char *row_id) {
    const HomeRow *out[16]; std::size_t n = home_search(query, out, 16);
    for (std::size_t i = 0; i < n && i < 16; ++i) if (std::strcmp(out[i]->id, row_id) == 0) return true;
    return false;
}
void home_thing_summary(HomeSide side, const char *thing_id, char *buf, std::size_t n) {
    const HomeThing *t = home_thing_find(side, thing_id);
    if (!t) { std::snprintf(buf, n, "Unknown thing."); return; }
    // Per-thing honest bodies. Detection up top; on Red, control below
    // the detection summary where the model puts both on one screen.
    if (std::strcmp(thing_id, "fridge") == 0 && side == HOME_BLUE) {
        std::snprintf(buf, n,
            "Detection (shared census engine view)\n"
            "Home section: residential fridge census view (shared census engine)\n"
            "Commercial section:\nM679 Commercial Refrigeration Supervisor Census - working (fridge_census engine screen)\n"
            "No fridge-only scan is started here.");
        return;
    }
    if (std::strcmp(thing_id, "fridge") == 0) {
        std::snprintf(buf, n,
            "Detection summary (shared census engine view)\n"
            "Residential section:\nM676 Refrigerator Control - working (fridge engine screen)\n"
            "Commercial section:\nM678 Commercial Refrigeration Control - working, flow-step of M676\n"
            "Control drives shared channels only; nothing faked.");
        return;
    }
    if (std::strcmp(thing_id, "lights") == 0 && side == HOME_BLUE) {
        std::snprintf(buf, n, "Detection (shared census engine view)\nM675 Lighting Census - working (lights engine screen)\n802.15.4 channel: needs an 802.15.4 sensor (adapter-gated)");
        return;
    }
    if (std::strcmp(thing_id, "lights") == 0) {
        std::snprintf(buf, n, "Detection summary (shared census engine view)\nControl below:\nM677 Lighting Control - working (lights engine screen)\nOwn lights / own networks only.");
        return;
    }
    if (std::strcmp(thing_id, "locks_doors") == 0 && side == HOME_BLUE) {
        std::snprintf(buf, n, "Detection up top:\nM54 Door Census - working (shared door engine)\nM55 Door Posture - flow-step of M54\nM56 Threshold Lab - flow-step of M54\nDoor engine summary below.");
        return;
    }
    if (std::strcmp(thing_id, "registers") == 0 && side == HOME_BLUE) {
        std::snprintf(buf, n, "Detection only - no interaction, no Red pair.\nM674 Register / POS Census - working (pos_census engine, summary below)\nCommercial section: registers / POS terminals");
        return;
    }
    if (std::strcmp(thing_id, "cameras") == 0) {
        std::snprintf(buf, n, "Home-context view over the shared camera engine.\nNot a second home for M31 Camera Census or M25 Recorder Detection - they keep their category homes.\nNo cameras seen yet in this view.");
        return;
    }
    if (std::strcmp(thing_id, "thermostat") == 0 && side == HOME_BLUE) {
        std::snprintf(buf, n, "Detection (shared census engine view)\nM680 Thermostat Census - working (thermostat engine screen)\nHome section + Building section on the engine screen.");
        return;
    }
    if (std::strcmp(thing_id, "thermostat") == 0) {
        std::snprintf(buf, n, "Detection summary (shared census engine view)\nControl below:\nM681 Thermostat Control - working (thermostat engine screen)\nOwn thermostats only, verified by read-back.");
        return;
    }
    if (std::strcmp(thing_id, "garage") == 0 && side == HOME_BLUE) {
        std::snprintf(buf, n, "Detection view over M54 Door Census (garage-opener class).\nControl lives on Red -> Home -> Garage (M682).");
        return;
    }
    if (std::strcmp(thing_id, "garage") == 0) {
        std::snprintf(buf, n, "Own-device control:\nM682 Garage Door Control - working (garage engine screen)\nDetection up top is M54's, on the Blue side.");
        return;
    }
    if (std::strcmp(thing_id, "remotes") == 0) {
        std::snprintf(buf, n, "%s destination over the shared IR / sub-GHz engines.\nGeneral IR/sub-GHz rows keep their own category homes; no own-home remote row on this base yet - pending.",
                      side == HOME_BLUE ? "Detection" : "Own-home control");
        return;
    }
    if (std::strcmp(thing_id, "locks_doors") == 0) {
        std::snprintf(buf, n, "Own-device control side.\nNo own-lock control row on this base - pending.\nDetection/posture lives on Blue -> Home -> Locks & Doors (M54/M55/M56).");
        return;
    }
    // registers red
    std::snprintf(buf, n, "No Red pair for Registers by design (M674 is detection only).\nSee Blue -> Home -> Registers.");
}
