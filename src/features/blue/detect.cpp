// Threat Watch detectors — see detect.h for provenance and scope.
// Classification is consumed from Lane 1's fingerprint pack output
// (category + display + confidence ride on DetectObs); this file owns
// only per-detector bookkeeping: distinct-id sets, persistence, and
// the plain-language summaries the screens render.

#include "features/blue/detect.h"

#include <cstdio>
#include <cstring>

#include "features/scan/fingerprints.h"

namespace {

// Bounded distinct-id sets: DRAM is the tight segment on the CYD
// build, so each detector keeps the 16 most relevant distinct ids.
constexpr std::size_t kMaxIds = 16;

// DRAM budget (integration link fix, Dec 24 2026): these sets are only
// ever added to, membership-tested, and counted -- the id strings are
// never read back -- so each entry stores a 64-bit FNV-1a hash of the
// id instead of the 18-char string: 292 B -> 136 B per set, 11 sets.
uint64_t id_hash(const char *id) {
    uint64_t h = 1469598103934665603ULL;
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(id);
         *p != 0; ++p) {
        h ^= *p;
        h *= 1099511628211ULL;
    }
    return h;
}
struct IdSet {
    uint64_t ids[kMaxIds];
    std::size_t count = 0;
    bool add(const char *id) {  // true when newly added
        const uint64_t h = id_hash(id);
        for (std::size_t i = 0; i < count; ++i)
            if (ids[i] == h) return false;
        if (count < kMaxIds) {
            ids[count] = h;
            ++count;
        }
        return true;
    }
    bool has(const char *id) const {
        const uint64_t h = id_hash(id);
        for (std::size_t i = 0; i < count; ++i)
            if (ids[i] == h) return true;
        return false;
    }
};

IdSet g_cameras, g_bodycams, g_flock, g_glasses, g_skimmers, g_raven;
IdSet g_flipper, g_pwn, g_pineapple, g_drones, g_trackers;
uint32_t g_lorawan = 0;
char g_netid_op[24] = "";
// RSSI sentinels start at -127 (silence), not 0: a zero-initialized
// "best" would outrank every real (negative) reading.
PentestStats g_pentest{0, 0, 0, 0, -127, -127, false};
DroneStats g_drone{0, 0, -127};
uint32_t g_findmy = 0;

// Tracker persistence (M137/M138): per tracker id, the set of
// 10-minute epochs it was sighted in + first/last sighting times.
struct TrackerTrack {
    char id[18];
    uint32_t epochs[8];
    std::size_t epoch_count;
    uint32_t first_s, last_s;
};
TrackerTrack g_tracks[8];
std::size_t g_track_count = 0;
char g_following_id[18] = "";

bool name_has(const DetectObs &o, const char *sub) {
    return o.name[0] != '\0' && std::strstr(o.name, sub) != nullptr;
}
bool display_has(const DetectObs &o, const char *sub) {
    return o.display[0] != '\0' && std::strstr(o.display, sub) != nullptr;
}

void track_observe(const DetectObs &o) {
    TrackerTrack *t = nullptr;
    for (std::size_t i = 0; i < g_track_count; ++i)
        if (std::strcmp(g_tracks[i].id, o.id) == 0) t = &g_tracks[i];
    if (t == nullptr) {
        if (g_track_count >= 8) return;
        t = &g_tracks[g_track_count++];
        std::snprintf(t->id, sizeof(t->id), "%s", o.id);
        t->epoch_count = 0;
        t->first_s = t->last_s = o.now_s;
    }
    t->last_s = o.now_s;
    const uint32_t epoch = o.now_s / 600;
    bool known = false;
    for (std::size_t i = 0; i < t->epoch_count; ++i)
        if (t->epochs[i] == epoch) known = true;
    if (!known && t->epoch_count < 8) t->epochs[t->epoch_count++] = epoch;
    if (t->epoch_count >= kTrackerEpochs &&
        t->last_s - t->first_s >= kTrackerSpanS)
        std::snprintf(g_following_id, sizeof(g_following_id), "%s", t->id);
}

}  // namespace

void detect_reset() {
    g_cameras = IdSet{};
    g_bodycams = IdSet{};
    g_flock = IdSet{};
    g_glasses = IdSet{};
    g_skimmers = IdSet{};
    g_raven = IdSet{};
    g_flipper = IdSet{};
    g_pwn = IdSet{};
    g_pineapple = IdSet{};
    g_drones = IdSet{};
    g_trackers = IdSet{};
    g_lorawan = 0;
    g_netid_op[0] = '\0';
    g_pentest = PentestStats{};
    g_pentest.flipper_best_rssi = -127;
    g_pentest.flipper_last_rssi = -127;
    g_drone = DroneStats{};
    g_drone.nearest_rssi = -127;
    g_findmy = 0;
    g_track_count = 0;
    g_following_id[0] = '\0';
}

void detect_observe(const DetectObs &o) {
    // M25 families, keyed on the pack's categories.
    if (o.category == FP_CAMERA) {
        g_cameras.add(o.id);
        if (display_has(o, "Flock") || name_has(o, "Flock")) g_flock.add(o.id);
    } else if (o.category == FP_BODYCAM) {
        g_bodycams.add(o.id);
    } else if (o.category == FP_GLASSES) {
        g_glasses.add(o.id);  // M142 Meta Detect rides the glasses class
    } else if (o.category == FP_SKIMMER) {
        g_skimmers.add(o.id);  // M466
    } else if (o.category == FP_DRONE) {
        if (g_drones.add(o.id) || o.rssi > g_drone.nearest_rssi)
            g_drone.nearest_rssi = o.rssi;
        g_drone.drones = static_cast<uint32_t>(g_drones.count);
        const bool rid = display_has(o, "Remote ID") || o.confidence >= 90;
        const uint8_t cls = drone_threat_class(rid, o.rssi);
        if (cls > g_drone.worst_class) g_drone.worst_class = cls;
    } else if (o.category == FP_TRACKER) {
        g_trackers.add(o.id);
        track_observe(o);
    }
    // M467 RAVEN: gunshot-mic arrays advertise under their own name;
    // a name hit is a mic-hunt hit regardless of pack category.
    if (name_has(o, "RAVEN")) g_raven.add(o.id);
    // M137: FindMy adverts count even when the pack left them generic.
    if (o.findmy) ++g_findmy;

    // M26 families ride the AP/client name+display classes.
    if (display_has(o, "Flipper") || name_has(o, "Flipper")) {
        g_flipper.add(o.id);
        if (o.rssi > g_pentest.flipper_best_rssi)
            g_pentest.flipper_best_rssi = o.rssi;
        g_pentest.flipper_nearer =
            g_pentest.flipper_last_rssi != -127 && o.rssi > g_pentest.flipper_last_rssi;
        g_pentest.flipper_last_rssi = o.rssi;
    }
    if (display_has(o, "Pwnagotchi") || name_has(o, "pwnagotchi")) {
        // M100: a pwnagotchi advertising its pwngrid peer beacon is a
        // pwngrid peer; the producer marks it in the display string.
        if (display_has(o, "pwngrid")) ++g_pentest.pwngrid;
        g_pwn.add(o.id);
    }
    if (display_has(o, "Pineapple") || name_has(o, "Pineapple"))
        g_pineapple.add(o.id);
    g_pentest.flipper = static_cast<uint32_t>(g_flipper.count);
    g_pentest.pwnagotchi = static_cast<uint32_t>(g_pwn.count);
    g_pentest.pineapple = static_cast<uint32_t>(g_pineapple.count);

    // M64: LoRaWAN NetID attribution for sub-GHz LoRaWAN frames.
    if (o.has_netid) {
        ++g_lorawan;
        std::snprintf(g_netid_op, sizeof(g_netid_op), "%s",
                      lorawan_netid_operator(o.netid, nullptr));
    }
}

const char *lorawan_netid_operator(uint32_t netid, uint8_t *type_out) {
    // NetID type is encoded in the DevAddr NwkID bits; the type value
    // carried on the frame's NetID is its leading-bit count per the
    // LoRaWAN spec's NetID type table (types 0..7). The built-in
    // operator table is deliberately small: reserved/experimental and
    // the two best-known allocations from the LoRa Alliance's public
    // NetID registry — everything else is honestly "unknown operator"
    // until a Definition Update pack extends the table.
    const uint32_t id = netid & 0x1FFFFF;
    if (type_out != nullptr) {
        // Type derives from the top bits of the 21-bit NetID field:
        // 0b0 -> 0, 0b10 -> 1, 0b110 -> 2, ... (leading-ones count).
        uint8_t t = 0;
        for (int bit = 20; bit >= 0 && t < 7; --bit) {
            if (id & (1u << bit)) ++t; else break;
        }
        *type_out = t;
    }
    if (id == 0x000000 || id == 0x000001) return "reserved / experimental";
    if (id == 0x000013) return "The Things Industries";
    if (id == 0x000024) return "Helium";
    return "unknown operator";
}

void hunt_stats(HuntStats &out) {
    out.cameras = static_cast<uint32_t>(g_cameras.count);
    out.bodycams = static_cast<uint32_t>(g_bodycams.count);
    out.flock = static_cast<uint32_t>(g_flock.count);
    out.glasses = static_cast<uint32_t>(g_glasses.count);
    out.skimmers = static_cast<uint32_t>(g_skimmers.count);
    out.raven = static_cast<uint32_t>(g_raven.count);
    out.lorawan = g_lorawan;
    std::snprintf(out.last_netid_op, sizeof(out.last_netid_op), "%s", g_netid_op);
}

void hunt_summary(char *buf, std::size_t n) {
    HuntStats s;
    hunt_stats(s);
    std::snprintf(buf, n,
                  "Camera & Mic Hunt\nCameras: %u  Body-cams: %u\n"
                  "Flock/ALPR: %u  Meta glasses: %u\n"
                  "Skimmers: %u  RAVEN mics: %u\nLoRaWAN frames: %u\n"
                  "Last NetID op: %s",
                  static_cast<unsigned>(s.cameras),
                  static_cast<unsigned>(s.bodycams),
                  static_cast<unsigned>(s.flock),
                  static_cast<unsigned>(s.glasses),
                  static_cast<unsigned>(s.skimmers),
                  static_cast<unsigned>(s.raven),
                  static_cast<unsigned>(s.lorawan),
                  s.lorawan ? s.last_netid_op : "-");
}

void pentest_stats(PentestStats &out) { out = g_pentest; }

void pentest_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n,
                  "Pentest Hardware\nFlipper Zero: %u (best %d dBm)\n"
                  "Flipper homing: %s\nPwnagotchi: %u  Pwngrid peers: %u\n"
                  "Pineapple APs: %u",
                  static_cast<unsigned>(g_pentest.flipper),
                  static_cast<int>(g_pentest.flipper_best_rssi),
                  g_pentest.flipper ? (g_pentest.flipper_nearer ? "nearer" : "farther/steady")
                                     : "-",
                  static_cast<unsigned>(g_pentest.pwnagotchi),
                  static_cast<unsigned>(g_pentest.pwngrid),
                  static_cast<unsigned>(g_pentest.pineapple));
}

uint8_t drone_threat_class(bool remote_id, int8_t rssi) {
    if (!remote_id) return rssi > -70 ? 4 : 1;
    if (rssi > -55) return 3;
    if (rssi >= -75) return 2;
    return 1;
}

const char *drone_threat_name(uint8_t cls) {
    switch (cls) {
        case 4: return "UNIDENTIFIED, CLOSE";
        case 3: return "Remote ID, close";
        case 2: return "Remote ID, near";
        case 1: return "Remote ID, far";
        default: return "none seen";
    }
}

void drone_stats(DroneStats &out) { out = g_drone; }

void drone_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n,
                  "Drone Watch\nDrones seen: %u\nNearest: %d dBm\n"
                  "Threat class: %s\nRemote ID is receive-only;\n"
                  "nothing is transmitted.",
                  static_cast<unsigned>(g_drone.drones),
                  static_cast<int>(g_drone.nearest_rssi),
                  drone_threat_name(g_drone.worst_class));
}

void tracker_stats(TrackerStats &out) {
    out.trackers = static_cast<uint32_t>(g_trackers.count);
    out.findmy = g_findmy;
    out.following = g_following_id[0] != '\0';
    std::snprintf(out.following_id, sizeof(out.following_id), "%s", g_following_id);
}

void tracker_summary(char *buf, std::size_t n) {
    TrackerStats s;
    tracker_stats(s);
    if (s.following) {
        std::snprintf(buf, n,
                      "AirTag Sniff\nTrackers: %u  FindMy ads: %u\n"
                      "One tracker has stayed\nwith you across %u+ stops\n"
                      "over 30+ min: %s\nIt may be following you.",
                      static_cast<unsigned>(s.trackers),
                      static_cast<unsigned>(s.findmy),
                      static_cast<unsigned>(kTrackerEpochs), s.following_id);
    } else {
        std::snprintf(buf, n,
                      "AirTag Sniff\nTrackers: %u  FindMy ads: %u\n"
                      "No tracker has followed\nyou across places yet.\n"
                      "Monitoring stays on.",
                      static_cast<unsigned>(s.trackers),
                      static_cast<unsigned>(s.findmy));
    }
}
