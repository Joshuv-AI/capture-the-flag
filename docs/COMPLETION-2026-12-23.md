# Completion Wave — Dec 23, 2026 (Joshua's completion order)

**Order:** "Do all of it, and finish any other code that still needs to be
written. We want this finished and ready for me to flash." Local commits
only — **no push** (standing hold). Final HEAD at gate time: `301e67b`.

**Accounting:** same scheme as `docs/WAVE-FINAL-COVERAGE.md` — the
370 testable rows of the 381-row denominator (Blue 87 · Red 157 ·
Tools/Platform 98 · Shell/Settings 28). Step-0 baseline for this wave
was the wave-final state: **83/370 sim-exercised (22.4%)**, 45
built-unverified, 238 not-built, 4 blocked-oracle-gap.

## Final state: 248/370 sim-exercised (67.0%)

| Area | Denominator | Sim-exercised | Built-unverified | Not-built | Blocked |
|---|---|---|---|---|---|
| Blue | 87 | 84 | 0 | 1 (M60, parked by spec) | 2 (M75, M76) |
| Red | 157 | 59 | 0 | 98 | 0 |
| Tools/Platform | 98 | 77 | 7 | 12 | 2 (M36, M110) |
| Shell/Settings | 28 | 28 | 0 | 0 | 0 |
| **Total** | **370** | **248** | **7** | **111** | **4** |

(Not-built 111 = Red 98 + Tools platform board rows 10 + M366/M489 2 +
Blue M60 1. Built-unverified 7 = M103 dry-run-only on CYD, M246 JS
runtime not installed, M12 sim proxy, M427/M533/M335/M560 logic built
behind hardware gates. M557 counts as exercised with one named partial
half: its state logic is host-tested and rendered on the Observe
screen; the on-feed-screen rendering half is UI-core surface and
remains unbuilt.)

## What closed this wave

- **LED colour language (new):** full language in `docs/SPEC-LOCKED.md`
  (both copies byte-identical); semantic LED service
  (`src/features/led/`) — features call meanings, never GPIO; legend +
  test/calibration Settings screens; alert_io LED half delegates to
  it. Host tests 79 checks, 0 failures. Pin→colour mapping is a
  board-header config table, bench-verify (audit item 19).
- **Blue residuals:** 25 not-built rows built (Camera & Mic Hunt,
  Pentest Hardware, Wardriving, Drone Watch, BLE Observe, AirTag
  Sniff, Recon Missions + 16 flow-steps + M193/M557) and all 18
  built-unverified rows sim-exercised (Observe anchor M118 family,
  RING IT, GPS-tagged logs, M374). Blue host suite 149 checks, 0
  failures. M60 confirmed parked; M75/M76 verified unclaimed.
- **Settings:** all 18 built-unverified entries now carry per-entry
  sim assertions (change + get() + displayed label + store re-init
  round-trip), A228–A247 in the merged numbering. A settings-store seam
  was added to make them assertable; M179 now states the honest
  plug-in-USB story. Dead Overwatch / Replay Lab tiles re-pointed to
  their real screens (wave-final debt #6 closed). Sim visitation table
  shipped (debt #8): **87 of 87 registered screens visited**.
- **Tools residuals:** 25 tiles + 20 flow-steps + M93 built (Car Mode,
  Meshtastic, BadUSB Hunter, Printer discovery, Serial CLI, WebUI,
  Ghostchi, MeshCore, ...); M112 interop and the M570–M575 map family
  verified (MBTiles cache, tracked-object join). Tools host suite 187
  checks, 0 failures. Stale tools_module header fixed (debt #7).
- **Red RF/NFC/IR:** all 53 in-scope rows closed via the
  adapter-absent explainer path (RF Toolkit, NFC & RFID, IR & Remotes
  + M72 + M556; M243's CR-7 no-Blue-pair flag rendered on its screen).
  Host logic 86 checks, all pass. Adapter-present radio paths are
  bench-owed per family.
- **Docs:** GPIO17/CN1 supersession notes in DATASHEET-AUDIT.md and
  WAVE-FINAL-COVERAGE.md §4; BOARD-ENVS CYD row corrected; Lane 6
  claims (4 UNPLACED, 17 oracle gaps, 3 Tools placements) spot-checked
  — all verified, no disagreements.
- **Integration fixes (coordinator):** Tools grid layout defect found
  by the Tools lane (tiles stacked at cell 0,0, untappable) — grid is
  flex row-wrap now and does not capture scrolling; sim checks A900/
  A901 prove the tap path on the merged tree.

## What did NOT close (named, not hidden)

- **Red Wi-Fi Attacks + Capture (34 rows), Red BLE Attacks (27
  rows), Red LAN & Network (37 rows incl. M34): not built.** The
  three lanes assigned to these families stopped mid-run (one lane's
  completion report was removed before delivery; two lanes halted
  after partial pure-logic slices). Their partial work sits
  unintegrated on `lane/redwifi` (wifi_frames completion + host test),
  `lane/redble` (BLE logic core + host test) — no tiles, no screens,
  no gates, so by this project's own definition none of it counts as
  built. `lane/redlan` has no commits beyond the wave base.
- **M366 / M489 emulators:** not built (no vendored core; flash
  headroom). Tiles stay "planned".
  **Update (Dec 24, 2026, 4:31 AM ET): M366 is closed DECIDED-NOT-BUILT
  by Joshua's decision — the emulator core will not be built; the
  cartridge load layer built by Lane 7 stays as-is. M489 is unchanged
  (still not built / planned).**
- **9 non-CYD board envs:** still config-only (Lane 7 state unchanged).

## Final gates (this tree, coordinator-run, Dec 23, 2026)

| Gate | Result |
|---|---|
| CYD build `pio run -e cyd_2432s028` | **SUCCESS** — RAM 36.7% (120,288/327,680 B), Flash 71.7% (2,256,907/3,145,728 B) |
| Full-surface sim `sim_rounds.sh` | **fails=0** — stock gate PASS; Phase A **460 checks, 0 failures** ×3 seeds; Walk-U 10,000 actions no death; flood 900 s pinned at 50-row cap; visitation **87/87** registered screens |
| Regression `run_rounds.sh` | **20/20 rounds, fails=0** |
| Host suites | Blue 149 · Tools 187 · LED 79 · Scan PASS · (census/selftests/redrf logic suites pass inside their lanes' gates) |

## Bench package (flash-ready)

`~/workspace/esp32-firmware-project/bench/` rebuilt from final HEAD
`301e67b` LAST, superseding the parallel refresh lane's 0f2bbf4
package: bootloader.bin (23,584 B), partitions.bin (huge_app, 3,072 B),
firmware.bin (2,291,696 B, sha256
`504156ab19df0c1c8c293e8bedfe60b4aee40b223306408e624eb8b81a5b9624`) —
all three verified byte-identical (cmp) to the build output. README +
checklist stamped with HEAD/date/sizes; checklist is ST7789-first and
carries all Dec 23 decisions (GPIO17 LED reservation, CN1/P3, plug-in
updates, LED pin→colour verification).

---

# Addendum — Red Completion Wave (Dec 23, 2026, later session)

**Order:** finish the 98 Red rows the completion wave left not-built
(Wi-Fi Attacks + Capture 34, Bluetooth Attacks 27, LAN & Network 37
incl. M34). Final HEAD at gate time: `6e79854` (merge of
`lane/redble` 28e4d74).

## Result: 27 of 98 closed — Bluetooth Attacks only

| Family | Scope | Closed | State |
|---|---|---|---|
| Red → Bluetooth Attacks | 27 | **27** | DONE with proof (below) |
| Red → Wi-Fi Attacks + Capture | 34 | 0 | NOT BUILT — see below |
| Red → LAN & Network (incl. M34) | 37 | 0 | NOT BUILT — see below |

**Bluetooth Attacks (27/27):** `lane/redble` integrated onto main
(merge `6e79854`). New `src/features/red/redble_module.cpp` (registry
adapter, redrf pattern) + `redble_adapter.h` (BleQueue producer queue,
settable sim fake advertiser/peer; device builds report the BLE radio
path bench-owed, never a fake positive) over the lane's `ble_attacks`
core (extended: `jammer_plan()` for M497, `gatt_char_writable()` write
gate for M454/M71; a pre-existing host-only include path in
`ble_attacks.cpp` fixed — it blocked the device build). Six anchor
tiles only (Weight Rule): BLE Spam (M143 + M144/M145/M146/M217/M219/
M416/M519/M524/M547/M599), BLE Keyboard (M213 + M220), BLE Suite
(M221 + M462), GATT Attacks (M454 + M70/M71/M450/M463), Spoof & Clone
(M495 + M87/M522/M525/M577/M588), BLE Jammer (M497, shield-gated:
shown with its 3×nRF24 requirement, hold transmits nothing). Every
executing flow is hold-to-confirm; GATT writes additionally refuse
with no inventoried peer. CR-7 pairs named on every screen (M73, M21,
M55, M100, M107, M298/M17; M462 names its M20 detection requirement).
Proof: host logic suite 86 checks PASS 0 failures (re-run on the
merged tree); sim lane block B01–B53; A21 red-grid count updated
13 → 19. On-device BLE radio execution (advertising, GATT client,
HID peripheral) is **bench-owed**, same status as redrf's adapter
paths — no transmission is claimed on hardware.

**Wi-Fi Attacks + Capture (34) and LAN & Network (37): NOT BUILT in
this wave.** Both lanes were dispatched (worktrees `wt-redwifi`,
`wt-redlan` on branches `lane/redwifi`, `lane/redlan`), but neither
lane's completion report was delivered to the coordinator — the
reports were removed upstream before delivery — so no work from
either lane was integrated, reviewed, or verified, and none of it is
counted here. The branches/worktrees are left exactly as they sit;
the rows remain "planned" tiles on the Red grid, named not-built:
Wi-Fi M81 (+M278, M408), M84 (+M207, M273, M452), M101 (+M191), M104
(+M163, M164, M274, M583), M125 (+M128, M129, M158, M159, M161,
M445), M132 (+M130, M131, M133), M436; Capture M90 (+M294, M279),
M91 (+M106, M581), M99 (+M295). LAN M35 (+M415), M82 (+M287, M370,
M435), M83, M149 (+M148, M150, M282, M283, M371, M439, M440, M441,
M602), M199 (+M196, M197, M198, M200, M422, M423, M424, M425), M202
(+M201, M203, M204, M205, M206, M420, M521), M426, M433, M459, M34.

## Updated accounting (same 370-row scheme)

| Area | Denominator | Sim-exercised | Built-unverified | Not-built | Blocked |
|---|---|---|---|---|---|
| Blue | 87 | 84 | 0 | 1 (M60, parked) | 2 (M75, M76) |
| Red | 157 | **86** (was 59) | 0 | **71** (was 98) | 0 |
| Tools/Platform | 98 | 77 | 7 | 12 | 2 (M36, M110) |
| Shell/Settings | 28 | 28 | 0 | 0 | 0 |
| **Total** | **370** | **275 (74.3%)** | **7** | **84** | **4** |

## Final gates (merged tree at 6e79854, coordinator-run, Dec 23, 2026)

| Gate | Result |
|---|---|
| CYD build `pio run -e cyd_2432s028` | **SUCCESS** — RAM 36.8% (120,464/327,680 B), Flash 72.1% (2,268,003/3,145,728 B) |
| Full-surface sim `sim_rounds.sh` | **fails=0** — 513 checks, 0 failures ×3 seeds; Walk-U/flood survived; visitation **93/93** registered screens (87 + 6 new BLE screens) |
| Regression `run_rounds.sh` | **20/20 rounds, fails=0** |
| BLE host suite (merged tree) | **PASS, 0 failures** |

## Bench package (flash-ready, supersedes the 301e67b package)

`~/workspace/esp32-firmware-project/bench/` rebuilt from final HEAD
`6e79854`: bootloader.bin (23,584 B), partitions.bin (huge_app,
3,072 B), firmware.bin (2,304,000 B, sha256
`80b9389f1177156e0b482b4ada8efb9ce2fa53682ad560a1d9620f4e8042b314`) —
all three verified byte-identical (cmp) to the build output. README +
checklist re-stamped with HEAD/date/sizes and state plainly that the
Wi-Fi and LAN Red families remain planned tiles in this build.

## Bench-owed additions from this wave

BLE on-device radio paths for all 27 rows (advertising floods, GATT
client ops + fuzzing against a real peer, HID peripheral pairing,
FindMy/clone advert airtime, M599 nRF24 transport, M497 jammer shield
detection) — none verified, none back-filled; see the bench checklist.

## Bench-owed (hardware — none of it verified, none back-filled)

Everything in WAVE-FINAL-COVERAGE §4 (18 checklist lines) plus this
wave's additions: LED physical output + pin→colour mapping (audit
item 19) + per-channel PWM brightness (HAL-owed); real NVS persistence
across reboot/reflash (all Settings entries, esp. M564/M518/M180);
every detector's real-radio half (Blue residuals); adapter-present
paths for CC1101/PN532/IR (Red RF/NFC/IR) incl. adapter detection
itself and the FPV derived-LE latch; sub-GHz/BLE/LAN real effects for
rows as built; LoRa radio half (Tools mesh rows); CAN transceiver
listen (M61/M93); real-LAN printer discovery (M98); WebUI socket task
over real Wi-Fi (M253); GPS fix source (M59/M86/M570 family).

## Bookkeeping correction — G10 (Dec 24, 2026, four-additions consolidation pass)

- **Matrix total is 673, not 671.** Lane 2 (Sentry) added rows **M672** (BLE pairing-attempt detector) and **M673** (live door-sensor trigger alerts), both BUILT on `lane/sentry-layer`; their full matrix row text lands with that lane's merge. Every Dec 24 statement of "671 rows" (including the Lane 9 scoreboard in `BUILD-LOG-2026-12-24.md`, corrected in the same pass) is superseded: **673 rows** is the total of record. The Dec 23 accounting in this doc (370 testable rows of the older scheme; 275/370) is a different denominator and is unchanged.
- **NAVIGATION-ASSIGNMENTS M16** now carries the same always-on-layer annotation as NAVIGATION-MODEL (G10b, same pass).

---

# Final-consolidation addendum — the 682-row accounting (Cleanup lane B, Dec 24, 2026)

**Supersedes the G10 correction above (673) and every earlier total-of-record
statement.** Consolidated tree: `lane/merge-staging @ 87ae705` (pio link
**RAM 37.8% / Flash 75.4%**; LVGL sim walk **645 checks, 0 failures**; every
host suite green — blue 148/0 · sentry 120/0 · partl 88/0 · partl_obs 51/0 ·
partm 738/0 · dashboard all passed · observation 48/0 · logstore 26/0 ·
tools 187/0 · led 79/0 · wifi_frames 21 OK · wifi_attacks_logic 61 OK ·
lan_attacks_logic 79 OK · ir_keys 64/0 · home_nav 157/0 · pos_census 38/0 ·
lighting 49/0 · fridge 45/0 · thermostat 110/0 · garage 94/0 ·
firstrun 108/0 · pack_signing 19/0 · four_connections 39/0). Counts below
are from readback of that tree + the consolidation suite evidence in
`BUILD-LOG-2026-12-24.md`, not from lane self-reports. **No blended
percentage is stated anywhere: each fraction names its own denominator.**

## Reconciliation of the 682 (auditable, sums exactly)

682 = **370** testable rows (Dec 23 scheme) + **243** deduped-into-winner
rows (no separate build; they inherit their winner's home and code) +
**11** dispositioned rows of the Dec 23 scheme (381-row denominator =
370 + 11, per WAVE-FINAL-COVERAGE) + **58** Dec 24 additions (M625–M682).

## The 370-row scheme, updated

| State | Count | Notes |
|---|---|---|
| Sim-exercised | **346 / 370** | 275 (Dec 23 final, above) + the **71 Red Wi-Fi/LAN rows** named not-built above, closed Dec 24 (`src/features/red/wifi_attacks.*`, `lan_attacks.*`, `redwifi_module.cpp`, `redlan_module.cpp` in tree; wifi_attacks_logic 61 OK, lan_attacks_logic 79 OK, wifi_frames 21 OK at consolidation) |
| Built-unverified | **7 / 370** | As recorded Dec 23: M103 (dry-run-only on CYD), M246 (JS runtime not installed — integration point only), M12 (sim proxy), M427/M533/M335/M560 (logic behind hardware gates) |
| Not-built | **13 / 370** | M60 parked + M366 decided-not-built + M489 + the 10 Tools/Platform board rows recorded Dec 23 (see design-only line below) |
| Blocked | **4 / 370** | M75, M76, M36, M110 — blockers below |

346 + 7 + 13 + 4 = 370. ✓

## The 58 Dec 24 additions (M625–M682)

| State | Count | Rows |
|---|---|---|
| Built + sim-exercised | **57 / 58** | M625–M628, M630–M634 (9, partl suites) · M635–M671 (37, partm 738/0) · M672–M673 (2, sentry 120/0) · **M674–M682 (9, code-built — each verified against the consolidated tree in this cleanup pass: M674 `src/features/blue/pos_census.*`, M675/M677 `src/features/lighting/`, M676/M678/M679 `src/features/fridge/`, M680/M681 `src/features/thermostat/`, M682 `src/features/garage/`, all wired through `src/features/home/` + shell search)** |
| Cut | **1 / 58** | M629 (below) |

Named sub-pieces honestly not built inside otherwise-built rows:
M639's crapto1 solver core (`kNeedsSolverCore` reported, not faked) and
M641's Loclass DES core (owed verbatim port, reported plainly) — see
`docs/PROVENANCE.md`. The rows' pipelines around those cores are built
and host-tested.

## Remaining categories (each row counted once, in exactly one list above)

- **Design-only / spec rows (not built): 11** — M489 (PC emulator/sim,
  planned, unchanged) + the 10 Tools/Platform board rows recorded as
  not-built in the Dec 23 accounting. No other whole matrix row is
  design-only after consolidation; M674–M682 left this category when
  they were code-built (their PARITY-MATRIX disposition cells are
  corrected in this pass).
- **Decided-not-built: 8 distinct rows** — the cut-with-reason set of 7
  (M13, M77, M78, M115, M116, M117, **M629** — Confidence Rule cut,
  docs-only basis) + **M366** (Joshua, Dec 24, 2026, 4:31 AM ET; its
  cartridge load layer stays as built). M629 is counted once.
- **Blocked: 4** — **M75 / M76** (ML spoof-scoring / on-device ML
  classification: blocked-oracle-gap — parked in the matrix pending the
  labeled dataset from Definition Updates; no oracle exists) ·
  **M36** (Shodan Companion Lookup: companion app unspecified) ·
  **M110** (RL-learned channel picker: feeds the ML R&D track, same
  dataset dependency — decision recorded in CURATED-FEATURES.md).
- **Parked: 1** — **M60** (Mesh sensing Phase 2, parked by spec).
- **Hardware-bench-owed (standing exception, not a row count):** the
  **18 checklist lines** of WAVE-FINAL-COVERAGE Lane 8 (§4) — **0/18
  run**, nothing back-filled from sim. Every built row's real-radio /
  real-sensor / adapter-present half rides this exception; it is the
  one standing remainder and it awaits the physical bench session.
