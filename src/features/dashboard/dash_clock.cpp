#include "features/dashboard/dash_clock.h"

namespace ctf {
namespace dash {
namespace {

// 2020-01-01T00:00:00Z in unix ms — the plausibility floor.
const uint64_t kMinPlausibleHostMs = 1577836800000ULL;

class MemoryClockSink : public ClockSink {
public:
    void set_clock_unix_ms(uint64_t ms) override { now_ms_ = ms; }
    uint32_t now_unix_s() const override {
        return static_cast<uint32_t>(now_ms_ / 1000);
    }
    uint64_t now_ms_ = 0;
};

MemoryClockSink g_default_sink;
ClockSink *g_sink = &g_default_sink;
ClockMarkerListener g_listener = nullptr;
ClockSyncMarker g_last;
bool g_synced = false;

}  // namespace

ClockSink &dash_clock_sink() { return *g_sink; }
void dash_set_clock_sink(ClockSink *s) { g_sink = s ? s : &g_default_sink; }
void dash_set_clock_marker_listener(ClockMarkerListener fn) {
    g_listener = fn;
}

bool dash_clock_sync_apply(uint64_t host_time_unix_ms,
                           ClockSyncMarker &out_marker) {
    if (host_time_unix_ms < kMinPlausibleHostMs) return false;
    ClockSyncMarker m;
    m.pre_sync_device_unix_s = g_sink->now_unix_s();
    m.host_time_unix_ms = host_time_unix_ms;
    m.was_synced = g_synced;
    m.backward_step =
        g_synced && host_time_unix_ms / 1000 < m.pre_sync_device_unix_s;
    // The step itself: set the clock, record the marker, nothing else.
    // Stored records are never touched here (FA-3: no retroactive
    // rewrite; sequence numbers stay the ordering of record).
    g_sink->set_clock_unix_ms(host_time_unix_ms);
    g_last = m;
    g_synced = true;
    out_marker = m;
    if (g_listener) g_listener(m);
    return true;
}

bool dash_clock_synced() { return g_synced; }
const ClockSyncMarker &dash_clock_last_sync() { return g_last; }

bool dash_parse_host_time_ms(const std::string &body, uint64_t &out_ms) {
    const std::string key = "\"host_time_unix_ms\"";
    std::size_t pos = body.find(key);
    if (pos == std::string::npos) return false;
    pos = body.find(':', pos + key.size());
    if (pos == std::string::npos) return false;
    ++pos;
    while (pos < body.size() &&
           (body[pos] == ' ' || body[pos] == '\t' || body[pos] == '\n' ||
            body[pos] == '\r'))
        ++pos;
    if (pos >= body.size() || body[pos] < '0' || body[pos] > '9')
        return false;
    uint64_t value = 0;
    while (pos < body.size() && body[pos] >= '0' && body[pos] <= '9') {
        value = value * 10 + static_cast<uint64_t>(body[pos] - '0');
        ++pos;
    }
    out_ms = value;
    return true;
}

}  // namespace dash
}  // namespace ctf
