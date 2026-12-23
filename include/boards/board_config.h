#pragma once

// Board selection: exactly one BOARD_* macro is defined per PlatformIO env.
// Every board header exposes the same contract (display geometry, touch pins,
// capability flags) so HAL and app code never hard-code a specific board.

#if defined(BOARD_CYD_2432S028)
#include "boards/cyd_2432s028.h"
#else
#error "No board selected: define a BOARD_* macro in the PlatformIO env."
#endif
