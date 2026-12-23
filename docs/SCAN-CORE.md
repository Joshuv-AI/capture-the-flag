# Scan Core — Lane 1 (Dec 23, 2026)

Engine room of the Live Feed: producers, schedules, fingerprints,
baseline. Code: `src/core/` (scan_core, scan_schedule, feed_format,
baseline) + `src/features/scan/` (ble_scan, subghz, fingerprints,
scan_module registry adapter).

## Producers (all FeedSourceDef, drained by the feed each tick)

| Source | File | Radio | Gate |
|---|---|---|---|
| wifi | `src/core/scan_core.cpp` | ESP32 Wi-Fi sweep, core 0 task | always |
| ble | `src/features/scan/ble_scan.cpp` | Arduino BLE passive scan, core 0 task, lazy-started on first feed drain | always |
| subghz | `src/features/scan/subghz_scan.cpp` | CC1101 SPI carrier listen | only when the board header defines `BOARD_HAS_CC1101` (`CTF_SUBGHZ_PRESENT`); cleanly absent otherwise |

CC1101 wiring on the CYD (Joshua reference update, Dec 23 2026 —
the spare connector GPIOs are exactly 22, 27 and 35-input-only;
touch owns 25/32/33/39/36): GPIO22 → SCLK, GPIO27 → SI (MOSI),
GPIO35 → SO (MISO — input-only pin on an input-only line), CSn tied
to GND (single-slave held-low configuration), GDO lines unwired —
the driver polls RSSI per dwell instead of taking an interrupt.
Alert hardware backing on the same board for Lane 2/5 surfaces:
RGB LED, light sensor, amplified speaker output are free to use
(alert states / ambient dimming / audible alerts).

Every producer emits the extended `ScanResult` (scan_core.h): display
name, identity, RSSI, radio, Lane-6 radio detail, KNOWN/NEW/ALERT
badge, fingerprint confidence, last-seen. The governing row format is
implemented in `src/core/feed_format.cpp` (FT-15, gap #5) for the
feed screen to render.

## Smart scan schedules (M9) — the defined numbers

`src/core/scan_schedule.h` is the single source. Normal: Wi-Fi sweep
every 8 s at 120 ms/channel dwell (13 channels); BLE 4 s window per
8 s cycle (50% duty, passive); sub-GHz 250 ms dwell stepping
315 / 433.92 / 868 / 915 MHz (1 s cycle, second radio, no contention).
Sentry (Lane-6 gap #8, design screen 9): wake every 2 min, scan 10 s
(Wi-Fi sweep + BLE), radio asleep the other 110 s.

## Fingerprints (M10/M108/M561/M562) + thresholds (M11)

`src/features/scan/fingerprints.{h,cpp}`: per-category field specs
(tracker, camera, body-cam, glasses, skimmer, drone, lock/door,
ap/client) as data tables over the six M562 signature classes (OUI,
full MAC, company ID, service UUID, name substring, composite), each
entry carrying a confidence; per-category classify/alert thresholds
in `kFpThresholds`. Below classify_min a match is suppressed (the
Level Lock case: name-grade 35 < lock classify_min 40 — "probable,
low confidence" stays honest); alert-class entries at/above
alert_min raise the ALERT badge.

## Baseline / Sentry change detection (M14/M16, L1-16)

`src/core/baseline.{h,cpp}` with the FT-48 Lane-6 numbers: learning
7 days + ≥20 sessions; persistent ≥3 sessions on ≥2 days; missing =
absent 3 consecutive sessions over ≥24 h; wrong-hour = <1-in-20
presence for the hour block; follower = same unstarred persistent
print at ≥3 places in 24 h; trusted prints never alert or
follower-flag.

## Test state (Dec 23, 2026)

- U: `tests/host/scan/run_scan_tests.sh` — 33 checks, PASS.
- S: sim stubs (`tests/host/sim/scan_stubs.cpp`, Lane 1's own file)
  script BLE adverts + sub-GHz carriers through the real classifier;
  `sim_rounds.sh` exercises them via the registered feed sources.
- H: BLE against real adverts, CC1101 against a real adapter — bench
  (Lane 8). Nothing here is hardware-verified.
