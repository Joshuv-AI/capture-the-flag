#pragma once

#include <cstddef>
#include <cstdint>

#include "blue_types.h"
#include "sentry_evidence.h"

// THE SENTRY LAYER (M16 as re-decided, Joshua Dec 24, 2026,
// SPEC-LOCKED.md Sentry block): Sentry is NOT a tappable feature or
// mode. It is an always-on background layer, running from boot in
// every context, with no on/off entry point and no home tile as a
// mode. This file is that layer. It:
//   - runs the boot/relocation baseline window (M14 behaviour:
//     adaptive close with min/max, honest "learning the room"
//     state, active-attack override, saved per-place baselines);
//   - selects stationary/mobile posture itself, with hysteresis,
//     and exposes the small posture indicator;
//   - dispatches the nine required detections as evidence bundles
//     (sentry_evidence) + two-tier pop-ups (notify) + forwarding
//     (sentry_forward), ranked by corroboration;
//   - states degraded coverage honestly when another feature owns
//     the radio — it never pretends full coverage.
// The pre-existing sentry.cpp engine (M17 watchlist/follower lists,
// sighting log, duty cycle) stays the M17 data engine; this layer
// consumes its alert bits and dispatches them.

// Baseline window bounds (M14 boot behaviour, spec points 1-2, 6):
// the window closes when the environment picture stops changing
// materially for kSettleStableS, never before the min (slow-beaconing
// devices must be heard into the baseline), never after the max.
// A place with a saved baseline settles on the fast min.
constexpr uint32_t kSettleMinNewS = 120;
constexpr uint32_t kSettleMinKnownS = 30;
constexpr uint32_t kSettleMaxS = 600;
constexpr uint32_t kSettleStableS = 30;

// Tamper pattern (detection 9): a baseline device absent for at
// least this long and then seen again is one tamper alert.
constexpr uint32_t kTamperAbsentS = 300;

// Lingering (detection 6): a non-baseline device sighted at least
// this many times spanning at least this long is lingering.
constexpr uint8_t kLingerSightings = 5;
constexpr uint32_t kLingerSpanS = 120;

// Posture hysteresis: posture flips only after this many
// consecutive scan cycles agree — no flapping at the boundary.
constexpr uint8_t kPostureCycles = 3;
// Environment overlap (vs the anchor place's baseline set) at or
// above kPostureHomePct reads as "at the anchor"; at or below
// kPostureAwayPct reads as "away / moving".
constexpr uint8_t kPostureHomePct = 70;
constexpr uint8_t kPostureAwayPct = 40;
// GPS (when an adapter is fitted) beyond this distance from the
// anchor is one "away" vote per cycle. No GPS = RF turnover only;
// distance is never estimated from RF.
constexpr uint32_t kPostureGpsAwayM = 100;

enum SentryState : uint8_t {
    SL_OFF = 0,        // before slayer_boot() only — never a user state
    SL_SETTLING,       // baseline window open; appearance alerts held
    SL_ARMED,          // baseline closed; full posture-dependent judging
};

enum SentryPosture : uint8_t {
    SL_STATIONARY = 0,
    SL_MOBILE = 1,
};

enum SentryCoverage : uint8_t {
    COV_FULL = 0,
    COV_SETTLING,        // baseline window open (stated, never hidden)
    COV_REDUCED_RADIO,   // another feature owns the radio
    COV_MOBILE_PARTIAL,  // mobile posture: appearance class off by design
};

enum RadioOwner : uint8_t {
    RADIO_SENTRY = 0,      // Sentry's scan schedule owns the radio
    RADIO_OTHER_FEATURE,   // an active feature owns it: coverage degrades
};

// Boot the layer. Called once from platform init — there is no user
// path that starts or stops Sentry. place = the anchor place name
// the boot point will be saved under once settled.
void slayer_boot(const char *place, uint32_t now_s);
void slayer_reset();  // tests + wipe only; not a user control

uint8_t slayer_state();
uint8_t slayer_posture();
uint8_t slayer_coverage();
const char *slayer_posture_label();   // small-indicator text: "Still" / "Moving"
const char *slayer_coverage_label();  // honest coverage text for status surfaces

// Radio-sharing honesty: the scan core / feature registry reports
// who owns the radio. Entering RADIO_OTHER_FEATURE posts ONE notice
// pop-up ("Sentry coverage reduced") per transition; leaving it
// posts the restored notice. Sentry never claims a detection class
// it cannot currently hear.
void slayer_set_radio_owner(uint8_t owner, uint32_t now_s);

// Feed one scan cycle's environment picture (the set of ids the
// cycle saw). Drives: settling material-change tracking, posture
// overlap vs the anchor, relocation detection. Call once per cycle.
void slayer_scan_cycle(const char *const *ids, std::size_t count, uint32_t now_s);
// Optional GPS distance from the anchor (adapter-fitted only).
void slayer_gps_distance(uint32_t metres, uint32_t now_s);

// Feed one observation. Routes through the baseline appearance
// rules, the M17 engine (watchlist/follower bits), pack matching
// (tracker/evil-twin/verdict), lingering tracking and the tamper
// pattern. Returns the EvidenceBundle alert id when an alert was
// dispatched, else 0. Appearance-class alerts are held while
// SETTLING and suppressed while MOBILE (scenery, not signal);
// persistence, watchlist, pairing and active-attack classes stay
// live in every state.
uint32_t slayer_observe(const BlueObs &obs, const char *ssid, uint32_t now_s);

// Active-attack override: jamming / deauth flood / evil-twin of a
// known network alert IMMEDIATELY — baseline window or not, mobile
// or not. det_class is one of SDET_JAM / SDET_EVIL_TWIN /
// SDET_ATTACK. Also the entry point the layer uses to dispatch the
// M672 pairing, probing and M673 door alerts it polls in tick().
uint32_t slayer_attack_event(uint8_t det_class, const char *subject, uint8_t channels,
                             int8_t rssi, uint32_t now_s);

// Periodic housekeeping (call from the platform tick): closes the
// baseline window when its conditions are met, polls the pairing /
// probing / door detectors and dispatches their alerts, runs the
// tamper absence check, enforces retention.
void slayer_tick(uint32_t now_s);

// Saved per-place baselines: export/import the settled id set of a
// place as text lines (one id per line) so the storage lane can
// persist it; import restores it for fast settling (spec point 6).
//
// PLACES ARE NOT PROFILES (Joshua, Dec 24, 2026, 5:00 AM ET —
// binding correction): Sentry saved places (learned baselines) and
// tuning profiles are TWO DIFFERENT THINGS and are never linked —
// no place-triggered profile switching, no hooks or shared state
// between Sentry places and tuning profiles, from either side.
// Places exist only as Sentry baselines; profiles are user-chosen
// and user-switched. Do not build any bridge between them.
bool slayer_baseline_export(const char *place, char *buf, std::size_t n);
bool slayer_baseline_import(const char *place, const char *text);

// Retention/wipe hooks (watcher's-privacy requirement #5): the
// retention limits forward to the evidence store; wipe clears
// evidence bundles, saved baselines, the sighting log and detector
// state — the data operation behind the dashboard's press-and-hold
// wipe and the on-device one-tap wipe.
void slayer_set_retention(uint32_t max_age_s, std::size_t max_bundles);
std::size_t slayer_wipe();  // returns the number of records cleared

// One-line status for status surfaces (posture + coverage + counts).
void slayer_summary(char *buf, std::size_t n);
