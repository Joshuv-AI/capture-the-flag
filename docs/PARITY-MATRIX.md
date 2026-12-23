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

**Known limit of this matrix, stated plainly (updated Dec 23, 2026):**
the original 117 rows were built from secondary sources (MERGE-POOL.md and
friends), which never enumerated Marauder, Bruce, or GhostESP
feature-by-feature. That gap is now closed by the per-repo enumeration pass
(`PARITY-ENUMERATION.md`, Dec 23, 2026): **the denominator is now
117 + 507 = 624 rows**, every row sourced from the upstreams' own
enumerations (their READMEs, wikis, and docs sites), and all 507 amendment
rows (M118–M624, Part K below) were adopted by Joshua on Dec 23, 2026 —
"we need ALL of this." **Residual known incompleteness, named, not
hidden:** ESP32 Bit Pirate's mode list (its README truncates at
"Modes for:" — M102 parity is unaudited until re-read) · Wardriver rev3's
canonical GitHub repo (not located; its rows rest on the official project
wiki) · POSEIDON's ~47 claimed-but-unnamed features (163 claimed, 116
named) · per-repo detail pages not individually opened (Marauder wiki
detail pages, Bruce wiki RF/RFID/IR/FM/NRF24/Others pages, GhostESP docs
sub-pages beyond Wi-Fi, SquachWatch docs/, Evil-M5Project umbrella modules
whose sub-tools its Compatibility table does not name). Rows sourced from
partially read repos carry that flag in their section provenance line;
nothing "reported" has been upgraded to "verified."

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
surviving separate feature · adopted — original build = the feature is IN
under the parity directive but the source license blocks code reuse
(custom/NOASSERTION, unperfected, unstated, or undetermined license), so
the implementation is our own, built from the public feature description
(inspiration only).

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
| M53 | ESM Daughterboard (receive-only FPGA front end) | Ours | Original (hardware design) | design-only (specced; no board built) | N/A (hardware) | **The daughterboard itself** | Audit #53; ESM-DAUGHTERBOARD.md. **Navigation disposition (Dec 23, 2026, Lane 6): hardware-track — no software home exists for a board; tracked in the board-support matrix / ADAPTERS.md; see NAVIGATION-ASSIGNMENTS.md Reconciliation** |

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
| M66 | SATCOM Tracker (Tools) | POSEIDON (unique) | Inspiration only (license unperfected) | design-only (one-line spec; home RECORDED Dec 23, 2026 (Lane 6): Tools 2192 Intel Library, Tile 2014 NAVIGATION-MODEL.md 00a76 decision record; Tools screens undesigned) | none yet | none (offline TLE) | Audit #66; MERGE-POOL.md POSEIDON uniques |
| M67 | On-device NTLMv2 cracker (Tools) | POSEIDON (unique) | Inspiration only (license unperfected) | design-only (one-line spec; home RECORDED Dec 23, 2026 (Lane 6): Tools 2192 Intel Library, Tile 2014 NAVIGATION-MODEL.md 00a76 decision record; Tools screens undesigned) | none yet | none | Audit #67; MERGE-POOL.md POSEIDON uniques |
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
| M80 | Parity union itself (every incumbent feature, by name) | All pool members | Per-member (below) | planned tile (single Red tile "Parity tools"; no Blue equivalent) | `ui.cpp` Red tile "Parity tools" (planned) | Per feature | Audit #80; SPEC-LOCKED.md parity directive. **Navigation disposition (Dec 23, 2026, Lane 6): meta — no home by design; the "Parity tools" tile is rejected as the §11-banned anti-pattern and is to be removed from the scaffold; the union is discharged by every member row's own home — see NAVIGATION-ASSIGNMENTS.md Reconciliation** |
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

## K. Amendment — per-repo enumeration pass (rows M118–M624)

**Added:** Dec 23, 2026. **Source:** `PARITY-ENUMERATION.md` — every pool
member's own feature list, enumerated from its primary source and diffed
against M1–M117. **Decision:** Joshua, Dec 23, 2026 — "We need ALL of
this. Same stuff as before." All 507 NEW features are adopted into the
parity target under the standing rules. One row per upstream-named
feature; nothing collapsed into package names.

**Class rules applied in this amendment (each decided once, applied
uniformly — this is what resolves the cross-lane disposition
inconsistencies the enumeration flagged):**

- **CR-1 License gates code, not features.** MIT / AGPL-3.0 / GPL-3.0
  source → merged (parity target). Custom/NOASSERTION, unperfected,
  unstated, or undetermined license → adopted as original build
  (inspiration only): the feature is in, the implementation is ours.
- **CR-2 Transmission-attack classes follow the deauth pattern.**
  Deauth-family techniques (channel-switch/CSA, EAPOL logoff, association
  attacks), BLE/Wi-Fi spam execution, and RF jamming are Red Team tools
  behind hold-to-confirm — the same treatment the matrix already gives
  deauth (M104). The detection side is the Blue pair, noted on each row.
- **CR-3 Aggregates and sub-operations dedupe.** "All-in-one" wrappers,
  stop controls, housekeeping, and configuration sub-operations of an
  existing feature dedupe into that feature; genuinely distinct
  sub-capabilities become one-line requirements on the winner.
- **CR-4 Per-platform payloads are distinct; themed content is not.**
  BLE spam variants per target OS (Apple / Windows / Samsung / Android)
  keep separate rows — the payloads genuinely differ. Themed SSID content
  (Rick Roll, funny lists) is a content pack on the beacon-spam winner.
- **CR-5 Platform classes decided once.** On-device settings → the one
  Settings feature (M178) · theming / LED cosmetics → M3 · radio power
  on/off → M2 · on-device file browsing → M181, web-served file
  management / WebUI → M253 · self-MAC management → M165 · timekeeping →
  M258 · device firmware update → M179 · config backup/restore → M180 ·
  one on-device scripting runtime ships (M246, JavaScript); other
  runtimes dedupe into it, and domain dialects dedupe into their domain
  tool.
- **CR-6 One mascot system ships.** Ghostchi (M365) is the winner; other
  upstreams' mascot/gamification mechanics dedupe into it as
  requirements.
- **CR-7 Paired-Feature Rule.** Genuinely new Red rows name their Blue
  pair (an existing detection row, or a detection requirement recorded on
  one). Where no Blue pair exists anywhere in the union, the row says so
  explicitly — flagged, not hidden.

### K1. ESP32Marauder (enumeration §1)

Provenance: wiki index pages read in full; per-feature detail sub-pages
not individually opened — Channel Switch, Quiet Time, and Headless Mode
are name-verified only (flagged on their rows); four items rest on
`old_README.md` search excerpts (flagged on their rows).

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M118 | Scan APs | ESP32Marauder | MIT — MERGE | merged (parity target; not yet implemented) | none yet | none | Enumeration §1; adopted by Joshua, Dec 23, 2026 |
| M119 | Scan Stations | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; adopted Dec 23, 2026 |
| M120 | Scan All | ESP32Marauder | MIT — MERGE | deduped into M118 — no-duplicates rule, Dec 23, 2026 (combined mode is the union of M118+M119, not a third scan) | — | none | Enumeration §1; requirement on M118: combined AP+station mode |
| M121 | Probe Request Sniff | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; adopted Dec 23, 2026 |
| M122 | Beacon Sniff | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; adopted Dec 23, 2026 |
| M123 | Deauth Sniff | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; Blue detection sibling of M104; feeds M20 |
| M124 | Packet Count | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; lightweight counter distinct from M24 graph |
| M125 | Beacon Spam List | ESP32Marauder | MIT — MERGE | merged (parity target) — **beacon/SSID spam cluster winner** (CR-2, CR-4) | none yet | none | Enumeration §1; requirements inherited: random-generation mode (from M126), Rick Roll themed pack (from M127), single/custom-list modes (from deduped sibling rows); Blue pair: M20/M23 spam detection |
| M126 | Beacon Spam Random | ESP32Marauder | MIT — MERGE | deduped into M125 — no-duplicates rule (same capability, different SSID source) | — | none | Enumeration §1; mode recorded as requirement on M125 |
| M127 | Rick Roll Beacon | ESP32Marauder | MIT — MERGE | deduped into M125 — CR-4 (themed content pack, not a feature) | — | none | Enumeration §1 |
| M128 | Probe Request Flood | ESP32Marauder | MIT — MERGE | merged (parity target) — probe-flood winner (CR-2) | none yet | none | Enumeration §1; Blue pair: M20 detection |
| M129 | AP Clone Spam | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; distinct from beacon spam and Evil Portal |
| M130 | Bad Message (malformed EAPOL) | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; CR-2 deauth family, hold-to-confirm; Blue pair: M123/M20 |
| M131 | Association Sleep Attack | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; CR-2 deauth family; Blue pair: M20 |
| M132 | Channel Switch attack | ESP32Marauder | MIT — MERGE | merged (parity target) — **channel-switch cluster winner** (CR-2) | none yet | none | Enumeration §1; **name-only verified** (detail page not opened) — provenance flag; Blue pair: M20 |
| M133 | Quiet Time attack | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1; **name-only verified** — provenance flag; scope it when the upstream detail page is read |
| M134 | Bluetooth Analyzer | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Bluetooth radio (no ESP32-S2) | Enumeration §1 |
| M135 | Bluetooth Sniffer | ESP32Marauder | MIT — MERGE | merged (parity target) — **BLE discovery winner** | none yet | Bluetooth radio (no ESP32-S2) | Enumeration §1 |
| M136 | Bluetooth Wardrive | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Bluetooth radio + GPS | Enumeration §1; M86 covers Wi-Fi wardriving, not BLE |
| M137 | AirTag Sniff | ESP32Marauder | MIT — MERGE | merged (parity target) — **AirTag detection winner** | none yet | Bluetooth radio | Enumeration §1 |
| M138 | AirTag Monitor | ESP32Marauder | MIT — MERGE | deduped into M137 — no-duplicates rule (ongoing form of the same detection) | — | Bluetooth radio | Enumeration §1; requirement on M137: ongoing monitoring mode |
| M139 | iBeacon Sniff and Info | ESP32Marauder | MIT — MERGE | merged (parity target) — **BLE beacon detection winner** | none yet | Bluetooth radio | Enumeration §1 |
| M140 | Detect Card Skimmers | ESP32Marauder | MIT — MERGE | deduped into M466 — no-duplicates rule (SquachWatch's signature-specific detector wins on merit: named module models + SPP UUID + OUI) | — | Bluetooth radio | Enumeration §1 |
| M141 | Flock Wardrive | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Bluetooth radio + GPS | Enumeration §1; collection-mode variant of M107 |
| M142 | Meta Detect | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Bluetooth radio | Enumeration §1; named device-class detection |
| M143 | Sour Apple (Apple BLE spam) | ESP32Marauder | MIT — MERGE | merged (parity target) — **Apple BLE spam winner** (CR-2, CR-4) | none yet | Bluetooth radio | Enumeration §1; requirements inherited: AppleJuice + Apple TV payload set, selectable device types (from deduped sibling rows); Blue pair: M73 |
| M144 | Swift Pair Spam (Windows BLE spam) | ESP32Marauder | MIT — MERGE | merged (parity target) — **Windows BLE spam winner** (CR-4) | none yet | Bluetooth radio | Enumeration §1; requirement inherited: custom device name (from M215); Blue pair: M73 |
| M145 | Samsung BLE Spam | ESP32Marauder | MIT — MERGE | merged (parity target) — **Samsung BLE spam winner** (CR-4) | none yet | Bluetooth radio | Enumeration §1; Blue pair: M73 |
| M146 | Flipper BLE Spam | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Bluetooth radio | Enumeration §1; Blue pair: M73 |
| M147 | BT Spam All | ESP32Marauder | MIT — MERGE | deduped into M143 — CR-3 (aggregate wrapper over M143–M146, not a separate build item) | — | Bluetooth radio | Enumeration §1; requirement on the winner set: combined cycle mode |
| M148 | Ping scan | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Wi-Fi connection | Enumeration §1; ICMP host discovery |
| M149 | ARP scan | ESP32Marauder | MIT — MERGE | merged (parity target) — **LAN host-discovery winner** | none yet | Wi-Fi connection | Enumeration §1 |
| M150 | Port scan | ESP32Marauder | MIT — MERGE | merged (parity target) — **TCP port-scan winner** | none yet | Wi-Fi connection | Enumeration §1; requirements inherited: named service probes SSH 22, Telnet 23, SMTP 25, DNS 53, HTTP 80, HTTPS 443, RDP 3389 (from M151–M157) |
| M151 | SSH scan | ESP32Marauder | MIT — MERGE | deduped into M150 — CR-3 (service probe on a standard port) | — | Wi-Fi connection | Enumeration §1 |
| M152 | Telnet scan | ESP32Marauder | MIT — MERGE | deduped into M150 — CR-3 | — | Wi-Fi connection | Enumeration §1 |
| M153 | SMTP scan (TCP 25) | ESP32Marauder | MIT — MERGE | deduped into M150 — CR-3 | — | Wi-Fi connection | Enumeration §1 |
| M154 | DNS scan (TCP 53) | ESP32Marauder | MIT — MERGE | deduped into M150 — CR-3 | — | Wi-Fi connection | Enumeration §1 |
| M155 | HTTP scan (TCP 80) | ESP32Marauder | MIT — MERGE | deduped into M150 — CR-3 | — | Wi-Fi connection | Enumeration §1 |
| M156 | HTTPS scan (TCP 443) | ESP32Marauder | MIT — MERGE | deduped into M150 — CR-3 | — | Wi-Fi connection | Enumeration §1 |
| M157 | RDP scan (TCP 3389) | ESP32Marauder | MIT — MERGE | deduped into M150 — CR-3 | — | Wi-Fi connection | Enumeration §1 |
| M158 | Add SSID | ESP32Marauder | MIT — MERGE | merged (parity target) — SSID-list manager | none yet | display/keyboard | Enumeration §1 |
| M159 | Generate SSIDs | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1 |
| M160 | Clear SSIDs | ESP32Marauder | MIT — MERGE | deduped into M158 — CR-3 (list housekeeping) | — | none | Enumeration §1 |
| M161 | Save/load SSID and AP lists | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | SD or SPIFFS | Enumeration §1; list persistence, distinct from M8 export |
| M162 | Clear APs | ESP32Marauder | MIT — MERGE | deduped into M161 — CR-3 (list housekeeping) | — | none | Enumeration §1 |
| M163 | Select APs | ESP32Marauder | MIT — MERGE | merged (parity target) — **target-selection winner** | none yet | none | Enumeration §1; requirement inherited: multi-select (from M277) |
| M164 | Select Stations | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §1 |
| M165 | Set MACs | ESP32Marauder | MIT — MERGE | merged (parity target) — **self-MAC management winner** (convergent gap #11) | none yet | none | Enumeration §1; requirements inherited: randomize-on-boot option (from M565), on-demand randomize tool (from M614) |
| M166 | Select Evil Portal HTML | ESP32Marauder | MIT — MERGE | deduped into M101 — CR-3 (portal template selection is a portal sub-operation) | — | SD/SPIFFS | Enumeration §1 |
| M167 | Join WiFi | ESP32Marauder | MIT — MERGE | merged (parity target) — **client-join winner** | none yet | none | Enumeration §1 |
| M168 | Saved Wi-Fi profiles (multiple) | ESP32Marauder | MIT — MERGE | merged (parity target) — **saved-networks winner** | none yet | none | Enumeration §1; requirements inherited: up-to-6 networks with USE priority and per-network join result (from M487), station credential + radio settings (from M539) |
| M169 | Recon — Start WiFi | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | SD card | Enumeration §1; mission-grade collection, distinct from M9 schedules |
| M170 | Recon — Start BLE | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | SD card + Bluetooth radio | Enumeration §1 |
| M171 | Recon Desktop Tool | ESP32Marauder | MIT — MERGE | merged (parity target; host companion scope) | Host computer | host computer | Enumeration §1 |
| M172 | Direct Upload | ESP32Marauder | MIT — MERGE | merged (parity target) — **service-upload winner** | none yet | Wi-Fi + GPS-tagged logs | Enumeration §1; requirement inherited: WiGLE API-token upload (from M271) |
| M173 | GPS Data | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | GPS module | Enumeration §1; live fix display, distinct from M59 logging |
| M174 | NMEA Stream | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | GPS module | Enumeration §1 |
| M175 | GPS POI | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | GPS module | Enumeration §1 |
| M176 | Wardrive geofences | ESP32Marauder | MIT — MERGE | merged (parity target) — **geofence winner** | none yet | GPS module | Enumeration §1 |
| M177 | Device Info | ESP32Marauder | MIT — MERGE | merged (parity target) — **self-info screen winner** | none yet | none | Enumeration §1 |
| M178 | Settings | ESP32Marauder | MIT — MERGE | merged (parity target) — **the one Settings feature** (CR-5) | Settings (to be designed) | none | Enumeration §1; absorbs the settings-class rows deduped into it (M263, M345, M346, M465, M480, M538, M554) and the display-settings requirement from M182 |
| M179 | Update Firmware | ESP32Marauder | MIT — MERGE | merged (parity target) — **device firmware-update winner** (convergent gap #8) | none yet | SD card or Wi-Fi | Enumeration §1; requirements inherited: SD-card-at-boot update path (from M620), Wi-Fi OTA path (from M540) |
| M180 | SPIFFS Backup and Restore | ESP32Marauder | MIT — MERGE | merged (parity target) — **config backup/restore winner** (CR-5) | none yet | SPIFFS/SD | Enumeration §1 |
| M181 | SD File Browser | ESP32Marauder | MIT — MERGE | merged (parity target) — **on-device file-manager winner** (convergent gap #9) | none yet | SD card | Enumeration §1; requirements inherited: media view/playback + WiGLE upload (from M251), internal LittleFS management (from M252) |
| M182 | Display brightness | ESP32Marauder | MIT — MERGE | deduped into M178 — CR-5 (display setting) | — | display | Enumeration §1; **old_README-sourced** — provenance flag |
| M183 | Serial CLI | ESP32Marauder | MIT — MERGE | merged (parity target) — **serial CLI/shell winner** | none yet | USB serial/UART | Enumeration §1; primary headless interface, distinct from M99 |
| M184 | Flipper Zero companion | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Flipper Zero + expansion board | Enumeration §1 |
| M185 | Display menu | ESP32Marauder | MIT — MERGE | deduped into M3 — CR-5 (menu surface already rowed) | — | display + input | Enumeration §1 |
| M186 | Headless Mode | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | display-less target | Enumeration §1; **name-only verified** — provenance flag |
| M187 | Shutdown WiFi | ESP32Marauder | MIT — MERGE | deduped into M2 — CR-5 (radio power state belongs to the mode framework) | — | none | Enumeration §1; **old_README-sourced** — provenance flag |
| M188 | Shutdown BLE | ESP32Marauder | MIT — MERGE | deduped into M2 — CR-5 | — | Bluetooth radio | Enumeration §1; **old_README-sourced** — provenance flag |
| M189 | Draw | ESP32Marauder | MIT — MERGE | merged (parity target; novelty utility app) | none yet | display + touch/input | Enumeration §1; **old_README-sourced** — provenance flag |

### K2. Bruce (enumeration §2)

Provenance: README feature list read in full; wiki WiFi/BLE/GPS/Config
pages read in full. Wiki pages for RF, RFID, IR, FM, NRF24, Others, and
LoRa were **not** individually opened — wiki-only sub-features on those
pages are not in this count, so Bruce's true upstream total is higher.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M190 | Connect to WiFi | Bruce | AGPL-3.0 — MERGE | deduped into M167 — no-duplicates rule (client join is one capability) | — | none | Enumeration §2; requirement on M167: joining unlocks the connected-network tools |
| M191 | WiFi AP | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; device-as-AP mode for file/info sharing |
| M192 | Disconnect / Turn Off WiFi | Bruce | AGPL-3.0 — MERGE | deduped into M2 — CR-5 (radio power state) | — | none | Enumeration §2 |
| M193 | AP Info | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; own-link detail, distinct from M6 target detail |
| M194 | Beacon Spam | Bruce | AGPL-3.0 — MERGE | deduped into M125 — no-duplicates rule (same spam capability; its mode list is already covered by M125's inherited requirements) | — | none | Enumeration §2 |
| M195 | Scan Hosts | Bruce | AGPL-3.0 — MERGE | deduped into M149 — no-duplicates rule (ARP discovery winner; its per-host TCP scan is M150) | — | none | Enumeration §2 |
| M196 | ARP Spoofing | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; Blue pair: ARP-spoof detection, requirement on M20 (CR-7) |
| M197 | ARP Poisoning | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; distinct blast radius from M196 (random MACs, all hosts); Blue pair: requirement on M20 |
| M198 | NetCut | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; per-host ARP cut/resume with VIP exemptions; Blue pair: requirement on M20 |
| M199 | DHCP Starvation | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **DHCP-starvation winner** (convergent gap #7) | none yet | none | Enumeration §2; Blue pair: rogue-DHCP/starvation detection, requirement on M20 |
| M200 | MAC Flooding | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; Blue pair: requirement on M20 |
| M201 | TelNet client | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; remote-shell client |
| M202 | SSH client | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **SSH client winner** | none yet | none | Enumeration §2 |
| M203 | TCP Client | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2 |
| M204 | TCP Listener | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2 |
| M205 | SOCKS4 Proxy | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2 |
| M206 | WireGuard Tunneling | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2 |
| M207 | DPWO-ESP32 (default router credentials search) | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; distinct from M67 cracker |
| M208 | Channel Analyzer | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; per-channel utilisation view, distinct from M24 and M110 |
| M209 | Change MAC | Bruce | AGPL-3.0 — MERGE | deduped into M165 — no-duplicates rule (self-MAC winner) | — | none | Enumeration §2 |
| M210 | Brucegotchi | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; active Pwnagotchi peer behaviour — M100 is detection only; requirement inherited: Pwngrid faces/names spam incl. DoScreen (from M211) |
| M211 | Pwngrid spam faces & names | Bruce | AGPL-3.0 — MERGE | deduped into M210 — CR-3 (a mode of the peer feature, not a second feature) | — | none | Enumeration §2 |
| M212 | BLE Scan | Bruce | AGPL-3.0 — MERGE | deduped into M135 — no-duplicates rule (BLE discovery winner) | — | none | Enumeration §2 |
| M213 | BLE Keyboard | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **BLE HID winner** | none yet | Cardputer / T-Deck only per README | Enumeration §2; requirements inherited: mouse + media-remote emulation (from M526), BLE-transport BadKB (from M590) |
| M214 | iOS Spam | Bruce | AGPL-3.0 — MERGE | deduped into M143 — no-duplicates rule (Apple spam winner) | — | none | Enumeration §2; its AppleJuice/Apple TV payload set is a requirement on M143 |
| M215 | Windows Spam | Bruce | AGPL-3.0 — MERGE | deduped into M144 — no-duplicates rule (Windows spam winner) | — | none | Enumeration §2; custom-name capability is a requirement on M144 |
| M216 | Samsung Spam | Bruce | AGPL-3.0 — MERGE | deduped into M145 — no-duplicates rule (Samsung spam winner) | — | none | Enumeration §2 |
| M217 | Android Spam | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **Android/FastPair BLE spam winner** (CR-4) | none yet | none | Enumeration §2; Blue pair: M73 |
| M218 | Spam All | Bruce | AGPL-3.0 — MERGE | deduped into M143 — CR-3 (aggregate wrapper over the per-platform winners) | — | none | Enumeration §2 |
| M219 | Custom Spam | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; user-defined BLE spam payload with HID service; Blue pair: M73 |
| M220 | BLE Media Control | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | paired BLE device | Enumeration §2 |
| M221 | BLE Suite | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; named suite: Quick Vuln Scan (HFP CVE-2025-36911, FastPair), Deep Profiling, FastPair/HFP/Audio/HID attack suites, Universal Attack Chain — the largest single BLE gap in the old matrix |
| M222 | Jammer Full | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **sub-GHz jammer winner** (CR-2: Red, hold-to-confirm) | none yet | CC1101 or RF433 module | Enumeration §2; requirement inherited: intermittent/PWM mode (from M223); Blue pair: M21 Jam Detect |
| M223 | Jammer Intermittent | Bruce | AGPL-3.0 — MERGE | deduped into M222 — CR-3 (a transmit mode of the same jammer) | — | CC1101 or RF433 module | Enumeration §2 |
| M224 | RF Module support — CC1101 / RF433 T/R | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **sub-GHz backend-selection winner** | none yet | CC1101 / M5Stack RF433 | Enumeration §2; backend selection gates the M105 class |
| M225 | Read tag (13.56 MHz) | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **HF RFID/NFC read winner** (convergent gap #3) | none yet | PN532 / PN532Killer | Enumeration §2 |
| M226 | Read 125kHz | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2; LF read, upstream-separated from HF |
| M227 | Clone tag | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **tag-clone winner** | none yet | PN532 / PN532Killer | Enumeration §2 |
| M228 | Write NDEF records | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2 |
| M229 | AmiiboLink | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2 |
| M230 | Chameleon (on-device emulation support) | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2; distinct from M326 (control of an external Chameleon Ultra) |
| M231 | Write data | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2; raw write, distinct from M228 NDEF |
| M232 | Erase data | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **tag-erase winner** | none yet | PN532 / PN532Killer | Enumeration §2 |
| M233 | Save file (RFID) | Bruce | AGPL-3.0 — MERGE | deduped into M8 — CR-3 (export plumbing) | — | SD / LittleFS | Enumeration §2 |
| M234 | Load file (RFID) | Bruce | AGPL-3.0 — MERGE | deduped into M8 — CR-3 (export plumbing) | — | SD / LittleFS | Enumeration §2 |
| M235 | Emulate tag | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2 |
| M236 | TV-B-Gone | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **TV-B-Gone winner** (convergent gap #4) | none yet | IR TX LED | Enumeration §2; requirements inherited: Samsung smart-remote + multi-profile IR clone (from M609), BLE smart-light variant (from M464) |
| M237 | IR Receiver | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **IR capture winner** | none yet | IR RX | Enumeration §2; requirements inherited: runtime pin configuration (from M312), IR CLI surface (from M316) |
| M238 | Custom IR | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **IR replay winner** | none yet | IR TX/RX | Enumeration §2; protocol set NEC/NECext/SIRC/SIRC15/20/Samsung32/RC5/RC5X/RC6 + Flipper .ir; requirement inherited: saved-profile library with carrier frequency (from M507) |
| M239 | FM Broadcast standard | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **FM broadcast winner** | none yet | FM radio module | Enumeration §2; requirement inherited: stop control (from M241) |
| M240 | FM Broadcast reserved | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | FM radio module | Enumeration §2; separate band mode, upstream-listed separately |
| M241 | FM Broadcast stop | Bruce | AGPL-3.0 — MERGE | deduped into M239 — CR-3 (stop control, not a feature) | — | FM radio module | Enumeration §2 |
| M242 | FM Spectrum | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | FM radio module | Enumeration §2; FM-band spectrum, distinct from M24 |
| M243 | Hijack Traffic Announcements | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | FM radio module | Enumeration §2; **Blue pair: none exists anywhere in the union — flagged (CR-7)** |
| M244 | NRF24 Jammer | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **NRF24 jammer winner** (CR-2) | none yet | NRF24L01 | Enumeration §2; requirement inherited: nRF24 data-flood jammer presets (from M595); Blue pair: M21 |
| M245 | Mousejack | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **MouseJack injection winner** | none yet | NRF24L01 | Enumeration §2; Blue pair: M502 MouseJack Scan |
| M246 | JavaScript Interpreter | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **the one on-device scripting runtime** (CR-5; convergent gap #10) | none yet | none (excluded in LITE_VERSION) | Enumeration §2; requirement inherited: evaluate Lua as an alternate runtime binding — JS is the shipped runtime (from M364) |
| M247 | JS App Store | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **on-device store winner** (CR-5) | none yet | WiFi for install | Enumeration §2; requirement inherited: scripts + asset packs in the store (from M363) |
| M248 | Mic Spectrum | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **microphone spectrum winner** | none yet | microphone | Enumeration §2; requirement inherited: LED visualizer modes (from M339) |
| M249 | QR Codes — Custom | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **QR generator winner** | none yet | none | Enumeration §2; requirements inherited: PIX payload format (from M250), prank/funny-URL content pack (from M553) |
| M250 | QR Codes — PIX | Bruce | AGPL-3.0 — MERGE | deduped into M249 — CR-3 (a QR content type, not a second generator) | — | none | Enumeration §2 |
| M251 | SD Card Manager | Bruce | AGPL-3.0 — MERGE | deduped into M181 — no-duplicates rule (file-manager winner; Bruce's media view + WiGLE upload are requirements on it) | — | SD card | Enumeration §2 |
| M252 | LittleFS Manager | Bruce | AGPL-3.0 — MERGE | deduped into M181 — no-duplicates rule (internal-storage counterpart; requirement on M181) | — | none | Enumeration §2 |
| M253 | WebUI | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **WebUI winner** (convergent gap #9) | none yet | WiFi | Enumeration §2; requirements inherited: web file upload/download (from M528), remote command relay (from M288), whitelist configuration (from M580) |
| M254 | Megalodon | Bruce | AGPL-3.0 — MERGE | merged (parity target — **UNDOCUMENTED upstream**: named in the README "Others" menu, described nowhere fetched; row held open, cannot be scoped until upstream documents it) | none yet | unknown | Enumeration §2; **provenance flag — enumeration gap, not a spec**. **Navigation disposition (Dec 23, 2026, Lane 6): held — no home assigned; rule 1 cannot be applied to an undocumented function; assign by the normal rules if upstream documents it — see NAVIGATION-ASSIGNMENTS.md Reconciliation** |
| M255 | USB Keyboard | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **wired USB HID keyboard winner** | none yet | Cardputer / T-Deck only per README | Enumeration §2; manual HID mode, distinct from scripted M103 |
| M256 | iButton | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | iButton contact / header | Enumeration §2; entire 1-Wire key family, no prior row |
| M257 | LED Control | Bruce | AGPL-3.0 — MERGE | deduped into M3 — CR-5 (device cosmetics/UI layer) | — | RGB LED hardware | Enumeration §2 |
| M258 | Clock | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **timekeeping winner** (CR-5) | none yet | RTC where fitted | Enumeration §2; requirements inherited: clock display faces incl. status-bar analog/seven-segment (from M348, M349), RTC-backed clock surviving deep sleep (from M552), NTP/GPS/squad-hello clock sync plumbing (from M490) |
| M259 | ESP-NOW Send File | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; device-to-device transfer |
| M260 | ESP-NOW Receive File | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2 |
| M261 | ESP-NOW Send Commands | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2; remote-control mode, distinct from file transfer |
| M262 | ESP-NOW Receive Commands | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §2 |
| M263 | Config menu | Bruce | AGPL-3.0 — MERGE | deduped into M178 — CR-5 (the one Settings feature) | — | none | Enumeration §2 |
| M264 | UI Theme loading | Bruce | AGPL-3.0 — MERGE | deduped into M3 — CR-5 (theming is the UI layer; M96 covers alert skins specifically) | — | SD / LittleFS | Enumeration §2 |
| M265 | LED Effects | Bruce | AGPL-3.0 — MERGE | deduped into M3 — CR-5 (cosmetic LED layer) | — | RGB LED hardware | Enumeration §2 |
| M266 | Startup App / InstaBoot | Bruce | AGPL-3.0 — MERGE | deduped into M1 — CR-3 (boot-behaviour configuration is M1's scope) | — | none | Enumeration §2 |
| M267 | Mass Storage mode | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **USB mass-storage winner** | none yet | USB | Enumeration §2 |
| M268 | PN532 BLE mode | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 | Enumeration §2; PN532 exposed over BLE |
| M269 | PN532 UART mode | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 | Enumeration §2; PN532 exposed over UART |
| M270 | Companion Apps | Bruce | AGPL-3.0 — MERGE | merged (parity target; companion scope — desktop/Android app + iOS BLE remote are separate upstream projects, counted as the companion surface of the union) | Phone / PC | phone / PC | Enumeration §2 |
| M271 | WiGLE Upload | Bruce | AGPL-3.0 — MERGE | deduped into M172 — no-duplicates rule (service-upload winner; WiGLE API-token upload is a requirement on it) | — | WiFi + GPS wardriving file | Enumeration §2 |

### K3. GhostESP Revival (enumeration §3)

Provenance: full current README (v2.2), docs index, docs Wi-Fi landing
page, ghostesp.net/features and /compare read. Docs sub-pages beyond
Wi-Fi (BLE, NFC, SubGHz, LoRa, Ethernet, Camera, USB, GhostScript) were
**not** individually fetched — per-page-only features may be missed; the
CLI reference (hundreds of commands) was sampled, not exhaustively
enumerated. Counts are of documentation-*named* features, not
verified-implemented ones.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M272 | Channel switch test | GhostESP Revival | GPL-3.0 — MERGE | deduped into M132 — no-duplicates rule (channel-switch winner; this is its test-mode framing) | — | none | Enumeration §3; requirement on M132: test-mode framing |
| M273 | GTK abuse / client isolation testing | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; CR-2 deauth family; Blue pair: M20 |
| M274 | EAPOL logoff test | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; CR-2 deauth family; Blue pair: M20 |
| M275 | Beacon spam (single / list / random / Rickroll) | GhostESP Revival | GPL-3.0 — MERGE | deduped into M125 — no-duplicates rule (beacon-spam winner; all four modes already covered there) | — | none | Enumeration §3 |
| M276 | AP scan / STA scan / scanall | GhostESP Revival | GPL-3.0 — MERGE | deduped into M118 — no-duplicates rule (scan winners M118/M119 + combined-mode requirement) | — | none | Enumeration §3 |
| M277 | Multi-select APs and stations | GhostESP Revival | GPL-3.0 — MERGE | deduped into M163 — CR-3 (selection behaviour of the target-selection winners) | — | none | Enumeration §3; requirement on M163/M164: multi-select |
| M278 | Probe request listening (auto-spawned Evil Twin) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; automation layer beyond M101/M408 |
| M279 | Per-frame capture metadata (signal/channel/rate, VLAN, RTS/CTS/ACK) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; capture-fidelity upgrade landing in the M90/M99 pipeline |
| M280 | DHCP starvation | GhostESP Revival | GPL-3.0 — MERGE | deduped into M199 — no-duplicates rule (DHCP-starvation winner) | — | none | Enumeration §3 |
| M281 | ARP / port / SSH / local IP scanners | GhostESP Revival | GPL-3.0 — MERGE | deduped into M149 — no-duplicates rule (host-discovery winner; port half is M150, SSH probe is a requirement on M150) | — | none | Enumeration §3 |
| M282 | mDNS discovery / NetBIOS scan / HTTP banner scan / SNMP probe | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **service-discovery suite winner** | none yet | none | Enumeration §3; distinct from M83 |
| M283 | Passive local-name sniffer (mdnssniff) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; passive counterpart to M282 |
| M284 | PineAP detection | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **rogue-AP detection winner** | none yet | none | Enumeration §3; requirement inherited: many-SSID BSSID heuristic + SSID list with RSSI (from M542) |
| M285 | WPS detection | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **WPS detection winner** | none yet | none | Enumeration §3; Blue pair to M452 WPS Auditor |
| M286 | Custom channel-hopping plans | GhostESP Revival | GPL-3.0 — MERGE | deduped into M9 — CR-3 (configuration of the scan-schedule engine) | — | none | Enumeration §3; requirement on M9: user channel-hop plans |
| M287 | DNS Sinkhole | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; blocklist-based NXDOMAIN blocking — a defensive network mode, no pair needed |
| M288 | Web UI + filesystem + remote command relay | GhostESP Revival | GPL-3.0 — MERGE | deduped into M253 — no-duplicates rule (WebUI winner) | — | none | Enumeration §3; requirement on M253: remote command relay |
| M289 | SMB / NetBIOS enumeration & SNMP MIB walk | GhostESP Revival | GPL-3.0 — MERGE | deduped into M83 — no-duplicates rule (SMB explorer winner) | — | none | Enumeration §3; requirement on M83: SNMP MIB walk |
| M290 | Packet Visualizer | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; visualisation layer over M90/M99 captures |
| M291 | BLE scan modes (general, AirTag, Flipper, raw) | GhostESP Revival | GPL-3.0 — MERGE | deduped into M135 — no-duplicates rule (BLE discovery winner; the named modes are requirements on it) | — | none | Enumeration §3 |
| M292 | BLE advertisement scan with OUI/vendor filtering + RGB match pulses | GhostESP Revival | GPL-3.0 — MERGE | deduped into M135 — CR-3 (filtering variant of the discovery winner) | — | RGB LED board | Enumeration §3; requirements on M135: OUI/vendor filtering, LED match indication |
| M293 | BLE spam modes (Apple, Microsoft, Samsung, Google, Random, custom name) | GhostESP Revival | GPL-3.0 — MERGE | deduped into M143 — CR-3/CR-4 (combined row; the per-platform winners M143–M146 + M217 carry the payloads) | — | not on ESP32-S2 | Enumeration §3 |
| M294 | BLE packet capture | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **BLE capture winner** | none yet | none | Enumeration §3; BLE analogue of M90 |
| M295 | BLE stream to Wireshark | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | USB host | Enumeration §3; BLE analogue of M99 |
| M296 | Flipper finder + RSSI | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; named device-finder, distinct from generic M17 |
| M297 | BLE skimmer detection | GhostESP Revival | GPL-3.0 — MERGE | deduped into M466 — no-duplicates rule (skimmer-detection winner) | — | none | Enumeration §3 |
| M298 | BLE device detect scan (bledetect) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; classified detection list (Tile, SmartTag, Chipolo, AirPods, Apple Watch, FindMy clones, Fast Pair/Find Hub, hearing aids, exposure beacons, Chameleon Ultra) — broader than M17/M87 |
| M299 | Aerial (drone) detector with threat classification | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §3; threat-classification layer on M109 detection |
| M300 | GhostLink BLE bridge to Android companion app | GhostESP Revival | GPL-3.0 — MERGE | deduped into M377 — CR-3 (a sub-feature of the GhostLink link) | — | second ESP32 / Android | Enumeration §3 |
| M301 | USB keyboard host mode | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | ESP32-S3 builds | Enumeration §3; device hosts a keyboard — distinct from M103 execution |
| M302 | USB SD card passthrough | GhostESP Revival | GPL-3.0 — MERGE | deduped into M267 — no-duplicates rule (USB mass-storage winner) | — | ESP32-S3 with SD slot | Enumeration §3 |
| M303 | Remote keyboard control over GhostLink | GhostESP Revival | GPL-3.0 — MERGE | deduped into M377 — CR-3 (GhostLink sub-feature) | — | GhostLink peer | Enumeration §3 |
| M304 | BadUSB identity options (VID/PID/manufacturer/product/layout/randomize) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | USB HID board | Enumeration §3; identity-spoofing layer on M103 |
| M305 | BadUSB trackpad | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | USB HID board | Enumeration §3 |
| M306 | BadUSB mouse jiggler | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **mouse-jiggler winner** | none yet | USB HID board | Enumeration §3 |
| M307 | BadUSB type_char CLI | GhostESP Revival | GPL-3.0 — MERGE | deduped into M103 — CR-3 (CLI granularity of BadUSB execution) | — | USB HID board | Enumeration §3 |
| M308 | USB HID keyboard output mode | GhostESP Revival | GPL-3.0 — MERGE | deduped into M255 — no-duplicates rule (wired USB HID keyboard winner) | — | USB HID board | Enumeration §3 |
| M309 | Dedicated WebUI BadUSB page | GhostESP Revival | GPL-3.0 — MERGE | deduped into M103 — CR-3 (a control surface for BadUSB, not a capability) | — | none | Enumeration §3; requirement on M103: web control page (rides M253) |
| M310 | IR TX/RX | GhostESP Revival | GPL-3.0 — MERGE | deduped into M237 — no-duplicates rule (IR capture winner; its TX half is M238) | — | IR TX/RX board | Enumeration §3 |
| M311 | IR learn mode | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **IR learn winner** | none yet | IR RX board | Enumeration §3; requirement inherited: guided easy-learn with auto-naming (from M313) |
| M312 | Runtime IR TX/RX pin configuration | GhostESP Revival | GPL-3.0 — MERGE | deduped into M237 — CR-3 (configuration of the IR winners) | — | IR board | Enumeration §3 |
| M313 | IR easy learn mode | GhostESP Revival | GPL-3.0 — MERGE | deduped into M311 — CR-3 (guided variant of learn) | — | selected boards (e.g. T-Embed) | Enumeration §3 |
| M314 | Flipper .ir file support | GhostESP Revival | GPL-3.0 — MERGE | deduped into M112 — CR-3 (format interop, IR instance) | — | SD card | Enumeration §3 |
| M315 | Universal library IR transmit | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **universal-remote winner** | none yet | IR TX board | Enumeration §3 |
| M316 | IR CLI tools | GhostESP Revival | GPL-3.0 — MERGE | deduped into M237 — CR-3 (CLI surface of the IR domain) | — | IR board | Enumeration §3 |
| M317 | IR dazzler (38 kHz high duty) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | IR TX board | Enumeration §3; Blue pair: none in union beyond generic M21-class RF detection — noted |
| M318 | PN532 NTAG / MIFARE Classic support | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **NFC toolkit core winner** | none yet | PN532 module | Enumeration §3; requirement inherited: sector/block dump with keys (from M511) |
| M319 | ST25R3916 NFC backend (EMV, DESFire, PicoPass, iCLASS) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | ST25R3916 module | Enumeration §3; second backend, distinct card families; requirement inherited: DESFire detection (from M325) |
| M320 | Flipper .nfc import/export | GhostESP Revival | GPL-3.0 — MERGE | deduped into M112 — CR-3 (format interop, NFC instance) | — | SD card | Enumeration §3 |
| M321 | MIFARE Classic dictionary attack | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | NFC reader | Enumeration §3; requirement inherited: the full embedded key dictionary as a data asset (from M322); Blue pair: card posture checks, requirement on M55 (CR-7) |
| M322 | Full embedded MIFARE Classic dictionary | GhostESP Revival | GPL-3.0 — MERGE | deduped into M321 — CR-3 (data asset supporting the attack, not a feature) | — | NFC reader | Enumeration §3 |
| M323 | MIFARE Classic hardnested recovery | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | NFC reader | Enumeration §3; distinct algorithm from M321; Blue pair: requirement on M55 |
| M324 | Flipper NFC parser set (25+ formats) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | NFC reader | Enumeration §3; transit/payment card parser library (BIP, Clipper, Troika, Saflok, Gallagher, et al.) |
| M325 | MIFARE DESFire detection | GhostESP Revival | GPL-3.0 — MERGE | deduped into M319 — CR-3 (detection subset of the ST25R3916 backend) | — | NFC reader | Enumeration §3 |
| M326 | Chameleon Ultra support (CLI + UI + BLE control) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **external Chameleon Ultra control winner** | none yet | BLE | Enumeration §3; distinct from M230 on-device emulation support |
| M327 | Chameleon Ultra HF/LF RFID scan + reader controls | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | Chameleon Ultra | Enumeration §3 |
| M328 | SubGHz signal scanning across 64 channels | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | CC1101 | Enumeration §3; wide scan mode, distinct from M105 capture/replay |
| M329 | 20+ SubGHz protocol decoders | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **Sub-GHz protocol-decoder winner** | none yet | CC1101 | Enumeration §3 |
| M330 | Saved signals as .sub files | GhostESP Revival | GPL-3.0 — MERGE | deduped into M112 — CR-3 (format interop, SubGHz instance) | — | CC1101 + SD | Enumeration §3 |
| M331 | Flipper SubGHz Key File format compatibility | GhostESP Revival | GPL-3.0 — MERGE | deduped into M112 — CR-3 (format interop instance) | — | CC1101 | Enumeration §3 |
| M332 | CC1101 hardware support | GhostESP Revival | GPL-3.0 — MERGE | deduped into M224 — CR-3 (hardware enablement for the sub-GHz backend) | — | CC1101 | Enumeration §3 |
| M333 | SubGHz full CLI support | GhostESP Revival | GPL-3.0 — MERGE | deduped into M105 — CR-3 (CLI surface of the sub-GHz feature) | — | CC1101 | Enumeration §3; requirement on M105: full CLI control |
| M334 | SubGHz remote radio support via GhostLink | GhostESP Revival | GPL-3.0 — MERGE | deduped into M377 — CR-3 (GhostLink sub-feature) | — | GhostLink peer + CC1101 | Enumeration §3 |
| M335 | I2S DAC audio player (MP3) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; media app) | none yet | I2S DAC board | Enumeration §3 |
| M336 | Audio receiver (TLV320DAC I2S) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; board audio support) | none yet | TLV320DAC board | Enumeration §3 |
| M337 | T-Deck onboard MAX98357A speaker amp support | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; board support) | none yet | LilyGo T-Deck | Enumeration §3 |
| M338 | Music visualizer (RGB LED) | GhostESP Revival | GPL-3.0 — MERGE | deduped into M3 — CR-5 (cosmetic LED layer) | — | RGB LED board | Enumeration §3 |
| M339 | Microphone spectrum / MIC visualizer | GhostESP Revival | GPL-3.0 — MERGE | deduped into M248 — no-duplicates rule (mic-spectrum winner; its LED modes are a requirement there) | — | microphone board | Enumeration §3 |
| M340 | Custom asset packs from SD | GhostESP Revival | GPL-3.0 — MERGE | deduped into M3 — CR-5 (theming system) | — | SD + display | Enumeration §3 |
| M341 | 21 colour themes | GhostESP Revival | GPL-3.0 — MERGE | deduped into M3 — CR-5 (theming) | — | display | Enumeration §3 |
| M342 | Toast notification system | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | display | Enumeration §3; UI platform — matches the toast queue adopted from the UI reels |
| M343 | Persistent status bar with level badge | GhostESP Revival | GPL-3.0 — MERGE | deduped into M3 — CR-5 (UI chrome of the shell) | — | display | Enumeration §3; requirement on M3: status bar (badge ties to M365) |
| M344 | Touch drag scroll + tap-to-wake | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | touchscreen board | Enumeration §3; input behaviour — core to a resistive-touch product |
| M345 | Configurable screen timeout, brightness, orientation | GhostESP Revival | GPL-3.0 — MERGE | deduped into M178 — CR-5 (display settings) | — | display | Enumeration §3 |
| M346 | Country selector, Row Height setting, T-Embed rotary detent mode | GhostESP Revival | GPL-3.0 — MERGE | deduped into M178 — CR-5 (settings bundle) | — | varies | Enumeration §3 |
| M347 | Idle animations (9 named) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **idle/background animation winner** | none yet | display | Enumeration §3; Game of Life, Ghost, Starfield, HUD, Matrix, Flying Ghosts, Spiral, Falling Leaves, Bouncing Text |
| M348 | On-screen Clock | GhostESP Revival | GPL-3.0 — MERGE | deduped into M258 — no-duplicates rule (timekeeping winner; display faces are a requirement there) | — | display | Enumeration §3 |
| M349 | Status-bar clock with analog and seven-segment faces | GhostESP Revival | GPL-3.0 — MERGE | deduped into M258 — CR-3 (a face of the clock, not a second clock) | — | display | Enumeration §3 |
| M350 | Compass screen (magnetometer) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | magnetometer board | Enumeration §3 |
| M351 | Accelerometer screen | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | accelerometer board | Enumeration §3 |
| M352 | ENV-III sensor screen | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | ENV-III (SHT30+QMP6988) | Enumeration §3 |
| M353 | Trackpad / cursor control | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | display/touch board | Enumeration §3 |
| M354 | Setup wizard with Home Wi-Fi configuration | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | display | Enumeration §3; first-run onboarding, distinct from M2 mode pick |
| M355 | Accessibility settings | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **accessibility winner** | none yet | display | Enumeration §3; font size, high contrast, reduced motion, input repeat, epilepsy-safe mode; requirement inherited: terminal font sizing (from M356) |
| M356 | Terminal font size control | GhostESP Revival | GPL-3.0 — MERGE | deduped into M355 — CR-3 (accessibility subset) | — | display | Enumeration §3 |
| M357 | Rave mode | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; cosmetic display mode) | none yet | display build | Enumeration §3 |
| M358 | DRV2605 haptic feedback | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; board support) | none yet | S3TWatch / DRV2605 | Enumeration §3 |
| M359 | Native SD app system | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | PSRAM + display | Enumeration §3; sandboxed native apps with permissions and scoped storage — the app platform itself, distinct from M3 launcher |
| M360 | Ghost Build Tool (gbt) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; host tooling scope) | Host PC | host PC | Enumeration §3 |
| M361 | Plugin / app SDK and example apps | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **SDK winner** | none yet | PSRAM | Enumeration §3; requirement inherited: the Plugin UI API surface detail (from M362) |
| M362 | Plugin UI API additions | GhostESP Revival | GPL-3.0 — MERGE | deduped into M361 — CR-3 (API detail of the SDK) | — | PSRAM | Enumeration §3 |
| M363 | Cloud Store | GhostESP Revival | GPL-3.0 — MERGE | deduped into M247 — no-duplicates rule (one on-device store ships; winner is the JS App Store) | — | Wi-Fi | Enumeration §3; its scripts + asset-pack scope is a requirement on M247 |
| M364 | GhostScript (sandboxed Lua 5.4 runtime) | GhostESP Revival | GPL-3.0 — MERGE | deduped into M246 — CR-5 (one scripting runtime ships; JS wins on ecosystem and documentation) | — | SD card | Enumeration §3; Lua recorded as an alternate-binding requirement on M246 |
| M365 | Ghostchi virtual pet companion | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **the one mascot system** (CR-6) | none yet | display | Enumeration §3; 50-level XP, 27 XP sources, passive/aggressive modes, companion lockscreen, mood, level-up toasts; requirements inherited from the deduped SquachWatch mascot rows: outfits earned by catches (M478), companion pets (M479), field guide (M481), detection-type compendium cards (M482), dice encounters (M483), detection bingo (M484), lifetime stats diary (M485), mascot interaction (M486), POSEIDON hunt-mode personalities (M611) |
| M366 | Game Boy / Game Boy Color emulator | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; entertainment app) | none yet | PSRAM + display | Enumeration §3 |
| M367 | On-device Info screen | GhostESP Revival | GPL-3.0 — MERGE | deduped into M177 — no-duplicates rule (self-info winner) | — | display | Enumeration §3 |
| M368 | glbench GhostLink throughput benchmark and link statistics | GhostESP Revival | GPL-3.0 — MERGE | deduped into M377 — CR-3 (GhostLink diagnostic) | — | GhostLink peer | Enumeration §3 |
| M369 | Wired + web screen mirroring | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | USB | Enumeration §3 |
| M370 | TLS SNI / HTTP / FTP credential capture over Ethernet | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | W5500 Ethernet | Enumeration §3; wired credential capture, distinct from M82; Blue pair: credential-capture detection, requirement on M20 (CR-7) |
| M371 | DIAL / Chromecast V2 support (DIAL Connect) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **casting winner** | none yet | LAN Wi-Fi | Enumeration §3 |
| M372 | RGB LED modes + neopixel brightness | GhostESP Revival | GPL-3.0 — MERGE | deduped into M3 — CR-5 (cosmetic/feedback layer) | — | RGB/neopixel board | Enumeration §3 |
| M373 | Timezone configuration + NTP time set | GhostESP Revival | GPL-3.0 — MERGE | deduped into M258 — CR-5 (timekeeping) | — | none | Enumeration §3 |
| M374 | Camera motion detection with SD snapshot capture and Discord webhook alerts | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | XIAO ESP32-S3 Sense / camera board | Enumeration §3; own-camera motion mode, distinct from M31 census |
| M375 | NRF24 passive 2.4 GHz jamming detection | GhostESP Revival | GPL-3.0 — MERGE | deduped into M21 — no-duplicates rule (Jam Detect winner; upstream splits it from M89, the split is recorded here) | — | NRF24 module | Enumeration §3 |
| M376 | 802.15.4 / Zigbee channel capture | GhostESP Revival | GPL-3.0 — MERGE | deduped into M74 — no-duplicates rule (second upstream line for the same capability) | — | ESP32-C5/C6 | Enumeration §3 |
| M377 | GhostLink (dual-device command and display interface) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **paired-device link winner** | none yet | two ESP32s | Enumeration §3; sub-features deduped into it: BLE bridge to Android app (M300), remote keyboard control (M303), peer SubGHz radio (M334), link benchmark (M368), Android companion control (M381); its wardriving split maps to M113/M114; distinct from M60 mesh sensing (a two-device link, not a multi-node network) and from the deduped M92 |
| M378 | Battery monitoring / fuel gauge support (BQ27220) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; board support) | none yet | fuel-gauge board | Enumeration §3 |
| M379 | Sensor / RTC hardware support (PCF8563) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; board support) | none yet | PCF8563 board | Enumeration §3 |
| M380 | M5 Cardputer / Cardputer ADV keyboard support | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; board support) | none yet | Cardputer boards | Enumeration §3 |
| M381 | Android companion app | GhostESP Revival | GPL-3.0 — MERGE | deduped into M377 — CR-3 (the GhostLink companion surface) | — | Android phone | Enumeration §3 |
| M382 | Display driver support (CH422G / ST7262 / AXS15231B / APX2102) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; board support) | none yet | respective boards | Enumeration §3 |
| M383 | CrowPanel 1.28" rotary display with USB audio volume/mute control | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; board support) | none yet | CrowPanel 1.28" Rotary | Enumeration §3 |
| M384 | Light-sleep idle + frequency scaling + Wi-Fi power saving | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **power-management winner** | none yet | none | Enumeration §3; requirements inherited: deep-sleep state (from M537), GPS power-down (from M529), pocket mode + charge mode + screen timeout/dim (from M472) |
| M385 | SD config backup / restore | GhostESP Revival | GPL-3.0 — MERGE | deduped into M180 — CR-5 (config backup/restore winner) | — | SD card | Enumeration §3 |
| M386 | MeshCore companion stack | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **MeshCore winner** (convergent gap #12) | none yet | SX1262/SX1276/LLCC68 (Heltec V3, T-Deck, CrowPanel) | Enumeration §3; distinct from Meshtastic M65 and the deduped SquachMesh M97; Red pair: M456 PoisonCore |
| M387 | On-screen LoRa view (node list, map, chat, packet log) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | LoRa board + display | Enumeration §3; UI for M65 / M386 |
| M388 | Encrypted LoRa chat and Ed25519 PKI direct messages | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | LoRa board | Enumeration §3; secure messaging layer over M65 |
| M389 | MeshCore adverts, group and direct text, contacts and channels | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | LoRa board | Enumeration §3; the MeshCore stack's named messaging feature set |

### K4. Evil-M5Project (enumeration §4)

Provenance: the wiki Compatibility table (111 module rows, upstream's
"full per-module, per-device support table" for V2.0.0) read in full.
**Granularity limit:** the umbrella rows (Cap Sub-GHz, Cap NFC,
Cap LoRaWAN) hide sub-tools the table does not name individually — the
true sub-feature count exceeds 111 and cannot be fully enumerated from
the accessible V2 sources. One wiki page fetch hit a 429 and was not
retried.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M390 | Scan WiFi | Evil-M5Project | MIT — MERGE | deduped into M118 — no-duplicates rule (AP-scan winner) | — | none | Enumeration §4 |
| M391 | Select Network | Evil-M5Project | MIT — MERGE | deduped into M163 — CR-3 (target selection) | — | none | Enumeration §4 |
| M392 | Clone & Details | Evil-M5Project | MIT — MERGE | deduped into M408 — CR-3 (AP cloning + details is the Evil Twin setup step) | — | none | Enumeration §4; requirement on M408 |
| M393 | Set Wifi SSID | Evil-M5Project | MIT — MERGE | deduped into M101 — CR-3 (portal configuration) | — | none | Enumeration §4 |
| M394 | Set Wifi Password | Evil-M5Project | MIT — MERGE | deduped into M101 — CR-3 (portal configuration) | — | none | Enumeration §4 |
| M395 | Set Mac Address | Evil-M5Project | MIT — MERGE | deduped into M165 — no-duplicates rule (self-MAC winner; convergent gap #11) | — | none | Enumeration §4 |
| M396 | Stop Captive Portal | Evil-M5Project | MIT — MERGE | deduped into M101 — CR-3 (portal lifecycle) | — | none | Enumeration §4 |
| M397 | Change Portal | Evil-M5Project | MIT — MERGE | deduped into M101 — CR-3 (portal configuration) | — | none | Enumeration §4 |
| M398 | Check Credentials | Evil-M5Project | MIT — MERGE | deduped into M101 — CR-3 (portal output) | — | none | Enumeration §4 |
| M399 | Delete All Creds | Evil-M5Project | MIT — MERGE | deduped into M101 — CR-3 (portal housekeeping) | — | none | Enumeration §4 |
| M400 | Monitor Status | Evil-M5Project | MIT — MERGE | deduped into M4 — CR-3 (dashboard/status surface already rowed) | — | none | Enumeration §4 |
| M401 | Probe Attack | Evil-M5Project | MIT — MERGE | deduped into M81 — CR-3 (probe handling is Karma's input mechanism) | — | none | Enumeration §4 |
| M402 | Probe Sniffing | Evil-M5Project | MIT — MERGE | deduped into M81 — CR-3 (probe capture feeds Karma; the standalone sniff mode is M121) | — | none | Enumeration §4 |
| M403 | Select Probe | Evil-M5Project | MIT — MERGE | deduped into M81 — CR-3 (Karma sub-operation) | — | none | Enumeration §4 |
| M404 | Delete Probe | Evil-M5Project | MIT — MERGE | deduped into M81 — CR-3 (Karma housekeeping) | — | none | Enumeration §4 |
| M405 | Delete All Probes | Evil-M5Project | MIT — MERGE | deduped into M81 — CR-3 (Karma housekeeping) | — | none | Enumeration §4 |
| M406 | Beacon Spam | Evil-M5Project | MIT — MERGE | deduped into M125 — no-duplicates rule (beacon-spam winner) | — | none | Enumeration §4 |
| M407 | Auto Deauther | Evil-M5Project | MIT — MERGE | deduped into M104 — CR-3 (automation variant of deauth; cf. M106) | — | none | Enumeration §4 |
| M408 | Evil Twin | Evil-M5Project | MIT — MERGE | merged (parity target) — **Evil Twin winner** | none yet | none | Enumeration §4; distinct from captive portal M101 alone; requirement inherited: clone + details view (from M392) |
| M409 | Sniff Raw Clients | Evil-M5Project | MIT — MERGE | deduped into M90 — CR-3 (raw capture variant) | — | none | Enumeration §4 |
| M410 | Connect to network | Evil-M5Project | MIT — MERGE | deduped into M167 — no-duplicates rule (client-join winner) | — | none | Enumeration §4 |
| M411 | SSH Shell | Evil-M5Project | MIT — MERGE | deduped into M202 — no-duplicates rule (SSH client winner) | — | none | Enumeration §4 |
| M412 | Scan IP Ports | Evil-M5Project | MIT — MERGE | deduped into M150 — no-duplicates rule (port-scan winner) | — | none | Enumeration §4 |
| M413 | Scan Network Hosts | Evil-M5Project | MIT — MERGE | deduped into M149 — no-duplicates rule (host-discovery winner) | — | none | Enumeration §4 |
| M414 | Scan Network List | Evil-M5Project | MIT — MERGE | deduped into M149 — CR-3 (scan-result management) | — | none | Enumeration §4 |
| M415 | Web Crawler | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; distinct recon module |
| M416 | PwnGrid Spam | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; offensive counterpart to M100 detection (cf. M210/M211 peer spam) |
| M417 | Skimmer Detector | Evil-M5Project | MIT — MERGE | deduped into M466 — no-duplicates rule (skimmer-detection winner) | — | none | Enumeration §4 |
| M418 | Mouse Jiggler | Evil-M5Project | MIT — MERGE | deduped into M306 — no-duplicates rule (jiggler winner) | — | USB-HID-capable board | Enumeration §4 |
| M419 | Bluetooth Keyboard | Evil-M5Project | MIT — MERGE | deduped into M213 — no-duplicates rule (BLE HID winner) | — | Cardputer only in upstream table | Enumeration §4 |
| M420 | Reverse TCP Tunnel | Evil-M5Project | MIT — MERGE | merged (parity target) — **reverse-tunnel winner** | none yet | none | Enumeration §4; **Blue pair: none exists anywhere in the union — flagged (CR-7)** |
| M421 | DHCP Starvation | Evil-M5Project | MIT — MERGE | deduped into M199 — no-duplicates rule (DHCP-starvation winner) | — | none | Enumeration §4 |
| M422 | Rogue DHCP STA | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; hijack-chain component (gap #7); Blue pair: requirement on M20 |
| M423 | Rogue DHCP AP | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; AP-mode variant, upstream-listed separately; Blue pair: requirement on M20 |
| M424 | Switch DNS | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; hijack-chain component; Blue pair: requirement on M20 |
| M425 | Network Hijacking | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; upstream names the automated chain itself (starvation + rogue DHCP + DNS spoof + portal) as a module; Blue pair: requirement on M20 |
| M426 | HoneyPot | Evil-M5Project | MIT — MERGE | merged (parity target) — **network honeypot winner** | none yet | none | Enumeration §4; distinct from M70 BLE GATT honeypot; requirement inherited: fake Telnet service (from M607) |
| M427 | LLM Chat Stream | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | M5 LLM Module | Enumeration §4; hardware-gated accessory feature |
| M428 | SD on USB | Evil-M5Project | MIT — MERGE | deduped into M267 — no-duplicates rule (USB mass-storage winner) | — | USB-capable ESP32-S3 boards | Enumeration §4 |
| M429 | WPAD Abuse | Evil-M5Project | MIT — MERGE | deduped into M82 — CR-3 (Responder-suite sub-technique) | — | none | Enumeration §4; requirement on M82: WPAD technique |
| M430 | Clean NTLMv2 duplicate | Evil-M5Project | MIT — MERGE | deduped into M67 — CR-3 (cracker housekeeping) | — | none | Enumeration §4 |
| M431 | FileManager | Evil-M5Project | MIT — MERGE | deduped into M181 — no-duplicates rule (file-manager winner; convergent gap #9) | — | SD card | Enumeration §4 |
| M432 | UART Shell | Evil-M5Project | MIT — MERGE | deduped into M183 — no-duplicates rule (serial shell winner) | — | none | Enumeration §4 |
| M433 | SIP Toolkit | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; distinct protocol toolkit |
| M434 | CCTV Toolkit | Evil-M5Project | MIT — MERGE | deduped into M34 — no-duplicates rule (LAN camera audit is the NVR/DVR Audit's scope) | — | none | Enumeration §4; requirement on M34: LAN CCTV service audit |
| M435 | SSDP Poisoner | Evil-M5Project | MIT — MERGE | merged (parity target) — **SSDP poisoner winner** | none yet | none | Enumeration §4; Blue pair: SSDP/UPnP enumeration M602 + M439 (CR-7) |
| M436 | SkyJack | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; drone takeover tool; Blue pair: M109 Remote ID detection |
| M437 | BLENameFlood | Evil-M5Project | MIT — MERGE | deduped into M495 — no-duplicates rule (generic BLE advertisement flooding is the BLE Spoofer's scope) | — | none | Enumeration §4 |
| M438 | Wall Of Airtag | Evil-M5Project | MIT — MERGE | deduped into M137 — no-duplicates rule (AirTag detection winner) | — | none | Enumeration §4 |
| M439 | List UPnP Mapping | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; gateway NAT-mapping audit, distinct from M602 device enumeration |
| M440 | UPnP NAT | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; active counterpart to M439 |
| M441 | LDAPDump | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; enterprise directory recon |
| M442 | IMSI Catcher | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none stated in sources fetched (upstream table marks it available on all listed boards) | Enumeration §4; **cellular interception class; Blue pair: none exists anywhere in the union — flagged (CR-7); cellular hardware basis undocumented upstream — provenance flag**. **Navigation disposition (Dec 23, 2026, Lane 6): held — no home assigned; needs a rule-11 taxonomy amendment (no cellular category exists) AND a documented cellular hardware basis, decided together if a cellular adapter enters the board list — see NAVIGATION-ASSIGNMENTS.md Reconciliation** |
| M443 | Open Wifi Checker | Evil-M5Project | MIT — MERGE | deduped into M23 — CR-3 (posture check inside Privacy Checkup) | — | none | Enumeration §4 |
| M444 | Autodiscover Abuse | Evil-M5Project | MIT — MERGE | deduped into M82 — CR-3 (Responder-suite sub-technique) | — | none | Enumeration §4; requirement on M82: Exchange Autodiscover technique |
| M445 | CIW Zeroclick | Evil-M5Project | MIT — MERGE | merged (parity target) — **CIW payload-library winner** | none yet | none | Enumeration §4; SSID-delivered payload set; upstream gives no expansion of "CIW" in sources fetched; Blue pair: payload-SSID detection, requirement on M20 |
| M446 | TagTinker ESL | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | 2.4 GHz radio; Cardputer/StickS3/StickC-class boards | Enumeration §4; entirely new device class (electronic shelf labels) |
| M447 | Totem Compass | Evil-M5Project | MIT — MERGE | deduped into M18 — CR-3 (locate-by-direction is Locate Mode) | — | none | Enumeration §4 |
| M448 | Cap NFC | Evil-M5Project | MIT — MERGE | deduped into M225 — no-duplicates rule (umbrella row; its named sub-capabilities map to the NFC toolkit rows M225–M235 and M318–M327) | — | Cap CC1101-NFC (Cardputer) or NFC-capable board | Enumeration §4; requirements on the toolkit rows: ISO15693/FeliCa support and BLE NFC relay |
| M449 | Chameleon | Evil-M5Project | MIT — MERGE | deduped into M326 — no-duplicates rule (external Chameleon Ultra control winner) | — | Cap NFC hardware | Enumeration §4 |
| M450 | WhisperPair | Evil-M5Project | MIT — MERGE | merged (parity target) — **WhisperPair winner** | none yet | none | Enumeration §4; Blue pair: BLE pairing vuln scanning, requirement on M221 |
| M451 | Apple BLE Sniff | Evil-M5Project | MIT — MERGE | deduped into M73 — CR-3 (Apple-BLE observation is a subset of the spam/tracker Hunter) | — | none | Enumeration §4 |
| M452 | WPS Auditor | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; WPS attack surface not named in M84's set; Blue pair: M285 WPS detection |
| M453 | Beacon Scan | Evil-M5Project | MIT — MERGE | deduped into M139 — no-duplicates rule (BLE beacon detection winner) | — | none | Enumeration §4 |
| M454 | BLE GATT Explorer | Evil-M5Project | MIT — MERGE | merged (parity target) — **GATT explorer winner** | none yet | none | Enumeration §4; client-side counterpart to M70 |
| M455 | WiFi Radar | Evil-M5Project | MIT — MERGE | deduped into M15 — no-duplicates rule (the CSI Radar capability, M85, already deduped into Room Sense; a third name for it does not survive) | — | none | Enumeration §4 |
| M456 | PoisonCore | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | SX1262 LoRa hardware | Enumeration §4; MeshCore attack launcher (gap #12); Blue pair: M386 MeshCore stack |
| M457 | IR Remote | Evil-M5Project | MIT — MERGE | deduped into M315 — no-duplicates rule (universal-remote winner) | — | IR-capable board | Enumeration §4 |
| M458 | CSA Attack | Evil-M5Project | MIT — MERGE | deduped into M132 — no-duplicates rule (channel-switch winner; CSA is the same announcement technique) | — | none | Enumeration §4 |
| M459 | MITM Proxy | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | Cardputer/CoreS3/StickS3 only in upstream table | Enumeration §4; Blue pair: proxy/ARP-anomaly detection, requirement on M20 |
| M460 | Casting Chrome | Evil-M5Project | MIT — MERGE | deduped into M371 — no-duplicates rule (casting winner) | — | none | Enumeration §4 |
| M461 | Geofences | Evil-M5Project | MIT — MERGE | deduped into M176 — no-duplicates rule (geofence winner) | — | GPS/GNSS | Enumeration §4 |
| M462 | BitchatPoison | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §4; BitChat is a distinct BLE mesh system from M88 and M65; Blue pair: BitChat mesh detection, requirement on M20 |
| M463 | Lockpicker | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | USB-HID/BLE-capable boards (Cardputer/CoreS3/StickS3) | Enumeration §4; BLE smart-lock tool; Blue pair: M55 Door Posture |
| M464 | LED-B-Gone | Evil-M5Project | MIT — MERGE | deduped into M236 — no-duplicates rule (TV-B-Gone winner; its BLE smart-light variant is a requirement there) | — | IR/BLE depending on variant | Enumeration §4 |
| M465 | Settings | Evil-M5Project | MIT — MERGE | deduped into M178 — CR-5 (the one Settings feature) | — | none | Enumeration §4 |

### K5. SquachWatch-CYD (enumeration §5)

Provenance: README read in full (2,305 rendered lines). The repo's docs/
files (DETECTIONS.md, LORA.md, FAQ.md, DESIGN.md) were **not** accessed —
detection-type granularity is at the README table's granularity;
signature-level sub-features inside DETECTIONS.md are not enumerated.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M466 | SKIMMER detection | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target) — **card-skimmer detection winner** (convergent gap #5) | none yet | none | Enumeration §5; signature-specific: HC-05/06/03, RN42, BT04-A by BLE name + SPP UUID + OUI; deduped into it: M140, M417, M498, and GhostESP's BLE skimmer detection (M297) |
| M467 | RAVEN detection | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §5; Raven gunshot detector via BLE service UUID range 0x3100–0x3500 |
| M468 | IBEACON detection | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M139 — no-duplicates rule (beacon detection winner) | — | none | Enumeration §5; requirement on M139: exact Apple-header signature, off by default |
| M469 | PIN lock | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §5; 4/6/8-digit PIN, lock at boot, auto-lock, locked alert levels, wipe after 10 wrong guesses — the base lock M62 presupposes |
| M470 | Focus timer (Desk FOCUS 25) | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target; desk UX) | none yet | none | Enumeration §5 |
| M471 | Status light | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target) | none yet | board RGB LED / WS2812 | Enumeration §5; LED state language (idle breathe, alert colour hold, message double-blink, update colours) + test row |
| M472 | Power Saver / Pocket Mode / Charge Mode | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M384 — no-duplicates rule (power-management winner) | — | none | Enumeration §5; requirements on M384: pocket dark mode, radios+screen off while charging, screen timeout/dim, idle frame rate, CPU clock |
| M473 | SquachWatch Theater | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target) | none yet | microSD slot | Enumeration §5; SD films + interactive games inside NEWSROOM with the detector still running — media playback, distinct from M96 presentation |
| M474 | Network Goblin Scout visitor interop | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §5; third-party device visitor interop; M97-lineage rows cover own-firmware peers only |
| M475 | THEME palettes | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M3 — CR-5 (theming) | — | none | Enumeration §5; 7 named palettes |
| M476 | BACKGROUND scenes | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M347 — no-duplicates rule (idle/background animation winner) | — | none | Enumeration §5; 10 animated scenes |
| M477 | SEASONAL mode | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §5; calendar-driven mode (Dec 1–26 snow, detection-coloured light strings, holiday opt-out) — a mode, not just a scene |
| M478 | OUTFIT system | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M365 — CR-6 (one mascot system ships) | — | none | Enumeration §5; requirement on M365: costumes earned by lifetime catches, growth stages, Legend aura |
| M479 | PET companions | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M365 — CR-6 | — | none | Enumeration §5; requirement on M365: earnable companion pets |
| M480 | FONTS settings | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M178 — CR-5 (display settings) | — | none | Enumeration §5 |
| M481 | CRYPTID FIELD GUIDE | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M365 — CR-6 | — | none | Enumeration §5; requirement on M365: per-find guide pages with clues for unfound entries |
| M482 | SQUACHY-DEX | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M365 — CR-6 | — | none | Enumeration §5; requirement on M365: detection-type compendium cards with personal records and nemesis state |
| M483 | RANDOM ENCOUNTERS + FREE ROLL | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M365 — CR-6 | — | none | Enumeration §5; requirement on M365: timed dice encounters + field journal |
| M484 | BINGO | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M365 — CR-6 | — | none | Enumeration §5; requirement on M365: weekly detection bingo with streaks |
| M485 | SQUACHY'S DIARY | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M365 — CR-6 | — | none | Enumeration §5; requirement on M365: lifetime stats diary |
| M486 | SHOW OFF / throw-the-mascot | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M365 — CR-6 | — | none | Enumeration §5; requirement on M365: mascot pose/interaction |
| M487 | WIFI NETWORKS manager | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M168 — no-duplicates rule (saved-networks winner) | — | none | Enumeration §5; requirements on M168: up to 6 networks, USE priority, per-network last-join result |
| M488 | Web flasher + PLUG IN & FIND MY BOARD | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target) — **install/flashing UX winner** | Desktop browser | none (desktop browser) | Enumeration §5; browser flashing with chip read + board auto-pick + clock/zone set at install — distinct from M179 post-install update |
| M489 | PC emulator / sim | SquachWatch-CYD | GPL-3.0 — MERGE | merged (parity target; dev/test tooling scope) | PC | PC | Enumeration §5; same C++ compiled natively and to WASM — our own implementation is tests/host/sim; parity is with the capability |
| M490 | Clock sync plumbing | SquachWatch-CYD | GPL-3.0 — MERGE | deduped into M258 — CR-5 (timekeeping plumbing) | — | none | Enumeration §5 |

### K6. ESP32-DIV (enumeration §6)

Provenance: README read in full (49 features from its Features tables);
the wiki Features page is explicitly "a map, not a manual," a subset of
the README. Per-tool wiki articles were **not** opened — sub-features
named only inside a per-tool article are not enumerated.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M491 | Beacon Spammer | ESP32-DIV | MIT — MERGE | deduped into M125 — no-duplicates rule (beacon-spam winner) | — | none | Enumeration §6 |
| M492 | Probe Flood | ESP32-DIV | MIT — MERGE | deduped into M128 — no-duplicates rule (probe-flood winner) | — | none | Enumeration §6 |
| M493 | Hidden SSID Revealer | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §6 |
| M494 | WPS Scanner | ESP32-DIV | MIT — MERGE | deduped into M285 — no-duplicates rule (WPS detection winner) | — | none | Enumeration §6 |
| M495 | BLE Spoofer | ESP32-DIV | MIT — MERGE | merged (parity target) — **generic BLE advertisement spoofing winner** | none yet | none | Enumeration §6; distinct from the per-OS popup payloads (CR-4); Blue pair: M73/M298 |
| M496 | Sour Apple | ESP32-DIV | MIT — MERGE | deduped into M143 — no-duplicates rule (Apple spam winner) | — | none | Enumeration §6 |
| M497 | BLE Jammer | ESP32-DIV | MIT — MERGE | merged (parity target) (CR-2) | none yet | NRF24 shield (3× NRF24) | Enumeration §6; upstream itself flags lab/license gating; Blue pair: M21 |
| M498 | Skimmer Detect | ESP32-DIV | MIT — MERGE | deduped into M466 — no-duplicates rule (skimmer-detection winner) | — | none | Enumeration §6 |
| M499 | Protokill | ESP32-DIV | MIT — MERGE | merged (parity target) (CR-2) | none yet | NRF24 | Enumeration §6; multi-protocol 2.4 GHz disruption; Blue pair: M21 |
| M500 | ESB Sniffer | ESP32-DIV | MIT — MERGE | merged (parity target) — **ESB capture winner** | none yet | NRF24 | Enumeration §6; protocol-level capture beyond M89's spectrum view |
| M501 | ESB Replay | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | NRF24 | Enumeration §6; replay counterpart to M500; M105 covers sub-GHz replay only |
| M502 | MouseJack Scan | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | NRF24 | Enumeration §6; Blue detection side of M245 |
| M503 | MouseJack Inject | ESP32-DIV | MIT — MERGE | deduped into M245 — no-duplicates rule (MouseJack injection winner) | — | NRF24 | Enumeration §6 |
| M504 | Sub-GHz Jammer | ESP32-DIV | MIT — MERGE | deduped into M222 — no-duplicates rule (sub-GHz jammer winner, same CC1101 class) | — | CC1101 | Enumeration §6 |
| M505 | De Bruijn / Brute Force | ESP32-DIV | MIT — MERGE | merged (parity target) — **sub-GHz code brute-force winner** | none yet | CC1101 | Enumeration §6; transmission class, not M105 capture/replay; Blue pair: M49 Replay Watch |
| M506 | IR Replay Attack | ESP32-DIV | MIT — MERGE | deduped into M237 — no-duplicates rule (IR capture winner; its replay half is M238) | — | IR transceiver | Enumeration §6 |
| M507 | IR Saved Profiles | ESP32-DIV | MIT — MERGE | deduped into M238 — CR-3 (profile management for the IR replay winner) | — | IR transceiver + SD | Enumeration §6 |
| M508 | Universal IR Controller | ESP32-DIV | MIT — MERGE | deduped into M315 — no-duplicates rule (universal-remote winner) | — | IR transmitter | Enumeration §6 |
| M509 | RFID/NFC Card Reader | ESP32-DIV | MIT — MERGE | deduped into M225 — no-duplicates rule (HF read winner; LF side is M226) | — | PN532 (optional per wiki) | Enumeration §6 |
| M510 | RFID/NFC Card Clone | ESP32-DIV | MIT — MERGE | deduped into M227 — no-duplicates rule (clone winner) | — | PN532 | Enumeration §6 |
| M511 | RFID/NFC Dump | ESP32-DIV | MIT — MERGE | deduped into M318 — no-duplicates rule (NFC toolkit core; sector dump is a requirement there) | — | PN532 | Enumeration §6 |
| M512 | RFID/NFC Decode Access | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | PN532 | Enumeration §6; access-bits/ACL analysis layer for dumps, no counterpart row |
| M513 | RFID/NFC Erase | ESP32-DIV | MIT — MERGE | deduped into M232 — no-duplicates rule (erase winner) | — | PN532 | Enumeration §6 |
| M514 | RFID Jam Reader | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | PN532 | Enumeration §6; authorized-test-only upstream; Blue pair: reader-anomaly detection, requirement on M54 |
| M515 | RFID Tag Disrupt | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | PN532 | Enumeration §6; authorized-test-only upstream; Blue pair: requirement on M54 |
| M516 | RFID Disrupt Emulate | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | PN532 | Enumeration §6; disruption/emulation hybrid; Blue pair: requirement on M54 |
| M517 | GPS Satellite Scanner | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | GPS module | Enumeration §6; GNSS diagnostics beyond M59 logging |
| M518 | Touch Calibrate | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | XPT2046 touchscreen | Enumeration §6; four-corner calibration — directly relevant to our CYD target |

### K7. Minino (enumeration §7)

Provenance: full current README read live (628 lines). License metadata
is **internally inconsistent upstream** (README footer: AGPL v3.0; GitHub
sidebar: GPL-3.0) — recorded as found; both readings permit merge under
CR-1. Not accessed: source code and the Developer Guide — menu items
present in code but absent from the README would be missed.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M519 | DOS Attack (CatDoS) | Minino | AGPL-3.0 (README footer; see provenance) — MERGE | merged (parity target) | none yet | none | Enumeration §7; wireless DoS/beacon flooding distinct from single-target M104; Blue pair: M20 |
| M520 | SSID Spammer | Minino | AGPL-3.0 — MERGE | deduped into M125 — no-duplicates rule (beacon-spam winner) | — | none | Enumeration §7 |
| M521 | Modbus TCP | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §7; network industrial-protocol scanner — M102 is wired bus tools |
| M522 | Flock Simulator | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §7; test emitter built for detection auditing — the Red pair of M107 |
| M523 | BLE Spammer | Minino | AGPL-3.0 — MERGE | deduped into M143 — CR-3/CR-4 (combined row; per-platform winners carry the payloads) | — | none | Enumeration §7 |
| M524 | BLE Saturate | Minino | AGPL-3.0 — MERGE | merged (parity target) — **BLE saturation winner** (CR-2) | none yet | none | Enumeration §7; 20 ms advertising with MAC rotation, lab-only upstream; Blue pair: M73 |
| M525 | BLE Matter Spoof | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §7; Matter commissioning advertisements (0xFFF6), not covered by M74 |
| M526 | BLE HID Spoofing | Minino | AGPL-3.0 — MERGE | deduped into M213 — no-duplicates rule (BLE HID winner) | — | none | Enumeration §7; its mouse + media-remote emulation is a requirement on M213 |
| M527 | Zigbee Mesh Topology | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | ESP32-C6 802.15.4 radio | Enumeration §7; passive PAN/link map with LQI/RSSI — distinct from M60 mesh sensing |
| M528 | File Manager Web | Minino | AGPL-3.0 — MERGE | deduped into M253 — no-duplicates rule (WebUI winner) | — | none | Enumeration §7; requirement on M253: web file upload/download |
| M529 | GPS Sleep | Minino | AGPL-3.0 — MERGE | deduped into M384 — CR-3 (power-management sub-state) | — | GPS module (ATGM336H) | Enumeration §7 |
| M530 | SDR RX I/Q Burst Capture ([IDL]/[RX]) | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | ESP32-C6 I/Q dump engine / reserved SRAM | Enumeration §7; native 80 MS/s I/Q capture to .iq — distinct from M53 (FPGA daughterboard design) |
| M531 | SDR 802.11 Raw Packet TX ([TX:PKT]) | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | ESP32-C6 | Enumeration §7; raw frame injection via the SDR engine, distinct from M104 |
| M532 | SDR PHY Continuous Wave Carrier ([TX:CW]) | Minino | AGPL-3.0 — MERGE | merged (parity target) (CR-2) | none yet | ESP32-C6 PHY | Enumeration §7; CW test tone with 30-second safety timeout; Blue pair: M21 |
| M533 | ESPARGOS WebSDR Host ([HOST]) | Minino | AGPL-3.0 — MERGE | merged (parity target) — **WebSDR host winner** | none yet | ESP32-C6 + USB WebSerial host | Enumeration §7; new interoperability surface, not M99 |
| M534 | SDR On-Chip FFT Spectrum (SPEC/SPC1) | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | ESP32-C6 | Enumeration §7; upstream-named sub-capability of the WebSDR host, listed separately upstream |
| M535 | Stealth Mode | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | none | Enumeration §7; LEDs/buzzer/animations off for silent operation |
| M536 | Light Sleep Mode | Minino | AGPL-3.0 — MERGE | deduped into M384 — no-duplicates rule (power-management winner) | — | none | Enumeration §7 |
| M537 | Deep Sleep Mode | Minino | AGPL-3.0 — MERGE | deduped into M384 — CR-3 (second power state of the same feature) | — | none | Enumeration §7 |
| M538 | Display (screensaver style/timeout) | Minino | AGPL-3.0 — MERGE | deduped into M178 — CR-5 (display settings) | — | none | Enumeration §7 |
| M539 | WiFi Settings | Minino | AGPL-3.0 — MERGE | deduped into M168 — CR-3 (station credential management is the saved-networks feature's scope) | — | none | Enumeration §7; requirement on M168: radio settings |
| M540 | OTA Firmware Update | Minino | AGPL-3.0 — MERGE | deduped into M179 — no-duplicates rule (firmware-update winner; convergent gap #8) | — | 8 MB flash per upstream note | Enumeration §7; requirement on M179: Wi-Fi OTA path |
| M541 | radio_lease resource arbitration | Minino | AGPL-3.0 — MERGE | deduped into M9 — CR-3 (internal architecture pattern, not a user-facing feature) | — | ESP32-C6 single-radio arbitration | Enumeration §7; requirement on M9: reference-counted arbiter for mutually exclusive radio claims |

### K8. M5Stick NEMO (enumeration §8)

Provenance: full current README read live plus wiki Features, Home, and
Versions (v0.1–v2.6.0). The wiki Features page is stale relative to the
README; the README is the current authority. License is custom /
NOASSERTION — **inspiration tier for code on every row** (CR-1): rows
that survive as features are original builds; rows deduped into a
license-clean winner need no NEMO code at all. This pass also corrects
the Dec 22 claim that NEMO held exactly one unique — it does not hold
(11 of 25 map to pre-amendment rows).

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M542 | PineAP Hunter | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M284 — no-duplicates rule (rogue-AP detection winner) | — | none | Enumeration §8; its many-SSID heuristic + SSID list with RSSI is a requirement on M284 |
| M543 | TV B-Gone | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M236 — no-duplicates rule (TV-B-Gone winner) | — | IR LED/transmitter | Enumeration §8 |
| M544 | AppleJuice | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M143 — no-duplicates rule (Apple spam winner) | — | none | Enumeration §8; selectable device types are a requirement on M143 |
| M545 | SwiftPair Spam | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M144 — no-duplicates rule (Windows spam winner) | — | none | Enumeration §8 |
| M546 | Android Spam | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M217 — no-duplicates rule (Android spam winner) | — | none | Enumeration §8 |
| M547 | SourApple Crash | M5Stick NEMO | Custom/NOASSERTION — inspiration only | **adopted — original build** (inspiration only; feature in, code ours) — **BLE crash-variant winner** (CR-2) | none yet | none | Enumeration §8; iOS 17-era crash variant, named separately from popup spam; Blue pair: M73 |
| M548 | Bluetooth Maelstrom | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M143 — CR-3 (combined storm over the per-platform winners) | — | none | Enumeration §8; requirement on the winner set: aggressive 20 ms combined cycle mode |
| M549 | WiFi Spam — Funny SSIDs | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M125 — CR-4 (themed content pack) | — | none | Enumeration §8 |
| M550 | WiFi Spam — Rickrolling | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M125 — CR-4 (themed content pack) | — | none | Enumeration §8 |
| M551 | WiFi Spam — Random | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M125 — no-duplicates rule (beacon-spam winner) | — | none | Enumeration §8; requirement on M125: high-volume aggressive variant |
| M552 | 24-Hour Digital Clock | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M258 — CR-5 (timekeeping winner) | — | M5Stick RTC | Enumeration §8; requirement on M258: RTC-backed clock surviving deep sleep |
| M553 | QR Codes menu (funny/prank URLs) | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M249 — CR-3 (content pack for the QR generator) | — | none | Enumeration §8 |
| M554 | EEPROM-backed Settings | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M178 — CR-5 (the one Settings feature) | — | EEPROM | Enumeration §8; requirement on M178: persisted settings with defaults/reset |
| M555 | Color Themes / custom UI colours | M5Stick NEMO | Custom/NOASSERTION — inspiration only | deduped into M3 — CR-5 (theming) | — | none | Enumeration §8 |

### K9. Flock-You (enumeration §9)

Provenance: README read in full (694 lines) — complete for this repo.
The BLE companion and T-Dongle items are explicitly partial/unbuilt
upstream and are recorded as such, not inflated.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M556 | Per-tier distinct audio + heartbeat by strongest tier | Flock-You | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §9; ear-identifiable detection method while driving |
| M557 | T-Dongle S3 display idle/detect screen | Flock-You | MIT — MERGE | merged (parity target; board-specific) | none yet | LilyGO T-Dongle S3 / ST7735 | Enumeration §9; partial/unbuilt upstream — recorded as such |
| M558 | Boot sound (SMB World 1-2, XIAO only) | Flock-You | MIT — MERGE | deduped into M1 — CR-3 (boot confirmation audio is the boot splash's scope) | — | XIAO ESP32-S3 + buzzer | Enumeration §9; requirement on M1: boot audio |
| M559 | USB CDC dump_session live\|prev pull-after-the-fact | Flock-You | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §9; offline-first session import, extends M7/M8 |
| M560 | Python BLE companion bridging a second detector | Flock-You | MIT — MERGE | merged (parity target; host companion scope) | Host | second ESP32 running OUI-Spy Detector | Enumeration §9; host-side merge of a second radio's hits — related to M60 but host-side, not the on-device mesh |
| M561 | Classic BT SDP corroboration tagging | Flock-You | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §9; Qualcomm SDP Device-ID corroboration for camera-SoC records |

### K10. OUI-Spy Unified Blue (enumeration §10)

Provenance: Unified Blue README read in full (766 lines). The `oui-spy`
landing-repo README was **not** separately opened (429 batch) — its
content in search results is a subset/links page for Unified Blue, so no
feature loss is expected; that is an inference, not a read (flagged).

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M562 | Six signature classes incl. composite (company ID + UUID in same advert) | OUI-Spy Unified Blue | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §10; generalises the M10 fingerprinting engine — lands inside it as its matching model |
| M563 | OUI Database browsable vendor cards with "add all signatures" | OUI-Spy Unified Blue | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §10; one-tap vendor signature bundles, supports M57 |
| M564 | Config lock / burn-in, BOOT-hold clears lock, NVS survives reflash | OUI-Spy Unified Blue | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §10; tamper-resistant locked config — deployment hardening |
| M565 | MAC randomisation on every boot | OUI-Spy Unified Blue | MIT — MERGE | deduped into M165 — no-duplicates rule (self-MAC winner; convergent gap #11) | — | none | Enumeration §10; requirement on M165: randomize-on-boot |
| M566 | Remote node fleet key, fingerprint-only display, lock-to-mesh on power-up | OUI-Spy Unified Blue | MIT — MERGE | deduped into M60 — CR-3 (fleet provisioning detail under Mesh sensing) | — | second+ ESP32-S3 | Enumeration §10 |
| M567 | Over-mesh firmware update of remote nodes | OUI-Spy Unified Blue | MIT — MERGE | deduped into M63 — no-duplicates rule (fleet-propagated OTA winner) | — | ESP-NOW mesh | Enumeration §10; requirement on M63: ESP-NOW transport |
| M568 | AXEOFF buzzer-only UX (boot arpeggio, proximity lub-dub, lost tone) | OUI-Spy Unified Blue | MIT — MERGE | merged (parity target) | none yet | buzzer only | Enumeration §10; headless no-screen alert UX — a form factor for M26/M18 alerting, not new sensing |
| M569 | PCAP/BLE-Sniff per-frame CSV snapshot from dashboard | OUI-Spy Unified Blue | MIT — MERGE | deduped into M8 — CR-3 (export format variant) | — | none | Enumeration §10 |

### K11. Sky-Spy (enumeration §11)

Provenance: README read in full (852 lines) — complete for named
features. (Bundled OpenDroneID code is Apache-2.0; the repo's own
features are MIT.)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M570 | Offline map tile caching to MBTiles | Sky-Spy | MIT — MERGE | merged (parity target; host scope) | Host | none | Enumeration §11; pre-cached maps for air-gapped field use — no prior offline-maps row |
| M571 | Geofences / tracks drawn in mesh-mapper | Sky-Spy | MIT — MERGE | merged (parity target; host visualisation scope) | Host | none | Enumeration §11 |
| M572 | Operator/pilot location as a first-class tracked object | Sky-Spy | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §11; pilot position tracked separately from drone position — the operationally distinct half of M109 |

### K12. Chasing Your Tail NG (enumeration §12)

Provenance: README read in full (309 lines). **This is a Python/Kismet
host tool, not ESP32 firmware** — its rows are adopted as feature
requirements landing in our corresponding features, not as mergeable
firmware code. The current README is a rewrite ("experimental alpha");
legacy NG capabilities in secondary sources were not counted upstream
and are not counted here.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M573 | Location-separation recurrence label (recurring_across_locations) | Chasing Your Tail NG | MIT (host tool — requirement source) | merged (parity target) | none yet | none | Enumeration §12; lands inside M17 — recurrence counts only across separated places |
| M574 | Ingestion checkpointing / dedupe-on-restart | Chasing Your Tail NG | MIT (host tool) | deduped into M7 — CR-3 (data-integrity detail under Logging) | — | none | Enumeration §12 |
| M575 | GPS fix-quality rejection in the join | Chasing Your Tail NG | MIT (host tool — requirement source) | merged (parity target) | none yet | GPS log | Enumeration §12; unusable fixes rejected, not silently used — supports M59 honesty |
| M576 | Passive TPMS tire-sensor reception | Chasing Your Tail NG | MIT (host tool) | merged (parity target — **UNVALIDATED upstream plan**: a planned experiment, not a shipped feature; row held, do not build on the plan alone) | none yet | additional radio receiver | Enumeration §12; **provenance flag** |

### K13. ESP32 AirTag Scanner (enumeration §13)

**No new rows.** The repo's entire named surface (3 features) is already
covered by M17/M19-adjacent rows. Recorded here so the zero is a
decision, not an omission: the repo states **no license** — inspiration
only by default (CR-1); do not copy its code.

### K14. Minigotchi (enumeration §14)

Provenance: **partial** — the full README open was blocked by a 429 and
not retried; the feature list rests on a search-returned excerpt. Two of
the four NEW items come from the related minigotchi-ESP32 port's release
notes and are **unverified for this repo** (flagged on their rows). The
repo's GPL-3.0 is from secondary sources for the ESP32 port and is
**unconfirmed for this repo** — so under CR-1 every surviving feature is
an original build until the license is confirmed in-repo.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M577 | Pwnagotchi-like advertisement / befriending frames | Minigotchi (dj1ch) | License unconfirmed for this repo — inspiration only | **adopted — original build** (inspiration only; feature in, code ours) | none yet | none | Enumeration §14; advert transmission is the offensive twin of M100 detection (its Blue pair) |
| M578 | Raw arbitrary frame send/receive (80211Raw) | Minigotchi (dj1ch) | License unconfirmed — inspiration only | deduped into M104 — CR-3 (frame-injection substrate, not a user feature) | — | none | Enumeration §14 |
| M579 | BLE Spam (iOS) | Minigotchi-ESP32 port (release notes) | GPL-3.0 (port, per release notes) — **unverified for the named repo** | deduped into M143 — no-duplicates rule (Apple spam winner) | — | BLE radio | Enumeration §14; **provenance flag: port release notes only** |
| M580 | WebUI whitelist configuration | Minigotchi-ESP32 port (release notes) | GPL-3.0 (port) — **unverified for the named repo** | deduped into M253 — CR-3 (configuration surface of the WebUI winner) | — | none | Enumeration §14; requirement on M253: persistent whitelist config; **provenance flag: port release notes only** |

### K15. ESP32 WiFi Penetration Tool — risinek (enumeration §15)

Provenance: the complete Features bullet list was recovered identically
from two independent search results (full open blocked by 429) —
confidence in the feature list is high despite no full read; the
component-level sub-README was not read.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M581 | HCCAPX export for Hashcat | risinek ESP32 WiFi Penetration Tool | MIT — MERGE | merged (parity target) | none yet | none | Enumeration §15; crack-ready export format, sibling to M112's pcap→22000 requirement |
| M582 | Rogue duplicated AP handshake method | risinek ESP32 WiFi Penetration Tool | MIT — MERGE | deduped into M91 — CR-3 (a handshake-elicitation method, not a second capture feature) | — | none | Enumeration §15; requirement on M91: rogue-duplicate-AP elicitation |
| M583 | DoS attacks | risinek ESP32 WiFi Penetration Tool | MIT — MERGE | merged (parity target — **methods unspecified upstream**: upstream names the category and no methods; row held as named, scoped when upstream names them) | none yet | none | Enumeration §15; **provenance flag** |

### K16. POSEIDON (enumeration §16)

Provenance: README opened in full, but the cached copy was ~180 days
old at fetch and the repo has moved since. Of the claimed 163 features,
**116 are named in the README; ~47 are named nowhere in it** and cannot
be enumerated without a docs/-folder or source pass. License is
**unperfected** — the README text claims MIT, but no LICENSE file
appears in the repo root — so under CR-1 every surviving POSEIDON
feature is an **original build** (feature in, code ours), regardless of
the feature's merit.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M584 | CIW Zeroclick | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M445 — no-duplicates rule (CIW winner) | — | none | Enumeration §16 |
| M585 | WhisperPair | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M450 — no-duplicates rule (WhisperPair winner) | — | BLE | Enumeration §16 |
| M586 | Sour Apple | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M547 — no-duplicates rule (crash-variant winner; this row's CVE-2023-42941 payload is a requirement there) | — | BLE | Enumeration §16 |
| M587 | BLE GATT Explorer | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M454 — no-duplicates rule (GATT explorer winner) | — | BLE | Enumeration §16 |
| M588 | BLE Clone / iBeacon (clone + emit) | POSEIDON | Claimed MIT, unperfected — inspiration only | **adopted — original build** (inspiration only) | none yet | BLE | Enumeration §16; Blue pair: classified BLE detection M298 / tracker detection M17 |
| M589 | BLE Flood / BLE Karma | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M524 — no-duplicates rule (saturation winner) | — | BLE | Enumeration §16; requirement on M524: karma-style lure mode |
| M590 | Bad-KB HID | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M213 — no-duplicates rule (BLE HID winner; BadUSB execution over the BLE transport) | — | BLE HID | Enumeration §16 |
| M591 | The Salty Deep | POSEIDON | Claimed MIT, unperfected — inspiration only | **adopted — original build** (inspiration only; novelty feature, adopted as named) | none yet | BLE | Enumeration §16; BLE toy-controller feature; no Blue pair applicable (noted, CR-7) |
| M592 | Sub-GHz protocol decoder (Princeton/CAME/NICE/Linear) | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M329 — no-duplicates rule (protocol-decoder winner) | — | CC1101 | Enumeration §16 |
| M593 | Sub-GHz Brute Force (Came/Nice/Linear/Chamberlain/Holtek/Ansonic) | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M505 — no-duplicates rule (brute-force winner) | — | CC1101 | Enumeration §16 |
| M594 | Signal Broadcast Library (3,190+ .sub files) | POSEIDON | Claimed MIT, unperfected; library provenance is Flipper community — murky | **adopted — original build** (content library; ship only license-clean curated subsets — the upstream bundle's provenance does not clear our bar) | none yet | CC1101 + SD | Enumeration §16; **provenance flag on the content, not the feature** |
| M595 | Sub-GHz Jammer / nRF24 CW + Data Flood Jammer | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M222 — no-duplicates rule (sub-GHz jammer winner) | — | CC1101 / nRF24 | Enumeration §16; requirement on M244: nRF24 data-flood presets |
| M596 | Hot/Cold Signal Finder (Sub-GHz + nRF24) | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M18 — no-duplicates rule (Locate Mode is the same RSSI-homing capability, generalised) | — | CC1101 / nRF24 | Enumeration §16; requirement on M18: sub-GHz + nRF24 sources |
| M597 | Promiscuous ESB Sniffer (nRF24) | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M500 — no-duplicates rule (ESB capture winner) | — | nRF24L01+ | Enumeration §16 |
| M598 | MouseJack | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M245 — no-duplicates rule (MouseJack injection winner) | — | nRF24L01+ | Enumeration §16 |
| M599 | BLE Spam via nRF24 | POSEIDON | Claimed MIT, unperfected — inspiration only | **adopted — original build** (inspiration only) (CR-2) | none yet | nRF24L01+ | Enumeration §16; synthesised BLE adverts over an alternate radio — a distinct transport, not a duplicate payload; Blue pair: M73 |
| M600 | LoRa Scan / Beacon TX / LoRa Analyzer | POSEIDON | Claimed MIT, unperfected — inspiration only | **adopted — original build** (inspiration only) | none yet | SX1262 hat | Enumeration §16; raw LoRa scan/analyse — M64 is LoRaWAN ID, M65 is Meshtastic |
| M601 | Port Scan / Ping / DNS / LAN Recon (ARP+port+banner+vendor) | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M149 — no-duplicates rule (LAN recon winners M149/M150; banner/vendor detail is a requirement on M282/M150) | — | W5500 hat for wired | Enumeration §16 |
| M602 | SSDP/UPnP Scanner | POSEIDON | Claimed MIT, unperfected — inspiration only | **adopted — original build** (inspiration only) | none yet | LAN | Enumeration §16; UPnP device enumeration, distinct from M439 mapping list; Blue pair to M435 |
| M603 | SSDP Poisoner | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M435 — no-duplicates rule (SSDP poisoner winner) | — | LAN | Enumeration §16 |
| M604 | DHCP Starvation / Rogue DHCP / Network Hijacking (chained MitM) | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M199 — no-duplicates rule (starvation winner; the chain's other links are M422/M423/M425) | — | LAN | Enumeration §16 |
| M605 | WPAD Abuse / Autodiscover Abuse | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M82 — CR-3 (Responder-suite sub-techniques) | — | LAN | Enumeration §16 |
| M606 | Reverse TCP Tunnel | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M420 — no-duplicates rule (reverse-tunnel winner) | — | LAN | Enumeration §16 |
| M607 | Telnet Honeypot | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M426 — no-duplicates rule (network honeypot winner) | — | LAN | Enumeration §16; requirement on M426: fake Telnet service |
| M608 | UART Shell | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M183 — no-duplicates rule (serial shell winner) | — | UART pins | Enumeration §16 |
| M609 | TV-B-Gone / Samsung Smart Remote / IR Clone | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M236 — no-duplicates rule (TV-B-Gone winner) | — | IR LED (Cardputer built-in) | Enumeration §16; requirements on M236/M238: Samsung smart remote, multi-profile IR clone |
| M610 | IR LED Test | POSEIDON | Claimed MIT, unperfected — inspiration only | **adopted — original build** (inspiration only; diagnostic) | none yet | IR LED | Enumeration §16; pin/polarity diagnostic for the IR features |
| M611 | Argus mood sprite / gotchi hunt modes | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M365 — CR-6 (one mascot system ships) | — | none | Enumeration §16; requirement on M365: hunt-mode personalities (HUNT/STEALTH/SURGICAL/STORM) |
| M612 | PigSync ESP-NOW presence beacon | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M60 — CR-3 (mesh presence variant) | — | ESP-NOW | Enumeration §16 |
| M613 | Tools bundle: Flashlight, Stopwatch, Dice/Coin/8-Ball, Morse, Calculator, Screen Test, SD Format | POSEIDON | Claimed MIT, unperfected — inspiration only | **adopted — original build** (inspiration only; one upstream-named bundle row, members listed in the feature name) | Tools section | none (Morse may use buzzer/LED) | Enumeration §16; Morse is the member with signalling value |
| M614 | MAC Randomizer (tool) | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M165 — no-duplicates rule (self-MAC winner) | — | none | Enumeration §16; requirement on M165: on-demand randomize |
| M615 | Keyboard-first letter-mnemonic menus + typed parameters | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M3 — CR-3 (a navigation model for one form factor; the shell is form-factor agnostic) | — | Cardputer keyboard | Enumeration §16; requirement on M3: keyboard-first navigation on keyboard boards |
| M616 | TRIDENT remote 5 GHz deauth / dual-band scan via satellite | POSEIDON | Claimed MIT, unperfected — inspiration only | deduped into M114 — no-duplicates rule (C5 slave-node pattern already rowed; Node/Core relationship is the deduped M92) | — | ESP32-C5 satellite | Enumeration §16 |

### K17. ESP32 Bit Pirate (enumeration §17)

Provenance: **thinnest enumeration in the set** — the full README open
was blocked by a 429, and the search-returned excerpt **truncates
exactly at "Modes for:"**. Only headline-granularity items are counted.
**A re-read of this README and its wiki is required before treating
M102 parity as audited — highest-priority re-read owed.** License is
MIT per the returned material, so surviving features merge under CR-1.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M617 | Bus Pirate-style bytecode scripting | ESP32 Bit Pirate | MIT — MERGE | deduped into M102 — CR-5 (a domain dialect folds into its domain tool, not the general runtime) | — | none | Enumeration §17; requirement on M102: Bus Pirate-syntax scripting |
| M618 | Python scripting over serial | ESP32 Bit Pirate | MIT — MERGE | deduped into M102 — CR-5 (host automation for the bus tools) | — | none | Enumeration §17; requirement on M102: host Python automation |
| M619 | Web flasher install | ESP32 Bit Pirate | MIT — MERGE | deduped into M488 — no-duplicates rule (install/flashing UX winner) | — | none | Enumeration §17 |

### K18. ESP32 Dual Band Wardriver (enumeration §18)

Provenance: search-returned README text; the full open was blocked by a
429 and the excerpt cuts off mid-Usage. **License was not stated in any
returned material** — do not assume MIT from the author's other
projects; under CR-1, surviving features would be original builds. Both
NEW items dedupe into license-clean winners, so no code question arises.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M620 | SD-card-at-boot firmware update | ESP32 Dual Band Wardriver | **Not stated** in fetched material — verify in repo | deduped into M179 — no-duplicates rule (firmware-update winner; this is its no-host/no-network transport) | — | SD card | Enumeration §18; requirement on M179: SD-at-boot path |
| M621 | Persistent-vs-temporary mode selection | ESP32 Dual Band Wardriver | **Not stated** in fetched material | deduped into M2 — CR-3 (config semantics of the mode pick) | — | none | Enumeration §18 |

### K19. Wardriver rev3 (enumeration §19)

Provenance: **the official GitHub repository was not located in the
enumeration pass.** These rows rest on the official wardriver.uk wiki
pages, not a README; a third-party fork was used only for introduction
text and its extra features were **not** counted. **License
undetermined** — under CR-1, all three surviving features are original
builds. A follow-up pass to find the canonical repo is owed before any
code-level parity work.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M622 | GSM/SIM800L logging | Wardriver rev3 (Joseph Hewitt) | Undetermined (official repo not located) — inspiration only | **adopted — original build** (inspiration only) | none yet | SIM800L module | Enumeration §19; cellular data logged alongside Wi-Fi/BT — a genuinely different radio, gated on legacy 2G hardware |
| M623 | Temperature sensor logging (DS18B20) | Wardriver rev3 | Undetermined — inspiration only | **adopted — original build** (inspiration only) | none yet | DS18B20 | Enumeration §19; environmental context in the wardrive log |
| M624 | Channel-14 WiFi scanning (ESP32 B) | Wardriver rev3 | Undetermined — inspiration only | **adopted — original build** (inspiration only) | none yet | none | Enumeration §19; JP channel 14 in the B-unit scan set — regional detail under the wardriving rows |

### Amendment totals (Part K)

**507 amendment rows (M118–M624)** = the enumeration's 507 NEW features,
each on its own row: ESP32Marauder 72 · Bruce 82 · GhostESP Revival 118
· Evil-M5Project 76 · SquachWatch-CYD 25 · ESP32-DIV 28 · Minino 23 ·
M5Stick NEMO 14 · Flock-You 6 · OUI-Spy Unified Blue 8 · Sky-Spy 3 ·
Chasing Your Tail NG 4 · ESP32 AirTag Scanner 0 (all covered — §K13) ·
Minigotchi 4 · risinek 3 · POSEIDON 33 · ESP32 Bit Pirate 3 · ESP32 Dual
Band Wardriver 2 · Wardriver rev3 3.

By disposition within the amendment:

| Disposition | Count |
|---|---|
| merged (parity target) | 254 |
| adopted — original build (inspiration only) | 13 |
| deduped into winner (no-duplicates rule) | 240 |

**Rows adopted as named but not yet scopable (flagged, not dropped):**
M254 Megalodon (upstream documents no description anywhere fetched),
M583 DoS attacks (upstream names the category and no methods), M576
Passive TPMS (an unvalidated upstream plan, not a shipped feature).
**Rows with no Blue pair anywhere in the union (CR-7 flags):** M243
Hijack Traffic Announcements, M420 Reverse TCP Tunnel, M442 IMSI
Catcher.

## Totals

**624 features counted** = 117 original rows (M1–M117: 100 audit rows
+ 17 missed by the audit) + **507 amendment rows (M118–M624)** from the
per-repo enumeration pass, all adopted by Joshua on Dec 23, 2026.

By disposition:

| Disposition | Count | Rows |
|---|---|---|
| original-built | 9 | M1, M2, M3, M5, M12, M28, M30, M31, M37 |
| planned tile | 7 | M14, M15, M16, M18, M24, M29, M80 |
| design-only | 60 | M4, M6–M11, M17, M19–M23, M25–M27, M32–M35, M38–M59, M60–M64, M66–M73, M93, M94, M98, M111, M112 (see table rows for the full enumeration) |
| merged (parity target, incl. reference-tier) | 279 | M81–M84, M86, M88–M91, M95, M96, M99, M100, M101–M109, M113, M114 (25 original) + 254 amendment rows in Part K (see the amendment totals table) |
| adopted — original build (inspiration only) | 13 | M547, M577, M588, M591, M594, M599, M600, M602, M610, M613, M622, M623, M624 (all in Part K; the pre-amendment inspiration-tier rows M73, M93, M94, M98 remain counted under design-only, as originally recorded) |
| deduped into winner (no-duplicates rule) | 243 | M85 (into M15), M92 (into M60), M97 (into M60) + 240 amendment rows in Part K |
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

**Coverage caveat (updated Dec 23, 2026):** the per-repo enumeration
pass has been done (`PARITY-ENUMERATION.md`) and folded in as Part K —
the 624 rows are every feature the upstreams' own enumerations name.
The residual known incompleteness is the re-read debt named in the
header: Bit Pirate's mode list, Wardriver rev3's canonical repo,
POSEIDON's ~47 unnamed claimed features, and the per-repo detail pages
not individually opened. Until those re-reads land, "every upstream
feature" means every *named* feature in the sources actually read —
this matrix does not pretend otherwise.
