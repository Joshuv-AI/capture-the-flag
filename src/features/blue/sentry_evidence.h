#pragma once

#include <cstddef>
#include <cstdint>

// Sentry evidence bundles (SPEC-LOCKED.md, Sentry "Professional &
// community requirements" #1: evidence, not just alerts). Every
// Sentry alert captures a bundle: the raw advertisements/frames
// around the event, timestamps, and signal levels — showable in a
// client/professional report, made tamper-evident downstream by
// M58 signed-log integrity.
//
// Bundles are written through the platform logging API (Logging &
// export architecture, SPEC-LOCKED.md): every record carries
// provenance (source feature + detection context) and GPS
// coordinates WHEN a position source is available — absent when
// not, never estimated or fabricated.
//
// DEPENDENCY (Lane 1, logged in BUILD-LOG-2026-12-24.md): the
// platform logging API does not exist in the tree yet. This file
// defines the record format per the spec and a sink interface the
// logging lane binds via evidence_bind_plog(). Until bound, bundles
// live in the on-device rotation ring (the spec's always-on tier:
// capped store, oldest overwritten) and evidence_unlogged() counts
// what has NOT reached persistent logging — the state is stated,
// never hidden (Silent-Failure / Verified-Write rule).

enum EvidenceChannel : uint8_t {
    EV_CH_WIFI = 1 << 0,
    EV_CH_BLE = 1 << 1,
    EV_CH_MOTION = 1 << 2,   // CSI / radar premises feed (M15)
    EV_CH_DOOR = 1 << 3,     // door sensor adapter feed
    EV_CH_SUBGHZ = 1 << 4,
};

// Sentry detection classes (the nine required detections of
// SPEC-LOCKED.md's Sentry block, plus the M17/M20 classes the layer
// dispatches). Stable numbering: these values land in log records.
enum SentryDetClass : uint8_t {
    SDET_NEW_NETWORK = 1,    // det 1 — new Wi-Fi network/device (M14)
    SDET_EVIL_TWIN = 2,      // det 2 — rogue/evil-twin AP (M20)
    SDET_PAIRING = 3,        // det 3 — BLE pairing/connection attempt (M672)
    SDET_PROBING = 4,        // det 4 — repeated probing (M20)
    SDET_TRACKER = 5,        // det 5 — unfamiliar tracker/tag (M17)
    SDET_LINGERING = 6,      // det 6 — device lingering/approaching (M17/M15)
    SDET_JAM = 7,            // det 7 — sudden RF change / jamming (M21)
    SDET_DOOR = 8,           // det 8 — premises/door sensor trigger (M673)
    SDET_TAMPER = 9,         // det 9 — known device gone + returned (M14)
    SDET_WATCHLIST = 10,     // M17 watchlist hit
    SDET_FOLLOWER = 11,      // M17 follower flag
    SDET_ATTACK = 12,        // M20 active attack (deauth flood etc.)
};

constexpr std::size_t kEvidenceRawCap = 32;

struct EvidenceBundle {
    uint32_t alert_id;
    uint32_t now_s;
    uint8_t det_class;
    uint8_t channels;        // EvidenceChannel bitmask
    uint8_t score;           // corroboration score (see below)
    bool corroborated;       // >= 2 independent channels
    char source[16];         // provenance: originating feature ("sentry")
    char subject[33];        // device id / SSID the alert is about
    int8_t rssi;             // signal level at the event (0 = n/a)
    uint8_t raw[kEvidenceRawCap];  // raw advert/frame bytes around the event
    uint8_t raw_len;
    bool has_coords;         // false when no position source — never faked
    float lat;
    float lon;
};

// The platform log record: the bundle plus its provenance header,
// exactly what the logging lane persists (SD full store / internal
// rotation) and what the USB dashboard exports (JSON/CSV/KML).
struct SentryLogRecord {
    EvidenceBundle bundle;
    char feature[16];        // provenance: source feature
    char context[32];        // provenance: detection context (place/posture)
};

// Corroboration scoring (professional requirement #3): an alert
// corroborated by two independent channels ranks above a
// single-channel detection. Score = number of distinct channels;
// corroborated = score >= 2. This is the primary false-alarm
// control alongside baselining.
uint8_t evidence_corroboration_score(uint8_t channels);
bool evidence_corroborated(uint8_t channels);
// Rank comparator for alert lists: higher score first, then newer.
bool evidence_ranks_above(const EvidenceBundle &a, const EvidenceBundle &b);

// Platform logging sink (Lane 1 API, stubbed here per the header
// note). Return true only when the record was written AND verified
// (Verified-Write rule); a false return keeps the bundle counted
// as unlogged.
using PlogWriteFn = bool (*)(const SentryLogRecord &rec);
void evidence_bind_plog(PlogWriteFn fn);

// Capture one bundle. Assigns the alert id, computes corroboration,
// stores into the rotation ring, and offers the record to the
// bound plog sink. Returns the alert id (0 = ring write failed,
// which cannot happen with a rotation ring — kept for honesty).
uint32_t evidence_capture(uint8_t det_class, const char *subject, uint8_t channels,
                          int8_t rssi, const uint8_t *raw, uint8_t raw_len,
                          uint32_t now_s, const char *context,
                          bool has_coords, float lat, float lon);

std::size_t evidence_count();                       // bundles in the ring
bool evidence_at(std::size_t i, EvidenceBundle &out);  // oldest first
uint32_t evidence_unlogged();   // bundles never accepted by a plog sink
void evidence_reset();

// Retention policy hooks (watcher's-privacy requirement #5):
// configurable limits, enforced on every capture. 0 = unlimited
// on that axis. Defaults: 7 days / ring capacity.
void evidence_set_retention(uint32_t max_age_s, std::size_t max_bundles);
void evidence_retention(uint32_t &max_age_s, std::size_t &max_bundles);
// One-tap wipe support: clears the ring and the unlogged counter.
// (The dashboard's press-and-hold confirm is the dashboard lane's;
// this is the data operation it calls.)
void evidence_wipe();

const char *sentry_det_name(uint8_t det_class);
