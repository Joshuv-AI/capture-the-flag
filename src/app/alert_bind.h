#pragma once

// Platform binding for Lane 2's alert decision layer
// (src/features/blue/alert_io.h): binds the CYD's onboard RGB LED
// and amplified speaker as the alert sink via blue_alert_bind().
// Called once from ui_init(). On host (sim) builds this is a no-op —
// the sim exercises the decision layer directly.
void alert_bind_init();
