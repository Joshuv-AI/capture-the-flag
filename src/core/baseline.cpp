#include "core/baseline.h"

#include <cstring>

uint64_t baseline_id(const char *identity, uint8_t radio) {
    uint64_t h = 1469598103934665603ull;  // FNV-1a offset basis
    h ^= radio;
    h *= 1099511628211ull;
    for (const char *p = identity; *p != '\0'; ++p) {
        h ^= static_cast<uint8_t>(*p);
        h *= 1099511628211ull;
    }
    return h;
}

void BaselineTracker::begin_session(uint32_t day_index, uint32_t hour_of_day) {
    ++session_;
    ++session_count_;
    cur_day_ = day_index;
    cur_hour_ = hour_of_day % 24;
    if (day_index != last_day_) {
        ++days_covered_;
        last_day_ = day_index;
    }
}

BaselineDevice *BaselineTracker::find(uint64_t id) {
    for (std::size_t i = 0; i < count_; ++i) {
        if (devices_[i].used && devices_[i].id == id) return &devices_[i];
    }
    return nullptr;
}

const BaselineDevice *BaselineTracker::find(uint64_t id) const {
    for (std::size_t i = 0; i < count_; ++i) {
        if (devices_[i].used && devices_[i].id == id) return &devices_[i];
    }
    return nullptr;
}

BaselineDevice *BaselineTracker::observe(uint64_t id, uint8_t place_id) {
    BaselineDevice *d = find(id);
    if (d == nullptr) {
        if (count_ < kCapacity) {
            d = &devices_[count_];
            flags_[count_] = 0;
            ++count_;
        } else {
            // Evict the least-recently-seen slot.
            std::size_t lru = 0;
            for (std::size_t i = 1; i < count_; ++i) {
                if (devices_[i].last_session < devices_[lru].last_session) lru = i;
            }
            d = &devices_[lru];
            flags_[lru] = 0;
        }
        std::memset(d, 0, sizeof(*d));
        d->id = id;
        d->used = true;
        d->places_window_hour = cur_day_ * 24 + cur_hour_;
    }
    if (d->last_session != session_) {
        d->last_session = session_;
        ++d->sessions_seen;
        d->days_seen_mask |= (1u << (cur_day_ % 32));
        ++d->hour_presence[cur_hour_];
        d->absent_streak = 0;
    }
    // Follower place tracking, 24 h sliding window.
    const uint32_t now_hour = cur_day_ * 24 + cur_hour_;
    if (now_hour - d->places_window_hour >= kFollowerWindowHours) {
        d->places_mask = 0;
        d->places_window_hour = now_hour;
    }
    d->places_mask |= (1u << (place_id % 32));
    return d;
}

static uint32_t popcount32(uint32_t v) {
    uint32_t n = 0;
    while (v != 0) { n += v & 1u; v >>= 1; }
    return n;
}

uint32_t BaselineTracker::d_flags(const BaselineDevice *d) const {
    for (std::size_t i = 0; i < count_; ++i) {
        if (&devices_[i] == d) return flags_[i];
    }
    return 0;
}

uint32_t BaselineTracker::end_session(uint32_t hour_stamp) {
    uint32_t raised = 0;
    for (std::size_t i = 0; i < count_; ++i) {
        BaselineDevice &d = devices_[i];
        uint32_t f = 0;
        if (d.last_session == session_) {
            // Present this session.
            const bool was_persistent = d.persistent;
            if (!d.persistent &&
                d.sessions_seen >= kBaselinePersistentSessions &&
                popcount32(d.days_seen_mask) >= kBaselinePersistentDays) {
                d.persistent = true;
            }
            if (d.persistent && !was_persistent) f |= BASELINE_FLAG_NEW_PERSISTENT;
            // Wrong-hour: present now, but this hour block holds
            // < 1-in-20 of the device's baseline presence.
            if (d.persistent && d.sessions_seen >= 20 &&
                d.hour_presence[cur_hour_] * 20 < d.sessions_seen) {
                f |= BASELINE_FLAG_WRONG_HOUR;
            }
            // Follower: same unstarred, untrusted persistent print at
            // >= 3 distinct places within 24 h.
            if (d.persistent && !d.trusted && !d.starred &&
                popcount32(d.places_mask) >= kFollowerMinPlaces) {
                f |= BASELINE_FLAG_FOLLOWER;
            }
        } else {
            // Absent this session.
            if (d.absent_streak == 0) d.first_absent_hour = hour_stamp;
            ++d.absent_streak;
            if (d.persistent &&
                d.absent_streak >= kBaselineMissingSessions &&
                hour_stamp - d.first_absent_hour >= kBaselineMissingSpanHours) {
                f |= BASELINE_FLAG_MISSING;
            }
        }
        if (d.trusted) f &= ~(BASELINE_FLAG_FOLLOWER | BASELINE_FLAG_WRONG_HOUR);
        flags_[i] = f;
        raised |= f;
    }
    return raised;
}

void BaselineTracker::set_trusted(uint64_t id, bool trusted) {
    if (BaselineDevice *d = find(id)) d->trusted = trusted;
}

void BaselineTracker::set_starred(uint64_t id, bool starred) {
    if (BaselineDevice *d = find(id)) d->starred = starred;
}
