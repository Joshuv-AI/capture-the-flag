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
