#include "baseline.h"

#include <cstdio>
#include <cstring>

namespace {

constexpr std::size_t kMaxPlaces = 4;
constexpr std::size_t kMaxDevices = 40;
constexpr std::size_t kChangeCap = 16;

struct Device {
    char id[18];
    uint8_t kind;
    uint16_t sessions_seen;
    uint32_t day_bits_lo;  // distinct days seen, day & 31
    uint32_t day_bits_hi;  // distinct days seen, (day >> 5) & 31 window
    uint16_t last_day;
    uint8_t hour_sessions[24];  // sessions present per hour block (cap 255)
    bool was_persistent;
    bool missing_reported;
    uint16_t absent_sessions;
    uint32_t absent_since_s;
    bool seen_this_session;
    uint8_t session_hour_mask_lo;  // hours seen this session, bits 0-23 split
    uint8_t pending_hours[24];
    bool wrong_hour_reported_this_session;
};

struct Place {
    char name[16];
    bool used;
    uint16_t sessions;
    uint16_t first_day;
    uint16_t last_day;
    uint32_t day_bits_lo;
    uint32_t day_bits_hi;
    uint16_t baseline_sessions_frozen;  // sessions at learning completion
    bool learning_done;
    Device devices[kMaxDevices];
    std::size_t device_count;
};

Place g_places[kMaxPlaces];
BaselineChange g_changes[kChangeCap];
std::size_t g_change_head = 0, g_change_tail = 0;

void push_change(uint8_t type, const Device &d) {
    BaselineChange c{};
    c.type = type;
    std::snprintf(c.id, sizeof(c.id), "%s", d.id);
    c.kind = d.kind;
    const std::size_t next = (g_change_head + 1) % kChangeCap;
    if (next == g_change_tail) return;  // full: drop, never block
    g_changes[g_change_head] = c;
    g_change_head = next;
}

int distinct_days(uint32_t lo, uint32_t hi) {
    int n = 0;
    for (int i = 0; i < 32; ++i) {
        if (lo & (1u << i)) ++n;
        if (hi & (1u << i)) ++n;
    }
    return n;
}

void mark_day(uint32_t &lo, uint32_t &hi, uint16_t day) {
    // Two 32-day windows anchored at first_day multiples keep this
    // exact for any realistic baseline lifetime (< 64 days span).
    const uint16_t slot = day % 64;
    if (slot < 32) lo |= (1u << slot);
    else hi |= (1u << (slot - 32));
}

Place *find_place(const char *name, bool create) {
    for (auto &p : g_places) {
        if (p.used && std::strcmp(p.name, name) == 0) return &p;
    }
    if (!create) return nullptr;
    for (auto &p : g_places) {
        if (!p.used) {
            p = Place{};
            p.used = true;
            std::snprintf(p.name, sizeof(p.name), "%s", name);
            return &p;
        }
    }
    return nullptr;
}

Device *find_device(Place &p, const char *id, bool create, uint8_t kind) {
    for (std::size_t i = 0; i < p.device_count; ++i) {
        if (std::strcmp(p.devices[i].id, id) == 0) return &p.devices[i];
    }
    if (!create || p.device_count >= kMaxDevices) return nullptr;
    Device &d = p.devices[p.device_count++];
    d = Device{};
    std::snprintf(d.id, sizeof(d.id), "%s", id);
    d.kind = kind;
    return &d;
}

bool is_persistent(const Device &d) {
    return d.sessions_seen >= kBaselinePersistentSessions &&
           distinct_days(d.day_bits_lo, d.day_bits_hi) >= kBaselinePersistentDays;
}

}  // namespace

void baseline_reset_all() {
    for (auto &p : g_places) p = Place{};
    g_change_head = g_change_tail = 0;
}

bool baseline_begin_session(const char *place, uint16_t day, uint32_t now_s) {
    (void)now_s;
    Place *p = find_place(place, true);
    if (p == nullptr) return false;
    if (p->sessions == 0) p->first_day = day;
    p->last_day = day;
    mark_day(p->day_bits_lo, p->day_bits_hi, day);
    for (std::size_t i = 0; i < p->device_count; ++i) {
        p->devices[i].seen_this_session = false;
        p->devices[i].wrong_hour_reported_this_session = false;
        std::memset(p->devices[i].pending_hours, 0, sizeof(p->devices[i].pending_hours));
    }
    return true;
}

void baseline_observe(const char *place, const BlueObs &obs, uint8_t hour) {
    Place *p = find_place(place, false);
    if (p == nullptr) return;
    Device *d = find_device(*p, obs.id, true, obs.kind);
    if (d == nullptr) return;
    if (hour < 24) d->pending_hours[hour] = 1;
    // Wrong-hour is judged live, against the frozen baseline, once per
    // session per device (FT-48 change-only reporting).
    if (p->learning_done && d->was_persistent && hour < 24 &&
        !d->wrong_hour_reported_this_session) {
        const uint32_t in_hour = d->hour_sessions[hour];
        if (in_hour * 20 < p->baseline_sessions_frozen) {
            push_change(BLC_WRONG_HOUR, *d);
            d->wrong_hour_reported_this_session = true;
        }
    }
    d->seen_this_session = true;
}

void baseline_end_session(const char *place, uint32_t now_s) {
    Place *p = find_place(place, false);
    if (p == nullptr) return;
    ++p->sessions;
    for (std::size_t i = 0; i < p->device_count; ++i) {
        Device &d = p->devices[i];
        if (d.seen_this_session) {
            ++d.sessions_seen;
            mark_day(d.day_bits_lo, d.day_bits_hi, p->last_day);
            for (int h = 0; h < 24; ++h) {
                if (d.pending_hours[h] && d.hour_sessions[h] < 255) ++d.hour_sessions[h];
            }
            d.absent_sessions = 0;
            d.missing_reported = false;
            const bool now_persistent = is_persistent(d);
            if (now_persistent && !d.was_persistent && p->learning_done) {
                push_change(d.kind == BK_DOOR ? BLC_NEW_DOOR : BLC_NEW_PERSISTENT, d);
            }
            if (now_persistent) d.was_persistent = true;
        } else if (d.was_persistent) {
            if (d.absent_sessions == 0) d.absent_since_s = now_s;
            ++d.absent_sessions;
            if (!d.missing_reported && d.absent_sessions >= kBaselineMissingSessions &&
                now_s - d.absent_since_s >= kBaselineMissingSpanS) {
                push_change(BLC_MISSING, d);
                d.missing_reported = true;
            }
        }
    }
    if (!p->learning_done &&
        p->sessions >= kBaselineLearnSessions &&
        distinct_days(p->day_bits_lo, p->day_bits_hi) >= kBaselineLearnDays) {
        p->learning_done = true;
        p->baseline_sessions_frozen = p->sessions;
        // Devices already persistent at completion ARE the baseline;
        // mark them so their existence is never reported as "new".
        for (std::size_t i = 0; i < p->device_count; ++i) {
            if (is_persistent(p->devices[i])) p->devices[i].was_persistent = true;
        }
    }
}

void baseline_reset_place(const char *place) {
    Place *p = find_place(place, false);
    if (p != nullptr) *p = Place{};
}

bool baseline_learning_complete(const char *place) {
    Place *p = find_place(place, false);
    return p != nullptr && p->learning_done;
}

uint16_t baseline_sessions(const char *place) {
    Place *p = find_place(place, false);
    return p ? p->sessions : 0;
}

uint16_t baseline_device_count(const char *place) {
    Place *p = find_place(place, false);
    return p ? static_cast<uint16_t>(p->device_count) : 0;
}

uint16_t baseline_infrastructure_count(const char *place) {
    Place *p = find_place(place, false);
    if (p == nullptr) return 0;
    uint16_t n = 0;
    for (std::size_t i = 0; i < p->device_count; ++i) {
        if (p->devices[i].was_persistent &&
            blue_is_infrastructure(p->devices[i].kind)) ++n;
    }
    return n;
}

bool baseline_is_persistent(const char *place, const char *id) {
    Place *p = find_place(place, false);
    if (p == nullptr) return false;
    Device *d = find_device(*p, id, false, 0);
    return d != nullptr && d->was_persistent;
}

bool baseline_poll_change(BaselineChange &out) {
    if (g_change_tail == g_change_head) return false;
    out = g_changes[g_change_tail];
    g_change_tail = (g_change_tail + 1) % kChangeCap;
    return true;
}

void baseline_summary(const char *place, char *buf, std::size_t n) {
    Place *p = find_place(place, false);
    if (p == nullptr) {
        std::snprintf(buf, n, "No baseline yet.\nRun scan sessions here to\nstart learning this place.");
        return;
    }
    if (!p->learning_done) {
        std::snprintf(buf, n,
                      "Place: %s\nState: learning\nSessions: %u (need %u)\nDays: %d (need %u)\n"
                      "Devices seen: %u\nNo change reports while\nlearning.",
                      p->name, p->sessions, kBaselineLearnSessions,
                      distinct_days(p->day_bits_lo, p->day_bits_hi), kBaselineLearnDays,
                      static_cast<unsigned>(p->device_count));
        return;
    }
    std::snprintf(buf, n,
                  "Place: %s\nState: baselined\nSessions: %u\nDevices: %u\n"
                  "Infrastructure: %u\nChange-only reporting on.",
                  p->name, p->sessions, static_cast<unsigned>(p->device_count),
                  baseline_infrastructure_count(place));
}
