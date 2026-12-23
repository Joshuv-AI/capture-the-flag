#include "leak_check.h"

std::size_t LeakChecker::window_len() const {
    return count_ < cfg_.window ? count_ : cfg_.window;
}

uint32_t LeakChecker::at(std::size_t i) const {
    // Oldest window sample is at ring position (head_ - len + window) % window.
    const std::size_t len = window_len();
    const std::size_t start = (head_ + cfg_.window - len) % cfg_.window;
    return ring_[(start + i) % cfg_.window];
}

double LeakChecker::slope() const {
    const std::size_t n = window_len();
    if (n < 2) return 0.0;
    // Least-squares slope of free space vs sample index.
    double sx = 0, sy = 0, sxx = 0, sxy = 0;
    for (std::size_t i = 0; i < n; ++i) {
        const double x = static_cast<double>(i);
        const double y = static_cast<double>(at(i));
        sx += x;
        sy += y;
        sxx += x * x;
        sxy += x * y;
    }
    const double denom = static_cast<double>(n) * sxx - sx * sx;
    if (denom == 0.0) return 0.0;
    return (static_cast<double>(n) * sxy - sx * sy) / denom;
}

uint32_t LeakChecker::window_drop() const {
    const std::size_t n = window_len();
    if (n < 2) return 0;
    const uint32_t first = at(0);
    const uint32_t last = at(n - 1);
    return last < first ? first - last : 0;
}

bool LeakChecker::sample(uint32_t free_bytes) {
    ring_[head_] = free_bytes;
    head_ = (head_ + 1) % cfg_.window;
    ++count_;
    if (!failed_ && window_len() == cfg_.window) {
        if (slope() < -cfg_.min_slope_bytes_per_sample &&
            window_drop() > cfg_.min_drop_bytes) {
            if (++confirming_ >= cfg_.confirm_windows) failed_ = true;
        } else {
            confirming_ = 0;
        }
    }
    return !failed_;
}
