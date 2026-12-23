#pragma once

#include <cstddef>
#include <cstdint>

// Baseline / Sentry change detection — Lane 1 engine for L1-16
// (parity M14 Baseline Learning + M16 Sentry data path). Pure logic,
// host-testable; Lane 2's screens consume the flags.
//
// Thresholds are the Lane-6 decisions (FUNCTIONAL-TEST-CASES FT-48,
// gap #9 CLOSED):
//   learning   = 7 days AND >= 20 sessions before a baseline is trusted
//   persistent = seen in >= 3 sessions on >= 2 distinct days
//   missing    = absent 3 consecutive sessions spanning >= 24 h
//   wrong-hour = present in < 1-in-20 baseline sessions for that
//                hour block (presence ratio < 0.05)
// Follower flag (FT-51/54, gap #8 CLOSED): the same unstarred
// persistent fingerprint at >= 3 distinct places within 24 h.
// Trusted-listed fingerprints never alert and never count toward a
// follower flag (CURATED-FEATURES Blue #3 requirement).

inline constexpr uint32_t kBaselineMinLearningDays = 7;
inline constexpr uint32_t kBaselineMinLearningSessions = 20;
inline constexpr uint32_t kBaselinePersistentSessions = 3;
inline constexpr uint32_t kBaselinePersistentDays = 2;
inline constexpr uint32_t kBaselineMissingSessions = 3;
inline constexpr uint32_t kBaselineMissingSpanHours = 24;
inline constexpr uint32_t kFollowerMinPlaces = 3;
inline constexpr uint32_t kFollowerWindowHours = 24;

enum BaselineFlag : uint8_t {
    BASELINE_FLAG_NONE = 0,
    BASELINE_FLAG_NEW_PERSISTENT = 1,  // newly crossed persistent
    BASELINE_FLAG_MISSING = 2,
    BASELINE_FLAG_WRONG_HOUR = 4,
    BASELINE_FLAG_FOLLOWER = 8,
};

// One tracked fingerprint. Identity is a 64-bit hash of the radio
// identity (MAC / sub-GHz id + radio), computed by the caller.
struct BaselineDevice {
    uint64_t id;
    uint32_t sessions_seen;
    uint32_t days_seen_mask;      // bit per day index (mod 32)
    uint32_t last_session;
    uint32_t absent_streak;       // consecutive sessions absent
    uint32_t first_absent_hour;   // hour stamp when the streak began
    uint32_t hour_presence[24];   // sessions present per hour block
    uint32_t places_mask;         // bit per place id (mod 32), 24 h window
    uint32_t places_window_hour;  // hour the places window started
    bool persistent;
    bool trusted;   // trusted list: never alerts, never follower-counts
    bool starred;   // watchlist: alerts are Lane 2's job; excluded from follower
    bool used;
};

class BaselineTracker {
public:
    static constexpr std::size_t kCapacity = 96;

    // Session lifecycle: begin a session at (day_index, hour_of_day),
    // record sightings, then end_session() computes flags.
    void begin_session(uint32_t day_index, uint32_t hour_of_day);
    // Record one sighting; returns the device slot (never null while
    // capacity lasts; when full, returns the least-recently-seen slot
    // after evicting it).
    BaselineDevice *observe(uint64_t id, uint8_t place_id);
    // Close the session: updates absence streaks and returns the OR of
    // BaselineFlag values raised this session (also stored per device
    // in last_flags()).
    uint32_t end_session(uint32_t hour_stamp);

    void set_trusted(uint64_t id, bool trusted);
    void set_starred(uint64_t id, bool starred);
    BaselineDevice *find(uint64_t id);
    const BaselineDevice *find(uint64_t id) const;
    uint32_t last_flags(const BaselineDevice &d) const { return d_flags(&d); }
    bool learning_complete() const {
        return session_count_ >= kBaselineMinLearningSessions &&
               days_covered_ >= kBaselineMinLearningDays;
    }
    std::size_t device_count() const { return count_; }

private:
    uint32_t d_flags(const BaselineDevice *d) const;
    BaselineDevice devices_[kCapacity];
    uint32_t flags_[kCapacity];
    std::size_t count_ = 0;
    uint32_t session_ = 0;
    uint32_t session_count_ = 0;
    uint32_t days_covered_ = 0;
    uint32_t cur_day_ = 0;
    uint32_t cur_hour_ = 0;
    uint32_t last_day_ = 0xFFFFFFFFu;
};

// FNV-1a over an identity string ("AA:BB:..." MAC, sub-GHz id) + radio.
uint64_t baseline_id(const char *identity, uint8_t radio);
