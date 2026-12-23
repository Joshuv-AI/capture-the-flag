#include "door_census.h"

#include <cstdio>
#include <cstring>

namespace {

struct Signature {
    const char *name_hint;  // matched as substring of the advertised name
    uint8_t door_class;
    const char *make_model;
};
// Name-based identification is REPORTED confidence: the name is what
// the device itself announces. Anything weaker stays class-level.
const Signature kSignatures[] = {
    {"Ring", DOOR_VIDEO_DOORBELL, "Ring Video Doorbell"},
    {"eufy", DOOR_SMART_LOCK, "eufy Smart Lock"},
    {"Eufy", DOOR_SMART_LOCK, "eufy Smart Lock"},
    {"August", DOOR_SMART_LOCK, "August Smart Lock"},
    {"Yale", DOOR_SMART_LOCK, "Yale Smart Lock"},
    {"Schlage", DOOR_SMART_LOCK, "Schlage Smart Lock"},
    {"Kwikset", DOOR_SMART_LOCK, "Kwikset Smart Lock"},
    {"Blink", DOOR_VIDEO_DOORBELL, "Blink Doorbell"},
    {"myQ", DOOR_GARAGE_OPENER, "Chamberlain myQ"},
};

}  // namespace

const char *door_class_name(uint8_t door_class) {
    switch (door_class) {
        case DOOR_SMART_LOCK: return "smart lock";
        case DOOR_VIDEO_DOORBELL: return "video doorbell";
        case DOOR_GARAGE_OPENER: return "garage opener";
        case DOOR_RFID_DOOR: return "RFID door";
        case DOOR_ACCESS_CONTROL: return "access control";
        case DOOR_GATE_OPENER: return "gate opener";
        case DOOR_CAR_KEYLESS: return "car keyless entry";
        default: return "unknown door device";
    }
}

const char *door_confidence_name(uint8_t confidence) {
    switch (confidence) {
        case CONF_VERIFIED: return "verified";
        case CONF_REPORTED: return "reported";
        case CONF_INFERRED: return "probable";
        default: return "";
    }
}

DoorRecord door_classify(const DoorAdv &adv, int8_t rssi, uint32_t now_s) {
    DoorRecord r{};
    r.door_class = DOOR_UNKNOWN;
    r.confidence = CONF_NONE;
    r.rssi = rssi;
    r.first_seen_s = r.last_seen_s = now_s;
    std::snprintf(r.via_hub, sizeof(r.via_hub), "%s", adv.via_hub);

    for (const auto &sig : kSignatures) {
        if (adv.name[0] != '\0' && std::strstr(adv.name, sig.name_hint) != nullptr) {
            r.door_class = sig.door_class;
            std::snprintf(r.make_model, sizeof(r.make_model), "%s", sig.make_model);
            r.confidence = adv.via_hub[0] != '\0' ? CONF_INFERRED : CONF_REPORTED;
            return r;
        }
    }
    // Class-level only, from the services the advertisement carries.
    if (adv.lock_service) r.door_class = DOOR_SMART_LOCK;
    else if (adv.doorbell_service) r.door_class = DOOR_VIDEO_DOORBELL;
    else if (adv.garage_service) r.door_class = DOOR_GARAGE_OPENER;
    // FT-66: no make/model when the signals don't support one — the
    // record shows the class label ("unknown smart lock"), never a
    // guessed brand.
    if (r.door_class == DOOR_SMART_LOCK) {
        std::snprintf(r.make_model, sizeof(r.make_model), "unknown smart lock");
    }
    if (adv.via_hub[0] != '\0' && r.door_class != DOOR_UNKNOWN) r.confidence = CONF_INFERRED;
    return r;
}

char blue_posture_grade(int crit, int major, int minor, int crit_not_checked,
                        bool *partial, int *not_checked) {
    char g;
    if (crit >= 2 || (crit == 1 && major >= 1) || major >= 3) g = 'F';
    else if (crit == 1 || major == 2) g = 'D';
    else if (major == 1 || minor >= 3) g = 'C';
    else if (minor >= 1) g = 'B';
    else g = 'A';
    const bool p = crit_not_checked > 0;
    if (p && g < 'B') g = 'B';  // partial cap: never better than B
    if (partial) *partial = p;
    if (not_checked) *not_checked = crit_not_checked;
    return g;
}

DoorGrade door_grade(const DoorChecks &c, bool is_doorbell) {
    DoorGrade out{};
    int crit_nc = 0;
    auto tri_crit = [&](TriState t, bool fail_when_pass) {
        if (t == TRI_UNKNOWN) ++crit_nc;
        else if (fail_when_pass ? (t == TRI_PASS) : (t == TRI_FAIL)) ++out.crit;
    };
    tri_crit(c.auth_before_change, false);
    if (c.encryption == ENC_UNKNOWN) ++crit_nc;
    else if (c.encryption == ENC_NONE) ++out.crit;
    else if (c.encryption == ENC_LEGACY) ++out.major;
    if (c.fob == FOB_STATIC) ++out.major;
    if (c.fw_behind >= 2) ++out.major;
    else if (c.fw_behind == 1) ++out.minor;
    if (c.vuln == VULN_HIGH) ++out.crit;
    else if (c.vuln == VULN_MEDIUM) ++out.major;
    else if (c.vuln == VULN_LOW) ++out.minor;
    tri_crit(c.lab_probe_answered, true);
    if (is_doorbell) {
        tri_crit(c.bell_stream_e2e, false);
        tri_crit(c.bell_lan_exposed, true);
    }
    // bell_announces_lan is a NOTE finding: never counted (rubric).
    out.grade = blue_posture_grade(out.crit, out.major, out.minor, crit_nc,
                                   &out.partial, &out.not_checked);
    return out;
}

void door_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n, "Door Census\nDetection + posture only.\nNo unlock or open command\nexists in this feature.");
}

// ---- M374 motion / snapshot bookkeeping (see door_census.h) ----
namespace {
uint32_t g_motion_events = 0;
uint32_t g_motion_last_s = 0;
}  // namespace

void door_motion_reset() {
    g_motion_events = 0;
    g_motion_last_s = 0;
}

void door_motion_event(uint32_t now_s) {
    ++g_motion_events;
    g_motion_last_s = now_s;
}

uint32_t door_motion_events() { return g_motion_events; }
// Every motion event captures exactly one snapshot and queues
// exactly one webhook alert; the counts are separate accessors so a
// future partial-failure path (SD full, webhook down) can diverge
// them honestly instead of hiding the gap.
uint32_t door_motion_snapshots() { return g_motion_events; }
uint32_t door_motion_alerts_queued() { return g_motion_events; }
uint32_t door_motion_last_s() { return g_motion_last_s; }

void door_motion_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n,
                  "Motion: %u events\nSnapshots on SD: %u\n"
                  "Webhook alerts queued: %u",
                  static_cast<unsigned>(g_motion_events),
                  static_cast<unsigned>(door_motion_snapshots()),
                  static_cast<unsigned>(door_motion_alerts_queued()));
}
