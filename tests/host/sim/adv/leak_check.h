#pragma once

// Leak invariant checker for the monkey driver.
//
// Finding F-2 (docs/STRESS-TESTS.md) was an unbounded list eating the
// LVGL pool a little at a time: no single action looked wrong, the
// *trend* was the bug. This module catches that whole class
// generically: the driver samples free pool space every N actions and
// feeds it here; if free space trends downward beyond a stated
// threshold across a rolling window, the invariant is violated and
// the run fails — regardless of which feature is leaking.
//
// Method: least-squares slope over the last `window` samples. A run
// fails when BOTH hold over a full window, on `confirm_windows`
// consecutive evaluations:
//   slope < -min_slope_bytes_per_sample   (sustained downward trend)
//   total drop across window > min_drop_bytes (not just noise at floor)
// The confirmation count matters: a sawtooth workload (alloc/free
// cycles) can put one window entirely inside its drain phase, which
// locally looks exactly like a leak — but it recovers, so it never
// confirms. A real leak never recovers, so it always confirms.
// A pool that is merely *low but flat* (e.g. capped list at steady
// state) does NOT trip it — level is not a leak, slope is.

#include <cstddef>
#include <cstdint>

struct LeakCheckConfig {
    std::size_t window = 32;              // samples in the rolling window
    double min_slope_bytes_per_sample = 8.0;  // fail if slope below -this
    uint32_t min_drop_bytes = 1024;       // and window drop exceeds this
    unsigned confirm_windows = 3;         // on this many consecutive evals
};

class LeakChecker {
public:
    explicit LeakChecker(LeakCheckConfig cfg = {}) : cfg_(cfg), ring_(new uint32_t[cfg.window]) {}

    ~LeakChecker() { delete[] ring_; }
    LeakChecker(const LeakChecker &) = delete;
    LeakChecker &operator=(const LeakChecker &) = delete;

    // Feed one free-space sample (bytes). Returns true while the
    // invariant holds, false once it is violated (latched: once
    // failed, always failed — a leak that "recovers" by crashing
    // into the floor is still a leak).
    bool sample(uint32_t free_bytes);

    bool failed() const { return failed_; }
    std::size_t samples() const { return count_; }
    // Slope over the current window (bytes/sample); 0 until the
    // window has at least 2 samples. Negative = shrinking free space.
    double slope() const;
    // Drop from window start to latest sample (bytes); 0 if the
    // window rose overall.
    uint32_t window_drop() const;

private:
    LeakCheckConfig cfg_;
    uint32_t *ring_;
    std::size_t head_ = 0;   // next write position
    std::size_t count_ = 0;  // total samples fed
    unsigned confirming_ = 0;  // consecutive failing evaluations so far
    bool failed_ = false;
    uint32_t at(std::size_t i) const;  // i-th oldest sample in window
    std::size_t window_len() const;
};
