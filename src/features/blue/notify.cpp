#include "notify.h"

#include <cstdio>
#include <cstring>

namespace {
constexpr std::size_t kQueueCap = 8;
NotifyPopup g_q[kQueueCap];
std::size_t g_head = 0, g_count = 0;
uint16_t g_seq = 0;
uint32_t g_dropped = 0;

void retire_expired(uint32_t now_s) {
    while (g_count > 0 && now_s >= g_q[g_head].expires_s) {
        g_head = (g_head + 1) % kQueueCap;
        --g_count;
    }
}
}  // namespace

void notify_reset() {
    g_head = g_count = 0;
    g_seq = 0;
    g_dropped = 0;
}

uint32_t notify_tier_ttl(uint8_t tier) {
    return tier == TIER_SENTRY ? kNotifyTtlSentryS : kNotifyTtlNoticeS;
}

uint32_t notify_tier_accent(uint8_t tier) {
    return tier == TIER_SENTRY ? 0xEF4444u : 0x3D9BFFu;
}

const char *notify_tier_name(uint8_t tier) {
    return tier == TIER_SENTRY ? "sentry" : "notice";
}

uint16_t notify_post(uint8_t tier, const char *title, const char *body, uint32_t now_s) {
    retire_expired(now_s);
    if (g_count >= kQueueCap) {
        ++g_dropped;
        return 0;
    }
    NotifyPopup &p = g_q[(g_head + g_count) % kQueueCap];
    p = NotifyPopup{};
    p.tier = tier;
    std::snprintf(p.title, sizeof(p.title), "%s", title ? title : "");
    std::snprintf(p.body, sizeof(p.body), "%s", body ? body : "");
    p.raised_s = now_s;
    p.expires_s = now_s + notify_tier_ttl(tier);
    p.seq = ++g_seq;
    ++g_count;
    return p.seq;
}

bool notify_current(uint32_t now_s, NotifyPopup &out) {
    retire_expired(now_s);
    if (g_count == 0) return false;
    out = g_q[g_head];
    return true;
}

bool notify_poll(NotifyPopup &out) {
    if (g_count == 0) return false;
    out = g_q[g_head];
    g_head = (g_head + 1) % kQueueCap;
    --g_count;
    return true;
}

std::size_t notify_pending() { return g_count; }
uint32_t notify_dropped() { return g_dropped; }
