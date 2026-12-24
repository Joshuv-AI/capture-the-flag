#include "features/red/beacon_response.h"

#include <cstdio>
#include <cstring>

namespace {
constexpr std::size_t kMaxStations = 32;
constexpr std::size_t kMaxList = 16;
constexpr std::size_t kMaxLog = 32;

BrStation g_stations[kMaxStations];
std::size_t g_station_n = 0;
char g_ssid_allow[kMaxList][33];
char g_ssid_deny[kMaxList][33];
char g_mac_allow[kMaxList][18];
char g_mac_deny[kMaxList][18];
std::size_t g_sa = 0, g_sd = 0, g_ma = 0, g_md = 0;
BrMode g_mode = BR_LOUD;
uint32_t g_rate_max = 10, g_rate_window = 60;
BrLogEntry g_log[kMaxLog];
std::size_t g_log_n = 0;

bool in_list(const char *v, const char (*list)[33], std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        if (std::strcmp(list[i], v) == 0) return true;
    return false;
}
bool in_mac_list(const char *v, const char (*list)[18], std::size_t n) {
    for (std::size_t i = 0; i < n; ++i)
        if (std::strcmp(list[i], v) == 0) return true;
    return false;
}

BrStation *find_station(const char *mac) {
    for (std::size_t i = 0; i < g_station_n; ++i)
        if (std::strcmp(g_stations[i].mac, mac) == 0) return &g_stations[i];
    return nullptr;
}

void log_decision(uint32_t now_s, const char *mac, const char *ssid, BrDecision d) {
    BrLogEntry &e = g_log[g_log_n < kMaxLog ? g_log_n : kMaxLog - 1];
    e.at_s = now_s;
    std::snprintf(e.mac, sizeof(e.mac), "%s", mac);
    std::snprintf(e.ssid, sizeof(e.ssid), "%s", ssid);
    e.decision = d;
    if (g_log_n < kMaxLog) ++g_log_n;
}
}  // namespace

void br_reset() {
    g_station_n = 0;
    g_sa = g_sd = g_ma = g_md = 0;
    g_log_n = 0;
    g_mode = BR_LOUD;
    g_rate_max = 10;
    g_rate_window = 60;
}

void br_set_mode(BrMode mode) { g_mode = mode; }
void br_set_rate_limit(uint32_t max_per_window, uint32_t window_s) {
    g_rate_max = max_per_window;
    g_rate_window = window_s;
}
void br_ssid_allow(const char *ssid) {
    if (g_sa < kMaxList) std::snprintf(g_ssid_allow[g_sa++], 33, "%s", ssid);
}
void br_ssid_deny(const char *ssid) {
    if (g_sd < kMaxList) std::snprintf(g_ssid_deny[g_sd++], 33, "%s", ssid);
}
void br_mac_allow(const char *mac) {
    if (g_ma < kMaxList) std::snprintf(g_mac_allow[g_ma++], 18, "%s", mac);
}
void br_mac_deny(const char *mac) {
    if (g_md < kMaxList) std::snprintf(g_mac_deny[g_md++], 18, "%s", mac);
}

uint8_t br_link_score(const BrStation &stored, uint32_t ie_fingerprint, uint32_t rate_signature,
                      const char *const *ssids, uint8_t ssid_count) {
    int score = 0;
    if (stored.ie_fingerprint != 0 && stored.ie_fingerprint == ie_fingerprint) score += 40;
    if (stored.rate_signature != 0 && stored.rate_signature == rate_signature) score += 20;
    if (stored.ssid_count > 0 && ssid_count > 0) {
        int overlap = 0;
        for (uint8_t i = 0; i < ssid_count; ++i)
            for (uint8_t j = 0; j < stored.ssid_count; ++j)
                if (std::strcmp(ssids[i], stored.ssids[j]) == 0) ++overlap;
        const int denom = ssid_count > stored.ssid_count ? ssid_count : stored.ssid_count;
        score += 40 * overlap / denom;
    }
    return static_cast<uint8_t>(score > 100 ? 100 : score);
}

BrDecision br_probe(const char *mac, const char *ssid, uint32_t ie_fingerprint,
                    uint32_t rate_signature, uint32_t now_s) {
    // probe_ingest: find or create the station; try re-linking a fresh
    // randomised MAC to a stored station before creating a new one.
    BrStation *st = find_station(mac);
    if (!st) {
        const char *one[1] = {ssid};
        BrStation *best = nullptr;
        uint8_t best_score = 0;
        for (std::size_t i = 0; i < g_station_n; ++i) {
            const uint8_t s = br_link_score(g_stations[i], ie_fingerprint, rate_signature,
                                            one, ssid && ssid[0] ? 1 : 0);
            if (s > best_score) {
                best_score = s;
                best = &g_stations[i];
            }
        }
        if (best && best_score >= kBrLinkThreshold) {
            st = best;
            st->merged_estimate = true;  // an estimate, never certain identity
        } else if (g_station_n < kMaxStations) {
            st = &g_stations[g_station_n++];
            *st = BrStation{};
            std::snprintf(st->mac, sizeof(st->mac), "%s", mac);
            st->first_seen_s = now_s;
        }
    }
    if (!st) {
        log_decision(now_s, mac, ssid, BR_SILENT_RATELIMIT);
        return BR_SILENT_RATELIMIT;
    }
    st->last_seen_s = now_s;
    if (st->ie_fingerprint == 0) st->ie_fingerprint = ie_fingerprint;
    if (st->rate_signature == 0) st->rate_signature = rate_signature;
    const bool wildcard = !ssid || ssid[0] == '\0';
    if (!wildcard) {
        bool known = false;
        for (uint8_t i = 0; i < st->ssid_count; ++i)
            if (std::strcmp(st->ssids[i], ssid) == 0) known = true;
        if (!known && st->ssid_count < 8)
            std::snprintf(st->ssids[st->ssid_count++], 33, "%s", ssid);
    }

    // acl_engine: SSID filter, then MAC ACL, then mode — deny first at
    // every step; a deny match outranks an allow match.
    BrDecision d;
    if (!wildcard && in_list(ssid, g_ssid_deny, g_sd))
        d = BR_SILENT_DENY;
    else if (in_mac_list(mac, g_mac_deny, g_md))
        d = BR_SILENT_DENY;
    else if (wildcard)
        d = BR_SILENT_WILDCARD;
    else if (g_mode == BR_STEALTH &&
             !(in_list(ssid, g_ssid_allow, g_sa) || in_mac_list(mac, g_mac_allow, g_ma)))
        d = BR_SILENT_STEALTH;
    else if (st->responses >= g_rate_max && now_s - st->first_seen_s < g_rate_window)
        d = BR_SILENT_RATELIMIT;
    else {
        d = BR_ANSWER;
        ++st->responses;
    }
    log_decision(now_s, mac, ssid, d);
    return d;
}

const BrStation *br_station_at(std::size_t i) { return i < g_station_n ? &g_stations[i] : nullptr; }
std::size_t br_station_count() { return g_station_n; }
const BrLogEntry *br_log_at(std::size_t i) { return i < g_log_n ? &g_log[i] : nullptr; }
std::size_t br_log_count() { return g_log_n; }

void br_summary(char *buf, std::size_t n) {
    uint32_t answered = 0;
    for (std::size_t i = 0; i < g_log_n; ++i)
        if (g_log[i].decision == BR_ANSWER) ++answered;
    std::snprintf(buf, n, "M632: %u stations, %u probes logged, %u answered",
                  static_cast<unsigned>(g_station_n), static_cast<unsigned>(g_log_n),
                  static_cast<unsigned>(answered));
}
