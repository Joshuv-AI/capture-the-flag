#pragma once

#include <cstdint>

#include <lvgl.h>

#include "app/feature_registry.h"
#include "core/scan_core.h"

// Builds all screens (splash, home, Blue grid, Red grid, live feed) and loads
// the splash. Call once after hal_display_init().
void ui_init();

// Shell data seams (Lane 5): the dashboard/export screens read the
// feed's session state through these, never through ui.cpp internals.
uint32_t ui_feed_count();
bool ui_last_result(ScanResult &out);

// Core tile-grid renderer, shared with shell screens (Tools grid).
void ui_build_grid_tiles(lv_obj_t *grid, FeatureGrid side, bool red);
