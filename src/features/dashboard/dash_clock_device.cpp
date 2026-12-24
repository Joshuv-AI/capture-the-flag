// Device clock sink for silent clock sync (FA-3) — binds the
// dash_clock seam to the system clock on device builds (either
// dashboard transport env). Host builds keep the in-memory sink in
// dash_clock.cpp. settimeofday steps the wall clock; stored records
// are never touched (FA-3: no retroactive rewrite).

#if defined(CTF_DASH_WIFI_TRANSPORT) || defined(CTF_DASH_IDF_TRANSPORT)

#include <sys/time.h>
#include <time.h>

#include "features/dashboard/dash_clock.h"

namespace ctf {
namespace dash {
namespace {

class SystemClockSink : public ClockSink {
public:
    void set_clock_unix_ms(uint64_t ms) override {
        struct timeval tv;
        tv.tv_sec = static_cast<time_t>(ms / 1000);
        tv.tv_usec = static_cast<suseconds_t>((ms % 1000) * 1000);
        settimeofday(&tv, nullptr);
    }
    uint32_t now_unix_s() const override {
        return static_cast<uint32_t>(time(nullptr));
    }
};

SystemClockSink g_system_sink;
struct BindSink {
    BindSink() { dash_set_clock_sink(&g_system_sink); }
};
BindSink g_bind;

}  // namespace
}  // namespace dash
}  // namespace ctf

#endif  // device transports
