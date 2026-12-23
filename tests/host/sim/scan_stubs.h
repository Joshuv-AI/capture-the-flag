#pragma once

// Lane 1 sim stub controls (tests/host/sim/scan_stubs.cpp). The stubs
// script BLE adverts and sub-GHz carriers in the producers' real data
// shapes and run them through the real fingerprint classifier, so the
// feed integration exercised in the sim is the device classification
// path, not a parallel fake. Stub data proves shape handling only —
// never radio truth (BUILDOUT-TEST-PLAN §1 stub honesty rule).

long sim_ble_emitted();
long sim_subghz_emitted();
