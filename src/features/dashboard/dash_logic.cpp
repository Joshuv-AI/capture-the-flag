#include "features/dashboard/dash_logic.h"

#include <cstdlib>
#include <cstring>

namespace ctf {
namespace dash {

bool TimelineFilter::matches(const LogRecord &r) const {
    if (!feature.empty() && r.feature != feature) return false;
    if (!type.empty() && type != rec_type_name(r.type)) return false;
    if (!subject.empty() && r.subject != subject) return false;
    return true;
}

void timeline_filter(const std::vector<LogRecord> &in,
                     const TimelineFilter &f,
                     std::vector<LogRecord> &out) {
    out.clear();
    for (const auto &r : in) {
        if (f.matches(r)) out.push_back(r);
    }
}

// ---- WipeHold --------------------------------------------------------

void WipeHold::press(uint32_t now_ms) {
    if (fired_) return;
    holding_ = true;
    press_ms_ = now_ms;
    drain_from_ = 0;
}

void WipeHold::release(uint32_t now_ms) {
    if (!holding_ || fired_) return;
    uint32_t held = now_ms - press_ms_;
    holding_ = false;
    if (held >= kWipeHoldMs) {
        fired_ = true;
        drain_from_ = 0;
        return;
    }
    drain_from_ = held * 1000 / kWipeHoldMs;
    release_ms_ = now_ms;
}

uint32_t WipeHold::fill_permille(uint32_t now_ms) {
    if (fired_) return 1000;
    if (holding_) {
        uint32_t held = now_ms - press_ms_;
        if (held >= kWipeHoldMs) {
            fired_ = true;
            holding_ = false;
            return 1000;
        }
        return held * 1000 / kWipeHoldMs;
    }
    if (drain_from_ == 0) return 0;
    // Drain at the same rate the fill rose.
    uint32_t drained = (now_ms - release_ms_) * 1000 / kWipeHoldMs;
    return drained >= drain_from_ ? 0 : drain_from_ - drained;
}

void WipeHold::reset() {
    holding_ = false;
    fired_ = false;
    drain_from_ = 0;
}

// ---- Versions --------------------------------------------------------

static bool parse_part(const char **p, long &out) {
    if (**p < '0' || **p > '9') return false;
    char *end = nullptr;
    out = std::strtol(*p, &end, 10);
    *p = end;
    return true;
}

int version_compare(const char *a, const char *b) {
    const char *pa = a, *pb = b;
    while (true) {
        long va = 0, vb = 0;
        bool oka = parse_part(&pa, va);
        bool okb = parse_part(&pb, vb);
        if (!oka && !okb) return 0;
        if (!oka) return -1;  // non-numeric sorts older than numeric
        if (!okb) return 1;
        if (va != vb) return va < vb ? -1 : 1;
        if (*pa == '.' && *pb == '.') {
            ++pa;
            ++pb;
            continue;
        }
        if (*pa == '.') return 1;   // 1.2.1 > 1.2
        if (*pb == '.') return -1;
        return 0;
    }
}

} // namespace dash
} // namespace ctf
