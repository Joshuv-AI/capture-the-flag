#include "core/feed_format.h"

#include <cstdio>

void feed_format_time12(uint32_t seconds_of_day, char out[9]) {
    const uint32_t s = seconds_of_day % 86400u;
    uint32_t h = s / 3600u;
    const uint32_t m = (s % 3600u) / 60u;
    const char *ampm = h < 12 ? "AM" : "PM";
    h = h % 12u;
    if (h == 0) h = 12;
    std::snprintf(out, 9, "%u:%02u %s", static_cast<unsigned>(h),
                  static_cast<unsigned>(m), ampm);
}

const char *feed_badge_word(uint8_t badge) {
    switch (badge) {
        case FEED_BADGE_NEW: return "NEW";
        case FEED_BADGE_ALERT: return "ALERT";
        case FEED_BADGE_KNOWN:
        default: return "KNOWN";
    }
}

int feed_format_row(const ScanResult &r, uint32_t seconds_of_day,
                    char *out, std::size_t cap) {
    char t[9];
    feed_format_time12(seconds_of_day, t);
    const char *name = r.ssid[0] != '\0' ? r.ssid : "(unknown)";
    return std::snprintf(out, cap, "%s\n%s - %s - %s  %d dBm", name, t,
                         r.detail, feed_badge_word(r.badge),
                         static_cast<int>(r.rssi));
}
