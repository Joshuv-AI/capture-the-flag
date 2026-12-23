#pragma once

// Allocation-hook instrumentation for the sim build. LVGL is pointed
// at these wrappers by adv/poolhw/lv_conf.h (LV_MEM_CUSTOM_ALLOC /
// FREE / REALLOC). Every allocation carries a size header; the
// wrappers maintain exact live bytes, a high-water mark, and call
// counts — the numbers lv_mem_monitor's max_used failed to provide
// reliably in this build (constant 35,138 across a full session).
//
// hw_reset_high_water() re-bases the mark at the current live level,
// so a caller can measure the *marginal* high-water of one screen or
// one activity: reset on entry, read hw_high_water() - live_at_entry
// after exercising it.

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *hw_alloc(size_t size);
void hw_free(void *ptr);
void *hw_realloc(void *ptr, size_t size);

size_t hw_live_bytes();        // bytes currently held via hw_alloc
size_t hw_high_water();        // peak live bytes since last reset
void hw_reset_high_water();    // high-water := current live bytes
unsigned long hw_alloc_calls();
unsigned long hw_free_calls();

#ifdef __cplusplus
}
#endif
