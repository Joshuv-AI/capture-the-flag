#pragma once

// Adapter presence for the Red RF/NFC/IR lane (docs/ADAPTERS.md).
// Detection is a bench item: the CC1101 answers only on real SPI
// wiring (CN1 22/27 + SO on GPIO35, CSn tied low), the PN532 only on
// a real I2C bus, and no bench session has run yet — so on device
// builds presence honestly reports "not detected" and every gated
// screen shows its requirement explainer (the NAVIGATION-MODEL
// shown-with-requirement path) instead of faking a radio result.
// The host sim exercises that same explainer path; a sim-only setter
// lets integration tests flip presence without touching this logic.

#include "features/red/rf_toolkit.h"

namespace redrf {

// True only when the adapter has actually been detected. Device
// builds: detection is bench-owed, returns false today (documented
// above, never a fake positive). Host sim: settable below.
bool adapter_detected(Adapter a);

#ifdef CTF_HOST_TEST
void sim_set_adapter(Adapter a, bool present);
#endif

}  // namespace redrf
