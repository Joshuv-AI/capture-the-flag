# Feature Completeness Audit — Capture The Flag firmware

**Audit date:** Dec 23, 2026. **Method:** every feature named in any doc under
`repo/docs/` gets its own row (no lumping, per the project's own rule). Each row
was checked against four evidence points:

- **(a) Menu entry** — a tile in `repo/src/app/ui.cpp`, or a tile/screen in the
  design record (`repo/docs/screens/` screens 1–28; screens 1–6 in
  `docs/mockups.html`, 7–16 in `docs/mockups2.html`, 17–28 as individual PNGs).
- **(b) Detail screen** — a design mockup or an implemented screen one tap past
  the menu.
- **(c) Fields/controls** — the data fields and user controls explicitly listed
  in some doc or in `ui.cpp`.
- **(d) Status label** — the implementation status as labeled in the docs or in
  `ui.cpp` tile state strings ("working" / "planned"), quoted as found.

**"Complete on paper"** = all four present: menu entry (firmware or design),
a defined detail/next screen, fields/controls listed somewhere, and an honest
status label. It says nothing about code existing — that is the status column's
job.

**Totals: 100 features counted · 17 complete on paper · status labels honest
on 98 of 100 rows** (exceptions: Grid-Down lock-status conflict, ATM Wall
"searchable" claim — see Gaps).

---

## A. Locked improvement list & UI shell (SPEC-LOCKED.md)

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 1 | Branded boot splash / boot animation | Is the entry point — `ui.cpp build_splash()` | Screen 1 (Boot) | SPEC-LOCKED.md boot concept; text-decode effect named in UI-REEL-NOTES.md | Working (static placeholder) — `ui.cpp` comment admits text-decode is "a later pass" | Boot animation itself not implemented; placeholder only |
| 2 | Blue/Red mode pick home | `ui.cpp build_home()` — working | Screen 2 (Mode Pick) | SPEC-LOCKED.md (Blue top = defense, Red = offense) | Working (`ui.cpp`) | None on paper |
| 3 | Mayhem-style app grids | `ui.cpp` Blue/Red grids — working | Screens 5 (Red grid), 7 (Blue grid) | SPEC-LOCKED.md original #6 | Working (scaffold form, `ui.cpp`) | Firmware grids hold 6 Blue + 5 Red tiles vs. ~40 named features (see Gap list #2) |
| 4 | Dashboard (at-a-glance home) | None — `ui.cpp` home goes straight to grids | Screen 3 (Blue Dashboard "Know Your Normal") | CURATED-FEATURES.md #1; screen 3 | Planned (no firmware screen, no tile) | Designed (screen 3) but no firmware screen and no entry point |
| 5 | Live Detection Feed | `ui.cpp` Blue tile "Live Feed" — working | Screen 8 (Live Detection Feed) | `ui.cpp feed_poll_cb`: SSID, RSSI, channel, OPEN flag, count label | Working (`ui.cpp`) — Wi-Fi APs only | BLE/sub-GHz detections do not reach the feed yet (scan core is Wi-Fi only) |
| 6 | Tap-a-device detail view | None — feed rows in `ui.cpp` have no tap callback | Screen 4 (Tap-a-Device Detail) | SPEC-LOCKED.md #4: type, identifiers, signal, history | Planned | Designed but unimplemented; two other features (rows 27, 50) claim this screen as their home |
| 7 | Readable on-device logging | None | None dedicated (folded into screen 16) | SPEC-LOCKED.md #5 only | Planned | No log-viewer screen designed or built |
| 8 | Export to SD / phone | None | Screen 16 (Signed Logs + Export) | SPEC-LOCKED.md #6; CURATED-FEATURES.md #11 (CSV/KML) | Planned | No export flow in firmware; no export controls beyond screen 16 |
| 9 | Smart scan schedules (Wi-Fi/BLE radio time-sharing) | N/A (platform behavior) | None | SPEC-LOCKED.md #7 only — no numbers | Planned | No dwell times, duty split, or user controls defined anywhere |
| 10 | Fingerprinting quality (signature packs) | N/A (capability) | None | SPEC-LOCKED.md #8 category list; DOOR-SIGNATURES.md method for doors | Planned | Per-category field specs exist only for cameras and doors |
| 11 | False-positive filtering | N/A (capability) | None | SPEC-LOCKED.md #9 only | Planned | No thresholds or confidence-display UX defined (door confidence levels in DOOR-SIGNATURES.md are the only exception) |
| 12 | Dual-core split (scan core 0 / UI core 1) | N/A (platform) | None | SPEC-LOCKED.md #10; scaffold architecture | Working (scaffold) | None on paper |
| 13 | "Focused niche excellence" (improvement #11) | — | — | SPEC-LOCKED.md | Superseded — SPEC-LOCKED.md itself states the parity directive supersedes this framing | Goal statement, not a shippable feature; listed for completeness |

## B. Blue Team originals (CURATED-FEATURES.md, SPEC-LOCKED.md)

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 14 | Baseline Learning — "Know Your Normal" | `ui.cpp` Blue tile "Baseline" — planned | Screen 3 (dashboard is its face) | CURATED-FEATURES.md #1: change types (new persistent / missing / wrong-hour) | Planned (`ui.cpp`) | No baseline-management screen (train / reset / per-place baselines) designed Learning period (7 days AND ≥ 20 sessions), persistence/missing/wrong-hour thresholds, and per-place Train/Reset management DECIDED Dec 23, 2026 (Lane 6) in FUNCTIONAL-TEST-CASES.md FT-48 — oracle gap #9 closed; management screen still undesigned |
| 15 | CSI Room Sense | `ui.cpp` Blue tile "CSI Room Sense" — planned | Screen 10 (CSI Room Sense) | CURATED-FEATURES.md #2; ORIGINAL-CONTRIBUTIONS.md §B (ESPectre prior art) | Planned (`ui.cpp`) | Sensitivity / room-assignment controls not listed |
| 16 | Sentry Mode | `ui.cpp` Blue tile "Sentry" — planned | Screen 9 (Sentry Mode) | CURATED-FEATURES.md #3: duty-cycled scans, timestamped sighting log, watchlist-hit alert | Planned (`ui.cpp`) | Duty-cycle interval / power-budget settings fields not enumerated Duty cycle DECIDED Dec 23, 2026 (Lane 6): wake every 2 min, 10 s scan (per design screen 9) — see FUNCTIONAL-TEST-CASES.md FT-51/54, oracle gap #8 closed |
| 17 | Watchlist + follower detection | **None in `ui.cpp`** (absent from Blue grid); named in design Blue grid record (screen 7, `mockups2.html`) | Screen 13 (Watchlist / Follower Alert) | CURATED-FEATURES.md #3: star a fingerprint; same fingerprint across places/times = follower flag | Planned | Missing from the firmware Blue grid entirely |
| 18 | Locate Mode | `ui.cpp` Blue tile "Locate" — planned | Screen 6 (Locate Mode) | SPEC-LOCKED.md original #2; CURATED-FEATURES.md #4: RSSI homing meter + rising beep rate | Planned (`ui.cpp`) | None on paper |
| 19 | RING IT (command found tracker to play its sound) | None | None dedicated (sub-feature of screen 6) | CURATED-FEATURES.md inspired list — one line; MERGE-POOL.md | Planned | No control treatment; which tracker ecosystems it applies to is unspecified RING IT scope DECIDED Dec 23, 2026 (Lane 6): FindMy accessories + Tile only, control absent otherwise — see FUNCTIONAL-TEST-CASES.md FT-56, oracle gap #10 closed |
| 20 | Attack-Against-You Detection | **None in `ui.cpp`** (absent from Blue grid) | Screen 14 (Attack-Against-You) | CURATED-FEATURES.md #5: deauth flood, evil-twin SSID clone, BLE spam storm | Planned | Missing from the firmware Blue grid entirely |
| 21 | RF Jam Detect | None (inside row 20 per CURATED-FEATURES.md) | None dedicated | CURATED-FEATURES.md inspired list: sub-GHz carrier + broadband 2.4 GHz monitors (from MERGE-POOL.md HaleHound uniques) | Planned | No own screen; detection thresholds undefined |
| 22 | Guided Scenario Sweeps | **None in `ui.cpp`** (absent from Blue grid) | Screen 12 (Guided Scenario Sweep) | CURATED-FEATURES.md #6: Hotel/Airbnb, New Home, Car Check, Am I Being Followed; clean/not-clean verdict | Planned | Missing from firmware grid; per-scenario step lists not written |
| 23 | Privacy Checkup / probe-request self-check | None | None dedicated (inside screen 12 flow per CURATED-FEATURES.md #6) | CURATED-FEATURES.md #6 — one line ("here's what your own phone is announcing") | Planned | No own screen; output fields undefined |
| 24 | Spectrum View | `ui.cpp` Blue tile "Spectrum" — planned | Screen 11 (Spectrum View) | SPEC-LOCKED.md original #4; CURATED-FEATURES.md #7: 2.4 GHz channel waterfall + BLE activity strip | Planned (`ui.cpp`) | None on paper (fields thin but listed) |
| 25 | Recorder detection ("what in here is recording?") | None | None | CURATED-FEATURES.md inspired list — one line (AI voice recorders, smart speakers); MERGE-POOL.md SquachWatch uniques | Planned | One sentence is the entire spec: no fields, no screen |
| 26 | Pentest-hardware detection | None | None | CURATED-FEATURES.md inspired list — one line; MERGE-POOL.md (Flipper Zero / Pwnagotchi / Pineapple as alert type) | Planned | One sentence is the entire spec: no fields, no screen |
| 27 | Passive exploitability verdicts (device detail element) | N/A (element of row 6) | Claimed home: screen 4 (CURATED-FEATURES.md: "in the device detail view") | CURATED-FEATURES.md inspired list (KARR pattern: fingerprint → known-vuln verdict, zero transmission) | Planned | No field block for the verdict appears in screen 4's design record; no verdict data model |

## C. Red Team originals & camera lane (CURATED-FEATURES.md, CAMERA-CENSUS.md)

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 28 | Hold-to-confirm execution | `ui.cpp` — working (demo button on Red screen) | Screen 15 (Hold-to-Confirm) | UI-REEL-NOTES.md; `ui.cpp hold_confirm_create` (1,200 ms hold, drains on release) | Working (mechanism) — the demo action behind it is an admitted stub (`ui.cpp red_demo_confirmed`) | No real Red action is wired behind it yet |
| 29 | Overwatch Mode | `ui.cpp` Red tile "Overwatch" — planned | **None — no screen among 1–28** | CURATED-FEATURES.md #8: witness log of who noticed/reacted/changed | Planned (`ui.cpp`) | Only locked Red original with no design screen at all |
| 30 | ATM Malware Wall | `ui.cpp` Red tile "ATM Wall" — working | Screen 17 + implemented profile msgbox (`ui.cpp atm_family_cb`) | ATM-MALWARE-WALL.md: name, variants, first-seen, behavior tags, profile; data pack = 18 families (`data/atm_malware_wall.json`) | Working v1 (ATM-MALWARE-WALL.md "built") | Doc calls it "searchable" but `ui.cpp` has list + tap only — no search control exists |
| 31 | Camera Census | `ui.cpp` Red tile "Camera Census" — planned | Screens 18 (Census), 23 (Camera Detail) | CAMERA-CENSUS.md step 1: IP/MAC, make, model, hardware ID, firmware, ONVIF URL, stream paths, auth state | Core built — WS-Discovery probe/parser host-tested (CAMERA-CENSUS.md); `ui.cpp` tile honestly says "planned" | UDP network runner + RTSP prober not built (doc states this) |
| 32 | Camera Posture Check | Sub-screen of Census (no own tile) | Screen 19 (Camera Posture) | CAMERA-CENSUS.md step 2: unauth RTSP, ONVIF anonymous, default creds, stale firmware, UPnP, P2P relay; A–F grade | Planned (CAMERA-CENSUS.md flow) | Posture engine not built. **A–F grade rubric DECIDED Dec 23, 2026 (Lane 6): severity table + deterministic ladder in CAMERA-CENSUS.md, "Posture grade rubric" — oracle gap #1 closed** |
| 33 | Blind Spot Test | None (button on screen 23) | Button only — no results screen | CAMERA-CENSUS.md step 3: seconds of blindness, local-buffer verdict, alert verdict | Planned | No results/report screen designed "Brief" = 10 s link drop and a results screen (screen-19 pattern, three verdict rows) DECIDED Dec 23, 2026 (Lane 6) in FUNCTIONAL-TEST-CASES.md FT-37 — oracle gap #14 closed; screen still undesigned/unbuilt |
| 34 | NVR/DVR Audit | None | None | CURATED-FEATURES.md #15 — one line (ONVIF profile checks, recording-gap detection, time drift, retention) | Planned | One sentence in CURATED-FEATURES.md is the entire spec; no doc, no screen |
| 35 | Pocket Shodan (LAN census) | None | None | CURATED-FEATURES.md #12 — one paragraph (ports, banners, device classification, exportable report) | Planned | No doc, no screen, no field list beyond the paragraph |
| 36 | Shodan Companion Lookup | Phone-side (N/A on device) | None | CURATED-FEATURES.md #16 (user's own Shodan key, public-IP exposure view) | Parked — honestly labeled (CURATED-FEATURES.md) | Companion app itself unspecified |
| 37 | FPV Watch | `ui.cpp` Red tile "FPV Watch" — working, gated on `BOARD_HAS_FPV_RX` | Screen 20 (FPV Watch) + implemented screen (`ui.cpp build_fpv`) | FPV-WATCH.md: 40-ch grid, 3 alert tiers, band/channel/freq/RSSI/trend fields | Working — driver + sweep + UI built, compile-verified; bench verification owed and labeled as such (FPV-WATCH.md) | Walk-the-signal proximity view (FPV-WATCH.md §3) has no design screen and no `ui.cpp` screen — firmware shows status + bar + list only Proximity-view contents, Tier-2 cadence numbers, and the off-grid "AV sender / unknown video" UI path DECIDED Dec 23, 2026 (Lane 6) in FUNCTIONAL-TEST-CASES.md FT-47 — oracle gap #7 closed; view still unbuilt |

## D. Grid-Down Suite (GRID-DOWN.md)

**Status conflict affecting all rows in this section:** GRID-DOWN.md's own
header says "proposed Dec 23, 2026… **not yet locked**," while
CURATED-FEATURES.md and SPEC-LOCKED.md both record the suite as **LOCKED
Dec 23, 2026**. The design doc's header is stale relative to the two spec
files.

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 38 | Grid-Down suite hub | **None in `ui.cpp`** (no Grid-Down screen exists in firmware) | Screen 21 (Grid-Down hub) | GRID-DOWN.md suite structure | Locked per CURATED-FEATURES.md / SPEC-LOCKED.md; "not yet locked" per GRID-DOWN.md (conflict, above) | No firmware entry point at all |
| 39 | Outage Sentinel | None (row on screen 21) | Screen 24 (Outage Event detail) | GRID-DOWN.md §1: collapse % inside 60 s, collapse/recovery order log, local + LoRa alert paths | Planned | No settings screen (threshold/window not user-facing) Collapse threshold (≥ 50% of infrastructure in 60 s), trend confirmation (+30 s re-scan), and the infrastructure definition DECIDED Dec 23, 2026 (Lane 6) in FUNCTIONAL-TEST-CASES.md FT-61/62 — oracle gap #4 closed |
| 40 | Emergency Radio | None (row on screen 21) | None past the hub row | GRID-DOWN.md §2: AM/FM/SW/NOAA bands, 7 NOAA presets, RDS, signal meter | Planned | No tuner detail screen — no frequency/preset/meter UI designed |
| 41 | Radiation Monitor | None (row on screen 21) | None past the hub row | GRID-DOWN.md §3: CPM, µSv/h estimate, dose log, threshold alarms | Planned | No detail screen |
| 42 | Air Watch | None (row on screen 21) | None past the hub row | GRID-DOWN.md §4: PMS5003 particulate + CO, trend alarms | Planned | No detail screen; alarm thresholds not enumerated |
| 43 | Beacon & Check-In | None (row on screen 21) | None past the hub row | GRID-DOWN.md §5: packet fields (callsign, GPS coords, status code, battery); check-in schedule; missed-check-in alert; SOS strobe/tone | Planned | No detail screen; check-in interval / missed-window controls undefined |
| 44 | GPS Jam/Spoof Watch | None (row on screen 21) | None past the hub row | GRID-DOWN.md §6: loss-of-lock, satellite-count collapse, position teleport, clock-vs-RTC anomaly | Planned | No detail screen |
| 45 | Offline Reference | None (row on screen 21) | None past the hub row | GRID-DOWN.md §7: first aid, water, shelter, radio procedure, checklists on SD | Planned | No reader screen; content list not itemized |

## E. Echo Guard & ESM (ECHO-GUARD.md, ESM-DAUGHTERBOARD.md)

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 46 | Echo Guard hub | **None in `ui.cpp`** | Screen 22 (Echo Guard) | ECHO-GUARD.md structure | Planned (locked feature, ECHO-GUARD.md) | No firmware entry point |
| 47 | Mesh Anti-Replay | N/A (protocol) | None | ECHO-GUARD.md §1: monotonic counters + timestamp acceptance window; replay dropped + logged as event | Planned | No user-visible surface defined (no replay-event log view) |
| 48 | Meaconing Guard | None | None dedicated | ECHO-GUARD.md §2: identical sat power/delay, clock discontinuities, position-vs-RF-baseline; any 2 of 3 = suspected | Planned | "Position untrusted" flag's UI treatment undefined |
| 49 | Replay Watch | None (row on screen 22) | Screen 25 (Replay Detail) | ECHO-GUARD.md §3: bit-identical static frame; same frame twice in window; plain-language fix | Planned | Enrollment flow for fingerprinting "legitimate" signals is undefined Enrollment flow, 60 s window, and ±15 dB geometry tolerances DECIDED Dec 23, 2026 (Lane 6) in FUNCTIONAL-TEST-CASES.md FT-58/59 — oracle gap #11 closed (supersedes the "undefined" note in this cell) |
| 50 | Signal Integrity score | Element of device detail view (row 6) | None dedicated | ECHO-GUARD.md §4: word + reason, from frame history / geometry / timing | Planned | No field mock in any screen record |
| 51 | EW intel entries (definition packs) | None (rides intel library) | None | ECHO-GUARD.md §5: DRFM concepts; ECCM topics (frequency agility, PRI jitter, sidelobe blanking) | Planned | No entries written; no library screen beyond the ATM Wall pattern |
| 52 | Replay Lab (Red pair to Echo Guard) | None (button on screen 25) | None dedicated | ECHO-GUARD.md pair section: own inventoried devices + own mesh only, inventory confirmation + hold-to-confirm | Planned | No own screen; test-case list undefined |
| 53 | ESM Daughterboard (receive-only FPGA front end) | N/A (hardware) | None | ESM-DAUGHTERBOARD.md: pulse descriptor words (time of arrival, pulse width, frequency estimate, amplitude) | Specced (ESM-DAUGHTERBOARD.md) — hardware design only, no board built | Its three analytics (PRI analysis, emitter-library matching, RF-level replay analytics) have no screens designed |

## F. Door Census & Posture (DOOR-CENSUS.md, DOOR-SIGNATURES.md)

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 54 | Door Census | **None in `ui.cpp`** (no tile); screen 26 is the feature's own screen | Screen 26 (Door Census) | DOOR-CENSUS.md: class table (7 door classes) + per-door record (class, make/model, radios/channels, MAC/BLE/Zigbee IDs, RSSI, first/last seen); DOOR-SIGNATURES.md brand matrix | Planned (locked feature, DOOR-CENSUS.md) | No firmware entry; signature matrix is research data, not yet a shipped pack (verification protocol in DOOR-SIGNATURES.md unrun — fixtures not yet captured) |
| 55 | Door Posture | Sub-screen of Census (tap a door, screens 27/28) | Screens 27 (Lock Detail), 28 (Doorbell Detail) | DOOR-CENSUS.md: link encryption, auth demanded, fob rolling/static, firmware currency, known-vuln verdicts, doorbell stream checks | Planned | **Grade rubric DECIDED Dec 23, 2026 (Lane 6): doors share the camera ladder with door-specific severities in DOOR-CENSUS.md, "Door Posture grade rubric"; hubbed-door presentation also decided there — oracle gap #2 closed** |
| 56 | Threshold Lab (Red pair to Door Census) | Buttons on screens 27/28 | None dedicated | DOOR-CENSUS.md: unauthenticated connection, unauthenticated read, state-change without pairing; refusal = pass, logged as evidence | Planned | No results screen; probe set not itemized beyond the three attempts named |

## G. Platform & inspired originals (CURATED-FEATURES.md, MERGE-POOL.md)

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 57 | Definition Updates | **None — no Settings screen exists anywhere** | None | CURATED-FEATURES.md #10: signed, versioned packs; Wi-Fi/USB delivery; community submissions | Planned | The project's stated adoption engine has zero designed UI: no update screen, no version display, no channel controls **Behavior DECIDED Dec 23, 2026 (Lane 6): Settings → S1 Updates flow, per-pack version display, failure and rollback behavior defined in FUNCTIONAL-TEST-CASES.md FT-75 — oracle gap #3 closed; the screen itself is still undesigned/unbuilt** |
| 58 | Signed plain-language reporting | None | Screen 16 (Signed Logs + Export) | CURATED-FEATURES.md #11: Ed25519-signed logs, plain-language companion, GPS tags, CSV/KML | Planned | Report template / field list not specified beyond formats **Report template + no-GPS export behavior + signing-key identity DECIDED Dec 23, 2026 (Lane 6) in FUNCTIONAL-TEST-CASES.md FT-71/74 — oracle gap #13 closed** |
| 59 | GPS-tagged logs | Element of row 58 | Implied on screen 16 | SPEC-LOCKED.md original #5; ADAPTERS.md GPS row (geo-tagged locks/logs) | Planned | No GPS status/acquisition UI defined |
| 60 | Mesh sensing (Phase 2) | None | None | CURATED-FEATURES.md #12: ESP-NOW pooling, split radio duties, combined-RSSI localization, FTM between own nodes | Planned — Phase 2, honestly labeled (CURATED-FEATURES.md) | No screens (acceptable for Phase 2; noted, not counted against design) |
| 61 | Car Mode (listen-only CAN) | None | None | CURATED-FEATURES.md #13; ADAPTERS.md CAN row: unknown-module + telematics-chatter detection, never writes | Planned, module-gated | No screen; detection fields/controls not enumerated |
| 62 | Duress PIN | None (would live on a lock/PIN screen — none exists) | None | CURATED-FEATURES.md inspired list; MERGE-POOL.md: second PIN silently wipes sensitive data, reboots dark | Planned | A security feature with no designed surface at all: no PIN-entry, arming, or confirmation UI |
| 63 | UPDATE SQUAD (fleet-propagated OTA) | N/A | None | CURATED-FEATURES.md + MERGE-POOL.md — one line (feeds Mesh Phase 2) | Planned | Undefined beyond one line |
| 64 | LoRaWAN operator ID | None | None | MERGE-POOL.md (NetID registry attribution); ADAPTERS.md LoRa §4 | Planned | No screen or fields |
| 65 | Meshtastic client / node mode | None | None | CURATED-FEATURES.md inspired list (parked); ADAPTERS.md LoRa §2 | Parked — honestly labeled | — |
| 66 | SATCOM Tracker (Tools) | **None in `ui.cpp` or the design grids yet** — home RECORDED Dec 23, 2026 (Lane 6): Tools → Intel Library, Tile (NAVIGATION-MODEL.md §6 decision record; NAVIGATION-ASSIGNMENTS.md M66) | None | CURATED-FEATURES.md inspired list — one line (offline satellite passes); MERGE-POOL.md (TLE computation) | Planned | Home is decided (Joshua can veto); the Tools/T3 screens themselves still have no design |
| 67 | On-device NTLMv2 cracker (Tools) | None in `ui.cpp` or the design grids yet — home RECORDED Dec 23, 2026 (Lane 6): Tools → Intel Library, Tile (NAVIGATION-MODEL.md §6 decision record; NAVIGATION-ASSIGNMENTS.md M67) | None | CURATED-FEATURES.md inspired list — one line | Planned | Same status as row 66: home decided, Tools/T3 screens undesigned |
| 68 | WiFi Dead Drop | None in `ui.cpp` or the design grids yet — home RECORDED Dec 23, 2026 (Lane 6): Tools → Intel Library, Tile (NAVIGATION-MODEL.md §6 decision record; NAVIGATION-ASSIGNMENTS.md M68) | None | CURATED-FEATURES.md inspired list — one line; MERGE-POOL.md (hosted anonymous message board) | Planned | One line total spec; home decided, screen undesigned |
| 69 | USB peripheral vetting (BadUSB Hunter) | None | None | CURATED-FEATURES.md inspired list — one line (S3 OTG boards only); MERGE-POOL.md NEMO uniques | Planned | No screen; vetting verdict fields undefined |
| 70 | BLE GATT honeypot clone (Red) | None | None | CURATED-FEATURES.md inspired list — one line; MERGE-POOL.md HaleHound uniques | Planned (inspiration only, per proprietary rule) | One line total spec |
| 71 | SkeletonKey GATT fuzzing (Red) | None | None | CURATED-FEATURES.md inspired list; MERGE-POOL.md HaleHound uniques | Planned (inspiration only) | One line total spec |
| 72 | Remote-ID spoofing (Red) | None | None | CURATED-FEATURES.md inspired list — one line; MERGE-POOL.md | Planned (inspiration only) | One line total spec |
| 73 | BLE spam-flood Hunter | None | None | MERGE-POOL.md only (NEMO "one borderline" unique) | Noted in MERGE-POOL.md; **not adopted in CURATED-FEATURES.md** | Adoption decision unrecorded |

## H. Parked / R&D / cut — honesty check (CURATED-FEATURES.md)

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 74 | ESP32-C5 5 GHz + Thread/Zigbee detection | None | None | CURATED-FEATURES.md PARKED; ADAPTERS.md Zigbee section (smart-home census fields, network mapping: PAN IDs, coordinator/routers/end devices) | Parked — honestly labeled; best-defined parked item | Blocked on the ~10-board list (stated in CURATED-FEATURES.md) |
| 75 | ML spoof-scoring | None | None | CURATED-FEATURES.md PARKED (R&D track) | R&D — honestly labeled | Waits on labeled dataset from Definition Updates (stated) |
| 76 | On-device ML device classification | None | None | CURATED-FEATURES.md CUT section (moved to R&D) | R&D — honestly labeled | Same dataset dependency as row 75 |
| 77 | CSI vitals / pose claims | — | — | CURATED-FEATURES.md CUT, with reason (host-grade claims) | Cut — honestly labeled | None (correctly excluded) |
| 78 | Standalone FTM ranging | — | — | CURATED-FEATURES.md CUT; SPEC-LOCKED.md correction (S2/C3/S3 + cooperating responders only) | Cut as a feature; internal mesh technique — honestly labeled | None |
| 79 | SDR / radar / companion-hardware ideas | — | — | CURATED-FEATURES.md CUT | Cut — honestly labeled | None |

## I. Parity union & merge-pool named features (SPEC-LOCKED.md parity directive, MERGE-POOL.md)

Row 80 is the union itself; rows 81–100 are the features **individually named**
in MERGE-POOL.md's verification/uniqueness results. None of rows 81–100 has a
menu entry, a design screen, or a field spec in this repo — they exist as
names in the pool inventory only, because the comparison matrix that would
absorb them has not been built.

| # | Feature | Menu entry | Detail screen | Fields/controls defined | Status label | Gap |
|---|---|---|---|---|---|---|
| 80 | **Parity union (every incumbent feature, by name)** | Single `ui.cpp` Red tile "Parity tools" — planned; no Blue-side equivalent | Design grids (screens 5, 7) show intent only | SPEC-LOCKED.md parity directive; MERGE-POOL.md pool list | Planned | **The repo-by-repo feature comparison matrix does not exist** — SPEC-LOCKED.md's own Status section lists building it as still open. Per the project's no-lumping rule, every incumbent feature not named in the matrix is currently unaccounted |
| 81 | Karma attack (Evil-M5Project) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 82 | Responder / NTLM sniffing (Evil-M5Project) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 83 | SMB explorer (Evil-M5Project) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 84 | WEP / WPA3 attack set (Evil-M5Project) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 85 | CSI Radar + CSI-Beacon (Evil-M5Project) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Overlaps row 15 (CSI Room Sense); dedupe decision unrecorded (MERGE-POOL.md notes the nuance, CURATED-FEATURES.md does not resolve it) |
| 86 | Wardriving master/slave rig + offline-map wardriving (Evil-M5Project) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 87 | FindMy advertiser (Evil-M5Project) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 88 | EvilChatMesh LoRa chat (Evil-M5Project) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 89 | NRF24 128-channel spectrum (ESP32-DIV) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 90 | PCAP-to-SD packet monitor (ESP32-DIV) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 91 | PMKID / handshake capture components (risinek) | None | None | MERGE-POOL.md name only | Pool: ADD as component source (verified) | Awaiting parity matrix |
| 92 | Node/Core clustering (ESP32 Dual Band Wardriver) | None | None | MERGE-POOL.md name only | Pool: ADD; license to confirm (MERGE-POOL.md) | Overlaps row 60 (Mesh); relationship unrecorded |
| 93 | KARR passive car-alarm verdict (HaleHound) | None | None | MERGE-POOL.md uniqueness description | Inspiration only (proprietary source) | Generalized into row 27 in CURATED-FEATURES.md; KARR-as-named-feature adoption unrecorded |
| 94 | VALHALLA posture gate (HaleHound) | None | None | MERGE-POOL.md uniqueness description | Inspiration only | CURATED-FEATURES.md says it "validates our hold-to-confirm direction" — adoption as its own feature unrecorded |
| 95 | SNEAK calibration game (SquachWatch) | None | None | MERGE-POOL.md name only | Pool: MERGE (GPL-3.0) | Adoption decision unrecorded anywhere |
| 96 | NEWSROOM mode + retro-OS alert skins (SquachWatch) | None | None | MERGE-POOL.md name only | Pool: MERGE (GPL-3.0) | Adoption decision unrecorded anywhere |
| 97 | SquachMesh (SquachWatch) | None | None | MERGE-POOL.md name only | Pool: MERGE (GPL-3.0) | Overlaps row 60 (Mesh sensing); dedupe decision unrecorded |
| 98 | Printer discovery + raw print jobs (POSEIDON) | None | None | MERGE-POOL.md uniqueness list | Inspiration only (license unperfected) | Named in MERGE-POOL.md but absent from CURATED-FEATURES.md's inspired list — adoption unrecorded |
| 99 | Wireshark-over-serial live capture (Minino) | None | None | MERGE-POOL.md name only | Pool: ADD (verified) | Awaiting parity matrix |
| 100 | Pwngrid peer detection (Minigotchi) | None | None | MERGE-POOL.md (unique bit of Minigotchi) | Pool: REFERENCE | Awaiting parity matrix |

---

## Gaps to close — ordered by visibility to an expert user

1. **The parity comparison matrix does not exist (row 80).** The project's
   founding promise is "migrate and lose zero features," and SPEC-LOCKED.md's
   own rule says a feature not in the matrix is a feature failed. An expert
   user coming from Bruce or Marauder will ask where a specific tool is;
   today there is no document that can answer by name. Rows 81–100 are the
   individually-named pool features already waiting for it.
2. **The firmware grids omit most locked features (rows 17, 20, 22, 38, 46,
   54, and all of Grid-Down/Echo Guard/Doors).** `ui.cpp` shows 6 Blue tiles
   and 5 Red tiles. Watchlist, Attack-Against-You, and Guided Sweeps have
   design screens but no tile even labeled "planned"; Echo Guard, Door
   Census, and the entire Grid-Down suite have no firmware entry point at
   all. Anyone who flashes the current build sees a nearly empty product
   next to a spec that names ~40 user-facing features.
3. **Definition Updates has no UI anywhere (row 57).** No Settings screen
   exists in `ui.cpp` or in any of the 28 design screens — yet signed,
   versioned signature updates are the stated adoption engine, and three
   other features (ATM Wall refresh, EW intel, door signatures) depend on
   it. An expert's first question — "how do I update signatures / what
   version am I on?" — has no designed answer.
4. **Overwatch Mode has no design screen (row 29).** It is a headline Red
   original, has a firmware tile, and is the only locked feature with zero
   mockups. Its witness log — the actual deliverable — is undesigned.
5. **Five of seven Grid-Down members are a single row on screen 21 (rows
   40–45).** Emergency Radio is the worst: a radio audience expects a tuner
   screen (frequency, presets, signal meter, RDS) and none exists. Beacon
   & Check-In likewise has defined packet fields but no screen to compose
   or send one from.
6. **There is no Tools section built, but the three features assigned to
   it now have recorded homes (rows 66–68).** SATCOM Tracker, the NTLMv2
   cracker, and WiFi Dead Drop were specified as "Tools section" features
   in CURATED-FEATURES.md with the section itself undecided; **Dec 23,
   2026 (Lane 6) their homes were recorded as decisions: all three →
   Tools → Intel Library, Tile** (NAVIGATION-MODEL.md §6 + 
   NAVIGATION-ASSIGNMENTS.md M66–M68; Joshua can veto). What remains open
   is only that no Tools grid/screen exists in the firmware or the design
   record — a design/build debt, not an undecided placement.
7. **ATM Wall's doc claims a control the UI doesn't have (row 30).**
   ATM-MALWARE-WALL.md describes a "searchable" library; `ui.cpp` implements
   list + tap with no search field. Small, and exactly the kind of
   claim-vs-build mismatch an expert notices in the first minute.
8. **FPV Watch's proximity view is designed in prose only (row 37).**
   FPV-WATCH.md §3 specifies walk-the-signal as the core field interaction;
   neither a design screen nor the firmware implements it (status + bar +
   list only).
9. **Duress PIN has no designed surface (row 62).** A silent-wipe security
   feature with no PIN-entry, arming, or confirmation screens designed —
   the highest-stakes UI in the product is the least designed.
10. **The three Red self-tests have no results screens (rows 33, 52, 56).**
    Blind Spot Test, Replay Lab, and Threshold Lab each produce a verdict
    that is their entire deliverable; all three lack a designed results/
    report screen (Blind Spot has only a button on screen 23; Threshold
    Lab only buttons on screens 27/28).
11. **GRID-DOWN.md's status header contradicts the spec (section D note).**
    "Proposed… not yet locked" in GRID-DOWN.md vs. LOCKED in both
    CURATED-FEATURES.md and SPEC-LOCKED.md. Anyone reading the design doc
    first gets the wrong lock state for seven features.
12. **Six features are one sentence deep (rows 25, 26, 34, 35, 70, 71, 72).**
    Recorder detection, pentest-hardware detection, NVR/DVR Audit, Pocket
    Shodan, GATT honeypot, GATT fuzzing, and Remote-ID spoofing have no
    field lists, no screens, and no design docs — a name and a clause each.
13. **Adoption decisions unrecorded for pool uniques (rows 73, 85, 92–98).**
    SNEAK, NEWSROOM skins, SquachMesh (vs. our Mesh), Node/Core clustering
    (vs. our Mesh), CSI Radar (vs. CSI Room Sense), VALHALLA, KARR-as-named,
    printer jobs, and the BLE spam-flood Hunter are named in MERGE-POOL.md
    with no keep/drop/dedupe decision in CURATED-FEATURES.md — the
    simplicity directive's dedupe pass hasn't been recorded for them.
14. **Screen 4 (device detail) is overloaded with unrecorded claims (rows
    6, 27, 50).** Tap-a-device detail, passive exploitability verdicts, and
    the Signal Integrity score all name this screen as home; no field-level
    design for the two verdict features exists in its record.
15. **Two platform capabilities have no parameters an expert can inspect
    (rows 9, 11).** Scan scheduling and false-positive filtering are
    invisible behaviors with no defined settings, thresholds, or status
    readouts — the first things a technical user looks for in Settings
    (which also doesn't exist; see #3).

## What is genuinely complete on paper (17)

Mode pick home (2) · App grids (3) · Live Detection Feed (5) · Baseline
Learning (14) · CSI Room Sense (15) · Sentry Mode (16) · Locate Mode (18) ·
Spectrum View (24) · Hold-to-confirm (28) · ATM Malware Wall (30) · Camera
Census (31) · Camera Posture Check (32) · FPV Watch (37) · Outage Sentinel
(39) · Replay Watch (49) · Door Census (54) · Door Posture (55).

Each has a menu entry in firmware or design, a defined next screen,
fields/controls listed in a doc, and an honest status label. Of these, only
four are labeled working in any form — Live Feed (5), Hold-to-confirm (28),
ATM Wall (30), FPV Watch (37) — plus the UI shell rows (1–3, 12). Everything
else complete-on-paper is still planned or core-only, and the docs say so.

---

## Post-audit addendum (Dec 23, 2026, overnight finalization)

Gap #2 (firmware grids omit locked features) partially closed the same
night: `ui.cpp` Blue grid gained planned tiles for Watchlist,
Attack-Against-You, Guided Sweeps, Echo Guard, Door Census, and
Grid-Down; Red grid gained Replay Lab (planned). Grids now scroll
vertically. Tiles are honestly labeled "planned" with no action — the
features themselves remain unimplemented, so the audit rows' status
labels stand; only the missing-menu-entry gap is closed. Gap #7
(ATM Wall "searchable" claim) and gap #11 (GRID-DOWN lock status) were
corrected in their docs the same night. All other gaps remain open as
listed.

---

## Wave-final reconciliation (Dec 23, 2026, WAVE-FINAL gate lane)

**This addendum supersedes the Status label column of every row above
where they differ.** The full per-row accounting (381 assignment rows,
§2 states, gate evidence) is `docs/WAVE-FINAL-COVERAGE.md`. Headline
**(wave-final state, Dec 23, 2026 — superseded as the current figure
by the correction addendum at the end of this document)**:
**83/370 testable rows sim-exercised**; CYD build SUCCESS (RAM 34.3% /
Flash 69.8%); sim gate PASS (256 Phase-A checks ×3 seeds, 0 failures);
regression 20/20 rounds, 0 fails. **Nothing is hardware-verified —
every screen and radio path remains bench-owed.**

Updated status labels for this audit's rows (audit row # → wave-final
state; "sim-exercised" is the only state that may read "working"):

- **Now working (sim-exercised):** #1 boot animation (real animation,
  tap-skip verified in sim; smoothness on the real panel bench-owed) ·
  #4 Dashboard (built, S8) · #5 Live Feed (Wi-Fi + BLE + gated sub-GHz
  producers; real radios bench-owed) · #6 tap-a-device detail (S9,
  renders #27 verdicts, #50 Signal Integrity in honest unscored state,
  OUI ID #108-class data) · #7 log viewer (S40) · #8 export flow (S41,
  verified-write result shown) · #9 smart scan schedules (dwell/duty
  numbers defined and implemented) · #10 fingerprint packs (six
  classes incl. composite; cameras/doors field specs landed) · #11
  false-positive filtering (thresholds defined; confidence rendered) ·
  #14 Baseline · #15 CSI Room Sense · #16 Sentry · #17 Watchlist ·
  #18 Locate · #20 Attack-Against-You · #22 Guided Sweeps (+ #23
  Privacy Checkup step) · #24 Spectrum · #28 hold-to-confirm (wired to
  real actions: Camera Census gates) · #29 Overwatch (screen S32 +
  witness log built; its Red **grid tile still reads "planned" and is
  inert** — named debt in WAVE-FINAL-COVERAGE §5) · #30 ATM Wall ·
  #31 Camera Census (network runner built; real-LAN bench-owed) ·
  #32 Camera Posture (engine + Lane 6 rubric; host-tested) · #33 Blind
  Spot Test (logic + S33 results screen) · #37 FPV Watch (unchanged:
  working, bench-owed) · #38 Grid-Down hub + #39 Outage Sentinel +
  #40 Emergency Radio tuner (S37) + #43 Beacon compose (S38) + #41/#42/
  #44 member screens (S39a–d) — **hub duplication debt**: Lane 2's hub
  and Lane 5's shell member screens are two paths, dedupe decision
  open · #46 Echo Guard hub + #47 Mesh Anti-Replay + #48 Meaconing
  Guard + #49 Replay Watch + #52 Replay Lab (logic + S34 screen; Red
  grid tile still "planned"/inert — named debt) · #54 Door Census +
  #55 Door Posture + #56 Threshold Lab (logic + S35 screen) · #57
  Definition Updates UI (S31, FT-75 bad-pack rejection sim-verified) ·
  #58 Signed reporting (Ed25519, host-tested) · #62 Duress PIN (S36,
  sim-verified incl. silent wipe → dark reboot) · #66 SATCOM Tracker ·
  #67 NTLMv2 cracker · #68 WiFi Dead Drop (all three built in the
  Tools Intel Library screens) · M471 Status light — the semantic
  LED colour language (SPEC-LOCKED) is implemented as the LED
  service (`src/features/led/`): every spec binding host-tested
  (tests/host/test_led.cpp, 79 checks), LED Legend + LED Test
  Settings screens sim-verified (A228–A239); physical pin→colour
  verification is bench-owed (board-header config, audit item 19).
- **Built-unverified (code/screen exists, no sim assertion yet):**
  #19 RING IT (inside Locate; per-ecosystem treatment unasserted) ·
  #50 Signal Integrity (renders honest unscored state; scoring not
  asserted) · #59 GPS-tagged logs · #63 UPDATE SQUAD (state shown on
  the Updates screen; fleet propagation not built) · Settings entries
  M63/M96/M165/M167/M168/M177/M179/M180/M224/M347/M355/M384/M471/
  M477/M518/M535/M564/M610 (group screens render them; per-entry
  persistence unasserted; NVS-across-reboot bench-owed).
- **Still planned / not built (labels stand as audited):** #21 RF Jam
  Detect has no separate screen (its detection lives inside #20's
  family per the assignments; the standalone row remains unbuilt) ·
  #25 Recorder detection · #26 Pentest-hardware detection (both now
  named Red/Blue assignment rows M25/M26 — not built) · #34 NVR/DVR
  Audit · #35 Pocket Shodan · #45 Offline Reference reader (member
  screen exists in the Grid-Down shell set; reference content/reader
  not built) · #51 EW intel entries ship only as starter content in
  the Intel Library (full packs ride #57) · #53 ESM Daughterboard
  (hardware-track, dispositioned) · #60 Mesh sensing (Phase 2) ·
  #61 Car Mode · #64 LoRaWAN operator ID · #65 Meshtastic (parked
  label stands) · #69 BadUSB Hunter · #70/#71/#72 (Red flow-steps of
  unbuilt parents) · #73 BLE spam-flood Hunter — **label corrected**:
  adopted and built as a detector inside #20 (M73, `attack.cpp`); the
  MERGE-POOL "not adopted" note is stale · #80–#100 parity-union rows:
  the parity matrix now exists (`PARITY-MATRIX.md`,
  `NAVIGATION-ASSIGNMENTS.md` — gap #1 closed as a document), but of
  the individually named rows only the Camera/ATM/FPV cluster is
  built; the rest remain **not built**, enumerated row-by-row in
  WAVE-FINAL-COVERAGE Lane 3/Lane 4 lists.
- **Parked/R&D/cut rows (#74–#79): labels stand**, except #74's
  blocker note: the C5/C6 board envs now exist as config-only
  (Lane 7); the detection features themselves remain parked/not built.

---

## Lane 4 residual addendum (Dec 23, 2026, lane/tools2)

New logic module `src/features/tools/tools_residual.{h,cpp}` + 13
screens + 32 FEATURE_GRID_TOOLS tiles in `tools_module.cpp`
(stale "no Tools grid" header fixed — wave-final debt #7 closed).
Host evidence: `tests/host/run_tools_tests.sh` **187 checks, 0
failures** (was 124). Sim assertions A228-A251 added for the new
screens/tiles.

**Closed by this lane (logic + screen + tile, sim-asserted where the
screen exists):** M61 Car Mode, M65 Meshtastic, M69 BadUSB Hunter,
M88 EvilChatMesh, M98 Printer discovery, M171 Recon Desktop
(host-side line protocol), M172 Direct Upload, M183 Serial CLI,
M184 Flipper companion, M186 Headless Mode, M189 Draw, M247 JS App
Store (manifest/store plumbing), M253 WebUI (serving layer), M258
Clock, M270 Companion Apps (host-side), M359 Native SD apps
(manifests), M360 Ghost Build Tool (host-side packager format),
M361 Plugin SDK (manifest validation), M365 Ghostchi, M377
GhostLink, M386-M389 MeshCore family, M473 SquachWatch Theater
(frame logic), M488 Web flasher (host-side image validation),
M613 Tools bundle; flow-steps M210, M249, M255, M267, M301, M304,
M305, M306, M350, M351, M352, M369, M387, M388, M389, M470, M474,
M559, M591, M622; detail M93 KARR verdict (inside Car Mode).

**Closed as built-unverified -> verified converter logic (M112):**
Flipper `.sub` import/export, pcap->hashcat 22000 line builder and
pcap header/packet check are writer/parser-side complete and
host-tested; they consume capture records from any lane, so Lane
3's capture writers are not a dependency of the converters.
**M570-M573/M575:** MBTiles TMS keying + verified-write tile cache
+ tracked-object join with fix-quality rejection (M575) and the
recurring_across_locations label (M573) are built and host-tested;
map rendering and GPS hardware remain bench-owed. **M246:** still
`runtime not installed` — Bruce engine sources are not vendored in
this repo and no network fetch was performed in this lane; the
store/SD-app plumbing around it (M247/M359/M361) is built.
**M12 dual-core split:** unchanged — sim proxy only, real core
timing bench-owed.

**Left planned, with precise blockers (no fake labels):**
- M103 BadUSB execution — dry-run parser + identity/jiggler/
  trackpad logic built; HID execution is **impossible on the CYD**
  (no native USB, SPEC-LOCKED hardware truth). Tile state "dry-run".
  Execution half lands only on an S3 native-USB board.
- M335 I2S audio player — MP3 header/playlist logic built; CYD has
  no I2S DAC. Tile state "no DAC on CYD"; playback bench-owed on a
  DAC board (platform audio rows M336/M337 are that board support).
- M366 GB/GBC emulator — **not built**. No emulator core is vendored
  in this repo; a verbatim GPL core port was not fetchable in this
  lane and the remaining flash headroom (~30% of the 3 MB app slot
  at wave-final) does not fit a core + ROM plumbing with margin.
  Tile stays "planned", null callback.
- M489 PC emulator/sim — **not built**, same vendoring blocker as
  M366 plus it is a host-side tool by assignment. Tile "planned".
- M427 LLM Chat Stream — SSE client logic built; the feature is
  hardware-gated on the M5 LLM module and needs a user-supplied
  endpoint/key (none built in). Tile state "needs LLM module".
- M533 ESPARGOS WebSDR Host — waterfall/FFT scaling logic built;
  the host role needs an ESP32-C6 + USB host, not this board.
  Tile state "needs C6 host".
- M560 Python BLE companion — host-side by assignment; its line
  protocol is exercised on-device (Serial screen), the Python
  bridge itself runs on a host PC and is not firmware. Tile
  state "host-side".
- Platform board rows M336, M337, M353, M358, M378, M379, M380,
  M382, M383, M568 — board-support rows that surface only on their
  own boards; no CYD tile is forced for them. State unchanged:
  config-only per `docs/BOARD-ENVS.md`, exercise is per-board
  compile (Lane 7) + bench (Lane 8).

**Bench-owed from this lane:** LoRa link (M65/M88/M386-M389 radio
half), CAN transceiver listen (M61/M93), USB-OTG enumeration
(M69), mDNS/SSDP printer scan on a real LAN (M98), Flipper over a
real expansion board (M184), WebUI over real Wi-Fi (M253 socket
task is device glue), GPS/map rendering (M570 family).

---

## Correction addendum (Dec 24, 2026, Lane 9 — tests + bookkeeping)

**The 83/370 (22.4%) figure in the wave-final reconciliation above is
STALE as a statement of current completion.** It was the wave-final
state at the start of the Dec 23, 2026 completion wave. The current
accounting of record is `docs/COMPLETION-2026-12-23.md` (completion
wave + Red Completion Wave addendum, coordinator-run gates at HEAD
`6e79854`):

- **275/370 sim-exercised (74.3%)** of the old 370-row testable scheme
  (Blue 84/87 · Red 86/157 · Tools/Platform 77/98 · Shell/Settings
  28/28), with 7 built-unverified, 84 not-built, 4 blocked. The
  not-built remainder is named there (71 Red Wi-Fi/LAN rows were still
  not built at that accounting; the Dec 24 build-out lanes are
  closing them — see the build log).

**Denominator restated honestly (Dec 24, 2026):** the parity matrix
is now **671 rows** (M1–M671). The Dec 24, 2026 adoptions added **46
adopted rows** — Part L M625–M628 + M630–M634 (9; **M629 is CUT**,
counted in the 671 as a cut row, not an adopted one) and Part M
M635–M671 (37). Those 46 rows sit **outside** the 275/370 figure:
they were adopted after that accounting and none of them is counted
in its numerator or denominator. **No blended percentage is stated**:
275/370 (74.3%) describes only the old scheme, and completion of the
46 new rows is tracked separately in
`~/workspace/esp32-firmware-project/BUILD-LOG-2026-12-24.md` and in
`docs/FUNCTIONAL-TEST-CASES.md` (FT-76…FT-141, all SPEC until built
and exercised). Anyone quoting a single project-wide percentage
without naming which denominator they mean is overstating or
understating completion.

---

## Final-consolidation addendum (Cleanup lane B, Dec 24, 2026)

**Supersedes the Lane 9 correction addendum above as current
accounting.** That addendum's "671 rows" total and its statement that
the 46 Dec 24 rows sit outside any built accounting are intermediate
Dec 24 states. Final, on the consolidated tree
`lane/merge-staging @ 87ae705` (pio RAM 37.8% / Flash 75.4%; sim walk
645/0; all host suites green):

- **Matrix total: 682 rows** (M1–M682, mechanically re-parsed, none
  missing) = 370 testable + 243 deduped-into-winner + 11 dispositioned
  (Dec 23 scheme) + 58 Dec 24 additions.
- **370-row scheme: 346 sim-exercised · 7 built-unverified · 13
  not-built · 4 blocked (M75, M76, M36, M110).**
- **Dec 24 additions M625–M682: 57 built + sim-exercised · 1 cut
  (M629).** M674–M682 are code-built (verified per-row against the
  tree in this cleanup pass — file list in
  `docs/COMPLETION-2026-12-23.md`, final-consolidation addendum,
  which is the full accounting of record).
- Design-only/not-built remainder: **11** (M489 + 10 Tools/Platform
  board rows). Decided-not-built: **8** distinct (cut-with-reason 7
  incl. M629, + M366). Parked: **M60**. Bench-owed: **18 checklist
  lines, 0/18 run** — the standing exception.
- FT-76…FT-141 in `docs/FUNCTIONAL-TEST-CASES.md` are no longer
  "SPEC until built" for their rows: those rows are built and
  exercised at consolidation; the cases remain the written oracles.
  No blended project-wide percentage is stated.
