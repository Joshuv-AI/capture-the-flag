#pragma once

#include <cstddef>
#include <cstdint>

// Sentry Mode (M16) + Watchlist & follower detection (M17) — Blue
// originals per docs/CURATED-FEATURES.md Blue #3; no upstream winner.
// DECIDED (Closeout DC-1, Dec 24, 2026): M16 has no tile — Sentry is
// an always-on platform layer; this engine's user surface is the
// "Sentry Status" screen (screen id "sentry") under Logs & Reports,
// a status/log surface, not a mode entry or toggle.
//
// Spec: FT-51/FT-52/FT-53/FT-54 with the Lane 6 DECIDED block
// (gap #8): Sentry wakes every 2 minutes and scans for 10 s (full
// Wi-Fi sweep + BLE scan), screen off and radio asleep between wakes;
// WAKE NOW forces an immediate scan. Follower flag = the same
// unstarred persistent fingerprint sighted at >= 3 distinct places
// within 24 h ("three places, one day"). Watchlist-hit alert = tone +
// screen wake to the full alert screen (UI layer acts on
// SENTRY_ALERT_WATCHLIST). Star lives in the tap-a-device detail view
// (Lane 5 surface); this engine owns the lists. Trusted-listed
// fingerprints never alert and never count toward a follower flag.

constexpr uint32_t kSentryWakeIntervalS = 120;
constexpr uint32_t kSentryScanWindowS = 10;
constexpr uint32_t kFollowerWindowS = 86400;
constexpr uint8_t kFollowerPlaces = 3;

enum SentryAlert : uint8_t {
    SENTRY_ALERT_NONE = 0,
    SENTRY_ALERT_WATCHLIST = 1 << 0,
    SENTRY_ALERT_FOLLOWER = 1 << 1,
};

struct Sighting {
    char id[18];
    char place[16];
    uint32_t now_s;
};

void sentry_reset();

// Lists. Fingerprints are device ids (BSSID / BLE address strings).
bool watchlist_star(const char *id);
bool watchlist_unstar(const char *id);
bool watchlist_is_starred(const char *id);
bool trusted_add(const char *id);
bool trusted_is(const char *id);
std::size_t watchlist_count();

// Duty cycle: true while the radio should be scanning at now_s.
// sentry_wake_now forces the current moment into a scan window.
bool sentry_in_scan_window(uint32_t now_s);
void sentry_wake_now(uint32_t now_s);

// Battery estimate helper for the Sentry screen (screen 9 draws
// "hours of watching"): linear model on the duty cycle — scan draws
// kSentryScanMa, sleep draws kSentrySleepMa. Estimate only, labeled
// as such on screen.
constexpr uint32_t kSentryScanMa = 160;
constexpr uint32_t kSentrySleepMa = 8;
uint32_t sentry_battery_hours(uint32_t battery_mah);

// One sighting at a place. Returns the alert bitmask for this
// sighting. Every sighting is logged (FT-51) regardless of alerts.
uint8_t sentry_observe(const char *id, const char *place, uint32_t now_s);

std::size_t sentry_log_count();
bool sentry_log_at(std::size_t i, Sighting &out);  // oldest first

void sentry_summary(char *buf, std::size_t n);
void watchlist_summary(char *buf, std::size_t n);
