# Stress Tests — Capture The Flag

Record of the host-side stress suites run against this firmware. Each run is
preserved here as it actually happened — duration, scope, and limits included.
A run is evidence only for what it exercised; see the honest-limits section
under each run before reading a pass as more than it is.

## Run 1 — 2026-12-23, 2:29:49 AM–2:34:09 AM ET

**Result: 20/20 rounds complete, fails=0 in every round.**

- Window: 2026-12-23 02:29:49–02:34:09 ET (America/New_York, UTC−05:00),
  about 4 minutes 20 seconds total. This was a short, fast suite — it did
  **not** run all night.
- Supervisor log: runner (re)launched 02:29:49 ET; suite DONE, standing
  down 02:34:09 ET.
- Summary log: `round 1: fails=0` through `round 20: fails=0`, closing with
  `ALL 20 ROUNDS COMPLETE 2026-12-23T02:34:09-05:00`.

### What each round did

Every one of the 20 rounds ran the same five stages, in order:

1. **PlatformIO build** — environment `cyd_2432s028` (platform espressif32,
   board esp32dev, framework Arduino). Round 1 reported RAM 37.2%
   (121,816 / 327,680 bytes) and Flash 40.9% (1,287,227 / 3,145,728 bytes),
   build SUCCESS.
2. **Host unit tests** — `UNIT OK` / `unit: OK`.
3. **ONVIF fuzzing** — 300 generated cases per round under
   AddressSanitizer/UndefinedBehaviorSanitizer (ASan/UBSan), with the seed
   rotating each round: seed=1001 in round 1 through seed=1020 in round 20.
   Each round reported `fuzz: 0 crashes of 300`.
4. **ATM pack mutations** — 60 mutated ATM data-pack cases per round, each
   round reporting `pack_mutate: 60 rejected, 0 wrongly accepted,
   0 crashed/timeout of 60` and `pack: OK`.
5. **UI tile inventory** — tiles found in `ui.cpp`, identical in all
   20 rounds: ATM Wall, Baseline, CSI Room Sense, Camera Census, FPV Watch,
   Live Feed, Locate, Overwatch, Parity tools, Sentry, Spectrum.
   `ui_inventory: OK` / `inventory: OK`.

### Totals across Run 1

| Check | Per round | 20-round total | Result |
|---|---|---|---|
| PlatformIO builds (`cyd_2432s028`) | 1 | 20 | 20 OK |
| Host unit test runs | 1 | 20 | 20 OK |
| ONVIF fuzz cases (ASan/UBSan) | 300 | 6,000 | 0 crashes |
| ATM pack mutations | 60 | 1,200 | 1,200 rejected, 0 wrongly accepted, 0 crashed/timed out |
| UI tile inventory | 1 | 20 | 20 OK, same 11 tiles each round |

Round completion times ran from 02:30:09 ET (round 1) to 02:34:09 ET
(round 20), roughly 12–13 seconds per round after the first.

### Honest limits of Run 1

- **Host-side only.** Everything above ran on the build host. No firmware
  was flashed to or executed on physical hardware during this run.
- **No hardware interaction.** No button-pressing, no touch input, and no
  verification of radio (Wi-Fi/BLE), SD card, or display behavior on a real
  board. The UI check was a source-level tile inventory of `ui.cpp`, not a
  rendered-screen or touch test.
- **Bench checks are still owed.** On-device boot, display, touch, radio,
  and SD behavior remain unverified until they are exercised on the bench.
- **Not the final gate.** This run happened **before** the finalization
  queue was worked, so it does not certify the finalized tree. A second
  20-round run after finalization is the gate; its results belong in the
  Run 2 section below.

## Run 2 — post-finalization gate (placeholder)

> **Not yet run at the time this file was written.** This section is a
> placeholder for the second 20-round stress run, to be executed after the
> finalization queue is worked and appended here with its actual dates,
> duration, per-stage results, totals, and honest limits. No Run 2 numbers
> exist yet — do not read any figure above as a Run 2 result.

<!-- Run 2 results to be appended here after the post-finalization run. -->
