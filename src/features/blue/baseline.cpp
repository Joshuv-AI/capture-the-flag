#include "baseline.h"

#include <cstdio>
#include <cstring>
#include <new>

// Lane 1's core/baseline.h declares three threshold constants with
// the same names as this lane's baseline.h (different integer
// types). Rename Lane 1's copies for this translation unit only;
// the values are the same DECIDED numbers.
#define kBaselinePersistentSessions kL1PersistentSessions
#define kBaselinePersistentDays kL1PersistentDays
#define kBaselineMissingSessions kL1MissingSessions
#include "core/baseline.h"  // Lane 1 BaselineTracker — THE data store
#undef kBaselinePersistentSessions
#undef kBaselinePersistentDays
#undef kBaselineMissingSessions

// Integration wiring (Lane 5, Dec 23, 2026): this engine previously
// kept its own per-device record table (sessions_seen / day bits /
// hour presence / absence streaks) — a second store duplicating
// Lane 1's src/core/baseline.{h,cpp} BaselineTracker, which
// implements the same DECIDED rules (FT-48/49/51, gaps #8/#9).
// Per the integration decision, Lane 1's tracker is now THE data
// store: every device record lives in one shared BaselineTracker
// (heap-allocated on first use, so the old ~15.8 KB static table
// also leaves .dram0.bss). This file keeps only what is genuinely
// Lane 2's presentation/rule layer on top:
//   - per-place session counters, learning gate and the frozen
//     baseline-session count (tracker learning state is global;
//     the DECIDED learning rule is per-place, so it stays here);
//   - the change queue and its gating (no reports while learning;
//     devices persistent at learning completion are never "new";
//     missing reported once per absence run);
//   - the door-class change category (BLC_NEW_DOOR) and summaries.
// Device identity in the tracker is baseline_id("place\x1f<id>",
// kind), so per-place separation is preserved inside the one store.
//
// Known semantic convergences onto the tracker's DECIDED rules:
//   - absence streaks are tracker-global: a device tracked at
//     several places accrues absence from other places' sessions.
//     Sessions are driven per current place on device, so this is
//     the accepted single-store trade-off, stated not hidden.
//   - the tracker's missing span is fed real elapsed hours
//     (now_s / 3600), matching this lane's original seconds-based
//     span rule.
// Wrong-hour stays THIS lane's rule on top (per-observation hour
// against the frozen baseline count, judged live at observe, once
// per session): the tracker only models session-hour presence,
// which cannot express it. The per-entry hour table that requires
// is 24 B — the rest of the old record table is gone.

namespace {

constexpr std::size_t kMaxPlaces = 4;
constexpr std::size_t kMaxDevices = 40;
constexpr std::size_t kChangeCap = 16;

// Presentation-layer per-device state only. The long-term record
// (sessions, days, hours, persistence, flags) is the tracker's.
struct Entry {
    char id[18];
    uint8_t kind;
    bool was_persistent;              // persistent as of last session end
    bool missing_reported;            // change-only: once per absence run
    uint8_t hour_sessions[24];        // sessions present per hour block
    uint32_t session_hours_mask;      // hours already counted this session
    bool wrong_hour_reported;         // once per session (change-only)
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
    Entry entries[kMaxDevices];
    std::size_t entry_count;
    uint32_t cur_session;  // tracker session number of the active session
};

// DRAM optimization (optimization lane, Dec 24 2026): the place
// table is 4 x 2,284 B = 9,136 B of static BSS, yet places are
// created on first use (baseline_begin_session) and every read path
// already tolerates "no such place". Following the in-tree lazy
// pattern (probe corpus in partl_obs, BaselineTracker store()
// below), the table now lives on the heap, allocated at the first
// place creation; read-only queries never allocate. If allocation
// fails, creation honestly reports failure (begin_session returns
// false) and queries report no place.
Place *g_places = nullptr;

Place *places(bool create) {
    if (g_places == nullptr && create) {
        g_places = new (std::nothrow) Place[kMaxPlaces]();
    }
    return g_places;
}
BaselineChange g_changes[kChangeCap];
std::size_t g_change_head = 0, g_change_tail = 0;
uint32_t g_session_no = 0;  // mirrors the tracker's session counter

BaselineTracker *store() {
    static BaselineTracker *t = new BaselineTracker();
    return t;
}

uint64_t key_for(const char *place, const char *id, uint8_t kind) {
    char buf[40];
    std::snprintf(buf, sizeof(buf), "%s\x1f%s", place, id);
    return baseline_id(buf, kind);
}

void push_change(uint8_t type, const Entry &e) {
    BaselineChange c{};
    c.type = type;
    std::snprintf(c.id, sizeof(c.id), "%s", e.id);
    c.kind = e.kind;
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
    const uint16_t slot = day % 64;
    if (slot < 32) lo |= (1u << slot);
    else hi |= (1u << (slot - 32));
}

Place *find_place(const char *name, bool create) {
    Place *table = places(create);
    if (table == nullptr) return nullptr;
    for (std::size_t i = 0; i < kMaxPlaces; ++i) {
        Place &p = table[i];
        if (p.used && std::strcmp(p.name, name) == 0) return &p;
    }
    if (!create) return nullptr;
    for (std::size_t i = 0; i < kMaxPlaces; ++i) {
        Place &p = table[i];
        if (!p.used) {
            p = Place{};
            p.used = true;
            std::snprintf(p.name, sizeof(p.name), "%s", name);
            return &p;
        }
    }
    return nullptr;
}

std::size_t place_index(const Place &p) {
    return static_cast<std::size_t>(&p - &g_places[0]);
}  // g_places is non-null here: p is a live entry of the table

Entry *find_entry(Place &p, const char *id, bool create, uint8_t kind) {
    for (std::size_t i = 0; i < p.entry_count; ++i) {
        if (std::strcmp(p.entries[i].id, id) == 0) return &p.entries[i];
    }
    if (!create || p.entry_count >= kMaxDevices) return nullptr;
    Entry &e = p.entries[p.entry_count++];
    e = Entry{};
    std::snprintf(e.id, sizeof(e.id), "%s", id);
    e.kind = kind;
    return &e;
}

// Retire a place's device records from the shared store (the
// tracker has no erase; clearing `used` removes them from find()
// and from flag computation, at the cost of the slot until the
// store fills — resets are rare, hold-to-confirm UI actions).
void retire_entries(Place &p) {
    for (std::size_t i = 0; i < p.entry_count; ++i) {
        BaselineDevice *d = store()->find(key_for(p.name, p.entries[i].id, p.entries[i].kind));
        if (d != nullptr) d->used = false;
    }
}

}  // namespace

void baseline_reset_all() {
    if (g_places != nullptr) {
        for (std::size_t i = 0; i < kMaxPlaces; ++i) {
            Place &p = g_places[i];
            if (p.used) retire_entries(p);
            p = Place{};
        }
    }
    g_change_head = g_change_tail = 0;
}

bool baseline_begin_session(const char *place, uint16_t day, uint32_t now_s) {
    Place *p = find_place(place, true);
    if (p == nullptr) return false;
    if (p->sessions == 0) p->first_day = day;
    p->last_day = day;
    mark_day(p->day_bits_lo, p->day_bits_hi, day);
    store()->begin_session(day, (now_s / 3600) % 24);
    p->cur_session = ++g_session_no;
    for (std::size_t i = 0; i < p->entry_count; ++i) {
        p->entries[i].session_hours_mask = 0;
        p->entries[i].wrong_hour_reported = false;
    }
    return true;
}

void baseline_observe(const char *place, const BlueObs &obs, uint8_t hour) {
    Place *p = find_place(place, false);
    if (p == nullptr) return;
    Entry *e = find_entry(*p, obs.id, true, obs.kind);
    if (e == nullptr) return;
    // Wrong-hour is judged live, against the frozen baseline, once
    // per session per device (FT-48 change-only reporting) — this
    // lane's rule, on top of the shared store.
    if (p->learning_done && e->was_persistent && hour < 24 &&
        !e->wrong_hour_reported) {
        const uint32_t in_hour = e->hour_sessions[hour];
        if (in_hour * 20 < p->baseline_sessions_frozen) {
            push_change(BLC_WRONG_HOUR, *e);
            e->wrong_hour_reported = true;
        }
    }
    if (hour < 24 && !(e->session_hours_mask & (1u << hour))) {
        e->session_hours_mask |= (1u << hour);
        if (e->hour_sessions[hour] < 255) ++e->hour_sessions[hour];
    }
    store()->observe(key_for(place, obs.id, obs.kind),
                     static_cast<uint8_t>(place_index(*p)));
}

void baseline_end_session(const char *place, uint32_t now_s) {
    Place *p = find_place(place, false);
    if (p == nullptr) return;
    ++p->sessions;
    store()->end_session(now_s / 3600);  // real elapsed hours (span rule)
    for (std::size_t i = 0; i < p->entry_count; ++i) {
        Entry &e = p->entries[i];
        BaselineDevice *d = store()->find(key_for(place, e.id, e.kind));
        if (d == nullptr) continue;
        const uint32_t f = store()->last_flags(*d);
        if (d->last_session == p->cur_session) {
            e.missing_reported = false;
            if (f & BASELINE_FLAG_NEW_PERSISTENT) {
                if (p->learning_done) {
                    push_change(e.kind == BK_DOOR ? BLC_NEW_DOOR : BLC_NEW_PERSISTENT, e);
                }
            }
            e.was_persistent = d->persistent;
        } else if (e.was_persistent) {
            if ((f & BASELINE_FLAG_MISSING) && !e.missing_reported) {
                push_change(BLC_MISSING, e);
                e.missing_reported = true;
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
        for (std::size_t i = 0; i < p->entry_count; ++i) {
            BaselineDevice *d = store()->find(key_for(place, p->entries[i].id, p->entries[i].kind));
            if (d != nullptr && d->persistent) p->entries[i].was_persistent = true;
        }
    }
}

void baseline_reset_place(const char *place) {
    Place *p = find_place(place, false);
    if (p != nullptr) {
        retire_entries(*p);
        *p = Place{};
    }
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
    return p ? static_cast<uint16_t>(p->entry_count) : 0;
}

uint16_t baseline_infrastructure_count(const char *place) {
    Place *p = find_place(place, false);
    if (p == nullptr) return 0;
    uint16_t n = 0;
    for (std::size_t i = 0; i < p->entry_count; ++i) {
        if (p->entries[i].was_persistent &&
            blue_is_infrastructure(p->entries[i].kind)) ++n;
    }
    return n;
}

bool baseline_is_persistent(const char *place, const char *id) {
    Place *p = find_place(place, false);
    if (p == nullptr) return false;
    Entry *e = find_entry(*p, id, false, 0);
    return e != nullptr && e->was_persistent;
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
                      static_cast<unsigned>(p->entry_count));
        return;
    }
    std::snprintf(buf, n,
                  "Place: %s\nState: baselined\nSessions: %u\nDevices: %u\n"
                  "Infrastructure: %u\nChange-only reporting on.",
                  p->name, p->sessions, static_cast<unsigned>(p->entry_count),
                  baseline_infrastructure_count(place));
}
