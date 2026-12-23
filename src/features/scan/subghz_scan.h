#pragma once

#include <cstddef>
#include <cstdint>

#include "boards/board_config.h"
#include "core/scan_core.h"

// Sub-GHz (CC1101 adapter) producer — Lane 1. Capability-gated per
// docs/ADAPTERS.md: the CC1101 is a user-fitted SPI adapter, so the
// producer exists only when the board header defines
// BOARD_HAS_CC1101. On the CYD without the adapter the feed source is
// cleanly absent (scan_module.cpp registers it only under
// CTF_SUBGHZ_PRESENT); with the adapter defined it produces feed rows
// classified by band (TPMS / fob / garage / weather — the M576/M623
// passive-decoder families of L1-15).
//
// No board header defines BOARD_HAS_CC1101 yet — that flag is the
// platform lane's to add when the adapter wiring is pinned. Until
// then this producer compiles to nothing on device builds, and the
// host sim compiles it with CTF_HOST_TEST to exercise the gated path
// against scripted stub carriers.

#if defined(BOARD_HAS_CC1101) && BOARD_HAS_CC1101
#define CTF_SUBGHZ_PRESENT 1
#elif defined(CTF_HOST_TEST)
#define CTF_SUBGHZ_PRESENT 1
#endif

// Census bands the producer steps through (scan_schedule.h dwell).
struct SubGhzBand {
    uint32_t freq_khz;
    const char *label;  // feed detail band label
};
extern const SubGhzBand kSubGhzBands[];
extern const std::size_t kSubGhzBandCount;

// Classification of a carrier hit by band + RSSI shape. Pure logic,
// host-tested: returns the display name and fills detail text in the
// Lane-6 sub-GHz form ("433.92 MHz - key fob / garage").
const char *subghz_classify(uint32_t freq_khz, int8_t rssi,
                            char *detail, std::size_t detail_cap);

#ifdef CTF_SUBGHZ_PRESENT
void subghz_scan_start();
bool subghz_scan_poll(ScanResult &out);
#endif
