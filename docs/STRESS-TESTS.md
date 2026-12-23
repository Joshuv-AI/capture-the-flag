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

## UI Simulation Lane — LVGL host simulation, first session (Dec 23, 2026)

**Test level:** monkey testing + system testing of the whole UI over
its real navigation paths — the breadth layer Runs 1–2 lacked. (Runs
1–2 were gorilla/fuzz depth on single components: the ONVIF parser and
the ATM pack validator. Depth on one component is not product
coverage; this lane exists to supply the breadth, per the test plan in
`tests/host/sim/TEST-PLAN.md`, whose coverage items are enumerated by
name and whose exit criteria are stated there.)

**Method.** The unmodified `src/app/ui.cpp`, `src/app/hold_confirm.cpp`
and `src/features/atm_wall.cpp` are compiled against the vendored LVGL
8.4.0 the device build resolved, the project's own `lv_conf.h`, a
headless in-memory framebuffer at the CYD's real 240×320 geometry, and
scripted stubs for the two producer modules (`scan_core_poll`,
`fpv_watch_*`). Input is injected through a real LVGL pointer indev,
so taps, drags and holds travel the same event path as the XPT2046
touch. Everything runs under ASan/UBSan. One deliberate sim-only
deviation: LVGL's assert handler (default `while(1)` halt) is swapped
for a print-pool-state-and-abort handler so an assert becomes a logged
finding instead of a silent hang; the assert *firing* is the finding
either way. Harness: `tests/host/sim/` (`sim_main.cpp`, `stubs.cpp`,
`build_sim.sh`, `sim_rounds.sh`).

### Finding F-1 — the UI cannot finish starting up at the product's pool size (stock gate: FAIL)

At the product configuration (`LV_MEM_SIZE` = 48 KB in
`include/lv_conf.h`), `ui_init()` **exhausts the LVGL pool while
building the ATM Wall list** and dies on `LV_ASSERT_MALLOC` inside
`lv_label_set_text` ← `lv_list_add_btn` ← `build_atm` (ui.cpp:305).
Pool state at death: total 49,152 B, **free 24 B**, used 100%. Measured
total demand of `ui_init` (diagnostic 256 KB pool build, otherwise
identical): **58,528 B live** — the stock pool is ~9.4 KB short before
a single runtime allocation (feed rows, msgboxes) is even attempted.
On hardware, with LVGL's default assert handler, this presents as a
UI that halts during boot. The firmware has never run on hardware, so
nothing had ever executed this path before. **No `src/` change was
made by this lane**; the fix (raise `LV_MEM_SIZE` — 80 KB is the floor
suggested by the measurement, more with F-2 addressed) is a product
decision now on record.

Because of F-1, the interactive session below ran on a **sim-only
128 KB diagnostic pool** (scratch `lv_conf.h`, only `LV_MEM_SIZE`
changed; `tests/host/sim/pool128/`). Every result after this paragraph
is at 128 KB and must be read that way.

### Coverage actually achieved (session pool, 128 KB)

| Coverage item (TEST-PLAN IDs) | Result |
|---|---|
| Screens visited (S1–S7: splash, home, blue, red, feed, ATM, FPV) | **7 / 7** |
| Grid tiles tapped (12 Blue + 6 Red) | **18 / 18** |
| Navigation flows (F1–F12), incl. all 18 ATM family details (F12) | **12 / 12 flows; 18 / 18 families** |
| Scripted assertions (Phase A, checks A01–A48) | **48 / 48 pass**, in all 4 session runs |
| Hold-to-confirm (I1 partial no-fire, I2 release-drain, I3 full fire, I4 re-arm) | **4 / 4** |
| Grid drag-scroll + bottom-tile reachability (I5) | **pass** |
| FPV states (I6 sweeping, I7 zero-lock, I8 lock list, I9 mutating snapshots) | **4 / 4** |
| Feed population + count label (I10) | **pass** |
| Monkey walk, bounded feed (I11, Walk-B: seeds 1–3 × 10,000 actions) | **30,000 actions, 0 crashes, 0 check failures** |
| Monkey walk, unbounded feed (I11, Walk-U: seed 1) | **died of F-2** inside the first 250 Phase-B actions (Phase A had passed) |
| Flood probe (I12) | **characterized**: see F-2 (≈80–90 rows to death at 128 KB pool) |

Monkey-walk detail (Walk-B, per seed): 8–10 distinct screen
signatures, all 10 button-driven screen transitions exercised
(atm→red, blue→feed, blue→home, feed→blue, fpv→red, home→blue,
home→red, red→atm, red→fpv, red→home), 1,381–1,685 msgbox encounters
per seed, ~360,000 display flushes per seed. LVGL pool free space
stayed in a ~3 KB band across each 10,000-action walk (28,440 B at
action 250 → 26,696 B at action 10,000, fragmentation 29–36%): with
the feed capped, no pool growth trend. (The LVGL monitor's `max_used`
field read a constant 35,138 in every sample of every run in this
build and was judged unreliable; free-space trajectory is the pool
evidence used.) Host RSS grew under ASan (a host artifact); clean
Walk-B exits produced no sanitizer leak report.

### Finding F-2 — the Live Feed list is unbounded and kills the UI (severity: fatal, time-delayed)

`feed_poll_cb` (ui.cpp) appends one list row per scan result, forever,
with no cap, recycling, or dedupe — and it runs on its 250 ms timer
regardless of which screen is active. The real scan core re-reports
every AP every ~8 s sweep. Measured in-sim at the 128 KB pool: each
row costs ≈0.8 KB of pool; exhaustion arrives at **≈80–90 rows** —
under a minute of device runtime at real sweep rates (and the stock
48 KB pool never survives long enough to matter, per F-1). The death
door varies with fragmentation, all observed: (a) SEGV in
`lv_obj_class_create_obj` (lv_obj_class.c:97 — the parent's children
array `lv_mem_realloc` returns NULL and is written through) ←
`lv_list_add_btn` ← `feed_poll_cb` (ui.cpp:115) — flood probe and two
early walks; (b) LVGL malloc assert with the pool at 99% used / 49%
fragmented / 1,960 B free — Walk-U; (c) LVGL assert in `lv_mem_buf_get`
during an ordinary button press state-change — Walk-U stack. Root
cause is the unbounded list, not LVGL: the pool is being drained by
design. Suggested product fix (not applied by this lane): cap the
feed (e.g. keep the newest N rows and delete the oldest), dedupe by
BSSID, or pause accumulation off-screen — plus the F-1 pool raise.

### Exit criteria (from TEST-PLAN.md) — verdicts

1. All 7 screens visited — **met** (session pool; at stock pool, F-1 blocks all).
2. All 18 tiles tapped — **met**.
3. All 12 flows incl. 18 ATM details — **met**.
4. ≥10,000 actions/seed, ≥3 seeds, zero unhandled crashes — **met for
   Walk-B (bounded feed); FAILED for Walk-U**, the configuration that
   matches the device's real behavior (F-2).
5. Pool high-water/growth reported per seed — **met** via free-space
   trajectory (monitor `max_used` unreliable in this build, noted).
6. Flood outcome characterized — **met** (≈80–90 rows to death, F-2).
7. Failures mapped to coverage IDs — **met** (F-1: stock gate / all
   items at stock config; F-2: I11, I12).

### What remains untestable headless (still owed, unchanged)

Hardware-in-the-loop is a separate test level and **nothing here is
evidence about it**: real CYD touch accuracy and calibration, actual
display output, Wi-Fi/BLE radio behavior, the RX5808/FPV hardware
path, SD-card behavior, and on-device timing are all still unverified.
Also untested by this lane: the real `scan_core.cpp` and
`fpv_watch.cpp` task code (stubbed at their interfaces here), and any
pool size other than 48 KB (dies at init) and 128 KB (session). The
runner (`tests/host/sim/sim_rounds.sh`) is deterministic and
re-runnable as a regression gate after any `ui.cpp` change; while
F-1 stands, its Stage 0 keeps the gate red on purpose.

## Confirmation testing — F-1/F-2 fixes (2026-12-23)

Joshua approved both fixes; this section is the confirmation retest
(defect → fix → retest evidence), run against the fixed tree.

### F-1 — ui_init exhausts the LVGL pool; device cannot finish booting

- **Defect (as found):** at the product's 48 KB built-in pool,
  `ui_init()` demand measured **58,528 B**; the UI died on
  `LV_ASSERT_MALLOC` building the ATM Wall list, pool at 49,152 total /
  24 B free.
- **Why the obvious fix does not work:** raising the static pool does
  not link. The 48 KB build had only **1,352 B** of `dram0_0_seg`
  slack; measured link overflows: **47,800 B** at a 96 KB static pool,
  **15,032 B** at 64 KB. The static-pool ceiling on this board is
  ~49 KB — below the 58,528 B demand at any setting.
- **Fix applied:** `include/lv_conf.h` — LVGL memory is now
  heap-backed (`LV_MEM_CUSTOM 1`, malloc/free/realloc). The runtime
  heap has **253,624 B** free at boot (327,680 total − 74,056 static)
  against the 58,528 B measured startup demand. `LV_MEM_SIZE` is kept
  at 96 KB as the documented budget; it is unused under
  `LV_MEM_CUSTOM`.
- **Demand re-measured after the fix** (pool256 diagnostic probe,
  built-in-pool accounting): total 262,144, free 203,616 →
  **58,528 B**, identical to the pre-fix measurement. The F-2 feed
  table is static BSS, not pool, so it does not change pool demand.
- **Retest evidence:** device build links (below); simulator Stage 0
  stock gate **PASS** — `ui_init` completes at the product config.
  Note: under `LV_MEM_CUSTOM`, `lv_mem_monitor` reports 0 (it only
  exists for the built-in pool), so sim pool lines read
  total=0/free=0; pool-demand evidence is the pool256 probe above,
  and heap headroom on device is the link/boot arithmetic. No
  on-device boot has been performed — hardware-in-the-loop remains
  owed, unchanged.

### F-2 — Live Feed list grows unbounded and exhausts memory

- **Defect (as found):** `feed_poll_cb` appended one row per scan
  result forever; death at ≈80–90 rows, under a minute at real scan
  rates. Walk-U (unbounded feed) died inside its first 250 Phase-B
  actions.
- **Fix applied:** `src/app/ui.cpp` — rows are keyed by **BSSID**
  (from `ScanResult.bssid`): a re-sighting refreshes the existing
  row's text in place and marks it recently seen; the list is capped
  at **50 rows**; when full, the least-recently-seen row is evicted.
  Deterministic for a given scan stream; behavior is documented in a
  code comment at the feed table. `feed_count` now counts distinct
  networks seen this session.
- **Retest evidence (all at the stock product config):**
  - Walk-U seed 1 (unbounded feed): **completed all 10,000 actions,
    rc=0, no death**; 5,296 scan results emitted during the walk.
  - Flood probe: **survived 900 s of accelerated flood; list pinned
    at exactly 50 items** with 57,744 results emitted.
  - Walk-B seeds 1–3: 10,000 actions each, **48/48 checks, 0 fails**
    per seed.

### Coverage after the fix (simulator session, stock config)

| Coverage item | Result |
|---|---|
| Screens visited (S1–S7) | 7 / 7 |
| Grid tiles tapped (12 Blue + 6 Red) | 18 / 18 |
| Navigation flows (F1–F12), incl. 18 ATM family details | 12 / 12; 18 / 18 |
| Scripted assertions (Phase A) | 48 / 48 in each Walk-B seed (1–3) |
| Monkey walk, bounded feed (Walk-B) | 30,000 actions, 0 crashes, 0 check failures |
| Monkey walk, unbounded feed (Walk-U) | 10,000 actions, completed (previously died of F-2) |
| Flood probe | survived; list capped at 50 items |

TEST-PLAN.md exit criteria: criterion 4 (zero unhandled crashes in
walk mode) is now **met for both feed configurations** — it was
previously met for Walk-B and failed for Walk-U. Criterion 5's
pool-trajectory reporting changes character under heap-backed LVGL
memory (see F-1 note above).

### Full gate results

1. **Device build** (`pio run -e cyd_2432s028`): SUCCESS.
   RAM **74,056 / 327,680 B (22.6%)** — was 121,816 B with the 48 KB
   static pool (Δ −47,760 = −49,152 pool, +1,392 feed table).
   Flash **1,286,155 / 3,145,728 B (40.9%)**.
2. **Simulator gate** (`tests/host/sim/sim_rounds.sh`, re-pointed to
   run the whole session on the stock build): **fails=0** — stock
   gate PASS, Walk-U complete, Walk-B 3× pass, flood survived.
3. **Regression** (`tests/host/run_rounds.sh`): **20/20 rounds,
   fails=0 in every round** — 20 builds OK, 20 unit OK, 12,000 ONVIF
   fuzz cases 0 crashes, 2,400 ATM pack mutations all rejected
   (0 wrongly accepted, 0 crashed/timeout), UI inventory OK.

### Still open, stated plainly

- No new defects were found by this confirmation run.
- Hardware-in-the-loop is still entirely owed: on-device boot with
  the heap-backed config, touch, display, radio, SD, on-device
  timing. Nothing in this section is evidence about hardware.
- The simulator's scan stub cycles BSSIDs per emission (256 distinct
  values) rather than holding one BSSID per AP. With a 50-row cap, a
  recurring BSSID has almost always been evicted before it recurs,
  so the dedupe in-place-refresh branch is essentially unexercised
  headless: the cap is what the sim proves. Dedupe correctness
  against stable real-world BSSIDs rests on code inspection until a
  stable-BSSID stub scenario or the hardware bench exercises it.

## Simulator improvements (parallel lane) — 2026-12-23

Built in parallel with the F-1/F-2 fix lane, as new files only, under
`tests/host/sim/adv/`. Nothing in `src/`, `sim_main.cpp`,
`sim_rounds.sh`, `stubs.cpp/h`, or `TEST-PLAN.md` was modified. Four
components, in the priority order they were built:

### 1. Adversarial producers (`adv_stubs.cpp`, `build_adv.sh`, `run_adv.sh`)

Drop-in link-time replacements for the polite stubs, same symbols and
same `sim_*` control surface, selected by environment variable
(`ADV_SCAN_MODE` / `ADV_FPV_MODE`) so the existing `sim_main` phases
run unmodified. Scan modes: **flood** (unique BSSID/SSID per result,
512-deep queue refilled on every time advance), **empty** (producer
never returns a result), **malformed** (invalid/truncated UTF-8,
control characters and ESC sequences, format-string bait, embedded
newlines, RSSI −128/0/127, channel 0/255, empty BSSIDs, two SSIDs
sharing one BSSID), **churn** (fixed 24-AP set, order rotated and
~half swapped per refill, RSSI jittered). FPV modes: **lockflood**
(full 8-lock snapshot, every value mutating per call — the UI rebuild
signature changes on every 500 ms poll) and **flicker** (0 ↔ full
locks alternating per call).

Results (Phase A scripted checks + Phase B 3,000-action walk each;
logs in `/tmp/ctf-sim-adv/results/`):

| Run | Result |
|---|---|
| scan malformed | **48/48 checks, Phase B clean, no crash** — hostile fields traversed every path |
| scan churn | **48/48, Phase B clean** — and this is the first headless exercise of the F-2 dedupe in-place-refresh branch: fixed BSSIDs re-sighted continuously (the gap the confirmation section above flags in the polite stub) |
| scan flood (walk, 6,000 budget) | **48/48, Phase B clean** |
| scan flood (Phase C probe) | **Survived the full 900 s accelerated flood: 1,847,296 unique results emitted, feed list pinned at the 50-row cap in all 9,000 progress samples** |
| scan empty | Phase B clean, no crash; Phase A checks A12/A13 FAIL — see classification below |
| fpv lockflood | Phase B clean (FPV screen visited, rebuild path at max rate, no crash); Phase A A39–A42 FAIL — see classification below |
| fpv flicker | Phase B clean; Phase A A40–A42 FAIL — see classification below |

Classification of the 9 failed Phase A checks — none is a UI crash
or a UI defect found by this lane:

- **scan-empty A12/A13** assert the feed *populates* and the count
  label updates. Against a producer that legitimately never returns
  a result there is nothing to populate; the UI idled correctly for
  the full walk. This is a test-plan gap, not a product bug: Phase A
  has no "no data" expectation variant.
- **fpv lockflood/flicker A39–A42** assert the scripted FPV states
  that Phase A selects via `sim_fpv_set_mode(0..3)`. The adv
  producers deliberately override modes ≥4 so the flood data is what
  the screen renders; the asserted states never occur, by design of
  the override. The stress signal from these runs is Phase B, which
  completed with the FPV list rebuilding under flood/flicker data.

### 2. Leak invariant checker (`leak_check.h/.cpp`, `leak_check_demo.cpp`)

Rolling-window least-squares slope over free-space samples, built to
catch the F-2 class generically (a little lost per action, invisible
per step): fails a run when slope < −8 B/sample **and** window drop
> 1,024 B across a 32-sample window, on 3 consecutive evaluations.
The confirmation count exists because a sawtooth workload can put
one window entirely inside its drain phase; a real leak never
recovers, a sawtooth always does. Demo results (all expectations
met): a synthetic 100 B/sample drain **trips at sample 33**; flat
±200 B noise over 2,000 samples passes; low-but-flat 4 KB free
passes (level is not a leak); period-40 sawtooth passes. Stated
blind spot: a drain slower than 8 B/sample is below the detection
floor at the default config — documented in the demo, not hidden.

Integration (one step, not done here): in `phase_b`, sample
`lv_mem_monitor`'s free size (or the hw_track live bytes) every 250
actions into a `LeakChecker` and fail the walk when it trips.

### 3. Pool instrumentation fix (`hw_track.h/.cpp`, `poolhw/lv_conf.h`, `poolhw_demo.cpp`, `build_poolhw.sh`)

The LVGL monitor's `max_used` read a constant 35,138 across the
first sim session and was judged unreliable. The product config
allocates through `LV_MEM_CUSTOM`, so the fix wraps the allocator
itself: a sim-only config identical to the product `lv_conf.h`
except `LV_MEM_CUSTOM_ALLOC/FREE/REALLOC` point at tracking wrappers
(size header per block; exact live bytes, high-water, call counts).
Measured with the real `ui.cpp` (requested bytes, allocator level):

- **ui_init: high-water 43,731 B, live after init 43,731 B**
  (1,931 alloc / 111 free calls). Note this is *requested* bytes;
  the 58,528 B F-1 figure was LVGL-pool accounting, which includes
  pool block overhead — the two instruments measure different things
  and both are recorded rather than reconciled by assertion.
- Per-screen marginal peaks (high-water above live-at-entry):
  splash→home first render +10,614; blue grid +2,702; **live feed,
  10 s of results: +8,505 peak, +6,705 retained**; red grid +2,818;
  ATM wall + detail msgbox +2,492; **FPV watch, mode-2 locks, 3 s of
  polls: +10,170, all retained while the screen lives**. Home idle:
  +0. Session end live: 70,477 B against the 96 KB heap budget.

### 4. Visual regression (`shot.cpp`, `build_shot.sh`, `visual_diff.py`)

`shot` renders all 7 real screens to PNG from the framebuffer
(240×320; renders verified by eye — Blue grid, Live Feed with
deduped rows and "32 networks seen" all render correctly).
`visual_diff.py` crops each design mockup page to its screen panel
and compares coarse structure (16×12 luminance grid, Pearson
correlation) against the sim render rotated to landscape:

| Pair | corr | \|corr\| | Verdict |
|---|---|---|---|
| blue grid vs screen 7 | −0.057 | 0.057 | differs |
| live feed vs screen 8 | 0.077 | 0.077 | differs |
| atm wall vs screen 17 | 0.278 | 0.278 | weak |
| fpv watch vs screen 20 | 0.122 | 0.122 | differs |

Honest reading: **the scaffold UI does not yet structurally match
the design targets** — the mockups are dark-theme, 4-across icon
grids with a different tile set and header; the firmware is the
light LVGL default theme, 2-across text tiles. That gap was known
qualitatively ("design targets, not running hardware"); this lane
makes it a number that will move as the UI is brought to the
designs. Splash, home, and red were not compared: their mockups
exist only inside the composite sheets (`mockups.png`), with no
individual screen files to crop.

### Integration note (for whoever lands this lane)

1. Adversarial runs: `tests/host/sim/adv/run_adv.sh` is standalone
   today. To fold into the gate, add it as a stage in
   `sim_rounds.sh` after the Walk-B stage; expect the current
   Phase A assumption failures (empty/fpv-override) — either scope
   Phase A to the polite producers, or add the "no data" and
   adv-override expectation variants to TEST-PLAN.md first.
2. Leak checker: 5-line hook into `phase_b` (above). The F-2 flood
   probe is its natural first regression case.
3. Pool tracking: run `build_poolhw.sh` in the gate whenever
   `ui.cpp` changes size materially; the per-screen table is the
   early-warning for the next F-1.
4. Visual diff: re-run after any UI layout/theme work; treat rising
   correlation per screen as the progress signal, not a pass/fail
   gate, until the UI is intentionally brought to the designs.

### Still owed / untestable, unchanged

Everything here is host-side. Hardware-in-the-loop (real CYD touch,
display, radios, RX5808 path, SD, on-device timing) remains entirely
owed, and the real `scan_core.cpp` / `fpv_watch.cpp` task code is
still stubbed at its interfaces in every sim variant, adversarial
included.

## UI polish pass — scaffold restyled to the design targets (2026-12-23)

The scaffold UI was restyled to the design mockups (`design-mockups/`,
screens 1–28): dark theme throughout (bg `#10141B`, panel `#0D1117`,
cards `#151B25`, hairline borders `#232A36`, text `#E8ECF1` / muted
`#8B94A3`), topbar headers with a colored status dot and ghost Back
button, card-style list rows with colored tag chips, navy Blue tiles
(`#12283F`/`#1D4E79`) and dark-red Red tiles (`#1A1216`/`#3A1F28`),
two full-bleed gradient halves on the mode pick, and a centered boot
splash with progress bar. Presentation only: same tiles, navigation,
flows, feed cap/dedupe, and hold-to-confirm semantics; `lv_conf.h`
gained Montserrat 12 for subtitles/notes that overflowed at 14.
Grid construction is now table-driven (`kBlueTiles` / `kRedTiles`
in `ui.cpp`) so the navigation model can slot categories in as data.

### Visual-diff correlations (visual_diff.py, 16×12 luminance grid)

| screen | before | after | ink-agree before → after | verdict |
|---|---|---|---|---|
| blue grid vs screen 7 | −0.057 | +0.024 | 0.53 → 0.54 | improved |
| live feed vs screen 8 | +0.077 | +0.119 | 0.57 → 0.51 | improved |
| atm wall vs screen 17 | +0.278 | +0.162 | 0.60 → 0.57 | regressed (see below) |
| fpv watch vs screen 20 | +0.122 | +0.120 | 0.49 → 0.59 | flat (−0.002, see below) |

Nine styling variants were rendered and measured for the ATM and
FPV screens; the table above is the best design-faithful result for
each. The two non-improvements are a metric artifact, stated plainly
rather than painted around:

- `visual_diff.py` rotates the portrait sim render −90° to compare
  against the landscape mockups, so the portrait layout's brightness
  bands are transposed against the mockup's. The old light theme
  scored +0.278 on ATM largely by accident: cell-contribution
  analysis shows +38 of its +53 total product came from its uniform
  white list rows landing (after rotation) where the mockup's bright
  header sits. A faithful dark theme puts real card banding into the
  grid, and the transposition punishes exactly that banding. No
  design-faithful variant beat it; variants that scored higher did
  so by making the screen brighter and flatter — i.e. less like the
  design. The restyle was kept anyway: matching the designs is the
  requirement, and the renders now match them by eye (dark cards,
  name over "First seen YYYY", right-side tag pills on ATM; amber
  lock line, gradient bar, two-line lock cards with trend pills on
  FPV). FPV's −0.002 is inside this metric's noise; its ink-agree
  rose 0.49 → 0.59.
- The brief for this pass described the themes inverted (scaffold
  dark, designs light). The mockups and this file's own earlier
  reading agree: designs are dark, the scaffold was the light LVGL
  default. The restyle followed the mockups.

### Regression gates after the restyle

- Stock sim gate (`sim_rounds.sh`): **PASS** — Phase A 48/48 on all
  three Walk-B seeds, Walk-U 10,000 actions no death, flood probe
  survived 900 s pinned at the 50-row cap.
- Host rounds (`run_rounds.sh`): **20/20 rounds, fails=0** (12,000
  ONVIF fuzz cases, 2,400 ATM pack mutations, unit suites).
- Device build (`pio run -e cyd_2432s028`): **SUCCESS** — RAM
  74,056 / 327,680 B (22.6%), Flash 1,263,191 / 3,145,728 B (40.2%).

### Honest residue — what still differs from the designs

- **Orientation ceiling:** the sim renders portrait 240×320, the
  mockups are landscape 320×240. Until a lane renders landscape (or
  the metric compares unrotated), the correlation has a structural
  ceiling no portrait styling can cross; treat the numbers as a
  rough signal, not a fidelity proof. The renders were verified by
  eye against the mockup PNGs screen by screen.
- **No emoji icons:** the designs use emoji tile icons; LVGL's
  Montserrat has no emoji glyphs, so tiles are text-only (name +
  state line). An icon font or bitmap icon set is a separate lane.
- **Linear gradients only:** LVGL 8 has no radial gradients; the
  mode-pick halves and bars use linear gradients where the designs
  use radial washes.
- **Splash/home/red unmeasured:** their mockups exist only in the
  composite sheets, so `visual_diff.py` still cannot score them;
  they were matched by eye from `mockups.html` / `mockups2.html`.
- **Design-only screens unchanged:** screens whose features are
  still design + planned tiles (Settings, Overwatch detail, etc.)
  inherit the new theme furniture but were not individually
  restyled against their mockups.
