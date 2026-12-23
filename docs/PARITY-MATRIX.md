# Parity Matrix — Capture The Flag firmware

**Built:** Dec 23, 2026. **Purpose:** the single feature-UNION inventory the
parity directive (`SPEC-LOCKED.md`) demands: every feature of every merge-pool
member, plus every original, named on its own row — never collapsed into a
package name (Joshua's no-lumping rule). A feature not in this matrix is a
feature we failed to account for.

**Sources (read-only):** `MERGE-POOL.md`, `CURATED-FEATURES.md`,
`SPEC-LOCKED.md`, and `FEATURE-COMPLETENESS.md` (the Dec 23 audit, 100 rows).

**Reconciliation with the audit:** all 100 audit rows map to matrix rows
M1–M100 below (audit number cited in each row's evidence). **17 additional
features are named in the source docs but were missed by the audit** — they
are rows M101–M117, each flagged **MISSED BY AUDIT**. **Total: 117 features.**

**Known limit of this matrix, stated plainly:** MERGE-POOL.md enumerates
Evil-M5Project's, SquachWatch's, NEMO's, and POSEIDON's features by name, but
for Marauder, Bruce, and GhostESP it names only headline/reference items
(Wire Tools, Flock Sniff, the deauth lineage). Their full per-feature lists
were never written into any source doc, so rows for them below cover every
feature the sources actually name — no more. Closing that gap requires a
per-repo feature enumeration pass against the upstream repos themselves;
until then, "every Marauder/Bruce/GhostESP feature" is NOT fully accounted
for, and this matrix does not pretend otherwise.

**Disposition key:** merged = taken/being taken from the open pool under the
parity directive · original-built = our own code/design, built or building ·
design-only = spec and/or design screen exists, no firmware entry ·
planned tile = a tile exists in `ui.cpp`, labeled planned · parked = deferred
with a named unblock condition · cut-with-reason = decided out, reason in
evidence · UNDECIDED = named in a source, no keep/drop/dedupe decision
recorded anywhere (none remain — all nine were adopted by Joshua on
Dec 23, 2026; see the resolution list under Totals) · deduped into
<winner> = overlapped a stronger feature and was folded into it under
Joshua's no-duplicates rule (Dec 23, 2026); any genuinely distinct
sub-capability is recorded as a requirement on the winner, not as a
surviving separate feature.

## A. UI shell & locked improvements (audit rows 1–13)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M1 | Branded boot splash / boot animation | Ours (Konan improvement #1–2; Joshua boot concept) | Original | original-built (static placeholder; animation not implemented) | Entry point — `ui.cpp build_splash()` | none | Audit #1; design screen 1; SPEC-LOCKED.md boot concept |
| M2 | Blue/Red mode pick home | Ours (Joshua) | Original | original-built | `ui.cpp build_home()` | none | Audit #2; design screen 2 |
| M3 | Mayhem-style app grids (Blue/Red) | Ours; PortaPack Mayhem pattern | Original / REFERENCE pattern (GPL patterns only) | original-built (scaffold form) | `ui.cpp` Blue/Red grids | none | Audit #3; design screens 5, 7 |
| M4 | Dashboard (at-a-glance home) | Ours (improvement #2) | Original | design-only | Design screen 3; no firmware screen, no tile | none | Audit #4; CURATED-FEATURES.md #1 |
| M5 | Live Detection Feed | Ours (improvement #3) | Original | original-built (Wi-Fi APs only) | `ui.cpp` Blue tile "Live Feed" | none | Audit #5; design screen 8; `ui.cpp feed_poll_cb` |
| M6 | Tap-a-device detail view | Ours (improvement #4) | Original | design-only | Design screen 4; feed rows have no tap callback yet | none | Audit #6; SPEC-LOCKED.md #4 |
| M7 | Readable on-device logging | Ours (improvement #5) | Original | design-only | None dedicated (folded into screen 16) | none | Audit #7; SPEC-LOCKED.md #5 |
| M8 | Export to SD / phone | Ours (improvement #6) | Original | design-only | Design screen 16 | SD slot (CYD built-in) | Audit #8; SPEC-LOCKED.md #6 |
| M9 | Smart scan schedules (Wi-Fi/BLE time-sharing) | Ours (improvement #7) | Original | design-only (no parameters defined) | none yet | none | Audit #9; SPEC-LOCKED.md #7 |
| M10 | Fingerprinting quality (signature packs) | Ours (improvement #8) | Original | design-only (per-category fields only for cameras/doors) | none yet | none | Audit #10; SPEC-LOCKED.md #8 |
| M11 | False-positive filtering | Ours (improvement #9) | Original | design-only (no thresholds/UX defined) | none yet | none | Audit #11; SPEC-LOCKED.md #9 |
| M12 | Dual-core split (scan core 0 / UI core 1) | Ours (improvement #10) | Original | original-built (scaffold) | N/A (platform) | none | Audit #12; SPEC-LOCKED.md #10 |
| M13 | "Focused niche excellence" framing (improvement #11) | Ours | Original | cut-with-reason (superseded by the parity directive, per SPEC-LOCKED.md itself) | — | — | Audit #13; SPEC-LOCKED.md improvement #11 + parity directive |

## B. Blue Team originals (audit rows 14–27)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M14 | Baseline Learning — "Know Your Normal" | Ours (flagship original) | Original | planned tile | `ui.cpp` Blue tile "Baseline" (planned); design screen 3 is its face | none | Audit #14; CURATED-FEATURES.md #1 |
| M15 | CSI Room Sense | Ours (prior art: Espressif esp-csi, ESPectre, RuView) | Original design | planned tile | `ui.cpp` Blue tile "CSI Room Sense" (planned); design screen 10 | none (classic ESP32 OK) | Audit #15; CURATED-FEATURES.md #2; cluster winner vs M85 (Joshua's no-duplicates rule, Dec 23, 2026); requirement inherited from M85: cover the Evil-M5 module's radar sweep view and CSI-Beacon functions |
| M16 | Sentry Mode | Ours | Original | planned tile | `ui.cpp` Blue tile "Sentry" (planned); design screen 9 | none | Audit #16; CURATED-FEATURES.md #3 |
| M17 | Watchlist + follower detection | Ours; prior art studied: Chasing Your Tail NG (ArgeliusLabs) | Original (prior art studied, not merged) | design-only | Design screen 13; tile added to firmware grid in post-audit finalization (planned) | none | Audit #17; CURATED-FEATURES.md #3 |
| M18 | Locate Mode (RSSI homing) | Ours (from APRS FIND tool pattern) | Original | planned tile | `ui.cpp` Blue tile "Locate" (planned); design screen 6 | none | Audit #18; CURATED-FEATURES.md #4 |
| M19 | RING IT (command found tracker to play its sound) | SquachWatch-CYD | GPL-3.0 — MERGE | design-only (sub-feature of Locate) | None dedicated (inside screen 6) | none | Audit #19; MERGE-POOL.md SquachWatch uniques |
| M20 | Attack-Against-You Detection (deauth flood / evil twin / BLE spam) | Ours; deauth-detector prior art: ESP32-DIV | Original | design-only | Design screen 14; tile added in post-audit finalization (planned) | none | Audit #20; CURATED-FEATURES.md #5 |
| M21 | RF Jam Detect (sub-GHz carrier + broadband 2.4 GHz) | HaleHound-CYD (unique) | PROPRIETARY — inspiration only, our own design | design-only | None dedicated (inside M20) | CC1101 for the sub-GHz half | Audit #21; MERGE-POOL.md HaleHound uniques |
| M22 | Guided Scenario Sweeps | Ours | Original | design-only | Design screen 12; tile added in post-audit finalization (planned) | none | Audit #22; CURATED-FEATURES.md #6 |
| M23 | Privacy Checkup / probe-request self-check | Ours | Original | design-only | None dedicated (inside screen 12 flow) | none | Audit #23; CURATED-FEATURES.md #6 |
| M24 | Spectrum View (2.4 GHz waterfall + BLE strip) | Ours (PortaPack-style pattern) | Original / REFERENCE pattern | planned tile | `ui.cpp` Blue tile "Spectrum" (planned); design screen 11 | none | Audit #24; CURATED-FEATURES.md #7 |
| M25 | Recorder detection ("what in here is recording?") | SquachWatch-CYD | GPL-3.0 — MERGE | design-only (one-sentence spec) | none yet | none | Audit #25; MERGE-POOL.md SquachWatch uniques |
| M26 | Pentest-hardware detection (Flipper / Pwnagotchi / Pineapple alerts) | SquachWatch-CYD ("HACKER detection") | GPL-3.0 — MERGE | design-only (one-sentence spec) | none yet | none | Audit #26; MERGE-POOL.md SquachWatch uniques |
| M27 | Passive exploitability verdicts (device detail element) | HaleHound-CYD (KARR pattern, generalized by us) | PROPRIETARY — inspiration only, our own design | design-only | Claimed home: design screen 4 (no field block designed) | none (zero transmission) | Audit #27; CURATED-FEATURES.md inspired list |

## C. Red Team originals & camera lane (audit rows 28–37)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M28 | Hold-to-confirm execution | Ours (from UI reels) | Original | original-built (mechanism; demo action behind it is a stub) | `ui.cpp` Red screen demo; design screen 15 | none | Audit #28; `ui.cpp hold_confirm_create` |
| M29 | Overwatch Mode | Ours (Red original) | Original | planned tile | `ui.cpp` Red tile "Overwatch" (planned); **no design screen** | Second unit or second core (mesh pair for full form) | Audit #29; CURATED-FEATURES.md #8 |
| M30 | ATM Malware Wall | Ours; data seeded from cybercrime-tracker.net Global ATM Malware Wall | Original; public listing data | original-built (v1; list + tap, no search control) | `ui.cpp` Red tile "ATM Wall" (working); design screen 17 | none | Audit #30; ATM-MALWARE-WALL.md; `data/atm_malware_wall.json` (18 families) |
| M31 | Camera Census (ONVIF census) | Ours | Original | original-built (discovery core built + host-tested; network runner + UI pending) | `ui.cpp` Red tile "Camera Census" (planned); design screens 18, 23 | none (Wi-Fi LAN) | Audit #31; CAMERA-CENSUS.md |
| M32 | Camera Posture Check | Ours | Original | design-only | Sub-screen of Census; design screen 19 | none | Audit #32; CAMERA-CENSUS.md step 2 |
| M33 | Blind Spot Test | Ours (uses parity deauth primitive, M104) | Original | design-only | Button on design screen 23; no results screen | none (own Wi-Fi cameras) | Audit #33; CAMERA-CENSUS.md step 3 |
| M34 | NVR/DVR Audit | Ours | Original | design-only (one-sentence spec) | none yet | none | Audit #34; CURATED-FEATURES.md #15 |
| M35 | Pocket Shodan (LAN census) | Ours | Original | design-only (one-paragraph spec) | none yet | none | Audit #35; CURATED-FEATURES.md #12 |
| M36 | Shodan Companion Lookup | Ours (phone-side) | Original | parked (companion app unspecified) | Phone-side, N/A on device | none | Audit #36; CURATED-FEATURES.md #16 |
| M37 | FPV Watch | Ours (from ZARUBA A3 product formula) | Original | original-built (driver + sweep + UI; bench verification owed) | `ui.cpp` Red tile "FPV Watch" (working); design screen 20 | **RX5808 5.8 GHz module** | Audit #37; FPV-WATCH.md |

## D. Grid-Down Suite (audit rows 38–45)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M38 | Grid-Down suite hub | Ours | Original | design-only | Design screen 21; tile added in post-audit finalization (planned) | none | Audit #38; GRID-DOWN.md (lock-status header conflict noted by audit, corrected same night) |
| M39 | Outage Sentinel | Ours | Original | design-only | Row on screen 21; design screen 24 (event detail) | none (LoRa adapter extends alerting) | Audit #39; GRID-DOWN.md §1 |
| M40 | Emergency Radio | Ours | Original | design-only | Row on screen 21; no tuner screen designed | **Si4732/Si4735 adapter** | Audit #40; GRID-DOWN.md §2 |
| M41 | Radiation Monitor | Ours | Original | design-only | Row on screen 21 only | **Geiger adapter (CAJOE-class)** | Audit #41; GRID-DOWN.md §3 |
| M42 | Air Watch | Ours | Original | design-only | Row on screen 21 only | **PMS5003 + CO adapter** | Audit #42; GRID-DOWN.md §4 |
| M43 | Beacon & Check-In | Ours | Original | design-only | Row on screen 21 only | **LoRa + GPS adapters** | Audit #43; GRID-DOWN.md §5 |
| M44 | GPS Jam/Spoof Watch | Ours | Original | design-only | Row on screen 21 only | **GPS adapter** | Audit #44; GRID-DOWN.md §6 |
| M45 | Offline Reference | Ours | Original | design-only | Row on screen 21 only | SD slot (CYD built-in) | Audit #45; GRID-DOWN.md §7 |

## E. Echo Guard & ESM (audit rows 46–53)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M46 | Echo Guard hub | Ours | Original | design-only | Design screen 22; tile added in post-audit finalization (planned) | none | Audit #46; ECHO-GUARD.md |
| M47 | Mesh Anti-Replay | Ours | Original | design-only | none yet (no replay-event log view) | none | Audit #47; ECHO-GUARD.md §1 |
| M48 | Meaconing Guard (GPS replay detection) | Ours | Original | design-only | none dedicated | **GPS adapter** | Audit #48; ECHO-GUARD.md §2 |
| M49 | Replay Watch | Ours | Original | design-only | Row on screen 22; design screen 25 (detail) | CC1101 for sub-GHz signals | Audit #49; ECHO-GUARD.md §3 |
| M50 | Signal Integrity score | Ours | Original | design-only | Element of device detail (screen 4, unmocked) | none | Audit #50; ECHO-GUARD.md §4 |
| M51 | EW intel entries (definition packs) | Ours | Original | design-only (no entries written) | none yet (rides intel library) | none | Audit #51; ECHO-GUARD.md §5 |
| M52 | Replay Lab (Red pair to Echo Guard) | Ours (Paired-Feature Rule) | Original | design-only | Button on screen 25; tile added in post-audit finalization (planned) | Own inventoried devices / own mesh only | Audit #52; ECHO-GUARD.md pair section |
| M53 | ESM Daughterboard (receive-only FPGA front end) | Ours | Original (hardware design) | design-only (specced; no board built) | N/A (hardware) | **The daughterboard itself** | Audit #53; ESM-DAUGHTERBOARD.md |

## F. Door Census & Posture (audit rows 54–56)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M54 | Door Census | Ours | Original | design-only | Design screen 26; tile added in post-audit finalization (planned) | CC1101 (sub-GHz fobs), PN532 (RFID), 802.15.4 adapter (Zigbee) — partial coverage on bare board | Audit #54; DOOR-CENSUS.md; DOOR-SIGNATURES.md |
| M55 | Door Posture | Ours | Original | design-only | Design screens 27, 28 (sub-screens of Census) | Same as M54 | Audit #55; DOOR-CENSUS.md |
| M56 | Threshold Lab (Red pair to Door Census) | Ours (Paired-Feature Rule) | Original | design-only | Buttons on screens 27/28; no results screen | Own inventoried doors only | Audit #56; DOOR-CENSUS.md |

## G. Platform & inspired originals (audit rows 57–73)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M57 | Definition Updates | Ours | Original | design-only (**zero UI designed — no Settings screen exists**) | none yet | none (Wi-Fi/USB delivery) | Audit #57; CURATED-FEATURES.md #10 |
| M58 | Signed plain-language reporting (Ed25519 logs) | Ours (witness-chain pattern from RuView) | Original | design-only | Design screen 16 | none | Audit #58; CURATED-FEATURES.md #11 |
| M59 | GPS-tagged logs | Ours | Original | design-only | Element of screen 16 | GPS adapter or phone pairing | Audit #59; SPEC-LOCKED.md original #5 |
| M60 | Mesh sensing (Phase 2) | Ours; prior art: ESP32 Dual Band Wardriver Node/Core (M92), SquachMesh (M97) | Original | design-only (Phase 2, designed-in) | none yet | 3+ units | Audit #60; CURATED-FEATURES.md #12; cluster winner vs M92 + M97 (Joshua's no-duplicates rule, Dec 23, 2026); requirements inherited: an aggregator/core role for multi-node wardriving (from M92), SquachMesh-grade relay behavior and fleet-propagated OTA via Definition Updates (from M97) |
| M61 | Car Mode (listen-only CAN) | Ours | Original | design-only | none yet | **CAN/TWAI transceiver module** | Audit #61; CURATED-FEATURES.md #13 |
| M62 | Duress PIN | SquachWatch-CYD | GPL-3.0 — MERGE | design-only (**no surface designed at all**) | none yet (no PIN/lock screen exists) | none | Audit #62; MERGE-POOL.md SquachWatch uniques |
| M63 | UPDATE SQUAD (fleet-propagated OTA) | SquachWatch-CYD | GPL-3.0 — MERGE | design-only (one-line spec) | none yet | Mesh (Phase 2) | Audit #63; MERGE-POOL.md SquachWatch uniques |
| M64 | LoRaWAN operator ID (NetID attribution) | SquachWatch-CYD | GPL-3.0 — MERGE | design-only | none yet | **LoRa adapter** | Audit #64; MERGE-POOL.md; ADAPTERS.md |
| M65 | Meshtastic client / node mode | POSEIDON (unique); Meshtastic ecosystem | Inspiration only (POSEIDON license unperfected) | parked (with LoRa/module decisions) | none yet | **LoRa adapter** | Audit #65; CURATED-FEATURES.md inspired list |
| M66 | SATCOM Tracker (Tools) | POSEIDON (unique) | Inspiration only (license unperfected) | design-only (one-line spec; assigned to a Tools section that has no design) | none yet | none (offline TLE) | Audit #66; MERGE-POOL.md POSEIDON uniques |
| M67 | On-device NTLMv2 cracker (Tools) | POSEIDON (unique) | Inspiration only (license unperfected) | design-only (one-line spec; same missing Tools section) | none yet | none | Audit #67; MERGE-POOL.md POSEIDON uniques |
| M68 | WiFi Dead Drop | POSEIDON (unique) | Inspiration only (license unperfected) | design-only (one-line spec) | none yet | none | Audit #68; MERGE-POOL.md POSEIDON uniques |
| M69 | USB peripheral vetting (BadUSB Hunter) | M5Stick NEMO (unique) | Custom/non-standard license (NOASSERTION) — inspiration only | design-only (one-line spec) | none yet | **S3-class boards with USB OTG only** | Audit #69; MERGE-POOL.md NEMO uniques |
| M70 | BLE GATT honeypot clone (Red) | HaleHound-CYD (unique) | PROPRIETARY — inspiration only, our own design | design-only (one-line spec) | none yet | none | Audit #70; MERGE-POOL.md HaleHound uniques |
| M71 | SkeletonKey GATT fuzzing (Red) | HaleHound-CYD (unique) | PROPRIETARY — inspiration only, our own design | design-only (one-line spec) | none yet | none | Audit #71; MERGE-POOL.md HaleHound uniques |
| M72 | Remote-ID spoofing / transmission (Red) | HaleHound-CYD (unique) | PROPRIETARY — inspiration only, our own design | design-only (one-line spec) | none yet | none | Audit #72; MERGE-POOL.md HaleHound uniques |
| M73 | BLE spam-flood Hunter | M5Stick NEMO (borderline unique) | Custom/non-standard license — inspiration only | **adopted — original build** (inspiration only; joins the Attack-Against-You family as its own detector) | Attack-Against-You family (Blue) | none | Audit #73; MERGE-POOL.md NEMO uniques; Adopted by Joshua, Dec 23, 2026 |

## H. Parked / R&D / cut (audit rows 74–79)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M74 | ESP32-C5 5 GHz + Thread/Zigbee detection | Ours; merge source: Minino (only 802.15.4 source in pool) | Original; Minino AGPL-3.0 — MERGE | parked (blocked on the ~10-board list) | none yet | **ESP32-C5/C6-class board** | Audit #74; CURATED-FEATURES.md PARKED |
| M75 | ML spoof-scoring | Ours (R&D track) | Original | parked (waits on labeled dataset from Definition Updates) | none yet | S3-class preferred | Audit #75; CURATED-FEATURES.md PARKED |
| M76 | On-device ML device classification | Ours | Original | parked (moved to R&D; same dataset dependency) | none yet | S3-class (vector acceleration) | Audit #76; CURATED-FEATURES.md CUT → R&D |
| M77 | CSI vitals / pose claims | Ours | Original | cut-with-reason (host-grade claims; we ship presence/motion only) | — | — | Audit #77; CURATED-FEATURES.md CUT |
| M78 | Standalone FTM ranging | Ours | Original | cut-with-reason (demoted to internal mesh technique; S2/C3/S3 + cooperating responders only, unsupported on classic ESP32) | — | — | Audit #78; SPEC-LOCKED.md correction |
| M79 | SDR / radar / companion-hardware ideas (incl. SatDump, Busy Bar) | Ours | Original | cut-with-reason (different physics, different products) | — | — | Audit #79; CURATED-FEATURES.md CUT |

## I. Parity union & pool-named features (audit rows 80–100)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M80 | Parity union itself (every incumbent feature, by name) | All pool members | Per-member (below) | planned tile (single Red tile "Parity tools"; no Blue equivalent) | `ui.cpp` Red tile "Parity tools" (planned) | Per feature | Audit #80; SPEC-LOCKED.md parity directive |
| M81 | Karma attack | Evil-M5Project | MIT — MERGE | merged (parity target; not yet implemented) | none yet | none | Audit #81; MERGE-POOL.md verification results |
| M82 | Responder / NTLM sniffing | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Audit #82; MERGE-POOL.md |
| M83 | SMB explorer | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Audit #83; MERGE-POOL.md |
| M84 | WEP / WPA3 attack set | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Audit #84; MERGE-POOL.md |
| M85 | CSI Radar + CSI-Beacon | Evil-M5Project | MIT — MERGE | **deduped into M15 CSI Room Sense** — Joshua's no-duplicates rule, Dec 23, 2026 (Room Sense wins: it is the product-integrated presence/motion feature; Evil-M5's module is the same CSI capability as a standalone demo, and a second CSI entry would repeat it) | — (folded into M15) | none (classic ESP32 OK) | Audit #85; MERGE-POOL.md nuance note; Adopted by Joshua, Dec 23, 2026; distinct sub-capability recorded as a requirement on M15: radar sweep view + CSI-Beacon functions |
| M86 | Wardriving master/slave rig + offline-map wardriving | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | Spare ESP32 slave nodes | Audit #86; MERGE-POOL.md |
| M87 | FindMy advertiser | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Audit #87; MERGE-POOL.md |
| M88 | EvilChatMesh LoRa chat | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | **LoRa adapter** | Audit #88; MERGE-POOL.md |
| M89 | NRF24 128-channel spectrum | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | **NRF24 module** | Audit #89; MERGE-POOL.md |
| M90 | PCAP-to-SD packet monitor | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | SD slot | Audit #90; MERGE-POOL.md |
| M91 | PMKID / handshake capture components | risinek ESP32 WiFi Penetration Tool | MIT — MERGE (component source only; stale IDF 4.1 toolchain) | merged (parity target) | none yet | none | Audit #91; MERGE-POOL.md |
| M92 | Node/Core clustering (multi-node wardriving aggregation) | ESP32 Dual Band Wardriver (justcallmekoko) | License to confirm in-repo — MERGE pending confirmation | **deduped into M60 Mesh sensing (Phase 2)** — Joshua's no-duplicates rule, Dec 23, 2026 (M60 wins: designed into our architecture from day one — signed packets, anti-replay, radio-duty split; Node/Core is an aggregation pattern for the same mesh, not a second one) | — (folded into M60) | Multiple ESP32-C5 nodes | Audit #92; MERGE-POOL.md; Adopted by Joshua, Dec 23, 2026; distinct sub-capability recorded as a requirement on M60: aggregator/core role for multi-node wardriving |
| M93 | KARR passive car-alarm verdict (as a named feature) | HaleHound-CYD | PROPRIETARY — inspiration only | **adopted — original build** (inspiration only; the named passive car-alarm exploitability verdict, inside device detail / Car Mode) | Device detail view / Car Mode | none (passive) | Audit #93; MERGE-POOL.md HaleHound uniques; Adopted by Joshua, Dec 23, 2026 |
| M94 | VALHALLA posture gate | HaleHound-CYD | PROPRIETARY — inspiration only | **adopted — original build** (inspiration only; the posture-gate pattern behind hold-to-confirm, named VALHALLA in docs) | Hold-to-confirm flow (platform pattern) | none | Audit #94; MERGE-POOL.md HaleHound uniques; Adopted by Joshua, Dec 23, 2026 |
| M95 | SNEAK calibration game | SquachWatch-CYD | GPL-3.0 — MERGE | **adopted — merged** (kept as the calibration/onboarding game) | Onboarding / calibration | none | Audit #95; MERGE-POOL.md SquachWatch uniques; Adopted by Joshua, Dec 23, 2026 |
| M96 | NEWSROOM mode + retro-OS alert skins | SquachWatch-CYD | GPL-3.0 — MERGE | **adopted — merged** (kept as alert-presentation themes) | Alert presentation themes (Settings) | none | Audit #96; MERGE-POOL.md SquachWatch uniques; Adopted by Joshua, Dec 23, 2026 |
| M97 | SquachMesh | SquachWatch-CYD | GPL-3.0 — MERGE | **deduped into M60 Mesh sensing (Phase 2)** — Joshua's no-duplicates rule, Dec 23, 2026 (M60 wins on architecture fit — designed-in, signed, anti-replay; SquachMesh is a shipped implementation of the same mesh idea, not a second mesh) | — (folded into M60) | LoRa / ESP-NOW (per upstream design) | Audit #97; MERGE-POOL.md SquachWatch uniques; Adopted by Joshua, Dec 23, 2026; distinct sub-capabilities recorded as requirements on M60: field-proven relay behavior, and UPDATE SQUAD fleet-propagated OTA (lands under Definition Updates) |
| M98 | Printer discovery + raw print jobs | POSEIDON | Inspiration only (license unperfected) | **adopted — original build** (inspiration only; Tools-section feature — printer discovery + raw print jobs) | Tools section | none | Audit #98; MERGE-POOL.md POSEIDON uniques; Adopted by Joshua, Dec 23, 2026 |
| M99 | Wireshark-over-serial live capture | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | USB serial host | Audit #99; MERGE-POOL.md |
| M100 | Pwngrid peer detection | Minigotchi (dj1ch) | REFERENCE tier (reimplement clean; Marauder already scans for Pwnagotchis) | merged (reference-tier; parity target) | none yet | none | Audit #100; MERGE-POOL.md |


## J. Named in the sources, MISSED BY AUDIT (rows M101–M117)

These features are individually named in MERGE-POOL.md, CURATED-FEATURES.md,
or SPEC-LOCKED.md but received no row in FEATURE-COMPLETENESS.md's 100.
Each is flagged **MISSED BY AUDIT**.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M101 | Evil Portal / captive portal + template library | Evil Portal (bigbrodude6119); also a core Marauder/Bruce feature | REFERENCE (template library is the asset) | merged (parity target) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md REFERENCE list ("the portal template library is the asset") |
| M102 | Wired bus tools — UART/I2C/SPI/JTAG (Bus Pirate-style) | ESP32 Bit Pirate; Bruce "Wire Tools" | Pool ADD (Bit Pirate); Bruce AGPL-3.0 — MERGE | merged (parity target) | none yet | Wiring to target bus | **MISSED BY AUDIT** — MERGE-POOL.md second sweep ("the comparison point for Bruce's Wire Tools") |
| M103 | BadUSB / ducky script execution | Spacehuhn WiFiDuck (pattern); Bruce / NEMO implementations | REFERENCE (WiFiDuck pattern only) | merged (parity target) | none yet | **S3-class boards with native USB only — impossible on CYD** (SPEC-LOCKED.md hardware truths) | **MISSED BY AUDIT** — MERGE-POOL.md REFERENCE list (WiFiDuck). Distinct from M69 (vetting unknown USB devices) |
| M104 | Wi-Fi deauthentication attack | Spacehuhn Deauther lineage; Hydra32; Marauder/Bruce | REFERENCE (Deauther, genre ancestor); pool implementations MERGE | merged (parity target; primitive already assumed by M33 Blind Spot Test) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md (Deauther, Hydra32); CURATED-FEATURES.md #14 ("the deauth primitive already exists in the parity union") |
| M105 | Sub-GHz capture & replay (CC1101) with `.sub` interop | Evil Crow RF (dual-CC1101 notes); pool-wide CC1101 features | REFERENCE (Evil Crow RF, hardware-specific) | merged (parity target) | none yet | **CC1101 module** | **MISSED BY AUDIT** — MERGE-POOL.md REFERENCE list + format-interop section (Flipper `.sub`). Distinct from M49 (detection of replays) |
| M106 | Auto-Mode handshake capture | M5Gotchi | REFERENCE tier | merged (reference-tier; parity target) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md REFERENCE list ("Auto-Mode handshake capture worth comparing"). Companion to M91 |
| M107 | Flock / ALPR camera detection | Flock-You (colonelpanichacks); Marauder "Flock Sniff" | MIT — MERGE | merged (parity target) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md second sweep (dedicated detector firmware). Audit #10 covers fingerprinting only as a generic capability |
| M108 | OUI-based device identification | OUI-Spy Unified Blue (colonelpanichacks) | MIT — MERGE | merged (parity target; implementation to compare against our fingerprinting) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md second sweep |
| M109 | Drone Remote ID detection | Sky-Spy (colonelpanichacks); Bruce/GhostESP implementations | MIT — MERGE (Sky-Spy) | merged (parity target) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md second sweep ("compare its Remote ID implementation vs Bruce/GhostESP"). Counterpart to M72 (spoofing) |
| M110 | RL-learned channel picker (gotchi mode) | POSEIDON | Inspiration only (license unperfected) | parked (feeds the ML R&D track — decision recorded in CURATED-FEATURES.md) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md POSEIDON uniques; CURATED-FEATURES.md inspired list |
| M111 | Silent-Failure / Verified-Write Rule | Ours (locked platform rule, Dec 23, 2026) | Original | design-only (locked requirement, not yet implemented) | Dashboard/status surface (per rule text) | SD slot | **MISSED BY AUDIT** — SPEC-LOCKED.md rule text; CURATED-FEATURES.md platform bullet. Evidence: ESP32Marauder #249, ElectronicCats #3 |
| M112 | Format interop requirements (WigleWifi-1.6 CSV · pcap → hashcat 22000 · Flipper `.sub`) | Ours (planned requirements, Dec 23, 2026) | Original | design-only (planned requirement) | none (export formats) | none | **MISSED BY AUDIT** — SPEC-LOCKED.md parity directive; MERGE-POOL.md format-interop section; CURATED-FEATURES.md platform bullet |
| M113 | Dedicated dual-ESP32 wardriving rig | Wardriver rev3 (Joseph Hewitt) | License to confirm in-repo — MERGE pending confirmation | merged (parity target) | none yet | Two ESP32 units (dedicated pair) | **MISSED BY AUDIT** — MERGE-POOL.md verification results. Distinct from M86 (Evil-M5 master/slave) and M92 (C5 Node/Core) |
| M114 | Dual-band wardriving via C5 slave nodes (5 GHz) | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | **ESP32-C5 slave nodes** | **MISSED BY AUDIT** — MERGE-POOL.md verification results ("dual-band 5 GHz via C5 slaves"). Distinct from M74 (our parked C5 item) |
| M115 | EMP "detection" | Ours (Grid-Down candidate) | Original | cut-with-reason (no such sensor exists at this class — gimmick) | — | — | **MISSED BY AUDIT** — CURATED-FEATURES.md Grid-Down "Cut as gimmicks" |
| M116 | Internet-fed attack warnings | Ours (Grid-Down candidate) | Original | cut-with-reason (dies with the grid it warns about) | — | — | **MISSED BY AUDIT** — CURATED-FEATURES.md Grid-Down "Cut as gimmicks" |
| M117 | Prediction claims (any feature) | Ours (Grid-Down candidate) | Original | cut-with-reason (we ship detection, not prediction) | — | — | **MISSED BY AUDIT** — CURATED-FEATURES.md Grid-Down "Cut as gimmicks" |

## Totals

**117 features counted** = 100 audit rows (M1–M100, all reconciled) + 17
missed by the audit (M101–M117).

By disposition:

| Disposition | Count | Rows |
|---|---|---|
| original-built | 9 | M1, M2, M3, M5, M12, M28, M30, M31, M37 |
| planned tile | 7 | M14, M15, M16, M18, M24, M29, M80 |
| design-only | 60 | M4, M6–M11, M17, M19–M23, M25–M27, M32–M35, M38–M59, M60–M64, M66–M73, M93, M94, M98, M111, M112 (see table rows for the full enumeration) |
| merged (parity target, incl. reference-tier) | 25 | M81–M84, M86, M88–M91, M95, M96, M99, M100, M101–M109, M113, M114 |
| deduped into winner (no-duplicates rule) | 3 | M85 (into M15), M92 (into M60), M97 (into M60) |
| parked | 6 | M36, M65, M74, M75, M76, M110 |
| cut-with-reason | 7 | M13, M77, M78, M79, M115, M116, M117 |
| UNDECIDED | 0 | — (all nine adopted by Joshua, Dec 23, 2026 — see the resolution list below) |

## Formerly undecided rows — all resolved Dec 23, 2026

The audit's undecided nine (its Gap #13) are **all adopted** — Joshua,
Dec 23, 2026: "we should just get all nine." The undecided list is now
**zero**. Resolutions, recorded per row above and in CURATED-FEATURES.md:

1. **M73** — BLE spam-flood Hunter (NEMO) — adopted as an original build (inspiration only); joins the Attack-Against-You family as its own detector
2. **M85** — CSI Radar + CSI-Beacon (Evil-M5Project) — **deduped into M15 CSI Room Sense** (Joshua's no-duplicates rule, Dec 23, 2026: Room Sense is the one CSI feature; the Evil-M5 module's radar sweep view and CSI-Beacon functions are recorded as requirements on M15, not as separate modes)
3. **M92** — Node/Core clustering (Dual Band Wardriver) — **deduped into M60 Mesh sensing, Phase 2** (Joshua's no-duplicates rule, Dec 23, 2026: M60 is the one mesh; Node/Core's aggregator/core role is recorded as a requirement on M60)
4. **M93** — KARR (HaleHound) — adopted as an original build (inspiration only): the named passive car-alarm exploitability verdict, inside device detail / Car Mode
5. **M94** — VALHALLA (HaleHound) — adopted as an original build (inspiration only): the posture-gate pattern behind hold-to-confirm, named VALHALLA in docs
6. **M95** — SNEAK calibration game (SquachWatch) — adopted; kept as the calibration/onboarding game
7. **M96** — NEWSROOM mode + retro-OS alert skins (SquachWatch) — adopted; kept as alert-presentation themes
8. **M97** — SquachMesh (SquachWatch) — **deduped into M60 Mesh sensing, Phase 2** (Joshua's no-duplicates rule, Dec 23, 2026: one mesh, ours; SquachMesh's relay behavior and UPDATE SQUAD fleet-propagated OTA are recorded as requirements on M60 / Definition Updates)
9. **M98** — Printer discovery + raw print jobs (POSEIDON) — adopted as an original build (inspiration only) in the Tools section

**No new undecided rows were created by this matrix.** Every missed-by-audit
row (M101–M117) arrives with a decision already recorded in its source: the
parity directive (M101–M109, M113, M114), the R&D-track note (M110), the
locked platform rules (M111, M112), or an explicit cut (M115–M117). Note,
however, that the parity-directive rows are decided *as a class* — no
per-name keep decision exists for M101–M109, M113, or M114 individually;
if per-name decisions are wanted, they are a new decision pass, not a
documentation gap this matrix can close.

**Coverage caveat (repeated from the header because it bounds everything
above):** Marauder, Bruce, and GhostESP have no per-feature enumeration in
any source doc. The 117 rows are every feature the sources *name*. A
per-repo enumeration pass against upstream Marauder/Bruce/GhostESP is the
only way to make this matrix complete against the parity directive's actual
promise, and it has not been done yet.
