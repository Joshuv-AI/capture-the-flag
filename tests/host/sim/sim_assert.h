#pragma once

// Sim-only LVGL assert handler, injected via -DLV_ASSERT_HANDLER_INCLUDE
// in the host simulation build ONLY (see build_sim.sh). The device build
// keeps LVGL's default handler (while(1) halt). Rationale: an assert
// firing is the finding either way; on the host we want its location
// printed and the process aborted so the runner can log it, instead of
// a silent infinite loop indistinguishable from a hang.
// NOTE: this header is included from LVGL's C sources — keep it C-clean.
#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>

// Defined in sim_main.cpp (which sees the full lvgl.h): prints the LVGL
// pool monitor so a malloc assert reports exactly how full the pool was.
#ifdef __cplusplus
extern "C" void sim_on_assert(void);
#else
extern void sim_on_assert(void);
#endif

static inline void sim_assert_fail(void) {
    fprintf(stderr,
            "SIM-FINDING: LVGL assert fired (on device this halts the "
            "UI in while(1))\n");
    sim_on_assert();
    void *frames[24];
    const int n = backtrace(frames, 24);
    char **syms = backtrace_symbols(frames, n);
    if (syms != NULL) {
        for (int i = 0; i < n; ++i) fprintf(stderr, "  bt[%d] %s\n", i, syms[i]);
    }
    fflush(stderr);
    abort();
}

#undef LV_ASSERT_HANDLER
#define LV_ASSERT_HANDLER sim_assert_fail();
