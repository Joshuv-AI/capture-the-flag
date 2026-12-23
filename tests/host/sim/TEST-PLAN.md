# Test Plan — LVGL UI Simulation Lane (Capture The Flag)

Framework: ISTQB-style. This lane is **monkey testing + system testing**
of the whole UI over its real navigation paths (LVGL host simulation,
real `src/app/ui.cpp`, injected pointer input). It complements — and is
framed against — the earlier **gorilla/fuzz** depth work on single
components (ONVIF parser, ATM pack validator; see Runs 1–2 in
`docs/STRESS-TESTS.md`). Depth on one component is not breadth across
the product; this lane exists to supply the breadth.

**Hardware-in-the-loop is a separate test level and is NOT covered
here**: real CYD touch accuracy, display output, radio behavior, and
SD-card behavior on physical hardware remain untested and owed. Nothing
in this lane's results may be read as evidence about them.

## Test basis
- `src/app/ui.cpp`, `src/app/hold_confirm.cpp`, `src/features/atm_wall.cpp`
  — compiled unmodified (vendored LVGL 8.4.0, project `lv_conf.h`,
  240×320 CYD geometry, 48 KB LVGL pool).
- Stubs (sim-only): `scan_core_poll` (scripted WiFi results, queue-shaped),
  `fpv_watch_*` (scripted sweep scenarios). Stub data includes edge
  cases: empty SSID, 32-char SSID, RSSI −120, channels 0 and 255.

## Coverage items (each is exercised or reported not-exercised, by name)

### Screens (7)
| ID | Item |
|---|---|
| S1 | Splash screen renders and is first |
| S2 | Home (mode pick) |
| S3 | Blue Team grid |
| S4 | Red Team grid |
| S5 | Live Feed |
| S6 | ATM Malware Wall |
| S7 | FPV Watch |

### Navigation flows (12)
| ID | Item |
|---|---|
| F1 | Splash → Home (1200 ms timer, automatic) |
| F2 | Home → Blue (BLUE TEAM button) |
| F3 | Home → Red (RED TEAM button) |
| F4 | Blue → Live Feed (working tile) |
| F5 | Live Feed → Blue (Back) |
| F6 | Blue → Home (Back) |
| F7 | Red → ATM Wall (working tile) |
| F8 | ATM Wall → Red (Back) |
| F9 | Red → FPV Watch (working tile; starts sweep) |
| F10 | FPV Watch → Red (Back; stops sweep) |
| F11 | Red → Home (Back) |
| F12 | ATM family row → detail msgbox → close, for **each** of the 18 families: Ploutus, Tyupkin, Skimer, GreenDispenser, Alice, Cutlet, ATMii, ATMripper, ATMSpitter, ATMitch, Atmosphere, WinPot, DispCash, Prilex, Suceful, Ligsterac, NeoPocket, FiXS |

### Tiles — Blue grid (12)
Live Feed (working) · Baseline (planned) · CSI Room Sense (planned) ·
Sentry (planned) · Locate (planned) · Spectrum (planned) ·
Watchlist (planned) · Attack-Against-You (planned) ·
Guided Sweeps (planned) · Echo Guard (planned) · Door Census (planned) ·
Grid-Down (planned). Planned tiles are tapped and must be inert
(no navigation, no crash) — that is their specified behavior today.

### Tiles — Red grid (6)
ATM Wall (working) · FPV Watch (working) · Camera Census (planned) ·
Overwatch (planned) · Parity tools (planned) · Replay Lab (planned).

### Interactions
| ID | Item |
|---|---|
| I1 | Hold-to-confirm: partial hold 600/1200 ms must NOT fire |
| I2 | Hold-to-confirm: release after partial hold, drain, never fires |
| I3 | Hold-to-confirm: full hold fires exactly the confirm msgbox |
| I4 | Hold-to-confirm: re-arms after drain and fires a second time |
| I5 | Blue grid drag-scroll moves scroll offset; bottom tile (Grid-Down) reachable and tappable |
| I6 | FPV state: "sweeping" while sweep incomplete |
| I7 | FPV state: zero-lock message after completed empty sweep |
| I8 | FPV state: lock header + 3-row lock list from snapshot |
| I9 | FPV under mutating snapshots (rebuild path churn, 4 s) |
| I10 | Live Feed populates rows and updates the "networks seen" count |
| I11 | Monkey walk: seeded random taps/drags/stray presses across all reachable screens, msgbox encounters included |
| I12 | Feed flood probe: accelerated unlimited scan feed at the Live Feed screen until the 48 KB LVGL pool outcome is characterized (survival to 2,000 rows, or the failure point recorded) |

## Exit criteria
1. All 7 screens visited at least once (scripted pass).
2. All 18 grid tiles tapped at least once (12 Blue + 6 Red).
3. All 12 navigation flows exercised, including all 18 ATM details.
4. Monkey walk: ≥10,000 actions per seed, ≥3 deterministic seeds
   (recorded: 1, 2, 3), zero unhandled crashes/asserts in walk mode.
5. LVGL pool high-water (max_used) reported per seed; growth across
   the walk reported, not just the peak.
6. Flood probe outcome characterized either way; a crash there is a
   **finding**, reported with the item count and free-memory at death.
7. Any failure is reported against its coverage ID above. No coverage
   claim is made for anything not named here.

## Regression shape
`tests/host/sim/sim_rounds.sh` is deterministic (fixed seeds, scripted
Phase A) and re-runnable as a gate after any `ui.cpp` change:
build → Phase A assertions → Phase B walks (seeds 1–3) → flood probe.
Environment knobs: `SIM_SEEDS`, `SIM_ACTIONS`, `SIM_OUT`.

## Amendment (Dec 23, 2026, after the first session — recorded, not silent)
Two findings from the first session changed the run shape; the plan
above is the original and stands as written, including the exit
criteria the product currently fails:
- **F-1 (stock pool):** `ui_init` does not complete at the product's
  48 KB pool, so a **Stage 0 stock gate** (`ui_sim probe` at stock
  config) was added to the runner, and the interactive session runs
  on a sim-only 128 KB diagnostic config (identical except
  `LV_MEM_SIZE`) so the rest of the surface can be exercised at all.
- **F-2 (unbounded feed):** the monkey walk runs in two feed
  configurations — **Walk-U** (unbounded, the device's real behavior;
  evidence run, expected to die of F-2) and **Walk-B** (feed capped at
  60 rows, under the measured exhaustion point) so the remaining
  surface gets its 10,000-action coverage. Exit criterion 4 (zero
  crashes in walk mode) is therefore reported **per configuration**:
  failed for Walk-U, met for Walk-B.

## Amendment 2 (Dec 23, 2026 — F-1/F-2 fixes confirmed)
Both findings were fixed with Joshua's approval and retested; full
evidence in `docs/STRESS-TESTS.md`, section "Confirmation testing —
F-1/F-2 fixes".
- **F-1:** the static pool could not be raised to fit (link ceiling
  ~49 KB vs 58,528 B demand), so LVGL memory is heap-backed
  (`LV_MEM_CUSTOM 1`) in the product config. The runner's Stage 1
  session is re-pointed at the **stock build** — the pool128
  diagnostic config is retired from the gate. `lv_mem_monitor`
  reports 0 under heap-backed memory; exit criterion 5 (pool
  high-water/growth) is therefore evidenced by the pool256
  diagnostic probe (demand re-measured: 58,528 B, unchanged) plus
  device link/boot heap arithmetic, not by sim monitor lines.
- **F-2:** feed rows are BSSID-keyed, refreshed in place on
  re-sighting, capped at 50 rows with least-recently-seen eviction.
  Exit criterion 4 is now **met for both configurations**: Walk-U
  completed 10,000 actions and the flood probe survived with the
  list pinned at 50 items. Known sim limitation, recorded: the scan
  stub's cycling BSSIDs leave the dedupe refresh branch essentially
  unexercised headless (see the confirmation section).
