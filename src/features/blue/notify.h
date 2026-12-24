#pragma once

#include <cstddef>
#include <cstdint>

// Platform notification pop-up surface (SPEC-LOCKED.md, "Notification
// pop-ups" rule, Joshua Dec 24, 2026): ALL transient notices in the
// firmware are delivered ONE way — small phone-style overlay panels
// floating over the current screen. Two tiers, one surface:
//   TIER_NOTICE — routine notices (logging state, degraded coverage,
//                 state changes). Blue Team accent.
//   TIER_SENTRY — Sentry alerts. Visually distinct treatment (red
//                 accent, longer dwell): a user must never mistake a
//                 Sentry alert for a minor footnote, or vice versa.
// Clean content discipline (both tiers): a pop-up carries only what
// it needs — title <= 24 chars, body <= 48 chars, one short line of
// body. Anything longer is truncated here, by design: the detail
// lives in the log / dashboard, never in the banner.
// This is the decision/queue layer (pure, host-tested); the UI lane
// renders the head of the queue as the overlay.

enum NotifyTier : uint8_t {
    TIER_NOTICE = 0,
    TIER_SENTRY = 1,
};

constexpr uint32_t kNotifyTtlNoticeS = 6;
constexpr uint32_t kNotifyTtlSentryS = 12;
constexpr std::size_t kNotifyTitleCap = 25;  // incl. NUL
constexpr std::size_t kNotifyBodyCap = 49;   // incl. NUL

struct NotifyPopup {
    uint8_t tier;
    char title[kNotifyTitleCap];
    char body[kNotifyBodyCap];
    uint32_t raised_s;
    uint32_t expires_s;
    uint16_t seq;
};

void notify_reset();

// Post a pop-up. Returns its sequence number, or 0 if the queue is
// full (drop is counted, never silent: notify_dropped()).
uint16_t notify_post(uint8_t tier, const char *title, const char *body, uint32_t now_s);

// The pop-up the overlay should show at now_s (queue head, unexpired).
// False when nothing should be on screen. Expired heads are retired
// lazily by this call and by notify_poll().
bool notify_current(uint32_t now_s, NotifyPopup &out);
// Consume the head pop-up (user dismissed / dwell served).
bool notify_poll(NotifyPopup &out);

std::size_t notify_pending();
uint32_t notify_dropped();

// Tier treatment for the renderer: accent colour (dashboard tokens,
// SPEC-LOCKED dashboard brief) + dwell. Sentry = red, notice = blue.
uint32_t notify_tier_accent(uint8_t tier);
uint32_t notify_tier_ttl(uint8_t tier);
const char *notify_tier_name(uint8_t tier);
