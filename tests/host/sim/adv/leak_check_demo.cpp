// Unit demo for the leak invariant checker (leak_check.cpp).
//
// Proves the three behaviors the monkey driver depends on:
//   1. a synthetic F-2-style leak (steady drain) is DETECTED, and we
//      report the sample at which it trips;
//   2. a stable workload (flat free space with noise) PASSES;
//   3. a low-but-flat pool (capped list at steady state) PASSES —
//      level is not a leak;
//   4. a sawtooth workload (alloc/free cycles, net zero) PASSES;
//   5. a leak slower than the configured slope threshold is NOT
//      flagged (documents the detection floor honestly).
//
// Exit 0 = all five expectations met.

#include <cstdio>
#include <cstdint>
#include <random>

#include "leak_check.h"

namespace {
int g_fail = 0;
void expect(bool cond, const char *what) {
    std::printf("%s: %s\n", cond ? "PASS" : "FAIL", what);
    if (!cond) ++g_fail;
}
} // namespace

int main() {
    const LeakCheckConfig cfg;  // window 32, slope 8 B/sample, drop 1024 B

    // 1. Synthetic leak: free space drains 100 B/sample from 90,000.
    {
        LeakChecker lc(cfg);
        long tripped_at = -1;
        for (long i = 0; i < 500; ++i) {
            const uint32_t free_b = static_cast<uint32_t>(90000 - 100 * i);
            if (!lc.sample(free_b) && tripped_at < 0) tripped_at = i;
        }
        std::printf("leak case: tripped_at=%ld slope=%.1f window_drop=%u\n",
                    tripped_at, lc.slope(), lc.window_drop());
        expect(lc.failed() && tripped_at >= 31 && tripped_at < 100,
               "steady 100 B/sample drain detected within first full windows");
    }

    // 2. Stable workload: 60,000 B free ± 200 B uniform noise.
    {
        LeakChecker lc(cfg);
        std::mt19937 rng(42);
        for (long i = 0; i < 2000; ++i) {
            const int32_t noise = static_cast<int32_t>(rng() % 401) - 200;
            lc.sample(static_cast<uint32_t>(60000 + noise));
        }
        std::printf("stable case: slope=%.2f failed=%d\n", lc.slope(), lc.failed() ? 1 : 0);
        expect(!lc.failed(), "flat free space with +/-200 B noise passes 2000 samples");
    }

    // 3. Low but flat: 4,000 B free (near the floor), no trend.
    {
        LeakChecker lc(cfg);
        for (long i = 0; i < 500; ++i) lc.sample(4000 + (i % 3));
        expect(!lc.failed(), "low-but-flat pool (4 KB free, steady) is not flagged");
    }

    // 4. Sawtooth: drains ~940 B over 20 samples then recovers fully,
    //    period 40 — faster than the 32-sample window can mistake for
    //    a trend, and each drain phase is shorter than the window, so
    //    no window is ever pure drain.
    {
        LeakChecker lc(cfg);
        for (long i = 0; i < 2000; ++i) {
            const long phase = i % 40;
            const uint32_t free_b = phase < 20
                ? static_cast<uint32_t>(60000 - 47 * phase)
                : static_cast<uint32_t>(59060 + 47 * (phase - 20));
            lc.sample(free_b);
        }
        std::printf("sawtooth case: slope=%.2f failed=%d\n", lc.slope(), lc.failed() ? 1 : 0);
        expect(!lc.failed(), "sawtooth alloc/free cycles (net zero) pass");
    }

    // 5. Sub-threshold leak: 2 B/sample drain — below the 8 B/sample
    //    slope floor, so NOT flagged. This is the checker's blind
    //    spot, stated plainly: pair it with a long enough run or a
    //    tighter config if slower leaks matter.
    {
        LeakChecker lc(cfg);
        for (long i = 0; i < 500; ++i) {
            lc.sample(static_cast<uint32_t>(90000 - 2 * i));
        }
        std::printf("slow-leak case: slope=%.2f failed=%d (expected unflagged)\n",
                    lc.slope(), lc.failed() ? 1 : 0);
        expect(!lc.failed(), "2 B/sample drain sits below the stated detection floor");
    }

    std::printf("LEAK CHECK DEMO: %s\n", g_fail == 0 ? "ALL PASS" : "FAILURES PRESENT");
    return g_fail == 0 ? 0 : 1;
}
