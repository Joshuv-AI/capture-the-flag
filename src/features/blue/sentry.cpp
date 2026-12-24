#include "sentry.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr std::size_t kListCap = 24;
constexpr std::size_t kLogCap = 48;
constexpr std::size_t kFpCap = 24;
constexpr std::size_t kFpSightCap = 8;

char g_watch[kListCap][18];
std::size_t g_watch_count = 0;
char g_trusted[kListCap][18];
std::size_t g_trusted_count = 0;

Sighting g_log[kLogCap];
std::size_t g_log_head = 0, g_log_count = 0;

struct FpTrack {
    char id[18];
    char places[kFpSightCap][16];
    uint32_t times[kFpSightCap];
    std::size_t count;
    bool follower_flagged;
};
FpTrack g_fps[kFpCap];
std::size_t g_fp_count = 0;

uint32_t g_wake_override_until = 0;
uint32_t g_last_now = 0;

bool in_list(const char list[][18], std::size_t count, const char *id) {
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(list[i], id) == 0) return true;
    }
    return false;
}

bool list_add(char list[][18], std::size_t &count, const char *id) {
    if (in_list(list, count, id)) return true;
    if (count >= kListCap) return false;
    std::snprintf(list[count], 18, "%s", id);
    ++count;
    return true;
}

FpTrack *fp_find(const char *id, bool create) {
    for (std::size_t i = 0; i < g_fp_count; ++i) {
        if (std::strcmp(g_fps[i].id, id) == 0) return &g_fps[i];
    }
    if (!create || g_fp_count >= kFpCap) return nullptr;
    FpTrack &f = g_fps[g_fp_count++];
    f = FpTrack{};
    std::snprintf(f.id, sizeof(f.id), "%s", id);
    return &f;
}

}  // namespace

void sentry_reset() {
    g_watch_count = 0;
    g_trusted_count = 0;
    g_log_head = g_log_count = 0;
    g_fp_count = 0;
    g_wake_override_until = 0;
}

bool watchlist_star(const char *id) { return list_add(g_watch, g_watch_count, id); }

bool watchlist_unstar(const char *id) {
    for (std::size_t i = 0; i < g_watch_count; ++i) {
        if (std::strcmp(g_watch[i], id) == 0) {
            for (std::size_t j = i + 1; j < g_watch_count; ++j) {
                std::memcpy(g_watch[j - 1], g_watch[j], 18);
            }
            --g_watch_count;
            return true;
        }
    }
    return false;
}

bool watchlist_is_starred(const char *id) { return in_list(g_watch, g_watch_count, id); }
bool trusted_add(const char *id) { return list_add(g_trusted, g_trusted_count, id); }
bool trusted_is(const char *id) { return in_list(g_trusted, g_trusted_count, id); }
std::size_t watchlist_count() { return g_watch_count; }

bool sentry_in_scan_window(uint32_t now_s) {
    if (now_s < g_wake_override_until) return true;
    return (now_s % kSentryWakeIntervalS) < kSentryScanWindowS;
}

void sentry_wake_now(uint32_t now_s) { g_wake_override_until = now_s + kSentryScanWindowS; }

uint32_t sentry_battery_hours(uint32_t battery_mah) {
    // Average draw over one wake cycle.
    const uint32_t avg_ma = (kSentryScanMa * kSentryScanWindowS +
                             kSentrySleepMa * (kSentryWakeIntervalS - kSentryScanWindowS)) /
                            kSentryWakeIntervalS;
    return avg_ma ? battery_mah / avg_ma : 0;
}

uint8_t sentry_observe(const char *id, const char *place, uint32_t now_s) {
    g_last_now = now_s;
    Sighting s{};
    std::snprintf(s.id, sizeof(s.id), "%s", id);
    std::snprintf(s.place, sizeof(s.place), "%s", place);
    s.now_s = now_s;
    g_log[g_log_head] = s;
    g_log_head = (g_log_head + 1) % kLogCap;
    if (g_log_count < kLogCap) ++g_log_count;

    if (trusted_is(id)) return SENTRY_ALERT_NONE;  // FT-53: never alert
    uint8_t alerts = SENTRY_ALERT_NONE;
    if (watchlist_is_starred(id)) alerts |= SENTRY_ALERT_WATCHLIST;

    // Follower tracking only applies to unstarred fingerprints.
    if (!watchlist_is_starred(id)) {
        FpTrack *f = fp_find(id, true);
        if (f != nullptr) {
            if (f->count < kFpSightCap) {
                std::snprintf(f->places[f->count], 16, "%s", place);
                f->times[f->count] = now_s;
                ++f->count;
            } else {
                for (std::size_t i = 1; i < kFpSightCap; ++i) {
                    std::memcpy(f->places[i - 1], f->places[i], 16);
                    f->times[i - 1] = f->times[i];
                }
                std::snprintf(f->places[kFpSightCap - 1], 16, "%s", place);
                f->times[kFpSightCap - 1] = now_s;
            }
            // Distinct places inside the trailing 24 h window.
            char seen[kFpSightCap][16];
            std::size_t seen_count = 0;
            for (std::size_t i = 0; i < f->count; ++i) {
                if (now_s - f->times[i] > kFollowerWindowS) continue;
                bool dup = false;
                for (std::size_t j = 0; j < seen_count; ++j) {
                    if (std::strcmp(seen[j], f->places[i]) == 0) dup = true;
                }
                if (!dup && seen_count < kFpSightCap) {
                    std::snprintf(seen[seen_count], 16, "%s", f->places[i]);
                    ++seen_count;
                }
            }
            if (seen_count >= kFollowerPlaces && !f->follower_flagged) {
                f->follower_flagged = true;
                alerts |= SENTRY_ALERT_FOLLOWER;
            }
        }
    }
    return alerts;
}

std::size_t sentry_log_count() { return g_log_count; }

bool sentry_log_at(std::size_t i, Sighting &out) {
    if (i >= g_log_count) return false;
    const std::size_t start = (g_log_head + kLogCap - g_log_count) % kLogCap;
    out = g_log[(start + i) % kLogCap];
    return true;
}

void sentry_summary(char *buf, std::size_t n) {
    std::snprintf(buf, n,
                  "Sentry status: always on\nCurrently: %s\nWake every %us, scan %us\nEst. watching: %u h "
                  "(2000 mAh, est.)\nSightings logged: %u\nWatchlist: %u starred",
                  sentry_in_scan_window(g_last_now) ? "scanning" : "sleeping",
                  kSentryWakeIntervalS, kSentryScanWindowS,
                  sentry_battery_hours(2000),
                  static_cast<unsigned>(g_log_count),
                  static_cast<unsigned>(g_watch_count));
}

void watchlist_summary(char *buf, std::size_t n) {
    if (g_watch_count == 0) {
        std::snprintf(buf, n, "Watchlist empty.\nStar a device from its\ndetail view to watch it.");
        return;
    }
    int written = std::snprintf(buf, n, "Starred fingerprints:\n");
    for (std::size_t i = 0; i < g_watch_count && written > 0 &&
                            static_cast<std::size_t>(written) < n; ++i) {
        written += std::snprintf(buf + written, n - written, "%s%s\n", g_watch[i],
                                 trusted_is(g_watch[i]) ? " (trusted)" : "");
    }
}
