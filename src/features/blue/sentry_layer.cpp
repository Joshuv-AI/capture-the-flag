#include "sentry_layer.h"

#include <cstdio>
#include <cstring>

#include "noise_floor.h"
#include "notify.h"
#include "sentry.h"
#include "sentry_detect.h"
#include "sentry_forward.h"
#include "sentry_observe_record.h"
#include "sentry_packs.h"

namespace {
constexpr std::size_t kSetCap = 36;  // DRAM budget: trimmed from 48
constexpr std::size_t kPlacesCap = 4;

struct IdSet {
    char ids[kSetCap][18];
    std::size_t count = 0;
    bool contains(const char *id) const {
        for (std::size_t i = 0; i < count; ++i) {
            if (std::strcmp(ids[i], id) == 0) return true;
        }
        return false;
    }
    bool add(const char *id) {
        if (contains(id)) return false;
        if (count >= kSetCap) return false;
        std::snprintf(ids[count], 18, "%s", id);
        ++count;
        return true;
    }
};

struct SavedPlace {
    bool used = false;
    char name[16] = {};
    IdSet set;
};

struct Track {
    char id[18] = {};
    uint8_t kind = 0;
    int8_t rssi = 0;
    uint32_t first_s = 0, last_s = 0;
    uint16_t sightings = 0;
    bool linger_alerted = false;
    bool near_miss_sent = false;   // sampled near-miss emitted once per device
    bool unknown_sent = false;     // unknown-signature capture emitted once
    bool gone = false;  // baseline device absent past kTamperAbsentS
};

constexpr std::size_t kTrackCap = 28;  // DRAM budget: trimmed from 48
Track g_tracks[kTrackCap];
std::size_t g_track_count = 0;

SavedPlace g_places[kPlacesCap];
IdSet g_settling;       // picture being built in the open window
IdSet g_anchor;         // settled baseline of the current place
char g_place[16] = "";
uint8_t g_state = SL_OFF;
uint8_t g_posture = SL_STATIONARY;
uint8_t g_radio = RADIO_SENTRY;
uint32_t g_window_open_s = 0;
uint32_t g_last_change_s = 0;
bool g_anchor_known = false;  // current place has a saved baseline
uint8_t g_away_votes = 0, g_home_votes = 0;
uint32_t g_gps_m = 0;
bool g_gps_set = false;

Track *track_for(const char *id, bool create, uint8_t kind) {
    for (std::size_t i = 0; i < g_track_count; ++i) {
        if (std::strcmp(g_tracks[i].id, id) == 0) return &g_tracks[i];
    }
    if (!create || g_track_count >= kTrackCap) return nullptr;
    Track &t = g_tracks[g_track_count++];
    t = Track{};
    std::snprintf(t.id, sizeof(t.id), "%s", id);
    t.kind = kind;
    return &t;
}

SavedPlace *saved_for(const char *place, bool create) {
    for (auto &p : g_places) {
        if (p.used && std::strcmp(p.name, place) == 0) return &p;
    }
    if (!create) return nullptr;
    for (auto &p : g_places) {
        if (!p.used) {
            p.used = true;
            std::snprintf(p.name, sizeof(p.name), "%s", place);
            return &p;
        }
    }
    return nullptr;
}

void open_window(uint32_t now_s) {
    g_state = SL_SETTLING;
    g_window_open_s = now_s;
    g_last_change_s = now_s;
    g_settling = IdSet{};
    // Honest state (spec point 3): the device says it is learning
    // the room — as a pop-up, per the platform notification rule.
    notify_post(TIER_NOTICE, "Sentry is learning", "Learning the room", now_s);
}

void close_window(uint32_t now_s) {
    g_anchor = g_settling;
    g_state = SL_ARMED;
    g_posture = SL_STATIONARY;
    g_away_votes = g_home_votes = 0;
    SavedPlace *p = saved_for(g_place, true);
    if (p != nullptr) p->set = g_anchor;
    for (std::size_t i = 0; i < g_track_count; ++i) g_tracks[i].gone = false;
    notify_post(TIER_NOTICE, "Sentry settled", "Watching this place", now_s);
}

// Central dispatch: evidence bundle first (so the pop-up is never
// the only record), then the Sentry-tier pop-up (title + one short
// line ONLY — clean content discipline), then forwarding hooks.
uint32_t dispatch(uint8_t det_class, const char *subject, uint8_t channels,
                  int8_t rssi, const uint8_t *raw, uint8_t raw_len, uint32_t now_s) {
    char context[32];
    std::snprintf(context, sizeof(context), "%s/%s", g_place,
                  g_posture == SL_MOBILE ? "mobile" : "stationary");
    const uint32_t id = evidence_capture(det_class, subject, channels, rssi, raw,
                                         raw_len, now_s, context, false, 0, 0);
    EvidenceBundle b{};
    for (std::size_t i = 0; i < evidence_count(); ++i) {
        if (evidence_at(i, b) && b.alert_id == id) break;
    }
    char body[48];
    std::snprintf(body, sizeof(body), "%s", subject ? subject : "");
    notify_post(TIER_SENTRY, sentry_det_name(det_class), body, now_s);
    if (id != 0) sentry_forward_alert(b, g_place);
    // Structured observation record (adopted Dec 24, 2026): every
    // detection lands as a typed record with an outcome/label field
    // (unlabeled until a user/professional labels it) — the
    // improvement loop's raw material.
    ObsRecord rec{};
    rec.now_s = now_s;
    std::snprintf(rec.peer_id, sizeof(rec.peer_id), "%s", subject ? subject : "");
    rec.medium = channels;
    rec.rssi = rssi;
    rec.det_class = det_class;
    rec.score = b.score;
    rec.outcome = OUT_UNLABELED;
    rec.obs_class = OBS_CLASS_KNOWN;
    obsrec_emit(rec);
    return id;
}

bool appearance_class(uint8_t det_class) {
    return det_class == SDET_NEW_NETWORK || det_class == SDET_TRACKER ||
           det_class == SDET_LINGERING;
}
}  // namespace

void slayer_boot(const char *place, uint32_t now_s) {
    std::snprintf(g_place, sizeof(g_place), "%s", place ? place : "place");
    g_anchor = IdSet{};
    SavedPlace *p = saved_for(g_place, false);
    g_anchor_known = p != nullptr && p->set.count > 0;
    if (g_anchor_known) g_anchor = p->set;
    g_radio = RADIO_SENTRY;
    g_posture = SL_STATIONARY;
    open_window(now_s);
    // A saved baseline pre-loads the settling picture: devices that
    // match it are baseline from the first cycle, so a known place
    // settles on the fast min without an alert flood (spec point 6).
    if (g_anchor_known) g_settling = g_anchor;
}

void slayer_reset() {
    g_track_count = 0;
    for (auto &p : g_places) p = SavedPlace{};
    g_anchor = IdSet{};
    g_settling = IdSet{};
    g_state = SL_OFF;
    g_posture = SL_STATIONARY;
    g_radio = RADIO_SENTRY;
    g_anchor_known = false;
    g_away_votes = g_home_votes = 0;
    g_gps_set = false;
}

uint8_t slayer_state() { return g_state; }
uint8_t slayer_posture() { return g_posture; }

uint8_t slayer_coverage() {
    if (g_state == SL_SETTLING) return COV_SETTLING;
    if (g_radio == RADIO_OTHER_FEATURE) return COV_REDUCED_RADIO;
    if (g_posture == SL_MOBILE) return COV_MOBILE_PARTIAL;
    return COV_FULL;
}

const char *slayer_posture_label() { return g_posture == SL_MOBILE ? "Moving" : "Still"; }

const char *slayer_coverage_label() {
    switch (slayer_coverage()) {
        case COV_SETTLING: return "learning the room";
        case COV_REDUCED_RADIO: return "reduced — radio busy";
        case COV_MOBILE_PARTIAL: return "mobile — persistence only";
        default: return "full";
    }
}

void slayer_set_radio_owner(uint8_t owner, uint32_t now_s) {
    if (owner == g_radio) return;
    g_radio = owner;
    // Degraded coverage is STATED, as a pop-up (platform rule) —
    // once per transition, never buried in a feature screen.
    if (owner == RADIO_OTHER_FEATURE) {
        notify_post(TIER_NOTICE, "Sentry coverage reduced", "Another feature has the radio",
                    now_s);
    } else {
        notify_post(TIER_NOTICE, "Sentry coverage full", "Radio back with Sentry", now_s);
    }
}

void slayer_gps_distance(uint32_t metres, uint32_t now_s) {
    (void)now_s;
    g_gps_m = metres;
    g_gps_set = true;
}

void slayer_scan_cycle(const char *const *ids, std::size_t count, uint32_t now_s) {
    if (g_state == SL_SETTLING) {
        for (std::size_t i = 0; i < count; ++i) {
            if (g_settling.add(ids[i])) g_last_change_s = now_s;
        }
        return;
    }
    if (g_state != SL_ARMED || g_anchor.count == 0) return;
    // Overlap of this cycle's picture with the anchor baseline.
    std::size_t seen_anchor = 0;
    for (std::size_t i = 0; i < g_anchor.count; ++i) {
        for (std::size_t j = 0; j < count; ++j) {
            if (std::strcmp(g_anchor.ids[i], ids[j]) == 0) {
                ++seen_anchor;
                break;
            }
        }
    }
    const uint32_t overlap_pct = (seen_anchor * 100) / g_anchor.count;
    const bool gps_away = g_gps_set && g_gps_m > kPostureGpsAwayM;
    if (overlap_pct <= kPostureAwayPct || gps_away) {
        ++g_away_votes;
        g_home_votes = 0;
    } else if (overlap_pct >= kPostureHomePct && !gps_away) {
        ++g_home_votes;
        g_away_votes = 0;
    } else {
        g_away_votes = g_home_votes = 0;  // ambiguous: hysteresis holds
    }
    if (g_posture == SL_STATIONARY && g_away_votes >= kPostureCycles) {
        g_posture = SL_MOBILE;
        notify_post(TIER_NOTICE, "Sentry: moving", "Persistence checks stay on", now_s);
    } else if (g_posture == SL_MOBILE && g_home_votes >= kPostureCycles) {
        // Stopped somewhere the environment is stable and resembles
        // an anchor again: re-settle and return to Stationary
        // (spec: re-settling at each new stop). A place that does
        // not match the old anchor re-baselines under the current
        // place name; place naming on relocation is the UI lane's.
        open_window(now_s);
    }
}

uint32_t slayer_observe(const BlueObs &obs, const char *ssid, uint32_t now_s) {
    if (g_state == SL_OFF) return 0;
    if (g_state == SL_SETTLING) {
        if (g_settling.add(obs.id)) g_last_change_s = now_s;
    }
    Track *t = track_for(obs.id, true, obs.kind);
    if (t != nullptr) {
        if (t->sightings == 0) t->first_s = now_s;
        // Detection 9: known (baseline) device returns after a long
        // absence — one tamper pattern, read as a single event.
        if (t->gone && g_anchor.contains(obs.id)) {
            t->gone = false;
            return dispatch(SDET_TAMPER, obs.id, EV_CH_WIFI | EV_CH_BLE, obs.rssi,
                            nullptr, 0, now_s);
        }
        t->last_s = now_s;
        t->rssi = obs.rssi;
        if (t->sightings < 0xFFFF) ++t->sightings;
    }

    // M17 engine: watchlist + follower bits (trusted never alerts).
    const uint8_t bits = sentry_observe(obs.id, g_place, now_s);
    if (bits & SENTRY_ALERT_WATCHLIST) {
        return dispatch(SDET_WATCHLIST, obs.id, EV_CH_BLE, obs.rssi, nullptr, 0, now_s);
    }
    if (bits & SENTRY_ALERT_FOLLOWER) {
        return dispatch(SDET_FOLLOWER, obs.id, EV_CH_BLE, obs.rssi, nullptr, 0, now_s);
    }

    // Near-miss + unknown-signature capture (adopted Dec 24, 2026):
    // a non-baseline device building toward the lingering threshold
    // is a sampled near-miss; a tracker-kind device no pack names is
    // an unknown signature for the pack pipeline. Each once per
    // device here; sampling/caps live in the record module.
    if (t != nullptr && !g_anchor.contains(obs.id)) {
        if (!t->near_miss_sent && t->sightings == 3) {
            t->near_miss_sent = true;
            ObsRecord nm{};
            nm.now_s = now_s;
            std::snprintf(nm.peer_id, sizeof(nm.peer_id), "%s", obs.id);
            nm.medium = EV_CH_BLE;
            nm.channel_no = obs.channel;
            nm.rssi = obs.rssi;
            nm.det_class = SDET_LINGERING;
            nm.score = 1;
            obsrec_near_miss(nm);
        }
        if (!t->unknown_sent && obs.kind == BK_TRACKER &&
            sentry_packs_match(obs.id, nullptr, 0) == SPACK_NONE) {
            t->unknown_sent = true;
            ObsRecord un{};
            un.now_s = now_s;
            std::snprintf(un.peer_id, sizeof(un.peer_id), "%s", obs.id);
            un.medium = EV_CH_BLE;
            un.channel_no = obs.channel;
            un.rssi = obs.rssi;
            un.det_class = SDET_TRACKER;
            un.score = 1;
            obsrec_unknown_sig(un);
        }
    }

    // Definition packs: tracker fingerprints and verdicts classify
    // devices the baseline has never seen; evil-twin patterns match
    // on SSID. Pack hits are appearance-class for gating purposes.
    char label[32];
    const uint8_t pack_cls = sentry_packs_match(obs.id, label, sizeof(label));
    if (pack_cls == SPACK_TRACKER || pack_cls == SPACK_VERDICT) {
        if (g_state == SL_ARMED && g_posture == SL_STATIONARY) {
            return dispatch(SDET_TRACKER, obs.id, EV_CH_BLE, obs.rssi, nullptr, 0, now_s);
        }
        return 0;
    }
    if (ssid != nullptr && sentry_packs_match(ssid, label, sizeof(label)) == SPACK_EVIL_TWIN) {
        return slayer_attack_event(SDET_EVIL_TWIN, ssid, EV_CH_WIFI, obs.rssi, now_s);
    }

    if (g_state != SL_ARMED) return 0;             // window open: baseline is being built
    if (g_posture == SL_MOBILE) return 0;          // appearance = scenery while moving
    if (g_radio == RADIO_OTHER_FEATURE) return 0;  // cannot hear it: do not claim it

    // Detection 1: new network/device vs the settled baseline.
    if (!g_anchor.contains(obs.id)) {
        if (obs.kind == BK_AP || obs.kind == BK_BEACON) {
            return dispatch(SDET_NEW_NETWORK, obs.id,
                            obs.kind == BK_AP ? EV_CH_WIFI : EV_CH_BLE, obs.rssi,
                            nullptr, 0, now_s);
        }
        // Detection 6: a non-baseline device that keeps showing up
        // and stays is lingering — alert once per device.
        if (t != nullptr && !t->linger_alerted && t->sightings >= kLingerSightings &&
            now_s - t->first_s >= kLingerSpanS) {
            t->linger_alerted = true;
            return dispatch(SDET_LINGERING, obs.id, EV_CH_BLE, obs.rssi, nullptr, 0,
                            now_s);
        }
    }
    (void)appearance_class;
    return 0;
}

uint32_t slayer_attack_event(uint8_t det_class, const char *subject, uint8_t channels,
                             int8_t rssi, uint32_t now_s) {
    // Active-attack override (spec point 4): immediate, in every
    // state and posture. No gating here, by design.
    return dispatch(det_class, subject, channels, rssi, nullptr, 0, now_s);
}

void slayer_tick(uint32_t now_s) {
    // Baseline window adaptive close (spec point 2).
    if (g_state == SL_SETTLING) {
        const uint32_t min_s = g_anchor_known ? kSettleMinKnownS : kSettleMinNewS;
        const uint32_t elapsed = now_s - g_window_open_s;
        const bool stable = now_s - g_last_change_s >= kSettleStableS;
        if ((elapsed >= min_s && stable) || elapsed >= kSettleMaxS) close_window(now_s);
    }
    // Tamper absence marking (detection 9, first half).
    if (g_state == SL_ARMED) {
        for (std::size_t i = 0; i < g_track_count; ++i) {
            Track &t = g_tracks[i];
            if (!t.gone && t.sightings > 0 && g_anchor.contains(t.id) &&
                now_s - t.last_s >= kTamperAbsentS) {
                t.gone = true;
            }
        }
    }
    // Poll the gap detectors and dispatch.
    PairingAlert pa{};
    while (pairing_poll_alert(pa)) {
        dispatch(SDET_PAIRING, pa.target, EV_CH_BLE, 0, nullptr, 0, pa.now_s);
    }
    ProbingAlert pr{};
    while (probing_poll_alert(pr)) {
        dispatch(SDET_PROBING, pr.source, EV_CH_WIFI, 0, nullptr, 0, pr.now_s);
    }
    char door_id[24];
    uint32_t door_s = 0;
    while (door_poll_trigger(door_id, sizeof(door_id), door_s)) {
        dispatch(SDET_DOOR, door_id, EV_CH_DOOR, 0, nullptr, 0, door_s);
    }
}

bool slayer_baseline_export(const char *place, char *buf, std::size_t n) {
    SavedPlace *p = saved_for(place, false);
    if (p == nullptr) return false;
    std::size_t w = 0;
    for (std::size_t i = 0; i < p->set.count; ++i) {
        const int k = std::snprintf(buf + w, n - w, "%s\n", p->set.ids[i]);
        if (k < 0 || w + static_cast<std::size_t>(k) >= n) return false;
        w += static_cast<std::size_t>(k);
    }
    return true;
}

bool slayer_baseline_import(const char *place, const char *text) {
    if (text == nullptr) return false;
    SavedPlace *p = saved_for(place, true);
    if (p == nullptr) return false;
    p->set = IdSet{};
    const char *cur = text;
    while (*cur) {
        const char *eol = std::strchr(cur, '\n');
        const std::size_t len = eol ? static_cast<std::size_t>(eol - cur) : std::strlen(cur);
        if (len > 0 && len < 18) {
            char id[18];
            std::memcpy(id, cur, len);
            id[len] = 0;
            p->set.add(id);
        }
        if (!eol) break;
        cur = eol + 1;
    }
    return p->set.count > 0;
}

void slayer_set_retention(uint32_t max_age_s, std::size_t max_bundles) {
    evidence_set_retention(max_age_s, max_bundles);
}

std::size_t slayer_wipe() {
    const std::size_t cleared = evidence_count() + sentry_log_count();
    evidence_wipe();
    obsrec_wipe();
    noise_floor_wipe();
    for (auto &p : g_places) p = SavedPlace{};
    g_anchor = IdSet{};
    g_track_count = 0;
    sentry_reset();
    pairing_reset();
    probing_reset();
    door_trigger_reset();
    return cleared;
}

void slayer_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n,
                  "Sentry: always on\nState: %s\nPosture: %s\nCoverage: %s\n"
                  "Alerts logged: %u (%u unlogged)\nWatchlist: %u starred",
                  g_state == SL_SETTLING ? "learning the room"
                  : g_state == SL_ARMED  ? "watching"
                                         : "not booted",
                  slayer_posture_label(), slayer_coverage_label(),
                  static_cast<unsigned>(evidence_count()),
                  static_cast<unsigned>(evidence_unlogged()),
                  static_cast<unsigned>(watchlist_count()));
}
