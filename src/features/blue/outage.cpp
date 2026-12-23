#include "outage.h"

#include <cstdio>
#include <cstring>

namespace {

uint16_t g_total = 0;
bool g_window_open = false;
uint32_t g_window_start_s = 0;
OutageEvent g_event{};
bool g_confirmed = false;

bool in_list(const char list[][18], std::size_t count, const char *id) {
    for (std::size_t i = 0; i < count; ++i) {
        if (std::strcmp(list[i], id) == 0) return true;
    }
    return false;
}

void append_unique(char list[][18], std::size_t &count, const char *id) {
    if (count >= kOutageOrderCap || in_list(list, count, id)) return;
    std::snprintf(list[count], 18, "%s", id);
    ++count;
}

}  // namespace

bool outage_qualifies(uint16_t total_infra, uint16_t missing) {
    if (total_infra >= 8) return missing * 2 >= total_infra;
    if (total_infra >= 4) return missing >= 4 && missing * 2 >= total_infra;
    return false;
}

void outage_reset(uint16_t total_infra) {
    g_total = total_infra;
    g_window_open = false;
    g_confirmed = false;
    g_event = OutageEvent{};
}

void outage_scan(uint32_t now_s, const char *const *missing_ids, std::size_t missing_count) {
    const uint16_t missing = static_cast<uint16_t>(missing_count);
    if (!g_confirmed) {
        if (!outage_qualifies(g_total, missing)) {
            // Set recovered before confirmation: no event (FT-62 /
            // trend-confirmation rule).
            g_window_open = false;
            g_event = OutageEvent{};
            return;
        }
        if (!g_window_open) {
            g_window_open = true;
            g_window_start_s = now_s;
            g_event = OutageEvent{};
            g_event.start_s = now_s;
            g_event.total_infra = g_total;
        }
        // Collapse order = the order ids are first seen missing.
        for (std::size_t i = 0; i < missing_count; ++i) {
            append_unique(g_event.collapse_order, g_event.collapse_count, missing_ids[i]);
        }
        if (now_s >= g_window_start_s + kOutageWindowS + kOutageConfirmDelayS) {
            g_confirmed = true;
            g_event.active = true;
        }
        return;
    }
    // Confirmed: recovery order = order in which collapsed ids stop
    // being reported missing.
    for (std::size_t i = 0; i < g_event.collapse_count; ++i) {
        const char *id = g_event.collapse_order[i];
        bool still_missing = false;
        for (std::size_t j = 0; j < missing_count; ++j) {
            if (std::strcmp(missing_ids[j], id) == 0) still_missing = true;
        }
        if (!still_missing) append_unique(g_event.recovery_order, g_event.recovery_count, id);
    }
    if (missing_count == 0) g_event.active = false;  // fully recovered
}

bool outage_pending() { return g_window_open && !g_confirmed; }
bool outage_event_active() { return g_confirmed && g_event.active; }
const OutageEvent &outage_event() { return g_event; }

void outage_clear() {
    g_window_open = false;
    g_confirmed = false;
    g_event = OutageEvent{};
}

void outage_summary(char *buf, std::size_t n) {
    if (g_confirmed) {
        std::snprintf(buf, n,
                      "OUTAGE EVENT\nStarted: %us\nInfrastructure: %u\n"
                      "Collapsed: %u  Recovered: %u\n%s",
                      static_cast<unsigned>(g_event.start_s),
                      g_event.total_infra,
                      static_cast<unsigned>(g_event.collapse_count),
                      static_cast<unsigned>(g_event.recovery_count),
                      g_event.active ? "Event in progress." : "Fully recovered.");
    } else if (g_window_open) {
        std::snprintf(buf, n, "Possible outage:\ncollapse seen, waiting\nfor trend confirmation.");
    } else {
        std::snprintf(buf, n,
                      "Outage Sentinel armed.\nInfrastructure baseline:\n%u devices.\n"
                      "No event.",
                      g_total);
    }
}
