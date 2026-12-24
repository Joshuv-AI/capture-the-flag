#include "noise_floor.h"

#include <cstdio>
#include <cstring>

#include "sentry_observe_record.h"  // credential-flow guard state lives in obsrec

namespace {
constexpr std::size_t kHourCap = 48;  // 2 days of per-channel hours, rotating
NoiseHourSummary g_hours[kHourCap];
std::size_t g_h_count = 0;
int32_t g_hour_sum[kHourCap];  // running dBm sum parallel to g_hours

NoiseSinkFn g_sink = nullptr;
bool g_card = false;
uint32_t g_dropped = 0;

struct Latest {
    uint8_t channel;
    int8_t noise_dbm;
    uint32_t hour;
    bool set;
};
Latest g_latest[14];  // channels 0..13

NoiseHourSummary *hour_for(uint32_t hour, uint8_t channel, bool create) {
    for (std::size_t i = 0; i < g_h_count; ++i) {
        if (g_hours[i].hour == hour && g_hours[i].channel == channel) return &g_hours[i];
    }
    if (!create) return nullptr;
    if (g_h_count >= kHourCap) {
        // Rotate: drop the oldest bucket.
        for (std::size_t i = 1; i < g_h_count; ++i) {
            g_hours[i - 1] = g_hours[i];
            g_hour_sum[i - 1] = g_hour_sum[i];
        }
        --g_h_count;
    }
    NoiseHourSummary &h = g_hours[g_h_count];
    h = NoiseHourSummary{};
    h.hour = hour;
    h.channel = channel;
    h.max_dbm = -128;
    g_hour_sum[g_h_count] = 0;
    ++g_h_count;
    return &h;
}
}  // namespace

void noise_floor_bind_sink(NoiseSinkFn fn) { g_sink = fn; }
void noise_floor_set_card_present(bool present) { g_card = present; }
bool noise_floor_full_logging() { return g_card && g_sink != nullptr; }
uint32_t noise_floor_dropped_full() { return g_dropped; }

void noise_floor_observe(const NoiseSample &s) {
    if (s.channel > 13) return;
    g_latest[s.channel].channel = s.channel;
    g_latest[s.channel].noise_dbm = s.noise_dbm;
    g_latest[s.channel].hour = s.now_s / 3600;
    g_latest[s.channel].set = true;

    // Full-resolution sample: SD tier only, and never during a
    // credential-capture flow (obsrec tracks that guard platform-
    // wide; while it is set the sample is not written anywhere).
    if (!obsrec_credential_flow_active()) {
        if (g_card && g_sink != nullptr) {
            if (!g_sink(s)) ++g_dropped;
        } else {
            ++g_dropped;  // cardless: full history not logging, stated
        }
    }
    // Hourly summary (internal tier) always updates — summaries are
    // the internal tier's whole job.
    NoiseHourSummary *h = hour_for(s.now_s / 3600, s.channel, true);
    if (h != nullptr) {
        const std::size_t idx = static_cast<std::size_t>(h - &g_hours[0]);
        g_hour_sum[idx] += s.noise_dbm;
        ++h->samples;
        h->mean_dbm = static_cast<int8_t>(g_hour_sum[idx] / h->samples);
        if (s.noise_dbm > h->max_dbm) h->max_dbm = s.noise_dbm;
    }
}

int8_t noise_floor_normal_dbm(uint8_t channel) {
    // The channel's normal is its history BEFORE the current hour —
    // a jam in progress must not be allowed to raise its own normal.
    const uint32_t cur_hour = (channel <= 13 && g_latest[channel].set)
                                  ? g_latest[channel].hour
                                  : 0xFFFFFFFFu;
    int32_t sum = 0;
    uint32_t n = 0;
    for (std::size_t i = 0; i < g_h_count; ++i) {
        if (g_hours[i].channel == channel && g_hours[i].samples > 0 &&
            g_hours[i].hour < cur_hour) {
            sum += g_hours[i].mean_dbm;
            ++n;
        }
    }
    if (n == 0) {  // no earlier hour yet: all history is the normal
        for (std::size_t i = 0; i < g_h_count; ++i) {
            if (g_hours[i].channel == channel && g_hours[i].samples > 0) {
                sum += g_hours[i].mean_dbm;
                ++n;
            }
        }
    }
    return n ? static_cast<int8_t>(sum / static_cast<int32_t>(n)) : 0;
}

int8_t noise_floor_latest_rise_db(uint8_t channel) {
    if (channel > 13 || !g_latest[channel].set) return 0;
    const int8_t normal = noise_floor_normal_dbm(channel);
    if (normal == 0) return 0;  // no history: no rise claim (honesty)
    return static_cast<int8_t>(g_latest[channel].noise_dbm - normal);
}

bool noise_floor_hour_at(std::size_t i, NoiseHourSummary &out) {
    if (i >= g_h_count) return false;
    out = g_hours[i];
    return true;
}

std::size_t noise_floor_hour_count() { return g_h_count; }

void noise_floor_reset() {
    g_h_count = 0;
    g_dropped = 0;
    for (auto &l : g_latest) l = Latest{};
}

void noise_floor_wipe() { noise_floor_reset(); }
