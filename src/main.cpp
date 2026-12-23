#include <Arduino.h>
#include <lvgl.h>

#include "app/ui.h"
#include "core/scan_core.h"
#include "hal/display.h"

// Core split (locked improvement #10): the Arduino loop runs on core 1 and
// owns LVGL; the scan task is pinned to core 0 (see core/scan_core.cpp), so
// radio work never stalls the UI.
void setup() {
    Serial.begin(115200);
    hal_display_init();
    ui_init();
    scan_core_start();
}

void loop() {
    lv_tick_inc(5);
    lv_timer_handler();
    delay(5);
}
