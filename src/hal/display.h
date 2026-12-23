#pragma once

// Display + touch HAL. Wraps LovyanGFX (panel config per board in
// lgfx_config.h) behind LVGL driver callbacks. Board specifics come only
// from include/boards/board_config.h and the board's LGFX config.

void hal_display_init();
