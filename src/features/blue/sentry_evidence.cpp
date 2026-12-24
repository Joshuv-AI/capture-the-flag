#include "sentry_evidence.h"

#include <cstdio>
#include <cstring>

namespace {
constexpr std::size_t kRingCap = 16;  // DRAM budget: trimmed from 32 (link overflow)
EvidenceBundle g_ring[kRingCap];
std::size_t g_head = 0, g_count = 0;
uint32_t g_next_id = 1;
uint32_t g_unlogged = 0;
PlogWriteFn g_plog = nullptr;
uint32_t g_max_age_s = 7 * 86400;
std::size_t g_max_bundles = kRingCap;

void prune(uint32_t now_s) {
    // Age: drop from the oldest end while the oldest is too old.
    while (g_count > 0 && g_max_age_s > 0) {
        const EvidenceBundle &oldest = g_ring[g_head];
        if (now_s < oldest.now_s || now_s - oldest.now_s <= g_max_age_s) break;
        g_head = (g_head + 1) % kRingCap;
        --g_count;
    }
    // Count: rotation overwrites the oldest (always-on tier rule).
    const std::size_t cap = g_max_bundles ? g_max_bundles : kRingCap;
    while (g_count >= cap) {
        g_head = (g_head + 1) % kRingCap;
        --g_count;
    }
}
}  // namespace

uint8_t evidence_corroboration_score(uint8_t channels) {
    uint8_t n = 0;
    for (int i = 0; i < 5; ++i) {
        if (channels & (1u << i)) ++n;
    }
    return n;
}

bool evidence_corroborated(uint8_t channels) {
    return evidence_corroboration_score(channels) >= 2;
}

bool evidence_ranks_above(const EvidenceBundle &a, const EvidenceBundle &b) {
    if (a.score != b.score) return a.score > b.score;
    return a.now_s > b.now_s;
}

void evidence_bind_plog(PlogWriteFn fn) { g_plog = fn; }

uint32_t evidence_capture(uint8_t det_class, const char *subject, uint8_t channels,
                          int8_t rssi, const uint8_t *raw, uint8_t raw_len,
                          uint32_t now_s, const char *context,
                          bool has_coords, float lat, float lon) {
    prune(now_s);
    EvidenceBundle b{};
    b.alert_id = g_next_id++;
    b.now_s = now_s;
    b.det_class = det_class;
    b.channels = channels;
    b.score = evidence_corroboration_score(channels);
    b.corroborated = evidence_corroborated(channels);
    std::snprintf(b.source, sizeof(b.source), "sentry");
    std::snprintf(b.subject, sizeof(b.subject), "%s", subject ? subject : "");
    b.rssi = rssi;
    b.raw_len = raw_len > kEvidenceRawCap ? static_cast<uint8_t>(kEvidenceRawCap) : raw_len;
    if (raw != nullptr && b.raw_len > 0) std::memcpy(b.raw, raw, b.raw_len);
    b.has_coords = has_coords;
    b.lat = has_coords ? lat : 0.0f;
    b.lon = has_coords ? lon : 0.0f;

    g_ring[(g_head + g_count) % kRingCap] = b;
    ++g_count;

    SentryLogRecord rec{};
    rec.bundle = b;
    std::snprintf(rec.feature, sizeof(rec.feature), "sentry");
    std::snprintf(rec.context, sizeof(rec.context), "%s", context ? context : "");
    if (g_plog == nullptr || !g_plog(rec)) ++g_unlogged;  // stated, not hidden
    return b.alert_id;
}

std::size_t evidence_count() { return g_count; }

bool evidence_at(std::size_t i, EvidenceBundle &out) {
    if (i >= g_count) return false;
    out = g_ring[(g_head + i) % kRingCap];
    return true;
}

uint32_t evidence_unlogged() { return g_unlogged; }

void evidence_reset() {
    g_head = g_count = 0;
    g_next_id = 1;
    g_unlogged = 0;
}

void evidence_set_retention(uint32_t max_age_s, std::size_t max_bundles) {
    g_max_age_s = max_age_s;
    g_max_bundles = max_bundles > kRingCap ? kRingCap : max_bundles;
}

void evidence_retention(uint32_t &max_age_s, std::size_t &max_bundles) {
    max_age_s = g_max_age_s;
    max_bundles = g_max_bundles;
}

void evidence_wipe() {
    g_head = g_count = 0;
    g_unlogged = 0;
}

const char *sentry_det_name(uint8_t det_class) {
    switch (det_class) {
        case SDET_NEW_NETWORK: return "new network";
        case SDET_EVIL_TWIN: return "evil twin";
        case SDET_PAIRING: return "pairing attempt";
        case SDET_PROBING: return "repeated probing";
        case SDET_TRACKER: return "tracker";
        case SDET_LINGERING: return "lingering device";
        case SDET_JAM: return "rf jam suspect";
        case SDET_DOOR: return "door sensor";
        case SDET_TAMPER: return "device returned";
        case SDET_WATCHLIST: return "watchlist hit";
        case SDET_FOLLOWER: return "possible follower";
        case SDET_ATTACK: return "active attack";
        default: return "sentry alert";
    }
}
