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

## Run 2 — post-finalization gate, 2026-12-23, 2:41:57 AM–2:48:37 AM ET

**Result: 20/20 rounds complete, fails=0 in every round.** This is the
final gate Joshua ordered (stress last, after finalization), run against
the finalized tree (commit e7157ab) under the supervisor/watchdog in
`tests/host/supervisor.sh`.

- Window: supervisor launched runner 02:41:57 ET; round 1 started
  02:41:59 ET; round 20 done 02:48:28 ET; supervisor stood down
  02:48:37 ET. About 6 minutes 40 seconds — again a short suite, not
  all night.
- Expanded counts vs Run 1: 600 ONVIF fuzz cases per round (was 300)
  and 120 ATM pack mutations per round (was 60), seeds rotating per round.
- Every round: PlatformIO build OK (`cyd_2432s028`, RAM 37.2%
  121,816/327,680, Flash 40.9% 1,287,455/3,145,728), host unit OK,
  `fuzz: 0 crashes of 600`, `pack_mutate: 120 rejected, 0 wrongly
  accepted, 0 crashed/timeout of 120`, UI inventory OK with the new
  18-tile set (ATM Wall, Attack-Against-You, Baseline, CSI Room Sense,
  Camera Census, Door Census, Echo Guard, FPV Watch, Grid-Down,
  Guided Sweeps, Live Feed, Locate, Overwatch, Parity tools, Replay Lab,
  Sentry, Spectrum, Watchlist).

### Totals across Run 2

| Check | Per round | 20-round total | Result |
|---|---|---|---|
| PlatformIO builds | 1 | 20 | 20 OK |
| Host unit test runs | 1 | 20 | 20 OK |
| ONVIF fuzz cases (ASan/UBSan) | 600 | 12,000 | 0 crashes |
| ATM pack mutations | 120 | 2,400 | all rejected, 0 wrongly accepted, 0 crashed/timed out |
| UI tile inventory | 1 | 20 | 20 OK, same 18 tiles each round |

### Honest limits of Run 2

Same as Run 1: host-side only, no hardware flashed or exercised, no
touch/button/radio/SD/display verification. The new grid scrolling and
planned tiles are compile- and inventory-verified only; bench checks
(boot, display, touch incl. grid scroll + tile taps, radio, SD) are
still owed before any on-device claim.
