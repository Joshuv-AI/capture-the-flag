# Wave-Final Coverage Reconciliation — Capture The Flag firmware

**Date:** Dec 23, 2026. **Lane:** WAVE-FINAL integration/gate lane.
**Accounting:** `docs/BUILDOUT-TEST-PLAN.md` §2 scheme only — one named
surface item per count, five states only, lane fractions over the plan's
own denominators, product fraction over the 370 testable rows of the
381-row denominator (`docs/NAVIGATION-ASSIGNMENTS.md`, mechanically
re-parsed for this report: 381 rows = Blue 87 · Red 157 · Tools 76 ·
Settings 24 · Platform 27 · Shell 4 · dispositioned/cut 11 — reconciles
exactly).

**Evidence rule applied:** where a lane's own final report and this
lane's gate evidence disagree, the gate evidence wins and the
disagreement is named (§9).

---

## 1. Gate results (all run on the final tree, this lane, Dec 23, 2026)

| Gate | Command | Result |
|---|---|---|
| CYD build | `pio run -e cyd_2432s028` | **SUCCESS** — RAM 34.3% (112,496 / 327,680 B), Flash 69.8% (2,195,871 / 3,145,728 B). Matches Lane 5's reported 34.3% / 69.8% exactly. |
| Full-surface sim | `tests/host/sim/sim_rounds.sh` (stock scripts, unpatched, after the Step-1 build fix) | **PASS, fails=0.** Stock gate PASS (ui_init completes at product pool size); boot animation PASS (splash first, tap-skip to home); Walk-U seed 1 (unbounded feed) completes 10,000 actions, no death; Walk-B seeds 1/2/3: **256 Phase-A checks each, 0 failures**; flood probe survived 900 s of accelerated unlimited feed, list pinned at the 50-row cap (57,744 rows emitted). |
| Regression | `tests/host/run_rounds.sh` | **20/20 rounds complete, 0 failed rounds.** Per round: firmware build OK ×20, host unit OK ×20, UI inventory OK ×20, ATM pack mutation OK ×20 (120 mutants/round = **2,400 mutants, all rejected, 0 wrongly accepted, 0 crashes**), fuzz **0 crashes of 12,000 cases** (600/round × 20, seeds 1001–1020). |
| Blue host suite | `tests/host/run_blue_tests.sh` | **105 checks, 0 failures** |
| Tools host suite | `tests/host/run_tools_tests.sh` | **124 checks, 0 failures** |
| Scan host suite | `tests/host/scan/run_scan_tests.sh` | **33 checks, 0 failures** (SCAN UNIT: PASS) |
| Census host tests | `tests/host/census_logic.cpp` vs `src/features/camera_census.cpp` | **55 checks, ALL OK** |
| Self-test host tests | `tests/host/selftests_logic.cpp` vs `src/features/red/selftests.cpp` | **28 checks, ALL OK** |

No gate failure required a fix beyond the two Step-1 integration fixes
(sim build include path; Tools hub Back button). No failure was papered
over.

---

## 2. Per-lane coverage fractions (§2 scheme)

### Lane 1 — Scan core / feed (lane-local denominator: 16)

> **16/16 sim-exercised** (0 built-unverified · 0 not-built ·
> 0 blocked-oracle-gap; **2 of the 16 also bench-owed**: L1-3, L1-14)

- L1-1…L1-13, L1-15, L1-16: sim-exercised — Wi-Fi/BLE producers, BSSID
  dedupe + 50-row LRU cap (Walk-U + flood), edge shapes, smart scan
  schedules (M9 numbers defined by Lane 1/Lane 6), confidence rendering
  (M11 thresholds defined), fingerprint pack (six classes, host scan
  suite 33 checks), Observe/BLE-Observe/Spectrum/CSI data paths against
  stubs, TPMS/temperature decoder families, baseline/Sentry change
  engine (host-tested).
- L1-3 (sub-GHz feed): sim-exercised **against the CC1101 stub**,
  **bench-owed** for the real adapter.
- L1-14 (dual-core queue shape): sim-exercised as the sim-observable
  proxy only, **bench-owed** for real core timing.
- Stub honesty: every radio claim above rests on the sim stubs in
  `tests/host/sim/scan_stubs.cpp`; no real radio behavior is claimed.

### Lane 2 — Blue features (denominator: 87)

> **41/87 sim-exercised** (18 built-unverified · 26 not-built ·
> 2 blocked-oracle-gap; **17 of the 41 also bench-owed** — every Blue
> detector's real-radio/real-sensor half, §8)

- **Sim-exercised (41):** Tiles M5 Live Feed, M7 Log viewer, M8 Export,
  M14 Baseline, M15 CSI Room Sense, M16 Sentry, M17 Watchlist, M18
  Locate, M20 Attack-Against-You, M22 Guided Sweeps, M24 Spectrum,
  M38 Grid-Down hub, M46 Echo Guard hub, M54 Door Census, M58 Signed
  reporting (15). Flow-steps M21, M23, M39, M40, M41, M42, M43, M44,
  M45, M47, M48, M49, M52, M55, M56, M73, M248, M284, M285, M534 (20).
  Detail elements M6, M27, M50, M108, M561, M562 (6).
- **Built-unverified (18):** M118 Scan APs / Observe anchor tile (scan
  core data path exists and is stub-exercised at Lane-1 level; no
  Observe tile/screen surface of its own) and its 14 flow-steps M74,
  M119, M121, M122, M123, M124, M208, M290, M493, M527, M530, M576,
  M623, M624; detail elements M19 RING IT (inside the Locate screen;
  per-ecosystem control treatment not separately asserted), M59
  GPS-tagged logs (export surface exists; GPS tag path not asserted);
  flow-step M374 (camera motion/SD snapshot on the Door hub).
- **Not-built (26):** Tiles M25 Camera & Mic Hunt, M26 Pentest-hardware
  detection, M60 Mesh sensing (Phase 2), M86 Wardriving rig, M109 Drone
  Watch, M135 BLE Observe (Bluetooth Sniffer), M137 AirTag Sniff, M169
  Recon missions (8). Flow-steps M64, M100, M107, M113, M114, M134,
  M136, M139, M141, M142, M170, M296, M298, M299, M466, M467 (16).
  Detail elements M193 AP Info, M557 T-Dongle idle/detect screen (2).
- **Blocked-oracle-gap (2):** M75 ML spoof-scoring, M76 On-device ML
  device classification — both parked R&D per the plan; dataset
  dependency (Definition Updates corpus) unmet.

### Lane 3 — Red features (denominator: 157)

> **6/157 sim-exercised** (0 built-unverified · 151 not-built ·
> 0 blocked-oracle-gap; **4 of the 6 also bench-owed**: M31, M32, M33,
> M37 — real-LAN / real-RX5808 halves, §8)

- **Sim-exercised (6):** Tiles M30 ATM Malware Wall (all 18 family
  details, F12), M31 Camera Census hub, M37 FPV Watch (sweep UI against
  scripted sweeps, I6–I9). Flow-steps M32 Camera Posture (grader
  host-tested, 55 census checks incl. the Porch Cam → F worked
  example), M33 Blind Spot Test (logic host-tested, 28 self-test
  checks; results screen S33 exercised). Detail element M29 Overwatch
  (Red dashboard toggle + witness log, S42/S32, A137–A148).
- **Not-built (151)** — every remaining Red row, named by family:
  - Wi-Fi Attacks: M81 (+M278, M408), M84 (+M207, M273, M452), M101
    (+M191), M104 (+M163, M164, M274, M583), M125 (+M128, M129, M158,
    M159, M161, M445), M132 (+M130, M131, M133), M436.
  - Capture: M90 (+M294; detail M279), M91 (+M106, M581), M99 (+M295).
  - Bluetooth Attacks: M143 (+M144, M145, M146, M217, M219, M416,
    M519, M524, M547, M599), M213 (+M220), M221 (+M462), M454 (+M70,
    M71, M450, M463), M495 (+M87, M522, M525, M577, M588), M497.
  - LAN & Network: M35 (+M415), M82 (+M287, M370, M435), M83, M149
    (+M148, M150, M282, M283, M371, M439, M440, M441, M602), M199
    (+M196, M197, M198, M200, M422, M423, M424, M425), M202 (+M201,
    M203, M204, M205, M206, M420, M521), M426, M433, M459.
  - Cameras: M34 NVR/DVR Audit (flow-step of M31).
  - RF Toolkit: M105 (+M328, M329, M456, M505, M531, M594, M600), M222
    (+M244, M499, M532), M239 (+M240, M242, M243), M500 (+M89, M245,
    M446, M501, M502), M72 (beside M37).
  - NFC & RFID: M318 (+M225, M226, M227, M228, M229, M230, M231, M232,
    M235, M268, M269, M319, M321, M323, M324, M512, M514, M515, M516),
    M326 (+M327).
  - IR & Remotes: M236 (+M317), M315 (+M237, M238, M311).
  - Detail element M556 (FPV per-tier audio/heartbeat).
  - Header-only residual (counted not-built, not built-unverified):
    M104/M125 frame builders exist only as the uncommitted header
    `src/features/red/wifi_frames.h` — no `.cpp`, no host test, not
    wired. See §7 and `docs/PROVENANCE.md`.
- **Safety-line note:** the §4.2 safety-line tests (hold-to-confirm per
  executing flow, VALHALLA posture, banned-action absence) are
  exercised for the flows that exist (Camera Census gates, FT-36
  credentials-after-inventory). For the 151 not-built rows there is no
  executing flow to test; no banned action (DRFM transmission,
  door-unlock, live ATM sample) is reachable in any sim walk — verified
  by absence across the full Phase-A/Phase-B walks.

### Lane 4 — Tools / platform (denominator: 98 = Tools 76 + Platform 22)

> **26/98 sim-exercised** (9 built-unverified · 61 not-built ·
> 2 blocked-oracle-gap; bench-owed items in §8)

- **Sim-exercised (26):** Tools tiles M66 SATCOM Tracker, M67 NTLMv2
  cracker, M68 WiFi Dead Drop, M102 Wired bus tools, M173 GPS Data,
  M181 SD File Browser, M259 ESP-NOW Send File, M563 OUI Database (8);
  flow-steps M174, M175, M176, M256, M260, M261, M262, M517 (8); detail
  element M51 EW intel entries (1). Platform M9 smart scan schedules,
  M10 fingerprint packs, M11 false-positive filtering, M28
  hold-to-confirm, M94 VALHALLA gate, M111 Verified-Write Rule, M342
  toasts/alert binding, M344 touch scroll, M354 setup wizard (9).
  Evidence: sim A193–A227 + A149–A192 walks; Tools host suite 124
  checks.
- **Built-unverified (9):** M246 JavaScript Interpreter (registry +
  store + dispatch exist and honestly report `runtime not installed`,
  sim A217; the engine itself is not built — vendored Bruce sources
  absent), M172 Direct Upload, M570 Offline map cache + M571, M572 +
  detail elements M573, M575 (tile math exists in the GPS screen; no
  MBTiles cache), Platform M12 dual-core split (B + sim proxy only),
  M112 format interop (WiGLE CSV verified via export; pcap→hashcat
  22000 and Flipper `.sub` import not built — their capture writers are
  Lane 3 not-built rows).
- **Not-built (61):** Tools tiles M61 Car Mode, M65 Meshtastic, M69
  BadUSB Hunter, M88 EvilChatMesh, M98 Printer discovery, M103 BadUSB
  execution, M171 Recon Desktop, M183 Serial CLI, M184 Flipper
  companion, M186 Headless Mode, M189 Draw, M247 JS App Store, M253
  WebUI, M258 Clock, M270 Companion Apps, M335 I2S audio player, M359
  Native SD apps, M360 Ghost Build Tool, M361 Plugin SDK, M365
  Ghostchi, M366 GB/GBC emulator, M377 GhostLink, M386 MeshCore, M427
  LLM Chat Stream, M473 SquachWatch Theater, M488 Web flasher, M489 PC
  emulator/sim, M533 ESPARGOS WebSDR Host, M560 Python BLE companion,
  M613 Tools bundle (30); flow-steps M210, M249, M255, M267, M301,
  M304, M305, M306, M350, M351, M352, M369, M387, M388, M389, M470,
  M474, M559, M591, M622 (20); detail element M93 KARR verdict (1).
  Platform board-support rows M336, M337, M353, M358, M378, M379,
  M380, M382, M383, M568 (10) — none surfaces on the CYD; per-board
  exercise is Lane 7 B-level at best and H on hardware.
- **Blocked-oracle-gap (2):** M36 Shodan Companion Lookup (parked,
  phone-side), M110 RL channel picker (parked R&D).

### Lane 5 — UI / screens (denominator: 28 rows + 51 screen items)

> **Rows: 10/28 sim-exercised** (18 built-unverified · 0 not-built ·
> 0 blocked-oracle-gap)
> **Screens: 51/51 built and exercised in the scripted Phase-A walk**
> (256 checks, 0 failures, this run)

- **Sim-exercised rows (10):** Shell M1 boot splash/animation (boot
  stage PASS: splash first, tap-skip), M2 mode-pick home, M3 app
  grids, M4 dashboard; Settings root M178; entries M57 Definition
  Updates (A159–A171 incl. FT-75 bad-pack rejection), M62 Duress PIN
  (A186–A192), M469 PIN lock (pinpad in the duress walk), M95 SNEAK
  (A173 → wizard), M357 Rave mode (A152–A157 change + re-entry
  persistence of displayed state).
- **Built-unverified rows (18):** Settings entries M63, M96, M165,
  M167, M168, M177, M179, M180, M224, M347, M355, M384, M471, M477,
  M518, M535, M564, M610 — group screens exist and render these
  entries, but no per-entry change/persistence assertion exists in the
  sim yet; NVS-across-reboot behavior is bench-owed where it applies
  (M518, M564, M180 esp.).
- **Screens:** S1–S47 as itemized in the plan (S39a–d and S43a–f
  counted individually) — every built screen is reached by the
  scripted walk, including S44 search (A104–A109), S45 gated explainer
  (A113–A121), S46 wizard (A174–A185), S47 self-test hub (A74–A89).
  Caveat, stated plainly: the visitation evidence is the scripted
  Phase-A walk itself; `sim_rounds.sh` does not emit a separate
  per-screen visitation table, so gate item §14.1 is met by the walk +
  this reconciliation, not by an auto-generated visitation report.
- **Label audit (§14.5):** 15 tiles carry `"working"` — Live Feed, the
  11 Lane-2 Blue tiles, Camera Census, ATM Wall, FPV Watch — every one
  is sim-exercised above. **PASS.** Two tiles carry `"planned"` with a
  null callback while a same-named screen exists elsewhere (Overwatch
  M29 — screen on the Red dashboard; Replay Lab M52 — screen in the
  self-test hub): the labels understate, never overstate, so the gate
  holds; the dead tiles are a named dedupe debt (§7).

### Lane 6 — Docs / decisions (denominator: 11 rows + 17 gaps + 3 placements + 7 cuts)

> **11/11 rows dispositioned · 17/17 oracle gaps closed · 3/3 Tools
> placements recorded · 7/7 cut rows absence-verified**

- 4 UNPLACED: M53 ESM Daughterboard → hardware-track; M80 parity-union
  → meta (no home by design); M254 Megalodon → held (undocumented
  upstream); M442 IMSI Catcher → held (taxonomy amendment + hardware
  basis required). All recorded in `NAVIGATION-ASSIGNMENTS.md`
  Reconciliation.
- 17 oracle gaps: closed with DECIDED specs (Camera Posture rubric
  #1 and Door Posture rubric #2 first), in
  `docs/FUNCTIONAL-TEST-CASES.md` + the feature docs.
- 3 Tools placements: M66/M67/M68 → Tools → Intel Library, recorded in
  `NAVIGATION-MODEL.md` §6 (Joshua can veto; not undecided).
- 7 cut rows (M13, M77, M78, M79, M115, M116, M117): absence verified
  in this run — no tile, grid entry, or search result exists for any
  of them (grid census + A104–A109 search walk in the sim run).

### Lane 7 — Board envs (lane-local denominator: 10 envs)

> **1/10 compile-verified** (`cyd_2432s028`, this run: SUCCESS,
> RAM 34.3% / Flash 69.8%) · **9/10 config-only** · 0 claimed verified
> beyond compile

- Config-only (env + `BOARD_*` macro + capability header in place; the
  firmware image does **not** build — each stops at
  `src/hal/lgfx_config.h` "No LovyanGFX config for the selected board
  yet"): `esp32_devkit`, `m5stack_core2`, `m5stack_cores3`,
  `m5stack_cardputer`, `lilygo_t_display_s3`,
  `waveshare_s3_touch_lcd_43`, `esp32_s3_devkitc`, `esp32_c6_devkitc`,
  `esp32_c5_devkitc`. Per-board owed work is recorded in
  `docs/BOARD-ENVS.md`. Non-CYD boards are compile-only by plan; no
  display/touch/radio behavior is claimed for any of them.

### Lane 8 — Bench (lane-local denominator: 18 checklist lines)

> **0/18 run — all 18 bench-owed.** Nothing in this lane is
> back-filled from sim results.

The flash package was rebuilt from the wave-final HEAD for this gate
(`~/workspace/esp32-firmware-project/bench/`, see its README for the
commit + hashes) and the checklist is current. Every line awaits the
physical session with Joshua.

---

## 3. The 381-row reconciliation

| Owner lane | Denominator | Sim-exercised | Built-unverified | Not-built | Blocked-oracle-gap |
|---|---|---|---|---|---|
| Lane 2 — Blue | 87 | 41 | 18 | 26 | 2 |
| Lane 3 — Red | 157 | 6 | 0 | 151 | 0 |
| Lane 4 — Tools/Platform | 98 | 26 | 9 | 61 | 2 |
| Lane 5 — Shell/Settings | 28 | 10 | 18 | 0 | 0 |
| **Testable subtotal** | **370** | **83** | **45** | **238** | **4** |
| Lane 6 — cut/unplaced | 11 | — (7 absence-verified, 4 dispositioned) | | | |
| **Total** | **381** | | | | |

**Product fraction: 83/370 sim-exercised (22.4%).**
*(Wave-final state only — SUPERSEDED as the current figure by the
Correction addendum at the end of this document: 275/370 per
`docs/COMPLETION-2026-12-23.md`, with the matrix since grown to 671
rows.)* The honest shape of
this wave: the shell, the Blue originals, the scan core, the Tools
data layer, Camera Census/ATM/FPV, settings core flows, all docs
decisions, and the CYD build are real and gate-verified; the bulk of
the Red parity union (151 rows) and the long tail of Tools tiles
(51 rows) are **not built** — they were never going to land in one
wave, and no lane's report should be read as claiming they did.

---

## 4. Bench-owed list (everything hardware — Lane 8, all unrun)

From `BUILDOUT-TEST-PLAN.md` §13/§15, verbatim in substance. **None of
these is verified; sim exercised at most the UI/arming path:**

1. Boot on real power; boot animation smoothness on the real panel.
2. Real display output: brightness, orientation, artifacts; **which
   controller the physical board has (ST7789 vs ILI9341)** — the
   first-flash colour check decides it.
3. Resistive touch accuracy + calibration (M518); tap-to-wake (M344).
4. Wi-Fi scan against real APs; BLE scan against real adverts; Live
   Feed with real Wi-Fi + BLE simultaneously (L1-2/L1-14 real halves).
5. SD mount/read/write + export to a real card (M8/M111 hardware half).
6. FPV Watch with a real RX5808 fitted (M37) — incl. the GPIO17 LE tap
   + RSSI divider verification Lane 3 recorded in `docs/FPV-WATCH.md`.

   > **Supersession note (Dec 23, 2026, ~3:29 PM ET; applied in
   > commits 6d6744b + 7848878):** the GPIO17 LE tap in item 6 above
   > is **OFF** the bench list — GPIO17 is RESERVED for the RGB LED
   > (Joshua, Dec 23, 2026), so no adapter may use it. In its place,
   > **derived-LE latch verification is ON the bench list**: the
   > RX5808's LE is derived on the adapter from CLK by an idle-detect
   > circuit, and the bench must verify that latch actually fires
   > (with the firmware's guaranteed inter-frame idle gap). The RSSI
   > divider verification in item 6 is unchanged. Original item-6
   > text above is left as written, as a record; live pin record is
   > `docs/ADAPTERS.md`.
7. Sub-GHz with a real CC1101 fitted (L1-3; M105 family if built).
8. NFC with a real PN532 fitted; LoRa link with a real SX1276/SX1262;
   GPS fix with a real u-blox module; IR TX/RX with real hardware.
9. Speaker/buzzer output (M336/M568 paths as fitted); battery /
   fuel-gauge readout as fitted (M378).
10. Camera Census against real cameras/NVRs on a real LAN (M31–M34):
    WS-Discovery/ONVIF/RTSP behavior, posture checks, blind-spot
    timing.
11. Duress PIN / config-lock across a real reflash and BOOT-hold clear
    (M62/M564 hardware halves); settings NVS persistence across reboot
    (M180, M518, M564).
12. Flash-from-clean package reproducibility (the bench package flashes
    a wiped board with no undocumented steps).
13. Alert outputs on CYD onboard hardware (RGB LED / light sensor /
    speaker) — Lane 2's Dec 23 hardware binding; sim proves the logic,
    not the light/sound.
14. Backlight setter + lux feed owed by HAL (see §7) — brightness
    behavior cannot be benched until the HAL lands them.
15. All Red transmission/emulation/jamming **effects** (for rows not
    yet built, this is owed twice over: build first, then bench in a
    lawful, controlled RF environment).
16. Any non-CYD board's display/touch/radio behavior (Lane 7 is
    compile-only; 9 envs do not yet even compile).

---

## 5. Known residual debts (named, not merged, not hidden)

1. **Grid-Down hub duplication (Lane 2 hub vs Lane 5 shell members).**
   Lane 2's `grid_down.cpp` implements the Grid-Down hub + member
   engines; Lane 5's shell separately implements the member screens
   (radio tuner S37, beacon S38, gd_radiation + 3 more S39a–d) reached
   from the dashboard. Both paths are sim-exercised; they are **not**
   the same screens. **Open dedupe decision — recorded, deliberately
   NOT merged by this lane.** Owner: Joshua/Lane 5 + Lane 2.
2. **HAL debts:** backlight setter + lux feed owed by HAL (no
   brightness control or light-sensor feed reaches the UI today);
   per-board LovyanGFX configs owed for all 9 non-CYD envs (Lane 7).
3. **PROVENANCE rows for Lane 3** — owed at wave start; **added by
   this lane** in this commit from Lane 3's commit contents
   (48790ba, 4f69266, b08f64a): Camera Census logic core, camera_net +
   registry screens, self-test logic, wifi_frames header. See
   `docs/PROVENANCE.md`.
4. **Verbatim-port vendoring decision outstanding.** Upstream sources
   (Marauder, Bruce, GhostESP, …) are **not vendored in this repo**;
   every "Reimplement (behavior)" PROVENANCE row carries that caveat.
   Until a vendoring decision is made and sources land, the
   merge-not-rewrite basis cannot be fully honored for those rows —
   the current code is behavior-level reimplementation, labeled as
   such per row. Owner: Joshua (decision) — named here so it is not
   silently absorbed.
5. **`src/features/red/wifi_frames.h` is uncommitted and orphaned:**
   header declares M104/M125 frame builders; no `.cpp`, no
   `tests/host/wifi_frames_logic.cpp`, not wired, not in any build.
   Left exactly as found by this lane (no new features authorized);
   Lane 3 owns completing or removing it.
6. **Dead planned tiles:** Red grid "Overwatch" and "Replay Lab" tiles
   are inert (`planned`, null callback) although their screens exist
   on the Red dashboard / self-test hub. Conservative labels (gate
   passes), but the tiles are dead ends until Lane 5 re-points them.
7. **Tools hub header comment is stale:** `tools_module.cpp` still
   says no Tools grid exists; Lane 5's `tools_grid` landed after.
   (This lane fixed the hub's missing Back button in Step 1; the
   comment is Lane 4's to update.)
8. **Sim visitation reporting:** `sim_rounds.sh` produces pass/fail
   per stage, not a per-screen visitation table (§14.1 wants the run
   to produce the coverage report). This document is reconciled by
   hand from run logs + the assignments parse; automating the
   visitation table is owed by Lane 5.

---

## 6. Disagreements between lane claims and gate evidence

1. **Lane 5's "shell screens complete" framing vs Settings rows:** the
   shell implements every Settings *group screen*, but only 5 of 23
   entries (M57, M62, M95, M357, M469) have a sim change/persistence
   assertion. Gate evidence wins: Lane 5 rows are 10/28, not 28/28.
2. **Lane 3's commit 4f69266 sim note ("A21 back to 5 tiles")** is
   consistent with the final grid census (Red grid: ATM Wall, Camera
   Census, FPV Watch working + Overwatch, Replay Lab planned = 5) —
   no disagreement on the count; the disagreement is only with any
   reading of Lane 3 as broader than Cameras: 151 of its 157 rows are
   not built, and its own commits never claimed otherwise.
3. **Lane 7's BOARD-ENVS.md CYD line (Flash 40.2% / RAM 22.7%)** is the
   pre-lane-merge scaffold build (same numbers as the old bench
   package, commit efb42b2). The final tree builds at **Flash 69.8% /
   RAM 34.3%** (this gate, and Lane 5's report agrees). BOARD-ENVS.md's
   CYD row is stale; its 9 config-only rows match gate evidence.
4. **Lane 4's tools_module header** ("Tools grid does not exist yet")
   is stale against Lane 5's landed `tools_grid` — see debt 7.
5. **Bench README (pre-rebuild)** described the efb42b2 package as
   ILI9341-built; the repo default is ST7789 and the rebuilt package
   (§Step 4 of the gate) is built from wave-final HEAD with the repo
   default. README updated accordingly.

---

## 7. Wave-final gate verdict (§14)

1. Full-surface sim exercise — **PASS with the §2 caveat above**
   (scripted walk covers every built screen; unbuilt items are named
   here with their states, per §14.1's "named as not-exercised"
   clause).
2. Regression 20/20 — **PASS** (0 failed rounds; fuzz 0/12,000;
   mutation 2,400/2,400 rejected).
3. CYD build — **PASS**; Lane 7 envs reported by name (§2, Lane 7).
4. Coverage report — **this document**; fractions reconcile to 381.
5. Label audit — **PASS** (15 working tiles, all sim-exercised).
6. Bench honesty — **PASS**: §4 lists everything bench-owed; the
   package + checklist are rebuilt/current; **hardware is not claimed
   verified under any wording.**

---

## Correction addendum (Dec 24, 2026, Lane 9 — tests + bookkeeping)

**This document is a historical wave-final record. Its headline
figure — 83/370 sim-exercised (22.4%), §3 — is SUPERSEDED as the
current completion figure** by `docs/COMPLETION-2026-12-23.md`
(completion wave + Red Completion Wave addendum, gates at HEAD
`6e79854`), which reconciles the same 370-row scheme to:

- **275/370 sim-exercised (74.3%)** · 7 built-unverified · 84
  not-built · 4 blocked (Blue 84/87 · Red 86/157 · Tools/Platform
  77/98 · Shell/Settings 28/28).

**Denominator restated honestly (Dec 24, 2026):** the parity matrix
is now **671 rows** (M1–M671). The Dec 24 adoptions added **46
adopted rows** — Part L M625–M628 + M630–M634 (9; **M629 CUT**,
present in the 671 only as a cut row) and Part M M635–M671 (37).
Those 46 rows are **outside** both this document's 83/370 and the
275/370 figure — in neither numerator nor denominator. **No blended
percentage is stated**, because blending would overstate completion
of the new rows (0 of them were built at adoption) or understate the
old scheme. New-row progress is tracked in
`~/workspace/esp32-firmware-project/BUILD-LOG-2026-12-24.md`;
their test oracles are FT-76…FT-141 in
`docs/FUNCTIONAL-TEST-CASES.md`. The §3 table and the 22.4% line
stand unedited as the wave-final record of Dec 23, 2026 — read them
with this addendum, not instead of it.

---

## Final-consolidation successor addendum (Cleanup lane B, Dec 24, 2026)

**This document's figures are historical wave-final state and are
superseded as current accounting.** The accounting of record is now
`docs/COMPLETION-2026-12-23.md`, final-consolidation addendum, on the
consolidated tree `lane/merge-staging @ 87ae705`:

- Old scheme, updated: **346/370 sim-exercised** (275 Dec 23 + the 71
  Red Wi-Fi/LAN rows closed Dec 24) · 7 built-unverified · 13 not-built
  · 4 blocked (M75, M76, M36, M110). No blended percentage.
- Matrix total: **682 rows** (not 671, not 673, not 674 — those were
  intermediate Dec 24 totals). Dec 24 additions M625–M682: **57 built +
  sim-exercised, 1 cut (M629)**; M674–M682 are code-built, verified
  against the tree in the cleanup pass.
- Gates at consolidation: pio **RAM 37.8% / Flash 75.4%**, LVGL sim
  walk **645/0**, all host suites green (tally in the addendum above).
- **Bench-owed standing exception unchanged: 18 checklist lines
  (Lane 8, §4), 0/18 run.**
- The Lane 9 statement that FT-76…FT-141 are "all SPEC
  until built and exercised" is superseded for the rows those cases
  cover: the Part L / Part M / Home rows are built and exercised at
  consolidation (the FT cases remain the written oracles).
