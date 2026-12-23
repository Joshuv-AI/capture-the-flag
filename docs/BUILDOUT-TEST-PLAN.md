# Build-Out Test Plan + Coverage Matrix — Capture The Flag firmware

**Wave:** 0a, Dec 23, 2026. **Governed by:** `~/workspace/esp32-firmware-project/BUILD-ORDER-2026-12-23.md`
(Joshua's build order, Dec 23, 2026) §7 — *testing = full surface, real user
path*: a written test plan / coverage matrix FIRST; every screen and flow
exercised in the host simulator (monkey + system level), not one component
fuzzed in isolation. **Companion documents, not duplicated here:**

- `tests/host/sim/TEST-PLAN.md` — the existing sim lane plan. Its coverage
  IDs (**S1–S7, F1–F12, I1–I12**) are the base of this plan and are
  **referenced, never renumbered**. New items in this plan continue those
  series (S8…, F13…, I13…) or use lane-local IDs (L1-…, B-…, R-…, T-…,
  U-…, D-…, E-…, H-…).
- `docs/FUNCTIONAL-TEST-CASES.md` — the oracle lane: **FT-01…FT-75**
  scripted cases with expected results, incl. 25 recorded ORACLE GAPs.
  A SPEC-level FT case is the acceptance oracle for its feature in this
  plan — at full functional depth for genuine originals, glue, and
  Konan improvements; for ported upstream features it serves as an
  integration check, per the *Testing basis: merge, not rewrite*
  section below. An ORACLE GAP blocks a "verified" claim for that
  behavior until the docs/decisions lane closes it.
- `docs/NAVIGATION-MODEL.md` §9 — the hard budgets (tap counts, category
  caps, tile caps) are testable assertions in this plan (§5 below).
- `docs/NAVIGATION-ASSIGNMENTS.md` — the denominator source: every live
  feature's one home. Counts below are taken from its Reconciliation
  section, mechanically verified Dec 23, 2026.
- `docs/FEATURE-COMPLETENESS.md` — the status-label method: a tile says
  "working" only when the evidence in this plan exists; otherwise it
  says "planned" (or its honest intermediate state). Tile labels are a
  test output, not a marketing surface.

**The denominator (memorize this; every fraction in every report uses it):**
624 matrix rows − 243 deduped = **381 live features** = 102 Tiles ·
199 Flow-steps · 19 Detail elements · 23 Settings entries · 27 Platform ·
7 cut-with-reason · 4 UNPLACED. Of these, **370 are testable surface**
(381 − 7 cut − 4 unplaced); the 7 cut rows are tested by *absence*
(no tile, no menu entry, no search hit) and the 4 unplaced rows are
owned by the docs/decisions lane until placed (§11, Lane 6).

---

## Testing basis: merge, not rewrite (Joshua correction, Dec 23, 2026)

**This build is a MERGE, not a rewrite.** Feature lanes adopt the
**winning upstream implementation per feature from the parity matrix**
(`docs/PARITY-MATRIX.md`) — porting its actual code, with its
optimizations — instead of reimplementing the feature from scratch.
Original code is written only for:

- **Genuine originals** — the features in `docs/CURATED-FEATURES.md`;
- **Glue** — the navigation model, the Blue/Red pairing, and the UI
  shell;
- **Konan improvements** layered on top of a port.

**The testing basis follows from that.** Upstream features are **NOT
re-proven from zero**: the upstream community has already tested the
ported implementation, and this plan does not re-litigate its internal
functional correctness. Testing under this plan is:

- **(a) Integration** — every feature is reachable and works *inside
  our firmware* on the CYD environment: wired to its home, its inputs
  and outputs connected, its data path live (against stubs where
  hardware is absent, per the stub honesty rule in §1);
- **(b) Full-surface simulator pass** — every screen and flow exercised
  on the real user path in the host simulator (§3–§5; §14 gate item 1);
- **(c) Compile gates** — the CYD build and the per-board builds
  (§14 gate items 2–3).

**Per-item test depth, by item class:**

| Item class | Test depth |
|---|---|
| **Ported upstream feature** (winner per the parity matrix) | **Integration-level**: reachable by the real user path, wired to its home and data path, operates in-firmware, sim-exercised (§2 state `sim-exercised`). No from-zero functional proving of the ported logic itself. Where an FT case exists for a ported feature, it is used as an integration check — does it behave as expected *here*, in our firmware — not as a re-proof of the upstream implementation. U tests assigned to ported parsers/writers/runtimes likewise check conformance at our boundaries (formats, data shapes, outputs as integrated), not upstream internals. |
| **Genuine original** (`docs/CURATED-FEATURES.md`) | **Full functional test depth**: U/S tests against its spec / FT oracle, exactly as this plan originally specified. |
| **Glue** (navigation model, Blue/Red pairing, UI shell) and **Konan improvements** | **Full functional test depth**: U/S tests against their spec, exactly as originally specified — this code has no upstream test history to inherit. |

**Entry criterion (all feature lanes):** a ported feature's provenance
(winner + license, per `docs/PROVENANCE.md`) must be recorded before
its item can leave `not-built`.

Nothing else in this plan changes: the fraction accounting (§2), the
per-item state model, all IDs, and the Wave-final gate (§14) stand as
written. The gate still requires full-surface sim exercise +
regression + CYD build for every item; only the *depth basis* per item
class changes. Where a lane section below reads as prescribing
from-zero functional proving of a feature, it is read subject to this
section: full depth for originals, glue, and Konan improvements;
integration-level for ports.

---

## 1. Test levels — definitions (used verbatim in every lane table)

| Level | Name | Meaning | Harness |
|---|---|---|---|
| **U** | Host unit | Pure-logic test on the host: parsers, validators, state machines, grading engines, format writers. No LVGL, no UI. | `tests/host/` (`census_fuzz.cpp` unit mode, pack validators, new per-module unit binaries as lanes add them) |
| **S** | Sim monkey + system | The real `src/app/ui.cpp` in the LVGL host simulator at 240×320 CYD geometry: scripted system walks over real navigation paths (Phase A style) + seeded monkey walks (Phase B style), per the existing sim plan. | `tests/host/sim/` — gate: `tests/host/sim/sim_rounds.sh` |
| **B** | Device build | Compiles and links for a PlatformIO board env. Proves buildability and flash/RAM fit only — **never** behavior. | `pio run -e <env>`; CYD gate: `pio run -e cyd_2432s028` |
| **H** | Bench-only | Requires physical hardware / real RF / real peripherals. **Never** marked verified from U, S, or B evidence. Listed in §15. | Physical CYD + adapters; bench checklist (Lane 8) |

A surface item's level is the **highest level at which it can honestly be
exercised today**. An item with an S-level test that also needs H
confirmation carries both (e.g. `S+H`): the S result may be reported,
the H part stays "bench-owed" until Lane 8 runs it.

**Stub honesty rule (carried from the sim plan):** sim stubs
(`scan_core_poll`, `fpv_watch_*`, future BLE/sub-GHz/LAN stubs) script
data shapes, including edge cases (empty SSID, 32-char SSID, RSSI −120,
channels 0 and 255). Passing against a stub proves the UI/logic handles
that *shape*; it proves nothing about the real radio, sensor, or
network. Reports must name the stub wherever a claim rests on one.

---

## 2. Fraction-accounting scheme (the one scheme; no other counting is valid)

**Unit of count = one named surface item in a lane table in this plan**
(a screen, a Tile, a flow-step, a detail element, a Settings entry, a
Platform surfacing point, an engine behavior, a decision, a board env,
a bench checklist line). Items are never lumped: a package name
("Camera Census done") is not an item; its Tile, each flow-step, and
each detail element are separate items.

**Ownership — each of the 381 assignment rows has exactly ONE owner lane**
for counting, so lane fractions sum to the product fraction with no
double-counting:

| Owner lane | Rows owned | Composition |
|---|---|---|
| Lane 2 — Blue features | **87** | All Blue assignments: 24 Tiles · 51 Flow-steps · 12 Detail elements |
| Lane 3 — Red features | **157** | All Red assignments: 36 Tiles · 118 Flow-steps · 3 Detail elements (incl. M29 Overwatch, a Detail element on the Red side home) |
| Lane 4 — Tools / platform | **98** | Tools 76 (42 Tiles · 30 Flow-steps · 4 Detail elements) + Platform cross-cutting 22 |
| Lane 5 — UI / screens | **28** | Shell surfaces 4 (M1–M4) + Settings 24 (23 entries + M178 Settings root) |
| **Testable subtotal** | **370** | |
| Lane 6 — Docs / decisions | **11** | 7 cut-with-reason (absence-verified) + 4 UNPLACED (decision-owed) |
| **Total** | **381** | = the assignment denominator. Any report whose lanes do not reconcile to 381 is wrong and must be fixed before it ships. |

Lanes 1, 7, and 8 count **lane-local items that are not assignment
rows** (engine behaviors, board envs, bench lines). Their fractions are
reported in their own denominators and are **never added into the 381**.

**Per-item states (exactly five; no others may be used in reports):**

1. `not-built` — no code/screen exists yet. Counts as uncovered.
2. `built-unverified` — compiles (B) and is wired to its home, but has
   not passed its assigned U/S test. Counts as uncovered.
3. `sim-exercised` — passed its assigned S-level scripted walk (and its
   U test, where one is assigned) in a recorded `sim_rounds.sh` run.
   For U-only items: passed its U test in a recorded run. **This is the
   only state that counts as "covered."**
4. `bench-owed` — modifier, not a state: appended to state 2 or 3 when
   the item also has an H component (§15). A `sim-exercised,
   bench-owed` item is covered for sim reporting and explicitly NOT
   hardware-verified.
5. `blocked-oracle-gap` — behavior is untestable because no spec defines
   the expected result (an FT ORACLE GAP or an unclosed Lane 6
   decision). Counts as uncovered, reported by name, never silently
   dropped from the denominator.

**Depth note (merge basis):** "passed its assigned test" in state 3 is
read per item class under *Testing basis: merge, not rewrite* —
integration-level tests for ported features, full functional tests for
originals, glue, and Konan improvements. The state itself, and what
counts as covered, do not change.

**Lane fraction = `sim-exercised items / lane denominator`**, always
reported with both numbers and the state split, e.g.:

> Blue: 31/87 sim-exercised (12 built-unverified, 40 not-built,
> 4 blocked-oracle-gap; 9 of the 31 also bench-owed).

**Product fraction = sum of owner-lane numerators / 370** for the
testable surface, with cut/absence and unplaced reported as their own
Lane 6 line. "Covered" without a numerator and denominator is a
reporting violation (same class as a made-up stat, NAVIGATION-MODEL
§11).

**Tile-label rule (ties counting to the shipped product):** a tile's
status label in `ui.cpp` may read "working" only when its item is
`sim-exercised`; "planned" while `not-built`; lanes must update the
label in the same commit that changes the state, and the Wave-final
coverage report (§10) cross-checks labels against states — a mismatch
fails the gate.

---

## 3. Full surface inventory — screens

### 3.1 Already covered by the existing sim plan (base, unchanged)

| ID | Screen | Base coverage |
|---|---|---|
| S1 | Splash screen | renders, is first |
| S2 | Home (mode pick) | — |
| S3 | Blue Team grid | — |
| S4 | Red Team grid | — |
| S5 | Live Feed | I10, I12 |
| S6 | ATM Malware Wall | F12 (all 18 family details) |
| S7 | FPV Watch | I6–I9 |

### 3.2 Designed screens 1–28 (design record) — sim coverage owed as each is built

Screens 1–6 are in `docs/mockups.html` / `mockups2.html`; 7–28 are the
PNGs in `docs/screens/`. New sim IDs continue the S series. A screen
enters the sim denominator when its firmware build lands (Lane 5 exit
rule); until then it is listed here as `not-built`, not silently absent.

| Sim ID | Design # | Screen | Owner lane |
|---|---|---|---|
| S1 | 1 | Boot splash / boot animation (real animation, not the static placeholder — BUILD-ORDER §2) | 5 |
| S2 | 2 | Mode-pick home (Blue top / Red) | 5 |
| S8 | 3 | Blue dashboard (at-a-glance home: baseline status, live counts, active alerts) | 5 |
| S9 | 4 | Tap-a-device detail view (M6; renders M27 verdicts, M50 Signal Integrity, M108 OUI ID, M561/M562 signature classes) | 5 (content: 2) |
| S3 | 5 | Red Team app grid (design screen 5) | 5 |
| S10 | 6 | Locate Mode (M18; incl. M19 RING IT control) | 2 |
| S11 | 7 | Blue Team app grid | 5 |
| S5 | 8 | Live Detection Feed (M5) | 1/2 |
| S12 | 9 | Sentry Mode (M16) | 2 |
| S13 | 10 | CSI Room Sense (M15) | 2 |
| S14 | 11 | Spectrum View (M24; incl. M248 mic spectrum, M534 on-chip FFT) | 2 |
| S15 | 12 | Guided Scenario Sweep (M22; incl. M23 Privacy Checkup step) | 2 |
| S16 | 13 | Watchlist / Follower Alert (M17) | 2 |
| S17 | 14 | Attack-Against-You (M20; incl. M21, M73, M284, M285 steps) | 2 |
| S18 | 15 | Hold-to-Confirm (Red execution pattern, M28/M94) | 5 (pattern: 4) |
| S19 | 16 | Signed Logs + Export (M58/M8; incl. M59 GPS tags, M112 formats) | 2 |
| S6 | 17 | ATM Malware Wall (M30) | 3 |
| S20 | 18 | Camera Census hub (M31) | 3 |
| S21 | 19 | Camera Posture (M32) | 3 |
| S7 | 20 | FPV Watch (M37) | 3 |
| S22 | 21 | Grid-Down hub (M38) | 2 |
| S23 | 22 | Echo Guard hub (M46) | 2 |
| S24 | 23 | Camera Detail | 3 |
| S25 | 24 | Outage Event (M39 detail) | 2 |
| S26 | 25 | Replay Detail (M49; hosts M52 Replay Lab entry) | 2 |
| S27 | 26 | Door Census hub (M54) | 2 |
| S28 | 27 | Lock Detail (M55 Door Posture face) | 2 |
| S29 | 28 | Doorbell Detail | 2 |

### 3.3 Screens with NO design yet — design + build owed (BUILD-ORDER §3), sim IDs reserved

| Sim ID | Screen | Source of obligation |
|---|---|---|
| S30 | Settings root (M178) + six group screens: Updates / Identity & Privacy / Display & Sound / Radios & Power / Storage & Backup / About & Board | BUILD-ORDER §3; NAV-MODEL §13 (no Settings screen has ever been designed) |
| S31 | Definition Updates UI (M57; incl. M63 UPDATE SQUAD state) | BUILD-ORDER §3 |
| S32 | Overwatch screen + witness log (M29) | BUILD-ORDER §3; FEATURE-COMPLETENESS gap (only locked Red original with no design screen) |
| S33 | Blind Spot Test results (M33) | BUILD-ORDER §3 (button exists on screen 23; no results screen) |
| S34 | Replay Lab (M52) | BUILD-ORDER §3 |
| S35 | Threshold Lab (M56) | BUILD-ORDER §3 |
| S36 | Duress PIN surface (M62; incl. PIN lock M469 entry/change flows) | BUILD-ORDER §3 |
| S37 | Emergency Radio tuner (M40, Grid-Down member) | BUILD-ORDER §3 |
| S38 | Beacon compose (M43, Grid-Down member) | BUILD-ORDER §3 |
| S39 | Remaining Grid-Down member screens: Radiation Monitor (M41) · Air Watch (M42) · GPS Jam/Spoof Watch (M44) · Offline Reference (M45) — one sim item each when built (S39a–d) | BUILD-ORDER §3 |
| S40 | Log viewer (M7) | BUILD-ORDER §2 (folded into screen 16 in design; needs its own readable screen) |
| S41 | Export flow screens (M8: destination pick, format pick, progress, verified-write result per M111) | BUILD-ORDER §2 |
| S42 | Red dashboard (side home: Overwatch toggle M29 + category grid + status) | NAV-MODEL §5 |
| S43 | Tools category grids ×6 (T1 Bus & Wired · T2 Files & Data · T3 Intel Library · T4 Mesh & Comms · T5 Scripts & Apps · T6 GPS & Maps) — one sim item each (S43a–f) | NAV-MODEL §13 (Tools screens do not exist yet) |
| S44 | Search screen + results (NAV-MODEL §8.2; index covers feature names, upstream-name aliases, category names) | NAV-MODEL §8.2 |
| S45 | Hardware-gated explainer screen (NAV-MODEL §8.4: gated tile → explainer, never a dead end, never a fake run) | NAV-MODEL §8.4 |
| S46 | First-run setup wizard (M354; incl. SNEAK calibration M95 woven in) | NAV-MODEL §10 |
| S47 | Self-test results generic screen (hosts S33–S35 result rendering pattern) | BUILD-ORDER §3 |

**Screen denominator for Lane 5 reporting:** S1–S47 as itemized above
(S39 and S43 count as 4 and 6 items respectively once built) =
**7 base + 22 designed (§3.2 new) + 22 owed (§3.3, counting S39a–d and
S43a–f individually) = 51 screen items**, each reported
visited/not-visited by name in the sim run summary — the extension of
base exit criterion 1 ("all screens visited at least once").

---

## 4. Full surface inventory — flows, by category (the 102 Tiles and their flows)

Every Tile below is a flow entry the sim must reach by the real user
path (mode-pick → side home → category grid → tile) and exercise
(open, primary action or honest gated/planned state, Back). Flow-steps
(199) are exercised **inside their parent flow**; detail elements (19)
are exercised **on their host surface**. The full per-row list with
parents is `NAVIGATION-ASSIGNMENTS.md`; this section names every Tile
flow and every parent flow so no flow is anonymous.

### 4.1 Blue — 24 Tiles / 8 categories (owner Lane 2)

- **Live (5):** Live Detection Feed (M5) · CSI Room Sense (M15) · Spectrum View (M24) · Scan APs / **Observe flow** (M118; steps: M119, M121, M122, M123, M124, M208, M290, M493, M527, M530, M576, M623, M624, M74) · Bluetooth Sniffer / **BLE Observe flow** (M135; steps: M134, M139, M298)
- **Guard (6):** Baseline Learning (M14) · Sentry Mode (M16) · Watchlist + follower detection (M17) · Mesh sensing (M60) · Wardriving rig (M86; steps M113, M114, M136) · **Recon missions** (M169; step M170)
- **Threat Watch (5):** Attack-Against-You (M20; steps M21, M73, M284, M285) · **Camera & Mic Hunt** (M25; steps M64, M107, M141, M142, M466, M467) · Pentest-hardware detection (M26; steps M100, M296) · **Drone Watch** (M109; step M299) · AirTag Sniff (M137)
- **Locate (1):** Locate Mode (M18; detail M19 RING IT)
- **Checkups (2):** Guided Scenario Sweeps (M22; step M23) · Door Census hub (M54; steps M55, M56, M374)
- **Echo Guard (1):** Echo Guard hub (M46; steps M47, M48, M49, M52)
- **Grid-Down (1):** Grid-Down hub (M38; steps M39–M45)
- **Logs & Reports (3):** Log viewer (M7) · Export to SD/phone (M8) · Signed reporting (M58; detail M59)

Blue detail elements (12) exercised on S9/S19/host surfaces: M6, M19,
M27, M50, M59, M75 (parked R&D — `blocked-oracle-gap` until unparked),
M76 (parked R&D — same), M108, M193, M557, M561, M562.

### 4.2 Red — 36 Tiles / 8 categories (owner Lane 3)

- **Wi-Fi Attacks (7):** **Evil Twin / Karma flow** (M81; steps M408, M278) · WEP/WPA3 attack set (M84; steps M207, M273, M452) · Evil Portal (M101; step M191) · **Deauth flow** (M104; steps M163, M164, M274, M583) · **Beacon Spam flow** (M125; steps M128, M129, M158, M159, M161, M445) · **More Attacks flow** (M132; steps M130, M131, M133) · SkyJack (M436)
- **Capture (3):** PCAP packet monitor (M90; steps M279-detail, M294) · Handshake/PMKID capture (M91; steps M106, M581) · Wireshark-over-serial (M99; step M295)
- **Bluetooth Attacks (6):** **BLE Spam flow** (M143; steps M144, M145, M146, M217, M219, M416, M519, M524, M547, M599) · BLE Keyboard (M213; step M220) · BLE Suite (M221; step M462) · **GATT Attacks flow** (M454; steps M70, M71, M450, M463) · **Spoof & Clone flow** (M495; steps M87, M522, M525, M577, M588) · BLE Jammer (M497)
- **LAN & Network (10):** ATM Malware Wall (M30 — Joshua-directed exception, stays Red) · Pocket Shodan (M35; step M415) · **Responder & Poison** (M82; steps M287, M370, M435) · SMB Explorer (M83) · **LAN Recon flow** (M149; steps M148, M150, M282, M283, M371, M439, M440, M441, M602) · **Hijack Chain flow** (M199; steps M196, M197, M198, M200, M422, M423, M424, M425) · **Tunnels & Clients** (M202; steps M201, M203, M204, M205, M206, M420, M521) · HoneyPot (M426) · SIP Toolkit (M433) · MITM Proxy (M459)
- **Cameras (1):** Camera Census hub (M31; steps M32, M33, M34)
- **RF Toolkit (5):** FPV Watch (M37; step M72 beside it; detail M556) · **Sub-GHz Capture & Replay** (M105; steps M328, M329, M456, M505, M531, M594, M600) · **Jammer family** (M222; steps M244, M499, M532) · FM Broadcast (M239; steps M240, M242, M243) · **ESB & MouseJack flow** (M500; steps M89, M245, M446, M501, M502)
- **NFC & RFID (2):** **NFC/RFID toolkit** (M318; steps M225–M232, M235, M268, M269, M319, M321, M323, M324, M512, M514, M515, M516) · Chameleon Ultra (M326; step M327)
- **IR & Remotes (2):** TV-B-Gone (M236; step M317) · **Universal Remote** (M315; steps M237, M238, M311)

Red detail elements (3): M29 Overwatch (on S42), M279 per-frame capture
metadata (in M90 results), M556 per-tier audio/heartbeat (in M37).

**Red safety-line tests (mandatory, not optional):** every executing
Red flow must pass, in sim: (a) hold-to-confirm gate — partial hold
does not fire (extends I1/I2 per flow), full hold fires exactly once
(extends I3/I4); (b) VALHALLA posture gate (M94) state shown before
arming; (c) no transmission-class action reachable in ≤ the budgeted
taps without the confirm. SPEC-LOCKED proprietary/safety boundaries
(no DRFM transmission, no door-unlock, intel-only ATM Wall) are tested
by *absence*: no sim path reaches a banned action.

### 4.3 Tools — 42 Tiles / 6 categories (owner Lane 4)

- **Bus & Wired (4):** Car Mode (M61; detail M93) · BadUSB Hunter (M69) · Wired bus tools (M102; step M256) · BadUSB/ducky execution (M103; steps M255, M301, M304, M305, M306)
- **Files & Data (13):** Recon Desktop Tool (M171, host-side) · Direct Upload (M172; step M622) · SD File Browser (M181; step M267) · Serial CLI (M183, host-side; step M559) · Flipper Zero companion (M184, host-side) · Headless Mode (M186, host-side) · WebUI (M253; step M369) · Companion Apps (M270, host-side) · Ghost Build Tool (M360, host-side) · Web flasher (M488, host-side) · PC emulator/sim (M489, host-side) · ESPARGOS WebSDR Host (M533, host-side) · Python BLE companion (M560, host-side)
- **Intel Library (6):** Shodan Companion Lookup (M36, parked) · SATCOM Tracker (M66) · NTLMv2 cracker (M67) · WiFi Dead Drop (M68) · Printer discovery + print (M98) · OUI Database (M563; detail-content M51 EW intel entries render in this library)
- **Mesh & Comms (5):** Meshtastic client (M65) · EvilChatMesh (M88) · **ESP-NOW transfer** (M259; steps M260, M261, M262) · GhostLink (M377) · MeshCore stack (M386; steps M387, M388, M389)
- **Scripts & Apps (12):** Draw (M189) · JavaScript Interpreter (M246) · JS App Store (M247) · Clock (M258) · I2S DAC audio player (M335) · Native SD app system (M359) · Plugin/app SDK (M361) · Ghostchi (M365; steps M210, M474) · GB/GBC emulator (M366) · LLM Chat Stream (M427) · SquachWatch Theater (M473) · **Tools bundle** (M613; steps M249, M350, M351, M352, M470, M591)
- **GPS & Maps (2):** GPS Data (M173; steps M174, M175, M176, M517) · Offline map cache (M570; steps M571, M572; details M573, M575)

Host-side Tiles (M171, M183, M184, M186, M360, M488, M489, M533, M560)
are tested at U level against their host tools plus an S-level
reachability check of their on-device surfacing point where one exists;
they are never counted sim-exercised on host-tool evidence alone if an
on-device surface is specified.

### 4.4 Settings entries (23) + root (owner Lane 5, surfaces S30/S31/S36)

Updates: M57 Definition Updates · M63 UPDATE SQUAD · M179 Update
Firmware. Identity & Privacy: M62 Duress PIN · M165 Set MACs · M469 PIN
lock · M535 Stealth Mode · M564 Config lock/burn-in. Display & Sound:
M96 NEWSROOM/retro skins · M347 Idle animations · M355 Accessibility ·
M357 Rave mode · M471 Status light · M477 SEASONAL mode. Radios &
Power: M167 Join WiFi · M168 Saved Wi-Fi profiles · M224 RF Module
support · M384 Light-sleep/power saving. Storage & Backup: M180 SPIFFS
Backup/Restore. About & Board: M95 SNEAK · M177 Device Info · M518
Touch Calibrate · M610 IR LED Test.

Each entry's sim test: open from its group screen, change the value,
Back, re-enter, assert persistence of the *displayed* state; NVS/
persistence-across-reboot behavior is bench-owed (H) where it depends
on real NVS.

### 4.5 Platform surfacing points (27 Platform rows; owner Lane 4, except M1–M4/M178 in Lane 5)

Tested **at their named surfacing points**, never as tiles: M9 smart
scan schedules (inside B1/B2 scan flows — dwell/duty numbers must exist
per BUILD-ORDER §2 before this can leave `blocked-oracle-gap`) · M10
fingerprint packs (detail views + B3 detectors) · M11 false-positive
filtering (confidence UX on detector results; thresholds owed) · M12
dual-core split (B + bench timing; sim checks queue behavior only) ·
M28 hold-to-confirm (every Red flow, §4.2) · M94 VALHALLA gate · M110
RL channel picker (parked R&D — `blocked-oracle-gap`) · M111
Verified-Write Rule (dashboard status + every capture/export result) ·
M112 format interop (export surface + `.sub` import: WigleWifi-1.6 CSV,
pcap→hashcat 22000, Flipper `.sub`) · M336/M337 audio paths · M342
toasts (every screen) · M344 touch scroll/tap-to-wake · M353 trackpad
layer · M354 setup wizard (S46) · M358 haptics · M378 fuel gauge ·
M379 RTC/sensors · M380 Cardputer keyboards · M382 display drivers ·
M383 CrowPanel rotary · M568 AXEOFF buzzer UX. Board-support Platform
rows (M336–M383, M568) are B-level per board env (Lane 7) + H where a
physical board/adapter is required; on the CYD sim they are exercised
only where the CYD surfaces them.

---

## 5. Navigation-budget assertions (NAVIGATION-MODEL §9, wired into the sim lane)

New interaction IDs, extending the base I series. These run as scripted
tap-walks over the UI tree in Phase A style; a budget failure fails the
sim gate exactly like a crash.

| ID | Assertion | Budget |
|---|---|---|
| I13 | Mode-pick home → any Tile's own screen | ≤ 3 taps, every Tile in §4 |
| I14 | Mode-pick home → any flow-step (parent = counted home) | ≤ 4 taps |
| I15 | Any side home → feature via search (S44) or favorites | ≤ 2 taps |
| I16 | Category counts: Blue ≤ 8 · Red ≤ 8 · Tools ≤ 6 · Settings groups ≤ 6 | exact counts asserted from grid definitions |
| I17 | Tiles fully visible per grid screen at 240×320 without scrolling | ≤ 12 |
| I18 | Direct Tiles per category | ≤ 24 (current max: Files & Data 13 — headroom asserted, not assumed) |
| I19 | Favorites row per side home with 8 seeded favorites | 6 shown + overflow entry |
| I20 | Recents row after opening 8 features | last 6, in order |
| I21 | Pair cross-link from any paired feature's detail (NAV-MODEL §8.5 standing pairs) | 1 lateral tap; no Pair row where no pair exists (no placeholder links) |
| I22 | Back behavior: top-left, same place, returns to exact list position left (extends F5/F6/F8/F10/F11 pattern to every screen in §3) | every screen |
| I23 | Gated-tile behavior: every hardware-gated tile renders in place with its requirement tag; tap opens S45 explainer; tag clears when the (stubbed) adapter is present | every gated Tile |
| I24 | Planned-tile honesty: tapping a `not-built` tile is inert (no navigation, no crash, no fake run) — generalizes the base plan's Blue/Red planned-tile rule to all grids incl. Tools | every planned Tile |
| I25 | Toast/badge behavior: background detection surfaces as one queued toast + real-count badge on the owning category; no stacked popups, no invented counts | scripted background-detection scenario |
| I26 | Monkey walk, extended surface: seeded random taps/drags/stray presses across **all reachable screens** (extends I11), ≥10,000 actions/seed, seeds 1–3, zero unhandled crashes/asserts; per-screen visitation recorded so the walk itself reports which §3 screens it never reached (unreached screens are named, not averaged away) | gate |
| I27 | Feed flood, extended: accelerated unlimited feed at S5 **and** at the dashboard live count (S8) until pool outcome characterized; post-F-2-fix expectation: list pinned at 50 rows, no crash (extends I12) | gate |
| I28 | Search correctness: for a fixed query set (our names, upstream aliases — "TV-B-Gone", "Sour Apple", "deauth" — and category names), each result lands on the correct flow in 1 tap with its category breadcrumb shown | per query |

New flow IDs, extending the base F series (F1–F12 stand, incl. F12's
18 ATM family details):

| ID | Flow |
|---|---|
| F13 | Splash → Home → Blue → dashboard (S8) → category grid → each Blue Tile → Back ×3 to Home (full Blue sweep, scripted) |
| F14 | Same full sweep, Red (incl. S42 Red dashboard) |
| F15 | Same full sweep, Tools (via either side home) |
| F16 | Home → gear → each Settings group → each entry → change → Back → re-enter (persistence of displayed state) |
| F17 | Live Feed row tap → S9 device detail → Pair row tap → paired feature → Back to detail → Back to feed at same scroll position |
| F18 | Export end-to-end: detection → S19 → destination/format pick → export → M111 verified-write result shown (stub SD) |
| F19 | Hold-to-confirm end-to-end on one real Red action per Red category (extends I3 from the demo button to real actions) |
| F20 | First-run: power-on (fresh-state sim) → S46 wizard → mode-pick → Guided Sweeps front door on Blue home (NAV-MODEL §10) |
| F21 | Gated flow: FPV Watch with RX5808 absent (explainer, S45) → with stubbed RX5808 present (sweep runs; extends I6–I9) |
| F22 | Grid-Down: hub (S22) → each member row (M39–M45) → member screen → Back to hub |
| F23 | Echo Guard: hub (S23) → Replay Watch → Replay Detail (S26) → Replay Lab (S34) → Back chain |
| F24 | Camera Census: hub (S20) → Posture (S21) → Camera Detail (S24) → Blind Spot Test → results (S33) |
| F25 | Door Census: hub (S27) → Lock Detail (S28) → Threshold Lab (S35) → Back chain; Doorbell Detail (S29) reached from census results |

---

## 6. Lane 1 — Scan core / feed

**Owns:** engine behaviors (lane-local denominator; not assignment
rows). **Feeds:** Lane 2's Live/Guard/Threat Watch surfaces.

| ID | Item | Level |
|---|---|---|
| L1-1 | Wi-Fi scan poll → feed rows (SSID/RSSI/channel/encryption), extends I10 | S (stub) |
| L1-2 | BLE detections reach the Live Feed (BUILD-ORDER §1: feed is not Wi-Fi-only) — BLE stub shapes incl. tracker adverts | S (stub) |
| L1-3 | Sub-GHz (CC1101 adapter) detections reach the Live Feed; gated when adapter absent (I23 pattern) | S (stub) + H |
| L1-4 | BSSID-keyed dedupe: re-sighting refreshes the row in place (the branch the base plan recorded as essentially unexercised headless — this plan requires a stub scenario that cycles *repeat* BSSIDs, closing that known gap) | S (stub) |
| L1-5 | 50-row cap with least-recently-seen eviction under flood (extends I12/I27) | S |
| L1-6 | Edge shapes: empty SSID, 32-char SSID, RSSI −120, channels 0/255, channel 14 (M624) | S (stub) |
| L1-7 | Smart scan schedules (M9): Wi-Fi/BLE time-sharing with the dwell/duty numbers defined by the platform lane — until those numbers exist this item is `blocked-oracle-gap` | S |
| L1-8 | False-positive filtering (M11): confidence value rendered per detection; threshold behavior per the defined thresholds — `blocked-oracle-gap` until thresholds are defined | S |
| L1-9 | Fingerprint matching (M10): six signature classes incl. composite (M562), SDP corroboration (M561), OUI ID (M108) against scripted advert/AP fixtures | U + S |
| L1-10 | Observe flow data path: probe/beacon/deauth sniff counts, packet count, channel analyzer values update from stub frames (M118 steps) | S (stub) |
| L1-11 | BLE Observe data path: analyzer/sniffer/iBeacon info from stub adverts (M135 steps) | S (stub) |
| L1-12 | Spectrum data path: 2.4 GHz waterfall + BLE strip + FFT values move under stub input (M24/M534) | S (stub) |
| L1-13 | CSI Room Sense data path: presence state changes under scripted CSI fixtures (M15) | U + S (stub) |
| L1-14 | Dual-core queue shape: scan core produces, UI consumes, no UI stall under flood-rate production (sim-observable proxy only; real core timing is H) | S + H |
| L1-15 | TPMS / temperature / passive-decoder families render as feed rows (M576, M623) | S (stub) |
| L1-16 | Sentry/baseline change detection: new-persistent / missing / wrong-hour changes flagged from scripted repeat scans (M14/M16 data path) | U + S |

**Denominator: 16 items.**
**Entry:** scan-core headers compile into the sim harness; stubs exist
for Wi-Fi (exists), BLE, and sub-GHz shapes.
**Exit:** `pio run -e cyd_2432s028` passes; `sim_rounds.sh` passes with
L1 items exercised by name; feed tiles' labels updated (Live Feed label
may claim BLE/sub-GHz only when L1-2/L1-3 are `sim-exercised`).

## 7. Lane 2 — Blue features (denominator 87)

**Surface:** §4.1 in full — 24 Tiles, 51 flow-steps, 12 detail
elements, across Live / Guard / Threat Watch / Locate / Checkups /
Echo Guard / Grid-Down / Logs & Reports. Screens S8–S17, S19, S22,
S23, S25–S29, S39a–d, S40, S41 as they host Blue flows.
**Levels:** every Tile and flow-step: **S** (scripted walk F13 + its
FT oracle where one exists). Detector logic with a defined oracle
(baseline diffing L1-16, posture grading, fingerprint matching): **U+S**.
Grid-Down member screens, Echo Guard self-test (Replay Lab is Red-paired
but Blue-homed, M52), Door Threshold Lab (M56): **S**, plus **H**
components per §15 (real radio/GPS/door hardware). **Depth per item
class (merge basis):** ported detector/feature logic is tested
integration-level — the S walk and any FT case check that it operates
in-firmware; full U+S depth applies where the logic is ours (posture
grading, originals, glue, Konan improvements).
**Oracle gate:** Camera/Door posture grading rubrics are Lane 6's top
oracle gaps — M32/M55 grading items are `blocked-oracle-gap` until the
rubrics land; the screens can still be `sim-exercised` for navigation
with the grading item reported separately.
**Entry:** Lane 1 stubs for every detector the lane consumes; FT case
(or recorded ORACLE GAP) named per Tile before its build starts.
Ported features: provenance (winner + license) recorded before the
item leaves `not-built` (merge-basis entry criterion).
**Exit:** `pio run -e cyd_2432s028` passes; `sim_rounds.sh` passes incl.
F13, F17, F18, F20, F22, F23, F25; every Blue tile label in `ui.cpp`
matches its item state (§2 tile-label rule).

## 8. Lane 3 — Red features (denominator 157)

**Surface:** §4.2 in full — 36 Tiles, 118 flow-steps, 3 detail
elements, across Wi-Fi Attacks / Capture / Bluetooth Attacks /
LAN & Network / Cameras / RF Toolkit / NFC & RFID / IR & Remotes.
Screens S6, S7, S18, S20, S21, S24, S32, S33, S42.
**Levels:** every Tile and flow-step: **S** (scripted walk F14 + the
§4.2 safety-line tests per executing flow). Parser/engine logic: **U+S**
— existing precedent: ONVIF census parser + ATM pack validator already
have U oracles (`census_fuzz.cpp` unit mode, `validate_atm_wall_pack.py`,
`pack_mutate.py`; FT-25, FT-27…FT-30 reference them; do not rebuild
these oracles, extend them). Capture file writers (pcap, HCCAPX,
`.sub`): **U** (byte-level format checks per M112) + **S** (result
surface shows M111 verified-write state). Anything that transmits,
emulates, or jams: the *arming path* is S; the *effect* is **H** (§15).
**Depth per item class (merge basis):** for ported parsers/engines/
writers, the U tests are integration checks — byte-level conformance
at our boundaries and correct operation as integrated — not from-zero
re-proofs of the upstream implementation; full U+S depth applies to
original engines (e.g. the ONVIF census parser, the ATM pack
validator) and Konan improvements. The §4.2 safety-line tests apply at
full strength to every executing Red flow regardless of class — they
test our glue (arming path, gates), not upstream logic.
**Entry:** hold-to-confirm + VALHALLA pattern available from Lane 4/5;
LAN/BLE/RF stubs for target data; FT case or ORACLE GAP named per Tile.
Ported features: provenance (winner + license) recorded before the
item leaves `not-built` (merge-basis entry criterion).
**Exit:** `pio run -e cyd_2432s028` passes; `sim_rounds.sh` passes incl.
F14, F19, F21, F24 and every §4.2 safety-line test; Red tile labels
match item states; no banned action (SPEC-LOCKED boundaries) reachable
in any walk — a reachability hit is a gate failure, not a finding to
note and pass.

## 9. Lane 4 — Tools / platform (denominator 98)

**Surface:** §4.3 (Tools 76) + §4.5 Platform surfacing points (22
cross-cutting). Screens S43a–f, S45, S46 (wizard mechanics), S18
(hold-to-confirm pattern implementation).
**Levels:** Tools Tiles/flow-steps: **S** (walk F15), except host-side
Tiles per §4.3 rule (U + reachability). File/format behavior: **U**
(M112 format writers/parsers, M111 verified-write outcomes incl.
failure injection — unwritable/full stub SD must produce a failure
state, never a silent success). Scripting runtimes (M246 family):
**U+S** (run a fixed script corpus, assert outputs). Platform patterns:
tested at surfacing points — M28/M94 in Lane 3's walks, M342 toasts via
I25, M344 via I5-generalized scroll checks on every grid, M111 via
F18 + every capture result in Lane 3. **Depth per item class (merge
basis):** ported Tools and ported runtimes (M246 family) are tested
integration-level — the script corpus and format checks verify they
run correctly as integrated, not a re-proof of the upstream
implementation; full depth for original Tools, the M111/M112 glue,
and Konan improvements.
**Entry:** stub SD/filesystem for T2; script corpus for T5; adapter
presence stubs for gated Tools (M61 CAN, M69/M103 S3-gated — gated
explainer path is S, function is H). Ported features: provenance
(winner + license) recorded before the item leaves `not-built`
(merge-basis entry criterion).
**Exit:** `pio run -e cyd_2432s028` passes; `sim_rounds.sh` passes incl.
F15, I23–I25; Tools tile labels match item states; every Platform row
has at least one named exercised surfacing point or is reported
`blocked-oracle-gap` / parked by name (M110, M75-class items).

## 10. Lane 5 — UI / screens (denominator 28 rows + 51 screen items)

**Surface:** §3 in full (51 screen items) + §4.4 Settings (23 entries +
root) + shell surfaces M1–M4. This lane owns the sim harness itself:
extending `sim_main.cpp` walks, stubs, and `sim_rounds.sh` stages as
new screens land is Lane 5 work, charged to this lane, not to the lane
whose feature needs the walk.
**Levels:** **S** for everything in this lane (it *is* the sim lane);
**B** for the CYD build; boot animation's real-device smoothness is H.
Budget assertions I13–I28 and flows F13–F25 are this lane's deliverables
jointly with the owning feature lanes.
**Entry:** design record exists for the screen (screens 1–28) or is
created under BUILD-ORDER §3 for §3.3 screens before build.
**Exit:** `pio run -e cyd_2432s028` passes; `sim_rounds.sh` passes with
the per-screen visitation report showing every built screen visited;
planned/working labels on every grid audited against §2 states in the
same commit as any state change.

## 11. Lane 6 — Docs / decisions (denominator 11 decisions + 17 oracle gaps + 3 placements)

**Surface (lane-local items, counted separately from feature rows):**
(a) **4 UNPLACED rows** — M53 ESM Daughterboard (hardware artifact),
M80 parity-union meta-row, M254 Megalodon (undocumented upstream),
M442 IMSI Catcher (no cellular category; needs a NAV-MODEL rule-11
taxonomy amendment). Each closes with a recorded placement + reason
or a recorded cut + reason; "still unplaced" is a valid interim state,
an unrecorded one is not.
(b) **17 oracle gaps** from `docs/FUNCTIONAL-TEST-CASES.md` (25 ORACLE
GAP annotations across FT-01…FT-75, grouped into the 17 decision items
the build order names) — grading rubrics first: Camera Posture (M32)
and Door Posture (M55), then the rest by blocking order. A gap closes
when the expected behavior is written into the feature doc + an FT
case; the owning lane's item then leaves `blocked-oracle-gap`.
(c) **3 Tools placements** — SATCOM Tracker (M66), NTLMv2 (M67),
WiFi Dead Drop (M68): homes decided per NAV-MODEL rules and recorded
in the model doc (current model position: all three in Tools → Intel
Library, §6/T3; this lane confirms or amends that record — it does not
leave them undecided).
(d) **7 cut-with-reason rows** (M13, M77, M78, M79, M115, M116, M117):
absence verification — no tile, grid entry, or search result exists
for any of them (checked in the I28 search walk + grid inventories).
**Levels:** document checks + the §12 self-check of NAVIGATION-MODEL
re-run on every amendment (mechanical reconciliation: assignments ==
denominator, no orphans/doubles, parents hold Tile homes, §9 caps) +
step 5's still-owed random sample of 10 flow-steps verified against
their parent flows' design/spec text.
**Entry/exit:** entry — none (starts immediately; it unblocks others).
Exit — every item in (a)–(d) has a recorded decision/verification in
its governing doc, the §12 check re-runs clean, and affected FT cases
are updated from SPEC/ORACLE-GAP to testable form. This lane has no
`pio`/sim gate of its own; its gate is that no other lane's exit is
blocked on an unrecorded decision from this list.

## 12. Lane 7 — Board envs (denominator = envs added; target ~10)

**Surface:** `platformio.ini` envs + `include/boards/<board>.h` per
board. Board #1 is fixed: **CYD ESP32-2432S028** (`cyd_2432s028`, dev +
main). The remaining short-list boards (~9, per SPEC-LOCKED short list
as it lands; the Bitcoin desk miner is OUT per Joshua Dec 23 and is
never an env) each get: env definition, board config header, and a
compile pass. Board-support Platform rows (M336–M383, M568) are
exercised per env at B level where the board surfaces them.
**Levels:** **B only.** A passing build for a non-CYD board proves it
compiles and fits; it proves nothing about that board's display, touch,
or radios — all H, and only the CYD has a bench lane (§13). Reports
must say "compile-verified" for non-CYD boards, never "verified."
**Entry:** board short list recorded; CYD env green first (it is the
gate every other lane uses).
**Exit:** `pio run -e cyd_2432s028` passes; `pio run` passes for every
env in the denominator (each env reported pass/fail by name — a failed
env is logged and the lane continues, per the iron rule, but the env
counts uncovered until it passes); `sim_rounds.sh` unaffected (sim is
CYD-geometry only; other geometries are explicitly out of sim scope
until a board ships with a different panel).

## 13. Lane 8 — Bench (denominator = bench checklist lines; all H)

**Surface:** the one-page bench checklist + flash package prepared
under BUILD-ORDER §8, run with Joshua at the physical CYD. Checklist
lines (each is one bench item, pass/fail/notes recorded per line):
boot on real power · boot animation smoothness · display output
(brightness, orientation, no artifacts) · resistive touch accuracy +
calibration (M518) · tap-to-wake (M344) · Wi-Fi scan against real APs ·
BLE scan against real adverts · Live Feed with real Wi-Fi+BLE
simultaneously · SD mount/read/write + export to real SD (M8/M111) ·
FPV Watch with a real RX5808 fitted · sub-GHz with a real CC1101
fitted · NFC with a real PN532 fitted · LoRa link with a real
SX1276/SX1262 fitted · GPS fix with a real u-blox module · IR TX/RX
with real hardware · speaker/buzzer output (M336/M568 paths as fitted)
· battery/fuel-gauge readout as fitted (M378) · flash-from-clean
package reproducibility (the prepared package flashes a wiped board
with no undocumented steps).
**Entry:** flash package + checklist exist and are current with the
Wave-final build (§14); CYD sim gate green (bench never substitutes
for a red sim gate).
**Exit:** every checklist line has a recorded result from a real
session with Joshua present. Partial sessions report per line;
unrun lines stay `bench-owed`. **Nothing in this lane is ever
back-filled from sim results.**

---

## 14. Wave-final gate (all must hold; no partial "basically done")

1. **Full-surface sim exercise against this plan:** a recorded
   `tests/host/sim/sim_rounds.sh` run whose summary reports, by ID,
   every §3 screen visited, every §4 Tile/flow-step/detail/Settings
   item exercised or named as not-exercised with its §2 state — the
   run produces the coverage report, the report is not written by hand
   from memory.
2. **Regression:** `tests/host/run_rounds.sh` completes **20/20
   rounds** (firmware build + host unit + fuzz batch + ATM pack
   mutation + UI inventory per round), with any failed lane logged per
   round and the final SUMMARY showing 20 rounds completed.
3. **CYD build:** `pio run -e cyd_2432s028` passes on the final tree;
   every Lane 7 env reported by name (pass = compile-verified).
4. **Coverage report:** published in the wave report with the §2
   scheme — per-lane fractions for all 8 lanes, the product fraction
   over 370, Lane 6's 11 + 17 + 3 + 7 lines, and every
   `blocked-oracle-gap` and `bench-owed` item named. Fractions must
   reconcile to the 381 denominator.
5. **Label audit:** every tile/status label in `ui.cpp` matches its
   item's reported state; a single "working" label on a
   non-`sim-exercised` item fails the gate.
6. **Bench honesty:** the wave report lists §15 items as bench-owed,
   with the flash package + checklist confirmed ready for Joshua's
   session. Hardware is not claimed verified under any wording.

## 15. Bench-only items — NOT sim-verifiable (explicit list)

The following can never be marked verified from U, S, or B evidence.
Sim may exercise their UI/arming paths; the item itself stays
`bench-owed` until Lane 8 runs it on hardware:

- Real CYD display output, brightness, orientation, artifacts.
- Resistive touch accuracy, calibration (M518), tap-to-wake on hardware (M344).
- Boot animation smoothness/timing on the real panel.
- Real Wi-Fi radio behavior: scan completeness, channel dwell, deauth/evil-twin/portal effects on real clients (all Red R1 effects), handshake/PMKID capture against real APs (M91/M106).
- Real BLE behavior: spam flood effects on real phones (M143 family), GATT interactions with real peripherals (M454 family), spoof/clone acceptance by real scanners (M495 family), BLE jamming effect (M497).
- Sub-GHz capture/replay effect with a real CC1101 (M105 family); `.sub` replay against real receivers.
- FPV Watch against real 5.8 GHz transmitters with a real RX5808 (M37) — sim proves the sweep UI against scripted sweeps only.
- Camera Census against real cameras/NVRs on a real LAN (M31–M34): WS-Discovery/ONVIF/RTSP behavior, posture checks, blind-spot timing.
- LAN attacks' effects on real networks (M82, M149, M199, M202 families, M426, M433, M459).
- NFC/RFID read/clone/emulate against real tags/readers (M318/M326 families, PN532 hardware).
- IR transmit/learn against real devices (M236, M315 families).
- LoRa range/mesh behavior (M65, M88, M386 families); ESP-NOW between two real units (M259 family); GhostLink with a real second unit (M377).
- GPS fix quality, NMEA accuracy, geotag correctness (M173 family, M59).
- CAN bus behavior in a real vehicle (M61 — listen-only, bench in Joshua's own vehicle only).
- SD card real-media behavior: mount failures, write endurance, verified-write on real cards (M8/M111 hardware half).
- Audio output (M335/M336), haptics (M358), buzzer UX (M568), fuel gauge (M378), RTC drift (M379) — on boards that fit them.
- Duress PIN / config-lock behavior across a real reflash and BOOT-hold clear (M564, M62 hardware half).
- Jammer-family effects (M222 family) — bench only in a lawful, controlled RF environment; sim covers arming path only.
- Any non-CYD board's display/touch/radio behavior (Lane 7 is compile-only).

## 16. Reporting template (every lane report, every wave report)

```
Lane <n> — <name>: <covered>/<denominator> sim-exercised
  built-unverified: <n> · not-built: <n> · blocked-oracle-gap: <n> (named below)
  bench-owed among covered: <n> (named below)
  CYD build: pass/fail · sim_rounds.sh: pass/fail (run id/date)
  Tile labels updated in commit: <hash>
  Named exceptions: <every uncovered item, by ID, one line each>
```

No lane report ships without the named-exceptions list. An unnamed
uncovered item is a missed item (audit rule: not named back = missed).
