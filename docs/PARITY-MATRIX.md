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
| M5 | Live Detection Feed | Ours (improvement #3) | Original | original-built (Wi-Fi APs only) | `ui.cpp` Blue tile "Live Feed" | none | Audit #5; design screen 8; `ui.cpp feed_poll_cb`. Dec 24, 2026: BLE side of this feed gains the nRF52840 + Nordic nRF Sniffer adapter node (connection-following capture; see M99 note) |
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
| M14 | Baseline Learning — "Know Your Normal" | Ours (flagship original) | Original | planned tile | `ui.cpp` Blue tile "Baseline" (planned); design screen 3 is its face | none | Audit #14; CURATED-FEATURES.md #1. **Sentry requirement (Joshua, Dec 24, 2026):** Baseline Learning carries Sentry detections **1** (new Wi-Fi networks / devices appearing vs baseline) and **9** (a known device suddenly disappearing and returning — the tamper/removal pattern, read from missing-device + reappearance events) for the always-on Sentry layer (SPEC-LOCKED.md, Sentry block). **Boot & baseline behavior (Joshua, Dec 24, 2026):** M14 also carries Sentry's boot/relocation baseline behavior — baseline window at boot, adaptive close, honest settling state, active-attack override, relocation re-baseline, saved per-place baselines (SPEC-LOCKED.md, Sentry block). **Stationary & mobile postures (Joshua, Dec 24, 2026 — approved):** M14's anchor (boot point / last settled place) and per-place baselines are what Sentry's posture selection reads — stationary while the environment matches the anchor, mobile when it turns over or stops resembling it (SPEC-LOCKED.md, Sentry block) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Sentry outcome labels + sampled near-misses are recorded against this row's baseline detectors (see M20 note); baseline-window min/max/stability parameters are tuned from the label corpus, not constants.
| M15 | CSI Room Sense | Ours (prior art: Espressif esp-csi, ESPectre, RuView) | Original design | planned tile | `ui.cpp` Blue tile "CSI Room Sense" (planned); design screen 10 | none (classic ESP32 OK) | Audit #15; CURATED-FEATURES.md #2; cluster winner vs M85 (Joshua's no-duplicates rule, Dec 23, 2026); requirement inherited from M85: cover the Evil-M5 module's radar sweep view and CSI-Beacon functions. **Dec 24, 2026 upgrades adopted (Joshua):** (a) **LD2450 24 GHz mmWave radar adapter** (UART module, ~$5–8) beside CSI — true Doppler motion + coarse position, works with zero Wi-Fi traffic; requirement: Room Sense fuses CSI + LD2450 feeds, either source alone still works. (b) **Multi-room floorplan presentation** (@sudo_solder × @northworkslab pattern): several radar/CSI zones rendered as one floorplan map with per-zone tracks, replacing the single-room graph as the primary view when >1 zone exists. Brief: ADOPTION-BRIEFS-2026-12-24.md. **Sentry requirement (Joshua, Dec 24, 2026):** Room Sense carries Sentry detection **6** (devices/people approaching or lingering at the guarded premises) and the premises half of detection **8** (premises sensor presence/motion) for the always-on Sentry layer (SPEC-LOCKED.md, Sentry block) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: per-place, per-zone calibration AGGREGATES only (CSI variance percentiles, radar track counts, user-labelled still-room periods) — raw CSI streams are explicitly NOT logged. Producer remains to code (no dedicated corpus type in Lane 1B's retention table yet; falls under Generic until one is added).
| M16 | Sentry Mode | Ours | Original | planned tile | `ui.cpp` Blue tile "Sentry" (planned); design screen 9 | none | Audit #16; CURATED-FEATURES.md #3. **DECIDED Dec 24, 2026 (3:37 AM ET): Sentry is NOT a tappable mode** — this row is the origin of an **always-on background layer** running from boot in every context; no on/off entry point, no home tile as a mode; alerts surface as a small overlay pop-up over the current screen. Required detection coverage (all nine) and the row mapping are recorded in SPEC-LOCKED.md, "Sentry Mode — required detection coverage (Joshua, Dec 24, 2026)". The planned-tile disposition above is superseded as a *destination* by that decision; the open question of what the Sentry tiles become (candidate: alert status/log surfaces) is Joshua's call, recorded in the spec block. **Stationary & mobile postures (Joshua, Dec 24, 2026 — approved):** the Sentry layer runs in two auto-selected postures — stationary (anchored, full coverage vs the place baseline) and mobile (appearance-class alerts suppressed as scenery; persistence/follower, watchlist, pairing-attempt and active-attack detections stay live) — re-settling via the boot baseline window at each new stop, with a small on-screen posture indicator (SPEC-LOCKED.md, Sentry block) |
| M17 | Watchlist + follower detection | Ours; prior art studied: Chasing Your Tail NG (ArgeliusLabs) | Original (prior art studied, not merged) | design-only | Design screen 13; tile added to firmware grid in post-audit finalization (planned) | none | Audit #17; CURATED-FEATURES.md #3. **Dec 24, 2026 requirement adopted (OpenHaystack intel): key-rotation rate is itself a fingerprint** — a BLE beacon cycling Find My identities at high rate (~30 s rotation, thousands of keys) is flagged as a probable tracker even when no single identity persists long enough for the standard "seen with you" logic; rotation-rate detection joins this row's follower-detection methods. Brief: ADOPTION-BRIEFS-2026-12-24.md. **Sentry requirement (Joshua, Dec 24, 2026):** this row carries Sentry detections **5** (unfamiliar Bluetooth trackers/tags appearing or lingering) and **6** (devices lingering near the guarded asset, fingerprint side) for the always-on Sentry layer (SPEC-LOCKED.md, Sentry block) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** longitudinal sighting series per identity (first/last, count, RSSI min/median/max, advert-interval estimate, co-travel inputs); identity-change linkages stored as INFERENCES with confidence, never facts; retention cap days-to-weeks (built: 14 d/10,000). Built: Lane 1B M17Series corpus + Lane 6R series/inferred-link producers.
| M18 | Locate Mode (RSSI homing) | Ours (from APRS FIND tool pattern) | Original | planned tile | `ui.cpp` Blue tile "Locate" (planned); design screen 6 | none | Audit #18; CURATED-FEATURES.md #4 |
| M19 | RING IT (command found tracker to play its sound) | SquachWatch-CYD | GPL-3.0 — MERGE | design-only (sub-feature of Locate) | None dedicated (inside screen 6) | none | Audit #19; MERGE-POOL.md SquachWatch uniques |
| M20 | Attack-Against-You Detection (deauth flood / evil twin / BLE spam) | Ours; deauth-detector prior art: ESP32-DIV | Original | design-only | Design screen 14; tile added in post-audit finalization (planned) | none | Audit #20; CURATED-FEATURES.md #5. **Sentry requirements (Joshua, Dec 24, 2026):** this family carries Sentry detections **2** (rogue / evil-twin AP impersonating a known network — a named M20 detection) and **4** (repeated probing / repeated connection attempts, fed by M121 + M123) for the always-on Sentry layer (SPEC-LOCKED.md, Sentry block). **Detection 3 — Bluetooth pairing or connection attempts aimed at the device or nearby assets — is recorded here as a Sentry requirement on this family; GAP: no dedicated pairing-attempt detector row exists (M73 covers BLE spam storms, not pairing attempts); flagged in the spec block as needing a row or an explicit M20 sub-detector at build time** | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Sentry outcome labels (one tap from the pop-up dismissal path: confirmed / false alarm / expected-device; unlabeled stays unlabeled) + sampled near-miss records (score 70–99% of trigger, score + top features only, ~200/day cap) for this family incl. evil-twin; unknown-signature capture feeds definition packs from this row's suspects (full beacon/IE fingerprint hash). Built (tracker class + labels/near-misses): Lane 2 Sentry fold-in f64e98e; evil-twin/spam classes remain to code.
| M21 | RF Jam Detect (sub-GHz carrier + broadband 2.4 GHz) | HaleHound-CYD (unique) | PROPRIETARY — inspiration only, our own design | design-only | None dedicated (inside M20) | CC1101 for the sub-GHz half | Audit #21; MERGE-POOL.md HaleHound uniques. **Sentry requirement (Joshua, Dec 24, 2026):** Jam Detect carries Sentry detection **7** (sudden radio-environment changes as possible jamming indicators) for the always-on Sentry layer (SPEC-LOCKED.md, Sentry block) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2 environment history: periodic noise-floor percentiles per band (with M44's GPS C/N0 history) — the rolling baseline Sentry detection 7 is judged against. Built: Lane 2 noise_floor history f64e98e.
| M22 | Guided Scenario Sweeps | Ours | Original | design-only | Design screen 12; tile added in post-audit finalization (planned) | none | Audit #22; CURATED-FEATURES.md #6 |
| M23 | Privacy Checkup / probe-request self-check | Ours | Original | design-only | None dedicated (inside screen 12 flow) | none | Audit #23; CURATED-FEATURES.md #6 |
| M24 | Spectrum View (2.4 GHz waterfall + BLE strip) | Ours (PortaPack-style pattern) | Original / REFERENCE pattern | planned tile | `ui.cpp` Blue tile "Spectrum" (planned); design screen 11 | none | Audit #24; CURATED-FEATURES.md #7 |
| M25 | Recorder detection ("what in here is recording?") | SquachWatch-CYD | GPL-3.0 — MERGE | design-only (one-sentence spec) | none yet | none | Audit #25; MERGE-POOL.md SquachWatch uniques |
| M26 | Pentest-hardware detection (Flipper / Pwnagotchi / Pineapple alerts) | SquachWatch-CYD ("HACKER detection") | GPL-3.0 — MERGE | design-only (one-sentence spec) | none yet | none | Audit #26; MERGE-POOL.md SquachWatch uniques. **Dec 24, 2026: Hak5 WiFi Pineapple Pager fingerprint added to this row's target list** (form factor + RF fingerprint characteristics in ADOPTION-BRIEFS-2026-12-24.md); the Pager's capabilities are adopted separately as rows M629+ (clean-room dispositions per row; **M629 cut Dec 24, 2026 under Joshua's Confidence Rule — docs-only basis, no source exists to read**) |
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
| M44 | GPS Jam/Spoof Watch | Ours | Original | design-only | Row on screen 21 only | **GPS adapter** | Audit #44; GRID-DOWN.md §6 | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: GPS C/N0 + satellite-count history (summary ~1/min; pairs with M21 noise-floor history) — the baseline slow jam/spoof drift is judged against. Built: Lane 6R C/N0 producer (mean + >=10 dB-Hz collapse indicator).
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
| M54 | Door Census | Ours | Original | design-only | Design screen 26; tile added in post-audit finalization (planned) | CC1101 (sub-GHz fobs), PN532 (RFID), 802.15.4 adapter (Zigbee) — partial coverage on bare board | Audit #54; DOOR-CENSUS.md; DOOR-SIGNATURES.md. **Sentry requirement (Joshua, Dec 24, 2026):** Sentry detection **8** (premises/door sensor triggers) names this row's door inventory as its asset side — **GAP: live door-sensor trigger alerting has no dedicated row (M54/M55 are census/posture); the requirement is recorded in SPEC-LOCKED.md's Sentry block, adapter-gated per the Adapter Detection & Gray-Out Rule** | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: each census logged as a snapshot, snapshots DIFFED over time (posture drift is the signal); unknown fob captures (CC1101 raw + timing summary) grow DOOR-SIGNATURES.md. Producer (census-diff + unknown-fob corpus) remains to code.
| M55 | Door Posture | Ours | Original | design-only | Design screens 27, 28 (sub-screens of Census) | Same as M54 | Audit #55; DOOR-CENSUS.md | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: census-diff snapshots (see M54 note) — posture drift between snapshots is surfaced by the diff, invisible in single censuses.
| M56 | Threshold Lab (Red pair to Door Census) | Ours (Paired-Feature Rule) | Original | design-only | Buttons on screens 27/28; no results screen | Own inventoried doors only | Audit #56; DOOR-CENSUS.md |

## G. Platform & inspired originals (audit rows 57–73)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M57 | Definition Updates | Ours | Original | design-only (**zero UI designed — no Settings screen exists**) | none yet | none (Wi-Fi/USB delivery) | Audit #57; CURATED-FEATURES.md #10 | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** definition-pack unknown-signature capture is this row's supply side: anomalous-but-unmatched observations kept as candidate signatures (pattern bytes/hash, occurrence count, first/last, context; no payload contents beyond the fingerprint) from M20/M73/M625/M107 classes; Corpus Export (patterns/hashes/counts only, coordinates dropped, peer IDs hashed) is the sharing path. **FOUR LOCKED ADDITIONS (Dec 24, 2026, 5:01 AM ET): pack types now include the KARR verdict pack (`verdict` line type; pack_id `karr-verdicts`) delivered over this row's machinery — see M93 note and brief FA-1.**
| M58 | Signed plain-language reporting (Ed25519 logs) | Ours (witness-chain pattern from RuView) | Original | design-only | Design screen 16 | none | Audit #58; CURATED-FEATURES.md #11; Sentry professional requirement (Joshua, Dec 24, 2026): M58's signed logs make Sentry evidence bundles tamper-evident — see SPEC-LOCKED Sentry block, *Professional & community requirements* |
| M59 | GPS-tagged logs | Ours | Original | design-only | Element of screen 16 | GPS adapter or phone pairing | Audit #59; SPEC-LOCKED.md original #5 |
| M60 | Mesh sensing (Phase 2) | Ours; prior art: ESP32 Dual Band Wardriver Node/Core (M92), SquachMesh (M97) | Original | design-only (Phase 2, designed-in) | none yet | 3+ units | Audit #60; CURATED-FEATURES.md #12; cluster winner vs M92 + M97 (Joshua's no-duplicates rule, Dec 23, 2026); requirements inherited: an aggregator/core role for multi-node wardriving (from M92), SquachMesh-grade relay behavior and fleet-propagated OTA via Definition Updates (from M97) |
| M61 | Car Mode (listen-only CAN) | Ours | Original | design-only | none yet | **CAN/TWAI transceiver module** | Audit #61; CURATED-FEATURES.md #13 |
| M62 | Duress PIN | SquachWatch-CYD | GPL-3.0 — MERGE | design-only (**no surface designed at all**) | none yet (no PIN/lock screen exists) | none | Audit #62; MERGE-POOL.md SquachWatch uniques |
| M63 | UPDATE SQUAD (fleet-propagated OTA) | SquachWatch-CYD | GPL-3.0 — MERGE | design-only (one-line spec) | none yet | Mesh (Phase 2) | Audit #63; MERGE-POOL.md SquachWatch uniques |
| M64 | LoRaWAN operator ID (NetID attribution) | SquachWatch-CYD | GPL-3.0 — MERGE | design-only | none yet | **LoRa adapter** | Audit #64; MERGE-POOL.md; ADAPTERS.md |
| M65 | Meshtastic client / node mode | POSEIDON (unique); Meshtastic ecosystem | Inspiration only (POSEIDON license unperfected); Meshtastic itself is GPL-3.0 open source | parked (with LoRa/module decisions) | none yet | **LoRa adapter** (SX1262-class module ~$15–25, or companion LoRa node ~$30–50; Adapter Assumed Rule, no price limit) | Audit #65; CURATED-FEATURES.md inspired list. **Dec 24, 2026 note (clean-room brief CR-8, ADOPTION-BRIEFS-2026-12-24.md): Meshtastic never needed clean-room treatment — it is adopted directly under GPL-3.0 and lands on this row + M60; the Pager's paid mesh mod reaches the same network** |
| M66 | SATCOM Tracker (Tools) | POSEIDON (unique) | Inspiration only (license unperfected) | design-only (one-line spec; home RECORDED Dec 23, 2026 (Lane 6): Tools 2192 Intel Library, Tile 2014 NAVIGATION-MODEL.md 00a76 decision record; Tools screens undesigned) | none yet | none (offline TLE) | Audit #66; MERGE-POOL.md POSEIDON uniques |
| M67 | On-device NTLMv2 cracker (Tools) | POSEIDON (unique) | Inspiration only (license unperfected) | design-only (one-line spec; home RECORDED Dec 23, 2026 (Lane 6): Tools 2192 Intel Library, Tile 2014 NAVIGATION-MODEL.md 00a76 decision record; Tools screens undesigned) | none yet | none | Audit #67; MERGE-POOL.md POSEIDON uniques |
| M68 | WiFi Dead Drop | POSEIDON (unique) | Inspiration only (license unperfected) | design-only (one-line spec) | none yet | none | Audit #68; MERGE-POOL.md POSEIDON uniques |
| M69 | USB peripheral vetting (BadUSB Hunter) | M5Stick NEMO (unique) | Custom/non-standard license (NOASSERTION) — inspiration only | design-only (one-line spec) | none yet | **S3-class boards with USB OTG only** | Audit #69; MERGE-POOL.md NEMO uniques |
| M70 | BLE GATT honeypot clone (Red) | HaleHound-CYD (unique) | PROPRIETARY — inspiration only, our own design | design-only (one-line spec) | none yet | none | Audit #70; MERGE-POOL.md HaleHound uniques |
| M71 | SkeletonKey GATT fuzzing (Red) | HaleHound-CYD (unique) | PROPRIETARY — inspiration only, our own design | design-only (one-line spec) | none yet | none | Audit #71; MERGE-POOL.md HaleHound uniques |
| M72 | Remote-ID spoofing / transmission (Red) | HaleHound-CYD (unique) | PROPRIETARY — inspiration only, our own design | design-only (one-line spec) | none yet | none | Audit #72; MERGE-POOL.md HaleHound uniques |
| M73 | BLE spam-flood Hunter | M5Stick NEMO (borderline unique) | Custom/non-standard license — inspiration only | **adopted — original build** (inspiration only; joins the Attack-Against-You family as its own detector) | Attack-Against-You family (Blue) | none | Audit #73; MERGE-POOL.md NEMO uniques; Adopted by Joshua, Dec 23, 2026 | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** definition-pack unknown-signature capture: spam-storm payload patterns kept as candidate signatures for the pack pipeline (see M57 note).

## H. Parked / R&D / cut (audit rows 74–79)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M74 | ESP32-C5 5 GHz + Thread/Zigbee detection | Ours; merge source: Minino (only 802.15.4 source in pool) | Original; Minino AGPL-3.0 — MERGE | parked (blocked on the ~10-board list) | none yet | **ESP32-C5/C6-class board** | Audit #74; CURATED-FEATURES.md PARKED |
| M75 | ML spoof-scoring | Ours (R&D track) | Original | parked (waits on labeled dataset from Definition Updates) | none yet | S3-class preferred | Audit #75; CURATED-FEATURES.md PARKED |
| M76 | On-device ML device classification | Ours | Original | parked (moved to R&D; same dataset dependency) | none yet | S3-class (vector acceleration) | Audit #76; CURATED-FEATURES.md CUT → R&D |
| M77 | CSI vitals / pose claims | Ours | Original | cut-with-reason (host-grade claims; we ship presence/motion only) | — | — | Audit #77; CURATED-FEATURES.md CUT |
| M78 | Standalone FTM ranging | Ours | Original | cut-with-reason (demoted to internal mesh technique; S2/C3/S3 + cooperating responders only, unsupported on classic ESP32) | — | — | Audit #78; SPEC-LOCKED.md correction |
| M79 | SDR / radar / companion-hardware ideas (incl. SatDump, Busy Bar) | Ours | Original | **adopted — original build (Dec 24, 2026: CUT LIFTED by Joshua — "Fuck that. That's not cut anymore. We want all that type of stuff.")** | — | companion hardware as add-on case (Adapter Assumed Rule, Dec 24, 2026) | Audit #79; CURATED-FEATURES.md CUT — **reversed in part Dec 24, 2026**; radar/companion-hardware scope restored; first restored-scope adoption: LiDAR mapper M628; LD2450 radar lands as adapter requirement on M15 |

## I. Parity union & pool-named features (audit rows 80–100)

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M80 | Parity union itself (every incumbent feature, by name) | All pool members | Per-member (below) | planned tile (single Red tile "Parity tools"; no Blue equivalent) | `ui.cpp` Red tile "Parity tools" (planned) | Per feature | Audit #80; SPEC-LOCKED.md parity directive. **Navigation disposition (Dec 23, 2026, Lane 6): meta — no home by design; the "Parity tools" tile is rejected as the §11-banned anti-pattern and is to be removed from the scaffold; the union is discharged by every member row's own home — see NAVIGATION-ASSIGNMENTS.md Reconciliation** |
| M81 | Karma attack | Evil-M5Project | MIT — MERGE | merged (parity target; not yet implemented) | none yet | none | Audit #81; MERGE-POOL.md verification results |
| M82 | Responder / NTLM sniffing | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Audit #82; MERGE-POOL.md |
| M83 | SMB explorer | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Audit #83; MERGE-POOL.md |
| M84 | WEP / WPA3 attack set | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | none | Audit #84; MERGE-POOL.md |
| M85 | CSI Radar + CSI-Beacon | Evil-M5Project | MIT — MERGE | **deduped into M15 CSI Room Sense** — Joshua's no-duplicates rule, Dec 23, 2026 (Room Sense wins: it is the product-integrated presence/motion feature; Evil-M5's module is the same CSI capability as a standalone demo, and a second CSI entry would repeat it) | — (folded into M15) | none (classic ESP32 OK) | Audit #85; MERGE-POOL.md nuance note; Adopted by Joshua, Dec 23, 2026; distinct sub-capability recorded as a requirement on M15: radar sweep view + CSI-Beacon functions |
| M86 | Wardriving master/slave rig + offline-map wardriving | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | Spare ESP32 slave nodes | Audit #86; MERGE-POOL.md | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** wardriving corpus: one deduplicated record per unique emitter per pass (fingerprint, channel/frequency, best RSSI + position at best RSSI, first/last in pass); retention days-to-weeks (built policy: Wardrive 21 d/20,000). Per-pass dedup/best-RSSI producer remains to code.
| M87 | FindMy advertiser | Evil-M5Project; **OpenHaystack (seemoo-lab, TU Darmstadt)** — origin implementation, pulled Dec 24, 2026 | MIT — MERGE | merged (parity target) | none yet | none | Audit #87; MERGE-POOL.md. Dec 24, 2026: OpenHaystack pooled as the reference implementation under this row (sources/openhaystack); its high-rate key-rotation behavior is the source of the M17 rotation-rate fingerprint requirement. Brief: ADOPTION-BRIEFS-2026-12-24.md |
| M88 | EvilChatMesh LoRa chat | Evil-M5Project | MIT — MERGE | merged (parity target) | none yet | **LoRa adapter** | Audit #88; MERGE-POOL.md |
| M89 | NRF24 128-channel spectrum | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | **NRF24 module** | Audit #89; MERGE-POOL.md |
| M90 | PCAP-to-SD packet monitor | ESP32-DIV | MIT — MERGE | merged (parity target) | none yet | SD slot | Audit #90; MERGE-POOL.md |
| M91 | PMKID / handshake capture components | risinek ESP32 WiFi Penetration Tool | MIT — MERGE (component source only; stale IDF 4.1 toolchain) | merged (parity target) | none yet | none | Audit #91; MERGE-POOL.md |
| M92 | Node/Core clustering (multi-node wardriving aggregation) | ESP32 Dual Band Wardriver (justcallmekoko) | License to confirm in-repo — MERGE pending confirmation | **deduped into M60 Mesh sensing (Phase 2)** — Joshua's no-duplicates rule, Dec 23, 2026 (M60 wins: designed into our architecture from day one — signed packets, anti-replay, radio-duty split; Node/Core is an aggregation pattern for the same mesh, not a second one) | — (folded into M60) | Multiple ESP32-C5 nodes | Audit #92; MERGE-POOL.md; Adopted by Joshua, Dec 23, 2026; distinct sub-capability recorded as a requirement on M60: aggregator/core role for multi-node wardriving |
| M93 | KARR passive car-alarm verdict (as a named feature) | HaleHound-CYD | PROPRIETARY — inspiration only | **adopted — original build** (inspiration only; the named passive car-alarm exploitability verdict, inside device detail / Car Mode) | Device detail view / Car Mode | none (passive BLE); CC1101 adapter for the sub-GHz sub-feature | Audit #93; MERGE-POOL.md HaleHound uniques; Adopted by Joshua, Dec 23, 2026. **DECIDED Dec 24, 2026 (3:20 AM ET): KEPT WITH CONDITION** — KARR's fingerprint→verdict database exists in no source we can pull; it must be built from research, and the information is scattered across documentation and public sources. Joshua's acceptance bar: the database must be good enough to catch ~80% of what's on the road (car alarm / keyless systems, weighted by brand/model prevalence) — **as amended Dec 24, 2026 (3:27 AM ET), that bar is measured on COMBINED BLE + sub-GHz coverage** (see the sub-GHz sub-feature note at the end of this row). KARR is gated on a dedicated research program (separate lane) that scopes and starts that database; this row is not build-ready until the research program reports its coverage plan. Effort rating on the call: 3/10 (the mechanism is easy; the database is the work) **KARR RESEARCH PROGRAM REPORTED Dec 24, 2026:** coverage plan in ADOPTION-BRIEFS-2026-12-24.md (KARR research program section, both copies); canonical database `repo/data/karr_verdicts.json` — **11 records** (the research lane's 10 plus the starter set's two Tesla entries, folded in during the Dec 24, 2026 reconciliation: KARR-001's scan-response fingerprint detail merged into the `tesla-vcsec-phonekey` record, KARR-002 shipping as the `tesla-modelx-keyfob` record; the duplicate hyphen-named starter file was deleted in the same reconciliation). Coverage, denominators labeled (canonical paragraph in the briefs' Phase 1 §4, "Coverage — two denominators"): **(a) BLE-keyless universe** — fingerprint-grade ~30%, verdict-grade ~79%; **(b) all vehicles on the road** — ≈1% (essentially the Tesla fleet) vs the ~80% bar, which is stated against (b). Headline finding: most factory keyless systems are sub-GHz/LF, not BLE, so the BLE-only scope cannot reach 80% — the plan ranks the top-8 factory families (~80% of VIO), phases the verdict/fingerprint research, and flagged the CC1101 sub-GHz lane as a scope decision for Joshua (Phase 3) — **DECIDED Dec 24, 2026 (3:27 AM ET): sub-GHz channel IN** (sub-feature note below). This row stays gated until coverage phases land. **SUB-FEATURE (Joshua, Dec 24, 2026, 3:27 AM ET): KARR sub-GHz channel** — passive RKE fingerprinting via the CC1101 adapter (hardware-gated, shown not hidden), feeding the same fingerprint→verdict database as the BLE channel; records declare their detection channel. Basis, stated honestly: the channel builds on the project's existing Sub-GHz pool code and on published RKE research already catalogued by the KARR research lane (e.g. the RollBack chipset class, already in the dataset as non-BLE records); the per-system sub-GHz fingerprint data joins the same research/capture program as the BLE signatures — it is not claimed as already-sourced. **Adapter Detection & Gray-Out Rule pointer (Dec 24, 2026):** this sub-feature is that rule's first worked example (SPEC-LOCKED.md) — with no CC1101 attached it shows grayed in place with a general "needs a sub-GHz sensor" label; the BLE channel stays live. | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** unknown-fingerprint capture on BOTH channels (BLE + sub-GHz) — every keyless-class observation that does NOT match the verdict DB is kept as an unknown (channel, advert/RKE bytes or evidence ref, company ID, name pattern, UUIDs, RSSI, GPS when available; sub-GHz adds frequency/modulation guess/pulse-timing), plus match confirmations for prevalence weighting. Corpus export = patterns/hashes/counts only. Built: Lane 6R producers + Lane 1B KarrUnknown corpus (90 d/5,000). **FOUR LOCKED ADDITIONS (Dec 24, 2026, 5:01 AM ET — G1 adopted): the verdict DB rides the definition-pack system — ONE pipe: same signing, same update channel (dashboard update button / control room), same community contribution path (capture → Corpus Export → reviewed verdict pack → devices) as M57/M58 definition packs. The research program owns the DATA; this decides the PIPE. Pack-format declaration: ADOPTION-BRIEFS "FA-1".**
| M94 | VALHALLA posture gate | HaleHound-CYD | PROPRIETARY — inspiration only | **adopted — original build** (inspiration only; the posture-gate pattern behind hold-to-confirm, named VALHALLA in docs) | Hold-to-confirm flow (platform pattern) | none | Audit #94; MERGE-POOL.md HaleHound uniques; Adopted by Joshua, Dec 23, 2026. **DECIDED Dec 24, 2026 (3:20 AM ET): KEPT** as adopted original build — Confidence Rule borderline flag resolved by Joshua; effort rating 9/10 on his light-effort bar (write it, test a few times, a couple of edits) |
| M95 | SNEAK calibration game | SquachWatch-CYD | GPL-3.0 — MERGE | **adopted — merged** (kept as the calibration/onboarding game) | Onboarding / calibration | none | Audit #95; MERGE-POOL.md SquachWatch uniques; Adopted by Joshua, Dec 23, 2026 |
| M96 | NEWSROOM mode + retro-OS alert skins | SquachWatch-CYD | GPL-3.0 — MERGE | **adopted — merged** (kept as alert-presentation themes) | Alert presentation themes (Settings) | none | Audit #96; MERGE-POOL.md SquachWatch uniques; Adopted by Joshua, Dec 23, 2026 |
| M97 | SquachMesh | SquachWatch-CYD | GPL-3.0 — MERGE | **deduped into M60 Mesh sensing (Phase 2)** — Joshua's no-duplicates rule, Dec 23, 2026 (M60 wins on architecture fit — designed-in, signed, anti-replay; SquachMesh is a shipped implementation of the same mesh idea, not a second mesh) | — (folded into M60) | LoRa / ESP-NOW (per upstream design) | Audit #97; MERGE-POOL.md SquachWatch uniques; Adopted by Joshua, Dec 23, 2026; distinct sub-capabilities recorded as requirements on M60: field-proven relay behavior, and UPDATE SQUAD fleet-propagated OTA (lands under Definition Updates) |
| M98 | Printer discovery + raw print jobs | POSEIDON | Inspiration only (license unperfected) | **adopted — original build** (inspiration only; Tools-section feature — printer discovery + raw print jobs) | Tools section | none | Audit #98; MERGE-POOL.md POSEIDON uniques; Adopted by Joshua, Dec 23, 2026 |
| M99 | Wireshark-over-serial live capture | Minino | AGPL-3.0 — MERGE | merged (parity target) | none yet | USB serial host | Audit #99; MERGE-POOL.md. **Dec 24, 2026 upgrade adopted: Nordic nRF Sniffer adapter node** — an nRF52840 USB dongle (~$10) running Nordic's nRF Sniffer firmware feeds this row's Wireshark path with true BLE connection-following capture (follow one device, full pcap), the Adapter-First expansion of the BLE sniffing family (with M5). Brief: ADOPTION-BRIEFS-2026-12-24.md |
| M100 | Pwngrid peer detection | Minigotchi (dj1ch) | REFERENCE tier (reimplement clean; Marauder already scans for Pwnagotchis) | merged (reference-tier; parity target) | none yet | none | Audit #100; MERGE-POOL.md |


## J. Named in the sources, MISSED BY AUDIT (rows M101–M117)

These features are individually named in MERGE-POOL.md, CURATED-FEATURES.md,
or SPEC-LOCKED.md but received no row in FEATURE-COMPLETENESS.md's 100.
Each is flagged **MISSED BY AUDIT**.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M101 | Evil Portal / captive portal + template library | Evil Portal (bigbrodude6119); also a core Marauder/Bruce feature | REFERENCE (template library is the asset) | merged (parity target) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md REFERENCE list ("the portal template library is the asset") |
| M102 | Wired bus tools — UART/I2C/SPI/JTAG (Bus Pirate-style) | ESP32 Bit Pirate; Bruce "Wire Tools" | Pool ADD (Bit Pirate); Bruce AGPL-3.0 — MERGE | merged (parity target) | none yet | Wiring to target bus | **MISSED BY AUDIT** — MERGE-POOL.md second sweep ("the comparison point for Bruce's Wire Tools"). **Flipper parity requirement (Dec 24, 2026, study G4):** DAP Link SWD/JTAG debug-probe flow (device works as a debug probe for other MCUs) |
| M103 | BadUSB / ducky script execution | Spacehuhn WiFiDuck (pattern); Bruce / NEMO implementations | REFERENCE (WiFiDuck pattern only) | merged (parity target) | none yet | **S3-class boards with native USB only — impossible on CYD** (SPEC-LOCKED.md hardware truths) | **MISSED BY AUDIT** — MERGE-POOL.md REFERENCE list (WiFiDuck). Distinct from M69 (vetting unknown USB devices). **Flipper parity requirement (Dec 24, 2026, study U2):** Flipper DuckyScript dialect commands (ALTCHAR, STRINGLN, SYSRQ, WAIT_FOR_BUTTON_PRESS, lock-state checks) + per-language keyboard layout packs |
| M104 | Wi-Fi deauthentication attack | Spacehuhn Deauther lineage; Hydra32; Marauder/Bruce | REFERENCE (Deauther, genre ancestor); pool implementations MERGE | merged (parity target; primitive already assumed by M33 Blind Spot Test) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md (Deauther, Hydra32); CURATED-FEATURES.md #14 ("the deauth primitive already exists in the parity union") |
| M105 | Sub-GHz capture & replay (CC1101) with `.sub` interop | Evil Crow RF (dual-CC1101 notes); pool-wide CC1101 features | REFERENCE (Evil Crow RF, hardware-specific) | merged (parity target) | none yet | **CC1101 module** | **MISSED BY AUDIT** — MERGE-POOL.md REFERENCE list + format-interop section (Flipper `.sub`). Distinct from M49 (detection of replays). **Flipper parity requirements (Dec 24, 2026, study S16):** duplicate detection, per-signal ignore lists, autosave, receive history, protocol+timestamp file naming (Momentum/Unleashed SubGHz app behaviour) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: sub-GHz raw unknowns — undecodable captures kept as a local corpus (decoders ship, captures don't; never exported raw). Producer remains to code.
| M106 | Auto-Mode handshake capture | M5Gotchi | REFERENCE tier | merged (reference-tier; parity target) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md REFERENCE list ("Auto-Mode handshake capture worth comparing"). Companion to M91 |
| M107 | Flock / ALPR camera detection | Flock-You (colonelpanichacks); Marauder "Flock Sniff" | MIT — MERGE | merged (parity target) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md second sweep (dedicated detector firmware). Audit #10 covers fingerprinting only as a generic capability. **Dec 24, 2026 upgrades adopted (Joshua):** (a) **Flocku offline-database proximity mode** — GPS add-on (~$10–15) + the DeFlock crowdsourced camera database on SD (~1.5 MB/state), progressive distance warning in the locked RGB-LED proximity language (dim/far → bright/close, first warning ~800 ft), fully offline — a second mode beside RF fingerprint detection. (b) **Blind Spot car-mode alert screen** (@driveblindspot product pattern, built on ESP32-DIV): persistent ALL CLEAR / POLICE DETECTED dash screen with range-trend arrows (closer / steady / moving away) fed by this row's detection. Brief: ADOPTION-BRIEFS-2026-12-24.md. **DECIDED Dec 24, 2026 (3:20 AM ET): the Flocku offline-database upgrade element and the Blind Spot car-mode screen are KEPT** — Confidence Rule borderline flag resolved by Joshua; effort rating 7/10 on his light-effort bar (write it, test a few times, a couple of edits) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** range-trend RSSI series per camera fingerprint during an encounter + user confirmations ('camera seen / not seen' at stop); adopted confirmation rule: POLICE DETECTED requires >=2 hits within 10 s, single hit stays ALL CLEAR. Built: Lane 6R FlockTrend producer + >=2-hit confirmation in the fold-in.
| M108 | OUI-based device identification | OUI-Spy Unified Blue (colonelpanichacks) | MIT — MERGE | merged (parity target; implementation to compare against our fingerprinting) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md second sweep |
| M109 | Drone Remote ID detection | Sky-Spy (colonelpanichacks); Bruce/GhostESP implementations | MIT — MERGE (Sky-Spy) | merged (parity target) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md second sweep ("compare its Remote ID implementation vs Bruce/GhostESP"). Counterpart to M72 (spoofing) |
| M110 | RL-learned channel picker (gotchi mode) | POSEIDON | Inspiration only (license unperfected) | parked (feeds the ML R&D track — decision recorded in CURATED-FEATURES.md) | none yet | none | **MISSED BY AUDIT** — MERGE-POOL.md POSEIDON uniques; CURATED-FEATURES.md inspired list |
| M111 | Silent-Failure / Verified-Write Rule | Ours (locked platform rule, Dec 23, 2026) | Original | design-only (locked requirement, not yet implemented) | Dashboard/status surface (per rule text) | SD slot | **MISSED BY AUDIT** — SPEC-LOCKED.md rule text; CURATED-FEATURES.md platform bullet. Evidence: ESP32Marauder #249, ElectronicCats #3 |
| M112 | Format interop requirements (WigleWifi-1.6 CSV · pcap → hashcat 22000 · Flipper `.sub`) | Ours (planned requirements, Dec 23, 2026) | Original | design-only (planned requirement) | none (export formats) | none | **MISSED BY AUDIT** — SPEC-LOCKED.md parity directive; MERGE-POOL.md format-interop section; CURATED-FEATURES.md platform bullet |
| M113 | Dedicated dual-ESP32 wardriving rig | Wardriver rev3 (Joseph Hewitt) | License to confirm in-repo — MERGE pending confirmation | merged (parity target) | none yet | Two ESP32 units (dedicated pair) | **MISSED BY AUDIT** — MERGE-POOL.md verification results. Distinct from M86 (Evil-M5 master/slave) and M92 (C5 Node/Core) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** wardriving corpus accumulation (see M86 note): deduped emitters, best-RSSI position; retention days-to-weeks.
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
| M136 | Bluetooth Wardrive | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Bluetooth radio + GPS | Enumeration §1; M86 covers Wi-Fi wardriving, not BLE | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** wardriving corpus accumulation (see M86 note): deduped emitters, best-RSSI position; retention days-to-weeks.
| M137 | AirTag Sniff | ESP32Marauder | MIT — MERGE | merged (parity target) — **AirTag detection winner** | none yet | Bluetooth radio | Enumeration §1 |
| M138 | AirTag Monitor | ESP32Marauder | MIT — MERGE | deduped into M137 — no-duplicates rule (ongoing form of the same detection) | — | Bluetooth radio | Enumeration §1; requirement on M137: ongoing monitoring mode |
| M139 | iBeacon Sniff and Info | ESP32Marauder | MIT — MERGE | merged (parity target) — **BLE beacon detection winner** | none yet | Bluetooth radio | Enumeration §1 |
| M140 | Detect Card Skimmers | ESP32Marauder | MIT — MERGE | deduped into M466 — no-duplicates rule (SquachWatch's signature-specific detector wins on merit: named module models + SPP UUID + OUI) | — | Bluetooth radio | Enumeration §1 |
| M141 | Flock Wardrive | ESP32Marauder | MIT — MERGE | merged (parity target) | none yet | Bluetooth radio + GPS | Enumeration §1; collection-mode variant of M107. Dec 24, 2026: the Flocku offline-database mode (see M107) is this row's consumption side — wardrive passes grow/verify the on-device DeFlock-format database the proximity mode warns from. **DECIDED Dec 24, 2026 (3:20 AM ET): KEPT** — consumption side of the kept M107 Flocku offline-database upgrade; Confidence Rule borderline flag resolved by Joshua (see M107) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** wardriving corpus: Flock-fingerprint hits AND near-hits (partial matches) logged with position — repeat passes grow/verify the on-device DeFlock-format DB M107's offline mode warns from.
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
| M181 | SD File Browser | ESP32Marauder | MIT — MERGE | merged (parity target) — **on-device file-manager winner** (convergent gap #9) | none yet | SD card | Enumeration §1; requirements inherited: media view/playback + WiGLE upload (from M251), internal LittleFS management (from M252). **Flipper parity requirements (Dec 24, 2026, study P3/P14):** file-manager edit ops (cut/copy/paste/rename/new folder) in the browser; per-app data-directory model (internal flash + SD dual-storage) |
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
| M227 | Clone tag | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **tag-clone winner** | none yet | PN532 / PN532Killer | Enumeration §2. **Flipper parity requirement (Dec 24, 2026, study L4):** EM4305 blank support + per-blank write behaviour |
| M228 | Write NDEF records | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2. **Flipper parity requirement (Dec 24, 2026, study N5):** on-device NDEF composition ("NFC Maker" — build URL/text/Wi-Fi/contact records on-device, then write/save) |
| M229 | AmiiboLink | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2 |
| M230 | Chameleon (on-device emulation support) | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2; distinct from M326 (control of an external Chameleon Ultra) |
| M231 | Write data | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2; raw write, distinct from M228 NDEF |
| M232 | Erase data | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **tag-erase winner** | none yet | PN532 / PN532Killer | Enumeration §2 |
| M233 | Save file (RFID) | Bruce | AGPL-3.0 — MERGE | deduped into M8 — CR-3 (export plumbing) | — | SD / LittleFS | Enumeration §2 |
| M234 | Load file (RFID) | Bruce | AGPL-3.0 — MERGE | deduped into M8 — CR-3 (export plumbing) | — | SD / LittleFS | Enumeration §2 |
| M235 | Emulate tag | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | PN532 / PN532Killer | Enumeration §2. **Flipper parity requirement (Dec 24, 2026, study N3):** custom UID / ATQA / SAK emulation parameters |
| M236 | TV-B-Gone | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **TV-B-Gone winner** (convergent gap #4) | none yet | IR TX LED | Enumeration §2; requirements inherited: Samsung smart-remote + multi-profile IR clone (from M609), BLE smart-light variant (from M464) |
| M237 | IR Receiver | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **IR capture winner** | none yet | IR RX | Enumeration §2; requirements inherited: runtime pin configuration (from M312), IR CLI surface (from M316) |
| M238 | Custom IR | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **IR replay winner** | none yet | IR TX/RX | Enumeration §2; protocol set NEC/NECext/SIRC/SIRC15/20/Samsung32/RC5/RC5X/RC6 + Flipper .ir; requirement inherited: saved-profile library with carrier frequency (from M507). **Flipper parity requirement (Dec 24, 2026, study I6):** IR Blaster high-power external module support (module ~$10) |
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
| M253 | WebUI | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **WebUI winner** (convergent gap #9) | none yet | WiFi | Enumeration §2; requirements inherited: web file upload/download (from M528), remote command relay (from M288), whitelist configuration (from M580) | **TRANSPORT DECISION (Joshua, Dec 24, 2026, 5:07 AM ET): the companion dashboard is WI-FI-served (device screen shows QR code + plain local URL; scan/type → dashboard) and this row's WebUI socket task is the existing Wi-Fi HTTP base it builds on. Dashboard transport is MULTI-TRANSPORT by board capability (correction Dec 24, 2026, 5:08 AM ET): Lane 3's TinyUSB NCM glue STAYS as the native-USB (S2/S3-class) boards' route; Wi-Fi + QR/URL is board #1's route; neither path is superseded or deleted. Serial remains agent-control/flashing.**
| M254 | Megalodon | Bruce | AGPL-3.0 — MERGE | merged (parity target — **UNDOCUMENTED upstream**: named in the README "Others" menu, described nowhere fetched; row held open, cannot be scoped until upstream documents it) | none yet | unknown | Enumeration §2; **provenance flag — enumeration gap, not a spec**. **Navigation disposition (Dec 23, 2026, Lane 6): held — no home assigned; rule 1 cannot be applied to an undocumented function; assign by the normal rules if upstream documents it — see NAVIGATION-ASSIGNMENTS.md Reconciliation** |
| M255 | USB Keyboard | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **wired USB HID keyboard winner** | none yet | Cardputer / T-Deck only per README | Enumeration §2; manual HID mode, distinct from scripted M103 |
| M256 | iButton | Bruce | AGPL-3.0 — MERGE | merged (parity target) | none yet | iButton contact / header | Enumeration §2; entire 1-Wire key family, no prior row. **Flipper parity requirements (Dec 24, 2026, study B2/B3/B5/B6):** memory-key content read/write (DS1992/DS1993/DS1995/DS1996 memory, DS1971 EEPROM); Cyfral + Metakom analog key systems; RW1990 / TM2004 blank classes for write-ID; add-manually (type a key ID in without the key present) |
| M257 | LED Control | Bruce | AGPL-3.0 — MERGE | deduped into M3 — CR-5 (device cosmetics/UI layer) | — | RGB LED hardware | Enumeration §2 |
| M258 | Clock | Bruce | AGPL-3.0 — MERGE | merged (parity target) — **timekeeping winner** (CR-5) | none yet | RTC where fitted | Enumeration §2; requirements inherited: clock display faces incl. status-bar analog/seven-segment (from M348, M349), RTC-backed clock surviving deep sleep (from M552), NTP/GPS/squad-hello clock sync plumbing (from M490). **Flipper parity requirement (Dec 24, 2026, study A2):** alarm clock + countdown timer on top of the clock (Unleashed Clock app) |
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
| M318 | PN532 NTAG / MIFARE Classic support | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **NFC toolkit core winner** | none yet | PN532 module | Enumeration §3; requirement inherited: sector/block dump with keys (from M511). **Flipper parity requirement (Dec 24, 2026, study N10):** Mifare Ultralight-C dictionary attack + unlock flows |
| M319 | ST25R3916 NFC backend (EMV, DESFire, PicoPass, iCLASS) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | ST25R3916 module | Enumeration §3; second backend, distinct card families; requirement inherited: DESFire detection (from M325). **Flipper parity requirement (Dec 24, 2026, study N11):** DESFire application/file browsing UX (enumerate applications/files with auth) |
| M320 | Flipper .nfc import/export | GhostESP Revival | GPL-3.0 — MERGE | deduped into M112 — CR-3 (format interop, NFC instance) | — | SD card | Enumeration §3 |
| M321 | MIFARE Classic dictionary attack | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | NFC reader | Enumeration §3; requirement inherited: the full embedded key dictionary as a data asset (from M322); Blue pair: card posture checks, requirement on M55 (CR-7) |
| M322 | Full embedded MIFARE Classic dictionary | GhostESP Revival | GPL-3.0 — MERGE | deduped into M321 — CR-3 (data asset supporting the attack, not a feature) | — | NFC reader | Enumeration §3 |
| M323 | MIFARE Classic hardnested recovery | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | NFC reader | Enumeration §3; distinct algorithm from M321; Blue pair: requirement on M55 |
| M324 | Flipper NFC parser set (25+ formats) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | NFC reader | Enumeration §3; transit/payment card parser library (BIP, Clipper, Troika, Saflok, Gallagher, et al.) |
| M325 | MIFARE DESFire detection | GhostESP Revival | GPL-3.0 — MERGE | deduped into M319 — CR-3 (detection subset of the ST25R3916 backend) | — | NFC reader | Enumeration §3 |
| M326 | Chameleon Ultra support (CLI + UI + BLE control) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **external Chameleon Ultra control winner** | none yet | BLE | Enumeration §3; distinct from M230 on-device emulation support |
| M327 | Chameleon Ultra HF/LF RFID scan + reader controls | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | Chameleon Ultra | Enumeration §3 |
| M328 | SubGHz signal scanning across 64 channels | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | CC1101 | Enumeration §3; wide scan mode, distinct from M105 capture/replay |
| M329 | 20+ SubGHz protocol decoders | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **Sub-GHz protocol-decoder winner** | none yet | CC1101 | Enumeration §3. **Flipper parity requirement (Dec 24, 2026, study S1):** adopt Flipper's ~53-protocol Sub-GHz decoder list (official firmware `lib/subghz`, HEAD 17eb22c) as this row's parity checklist |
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
| M347 | Idle animations (9 named) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **idle/background animation winner** | none yet | display | Enumeration §3; Game of Life, Ghost, Starfield, HUD, Matrix, Flying Ghosts, Spiral, Falling Leaves, Bouncing Text. **Flipper parity requirement (Dec 24, 2026, study V13):** playable Game of Life — interactive Conway's Life, not only an idle animation (an idle-animation requirement, not a game row; unaffected by the F37–F48 games exclusion) |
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
| M366 | Game Boy / Game Boy Color emulator | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target; entertainment app) — ⛔ DECIDED-NOT-BUILT (Joshua, Dec 24, 2026, 4:31 AM ET): the emulator core will not be built, by his decision; the cartridge load layer Lane 7 built stays as-is; this row is CLOSED, not an open blocker | none yet | PSRAM + display | Enumeration §3 |
| M367 | On-device Info screen | GhostESP Revival | GPL-3.0 — MERGE | deduped into M177 — no-duplicates rule (self-info winner) | — | display | Enumeration §3 |
| M368 | glbench GhostLink throughput benchmark and link statistics | GhostESP Revival | GPL-3.0 — MERGE | deduped into M377 — CR-3 (GhostLink diagnostic) | — | GhostLink peer | Enumeration §3 |
| M369 | Wired + web screen mirroring | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | USB | Enumeration §3 |
| M370 | TLS SNI / HTTP / FTP credential capture over Ethernet | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | W5500 Ethernet | Enumeration §3; wired credential capture, distinct from M82; Blue pair: credential-capture detection, requirement on M20 (CR-7) |
| M371 | DIAL / Chromecast V2 support (DIAL Connect) | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) — **casting winner** | none yet | LAN Wi-Fi | Enumeration §3 |
| M372 | RGB LED modes + neopixel brightness | GhostESP Revival | GPL-3.0 — MERGE | deduped into M3 — CR-5 (cosmetic/feedback layer) | — | RGB/neopixel board | Enumeration §3 |
| M373 | Timezone configuration + NTP time set | GhostESP Revival | GPL-3.0 — MERGE | deduped into M258 — CR-5 (timekeeping) | — | none | Enumeration §3 |
| M374 | Camera motion detection with SD snapshot capture and Discord webhook alerts | GhostESP Revival | GPL-3.0 — MERGE | merged (parity target) | none yet | XIAO ESP32-S3 Sense / camera board | Enumeration §3; own-camera motion mode, distinct from M31 census. **Flipper parity requirement (Dec 24, 2026, study G8):** companion-camera control (Flipper Camera Suite class — drive an ESP32-CAM companion) |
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
| M442 | IMSI Catcher → **Cellular scan (receive-only)** | Evil-M5Project (original row); **NoModem (jonathanmuller/NoModem)** — adopted basis, Dec 24, 2026 | MIT — MERGE (Evil-M5); NoModem license recorded in MERGE-POOL.md | **adopted — OFF HOLD (Joshua, Dec 24, 2026)** | none yet — cellular category created by this adoption (rule-11 taxonomy amendment recorded in SPEC-LOCKED.md Dec 24 adoption record) | ESP32-S3 add-on board (~$5–10) running the NoModem cell_scan build (Adapter Assumed Rule) | Enumeration §4. **Dec 24, 2026 resolution of both Dec 23 hold conditions:** (1) documented cellular hardware basis now exists — NoModem, ESP32-S3 software 4G, 24/24 lab sign-ins; **adopted scope is the receive-only cell-tower scanner** (nearby towers: band, signal, network; "lock" live signal-meter mode) — transmit stays off, exactly as upstream ships it. (2) Blue pair now exists: **M625 (Rayhunter detection model)** — the CR-7 flag on this row is **cleared**. Brief: ADOPTION-BRIEFS-2026-12-24.md | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: per-tower longitudinal log (cell ID, band, RSRP series summary, SIB/timing changes, downgrade events) — scanner side of the series M625's model consumes; SAME TowerSeries shape on both sides. Built: Lane 6R TowerSeries producer 0484669.
| M443 | Open Wifi Checker | Evil-M5Project | MIT — MERGE | deduped into M23 — CR-3 (posture check inside Privacy Checkup) | — | none | Enumeration §4 |
| M444 | Autodiscover Abuse | Evil-M5Project | MIT — MERGE | deduped into M82 — CR-3 (Responder-suite sub-technique) | — | none | Enumeration §4; requirement on M82: Exchange Autodiscover technique |
| M445 | CIW Zeroclick | Evil-M5Project | MIT — MERGE | merged (parity target) — **CIW payload-library winner** | none yet | none | Enumeration §4; SSID-delivered payload set; upstream gives no expansion of "CIW" in sources fetched; Blue pair: payload-SSID detection, requirement on M20 |
| M446 | TagTinker ESL | Evil-M5Project; TagTinker (Flipper app + web tool) pooled Dec 24, 2026 | MIT — MERGE | merged (parity target) | none yet | 2.4 GHz radio; Cardputer/StickS3/StickC-class boards; IR TX/RX adapter (~$2) | Enumeration §4; entirely new device class (electronic shelf labels). **Dec 24, 2026 requirement added: BOTH transports** — the 2.4 GHz transport (this row) and the **IR transport** demonstrated in the @709lab reel (barcode ID → BMP → IR pulse train, e-ink redraw in ~10–60 s), covered by the IR TX/RX adapter row. **Scope correction (Dec 24, 2026, from the pulled TagTinker source, sources/tagtinker, GPL-3.0): TagTinker upstream is IR-only** — its README states VUSION/Hanshow 2.4 GHz labels are out of its reach. The IR transport is fully sourced (furrtek ESL research / PrecIR lineage; protocol in the clone). The 2.4 GHz transport rests on this row's Evil-M5Project claim and needs its own source when built. Brief: ADOPTION-BRIEFS-2026-12-24.md. **2.4 GHz sweep (Dec 24, 2026, in the clean-room section of ADOPTION-BRIEFS-2026-12-24.md):** OpenEPaperLink is a **reflash route** (tags reflashed to its own 802.15.4 protocol), not stock interop; Hanshow/Telink tags have an **open BLE route** (ATC TLSR_Paper family); the **stock SES-imagotag 2.4 GHz protocol (CC2510 tags) has NO public implementation-level documentation — not behaviorally analyzable from available sources; it needs a bench RF capture of a live base-station↔tag exchange before a functional spec can be written** (recorded as an open bench item, not a brief). **CUT (Joshua, Dec 24, 2026, ~3:06 AM ET): the stock SES-imagotag 2.4 GHz protocol element is cut** — too complicated, no public implementation-level documentation, and it would need a bench RF capture Joshua declined to bench. Scope of the cut is that element only: **M446 survives** on its remaining transports — TagTinker IR rewrite, the Hanshow/Telink open BLE route, and the OpenEPaperLink reflash route. |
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
| M576 | Passive TPMS tire-sensor reception | Chasing Your Tail NG | MIT (host tool) | merged (parity target — **UNVALIDATED upstream plan**: a planned experiment, not a shipped feature; row held, do not build on the plan alone) | none yet | additional radio receiver | Enumeration §12; **provenance flag**. **Flipper parity requirement (Dec 24, 2026, study S15):** un-hold TPMS — the Flipper ecosystem ships it; the Unleashed plugin set is the named source |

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
| M622 | GSM/SIM800L logging | Wardriver rev3 (Joseph Hewitt) | Undetermined (official repo not located) — inspiration only | **adopted — original build** (inspiration only) | none yet | SIM800L module | Enumeration §19; cellular data logged alongside Wi-Fi/BT — a genuinely different radio, gated on legacy 2G hardware. **DECIDED Dec 24, 2026 (3:20 AM ET): KEPT** as adopted original build — Confidence Rule borderline flag resolved by Joshua; Wardriver group effort rating 8/10 on his light-effort bar (write it, test a few times, a couple of edits) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Wardriver rows join the wardriving corpus (deduped emitters, best-RSSI position, days-to-weeks retention); M623 temperature rides as a context field on the same record.
| M623 | Temperature sensor logging (DS18B20) | Wardriver rev3 | Undetermined — inspiration only | **adopted — original build** (inspiration only) | none yet | DS18B20 | Enumeration §19; environmental context in the wardrive log. **DECIDED Dec 24, 2026 (3:20 AM ET): KEPT** as adopted original build — Confidence Rule borderline flag resolved by Joshua; Wardriver group effort rating 8/10 on his light-effort bar (write it, test a few times, a couple of edits) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** temperature is a context field on the wardriving corpus record (adopted as log context; this is where it pays off).
| M624 | Channel-14 WiFi scanning (ESP32 B) | Wardriver rev3 | Undetermined — inspiration only | **adopted — original build** (inspiration only) | none yet | none | Enumeration §19; JP channel 14 in the B-unit scan set — regional detail under the wardriving rows. **DECIDED Dec 24, 2026 (3:20 AM ET): KEPT** as adopted original build — Confidence Rule borderline flag resolved by Joshua; Wardriver group effort rating 8/10 on his light-effort bar (write it, test a few times, a couple of edits) | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Wardriver rows join the wardriving corpus (deduped emitters, best-RSSI position, days-to-weeks retention).

## Part L — Dec 24, 2026 adoption rows (Joshua, voice call ~2:43 AM ET)

All 15 items of the Dec 24 Instagram AI-collection refresh adopted, nothing
skipped (`DEVICE-INSPIRATION-NOTES.md` refresh section; decisions recorded in
`SPEC-LOCKED.md`). New rows below; upgrades to existing rows (M5, M15, M17,
M26, M87, M99, M107, M141, M446) are recorded on those rows. Implementation
briefs: `ADOPTION-BRIEFS-2026-12-24.md`. Hardware needs follow the Adapter
Assumed Rule (Dec 24, 2026), **as amended Dec 24, 2026, 2:52 AM ET: there
is NO price limit on adapters/add-ons** — the ~$20 figure was an assumption
of cheapness, never a cap; an add-on is part of the build at whatever it
costs, never a limitation. **Clean-room update (Dec 24, 2026):** the rows
below that were flagged "no open implementation" (M630–M633), the
proprietary-tier scripting row (M629), and the OpenStick node row (M626)
now have clean-room build briefs in the "Clean-room build briefs" section
of `ADOPTION-BRIEFS-2026-12-24.md` (briefs CR-1 to CR-8), written under
the Clean-Room Build Rule in `SPEC-LOCKED.md`; the M446 2.4 GHz sweep
outcome is recorded on M446 and in the same section. **Confidence Rule
update (Dec 24, 2026, 3:08 AM ET):** Joshua's Confidence Rule
(clean-room reproduction requires code-level source material; docs-only
is cut) has been applied to this part: **M629 / brief CR-5 is CUT**
(see the row and Totals); **CR-1 / M630 survives** on a recorded
judgment (hardware integration on vendor SDK code, not a docs-only
reproduction); **CR-6 is retained as a substitution note, not a build
brief**. CR-2, CR-3, CR-4, CR-7 (code-read) and CR-8 (open source)
stand.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M625 | Cellular anomaly detection (IMSI-catcher detector) | Rayhunter (EFForg) — detection-model reference | Open source (EFF); runs on Qualcomm diag hardware — **reference/model only, not mergeable code** | **adopted — original build (Dec 24, 2026)** — Blue pair of M442 | none yet (cellular category, with M442) | cellular observation feed from the M442 NoModem scan node | The pair M442's Dec 23 CR-7 flag said did not exist; flag cleared Dec 24, 2026. Detection heuristics ported as a model from Rayhunter's published approach; implementation is ours. Brief: ADOPTION-BRIEFS-2026-12-24.md | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: per-tower longitudinal log is this model's baseline (see M442 note — same TowerSeries shape, Lane 6R producer built); definition-pack unknown-signature capture also feeds this model (cell-tower anomalies as candidate signatures: pattern/hash, count, first/last, context — no payload contents).
| M626 | OpenStick companion node (Debian on MSM8916 4G stick) | OpenStick project (analysed reference); clean-room build from public mainline components (lk2nd, in-tree MSM8916 device trees, stock Debian arm64, ModemManager/libqmi, configfs USB gadget) | **No LICENSE file in repo; README bars commercial use of images/derivatives — licence facts kept on record** (no OpenStick images or code ship in CTF; the node is a clean-room build from mainline components, per the Clean-Room Build Rule, Dec 24, 2026) | **adopted (Dec 24, 2026) — clean-room node path briefed (Dec 24, 2026, brief CR-7)** — network-side platform row | none yet (companion-node surface) | MSM8916 (Snapdragon 410) 4G USB stick (~$10) as the node itself | Network-side features declared in scope by Joshua, Dec 24, 2026. The stick is a full Linux node beside the ESP32 device: hosts M627 and future network-side services. Requirements from the brief: provisioning/backup gate (modemst1/modemst2 + full-eMMC backup before any flash), node telemetry, 4G failover. Briefs: ADOPTION-BRIEFS-2026-12-24.md (node brief + clean-room brief CR-7) |
| M627 | Network-wide DNS filtering (AdGuard Home on the node) | AdGuard Home (AdguardTeam) | GPL-3.0 — MERGE (runs on the M626 node, not on-device) | **adopted (Dec 24, 2026)** | none yet (node service; status surfaced on device) | M626 OpenStick node | The @709lab reel's build: stick runs AdGuard Home at 1–2 W, router DNS points at it → network-wide ad/tracker blocking. Brief: ADOPTION-BRIEFS-2026-12-24.md |
| M628 | LiDAR point-cloud mapper (handheld) | @sudo_solder handheld LiDAR unit (open source, his GitHub) | Open source — repo + license recorded in MERGE-POOL.md | **adopted — original build / merge per license (Dec 24, 2026)** — first restored-scope row under the lifted M79 cut | none yet | LiDAR sensor add-on (model + price in the brief) | Real-time point-cloud mapping + motion tracking, works in darkness, multitouch pan/zoom map UI (also the presentation reference for M15's floorplan upgrade). Brief: ADOPTION-BRIEFS-2026-12-24.md |
| M629 | Payload scripting system (user / recon / alert payload classes) | Hak5 WiFi Pineapple Pager (capability model) | **Proprietary — clean-room brief CR-5 written Dec 24, 2026, then SUPERSEDED BY CUT under Joshua's Confidence Rule (Dec 24, 2026, 3:08 AM ET)** (the Pager's DuckyScript dialect is Hak5's; never copied — and now not reproduced either: no source-level material exists to reproduce it from) | **cut-with-reason (Dec 24, 2026 — Confidence Rule: docs-only basis, no source exists to read; brief CR-5 superseded-by-cut)** | none yet | none | The Pager's three payload classes — operator-launched user payloads with on-device pickers/prompts, per-target recon payloads, event-driven alert payloads (ringtone + vibration + notice) — adopted as a system; CTF's scripting surface is its own (M246 interpreter integration point is the engine side). Full capability table: ADOPTION-BRIEFS-2026-12-24.md. **CUT Dec 24, 2026 (Joshua's Confidence Rule, 3:08 AM ET):** the payload system's only basis was Hak5's public documentation — no source exists to read — and docs-only is not enough confidence to reproduce a feature ("we're not here to make too much original shit"). Brief CR-5 is marked superseded-by-cut and retained for the record. M246 (on-device scripting interpreter, merged pool code) is unaffected — the engine stays; the Pager payload-system reproduction is what is cut. |
| M630 | Tri-band recon (2.4 / 5 / 6 GHz) via companion radio | Hak5 WiFi Pineapple Pager (capability) | Proprietary — clean-room build briefed (Dec 24, 2026, brief CR-1) | **adopted — clean-room build briefed (Dec 24, 2026)**; outside-pool references: Kismet / Linux mac80211 monitor mode | none yet | ESP32-C5 DevKitC-1 companion (~$15, 2.4 + 5 GHz, Espressif-datasheet-confirmed) + MT7921-class USB adapter on the M626 node (~$50–70, 6 GHz) — Adapter Assumed Rule, no price limit | One hardware fact behind Pager capabilities #1/#3. Closes via the CR-1 companion-radio plan (C5 closes 5 GHz; 6 GHz via the node-hosted adapter); recorded as an adopted gap with a build brief, not a cut. Brief CR-1: ADOPTION-BRIEFS-2026-12-24.md. **Confidence Rule judgment (Dec 24, 2026, 3:08 AM ET): SURVIVES** — hardware integration on Espressif's own open ESP-IDF SDK code plus open Linux mac80211 drivers; the datasheet supplies a hardware fact, not behaviour to reproduce (full reasoning in brief CR-1's evidence basis). |
| M631 | Dual-radio simultaneous operation (monitor + rogue AP at once) | Hak5 WiFi Pineapple Pager (capability) | Proprietary — clean-room build briefed (Dec 24, 2026, brief CR-2) | **adopted — clean-room build briefed (Dec 24, 2026)**; outside-pool references: Linux hostapd + multi-adapter setups, OpenWrt dual-radio | none yet | second radio add-on (Adapter Assumed Rule, no price limit): ESP32-C5 DevKitC-1 ~$15, second ESP32-S3 board ~$12–15, or node USB adapter ~$20–40 | Pool firmware is single-radio; the Pager's second radio is what lets recon continue while a rogue AP runs. Brief CR-2 (role manager + session coordinator on the CR-1 radio abstraction, with labelled single-radio degraded mode): ADOPTION-BRIEFS-2026-12-24.md |
| M632 | Targeted unicast Beacon Response | Hak5 Pineapple line (legacy PineAP feature; folded into Mimic in Pager v8 docs) | Proprietary — clean-room build briefed (Dec 24, 2026, brief CR-3; evidence basis: code-read of the open hostapd-mana MANA lineage) | **adopted — clean-room build briefed (Dec 24, 2026)**; outside-pool references: hostapd-mana / Berate_ap | none yet | none (2.4 GHz, main radio; 5/6 GHz via CR-1 companion hardware) | Unicast beacons sent only to the probing client, vs M-pool broadcast SSID-pool beacons. Brief CR-3 (per-station PNL, loud/stealth modes, SSID filter + MAC ACL, randomised-MAC re-linking, credential/half-handshake export): ADOPTION-BRIEFS-2026-12-24.md | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** probe corpus ONLY under the adopted caution: session-scoped, SSIDs hashed, auto-expires with the session. NO other extra logging on this row (credential-capture no-gain rule); making the corpus persistent is NOT a tuning knob.
| M633 | Evil Enterprise — WPA-Enterprise rogue AP credential capture | Hak5 Pineapple line | Proprietary — clean-room build briefed (Dec 24, 2026, brief CR-4; evidence basis: code-read of hostapd-mana + eaphammer, read as text) | **adopted — clean-room build briefed (Dec 24, 2026)**; outside-pool references: hostapd-wpe, eaphammer | none yet | M626 Linux node (CR-7) + AP-mode USB Wi-Fi adapter (~$20–40; CR-1 MT7921-class adapter also fills this role) | **Flagged:** documented for the Pineapple line / Mark VII comparison material; NOT confirmed as a named Pager panel in current Pager docs — adopted as a line capability, verification owed at build time (flag kept under the clean-room brief). Brief CR-4 (EAP termination + downgrade policy, credential store, certificate wizard, hostile-portal stage, three-outcome reporting; runs on the node): ADOPTION-BRIEFS-2026-12-24.md |
| M634 | Wired Ethernet assessment (Glytch Ethernet Mod pattern) | Hak5 WiFi Pineapple Pager (capability) | Proprietary — inspiration only | **adopted — original build (Dec 24, 2026)** | none yet | W5500 Ethernet add-on (already the CN1 companion standard) | Wired-network mapping / scanning over the Ethernet companion; no pool project is a wired scanner, tooling is CTF-original on the LAN rows' patterns. **DECIDED Dec 24, 2026 (3:20 AM ET): KEPT** as adopted original build — Confidence Rule borderline flag resolved by Joshua; effort rating 6/10 on his light-effort bar (write it, test a few times, a couple of edits) |

**Pager capabilities NOT given new rows, and why (nothing silently dropped):**
of the 44 Pager capabilities enumerated in the brief, 36 are adoptable and
nearly all land on existing rows (deauth → M104 family, handshake/PMKID
capture → Marauder/risinek rows, Evil Portal → portal rows, wardriving →
M86/M113 family, GPS → M59/M173 family, recon UI/logging → M5/M118
family). Two remaining items are substitutions, not features: the Pager's
**Linux/OpenWrt root base** — CTF's equivalent is its own shell/module
system, no row needed (**substitution specified Dec 24, 2026 in clean-room
brief CR-6**: on-device shell/module system + the M626 Linux node for
everything that genuinely requires Linux; docs-only basis, no source
exists to read; **Confidence Rule disposition, Dec 24, 2026: CR-6 is
retained as a substitution note, not a reproduction/build brief — it
reproduces nothing, so the docs-only basis does not fail it**); and the **Meshtastic Mesh Mod** — already in scope
via the LoRa adapter + M60 mesh (Meshtastic compatibility is an
Adapter-First Rule commitment; **note added Dec 24, 2026 as clean-room
brief CR-8: Meshtastic is open source GPL-3.0 and never needed clean-room
treatment; it lands on M60/M65**). The Pager's **fingerprint** (for detecting
one) is recorded on M26.

## Part M — Flipper Zero parity rows (merged Dec 24, 2026)

The non-game proposals of the Flipper Zero capability-parity study
(`DEVICE-INSPIRATION-NOTES.md`, "Dec 24, 2026 — Flipper Zero
capability-parity study", Joshua's directive Dec 24, 2026, 2:46 AM ET:
CTF must have ALL Flipper Zero capabilities), merged into this matrix
with real M-numbers. **F→M mapping: F1–F36 map in order to M635–M670,
and F49 maps to M671**; each row also carries its ex-F-number in its
evidence cell, so the study and the matrix cross-reference both ways.
Basis: the official Flipper firmware is **GPL-3.0 and already in the
pool** at `sources/flipperzero-firmware/` (HEAD 17eb22c); rows whose
implementation source is a community/catalog app instead carry that
source (and a license check at build where the study flagged one).
Hardware follows the Adapter Assumed Rule as amended (Dec 24, 2026,
2:52 AM ET): **no price limit on add-ons**. Menu/screen homes are the
taxonomy assignments in `NAVIGATION-ASSIGNMENTS.md`. **The 12 game
proposals F37–F48 are EXCLUDED by Joshua's order (Dec 24, 2026,
3:00 AM ET) and were never merged** — they are not rows M-anything and
are not in any total in this matrix. The study's 16 partial-upgrade
requirements were attached to their existing rows (M102, M103, M105,
M181, M227, M228, M235, M238, M256, M258, M318, M319, M329, M347,
M374, M576) in the same merge.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M635 | U2F security key (FIDO U2F over USB) | Flipper Zero official firmware (`u2f` app) | GPL-3.0 — in pool (`sources/flipperzero-firmware/`) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Apps & Utilities (Tile) | none (USB) | Flipper study U7 / ex-F1: GAP — 0 prior matrix hits for U2F/FIDO. FIDO U2F register/authenticate over USB; keys + counters stored on device |
| M636 | FIDO2 / CTAP2 authenticator | Flipper community authenticator app (catalog class) | Community app — **license check at build** (catalog presence not verified in the study pass) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Apps & Utilities (Tile) | none (USB) | Flipper study U8 / ex-F2: GAP. Full CTAP2/WebAuthn authenticator with PIN, resident keys, hmac-secret |
| M637 | TOTP Authenticator (2FA vault) | akopachov/flipper-zero_authenticator | GPL-3.0 | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Apps & Utilities (Tile) | none | Flipper study A3 / ex-F3: GAP — 0 prior matrix hits. Stores TOTP 2FA seeds, shows rotating codes |
| M638 | NFC Detect Reader (reader nonce harvest) | Flipper Zero official firmware (`nfc` app scenes) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M318) | PN532 or ST25R3916 module (~$10–15; both already pooled) | Flipper study N8 / ex-F4: GAP. Emulates a card so a real reader reveals its authentication nonces (incl. NTAG password recovery); pairs with M639 |
| M639 | MFKey on-device key recovery | Flipper Zero official firmware (mfkey scenes); noproto/FlipperMfkey | GPL-3.0 — in pool / GPL-3.0 | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M318) | none (pairs with M638) | Flipper study N9 / ex-F5: GAP. Recovers Mifare Classic keys on-device from Detect-Reader nonces |
| M640 | Magic-card write suite (Gen1a / Gen2-CUID / Gen4) | "NFC Magic" catalog app; Flipper OFW Mifare Classic write paths | Catalog app — **license check at build**; OFW paths GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M318) | PN532 / ST25R3916 module (pooled) | Flipper study N12 / ex-F6: GAP. Writes UID-changeable cards: Gen1a backdoor, Gen2/CUID direct write, Gen4/Ultimate configuration, incl. block-0 tools |
| M641 | PicoPass / iCLASS full app (loclass, block write, emulate) | bettse/picopass | GPL-3.0 | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M318, via the M319 ST25R3916 backend) | ST25R3916 module (~$15) | Flipper study N13 / ex-F7: PARTIAL made its own row — M319 named PicoPass/iCLASS as backend families only; this rows the app-grade feature set: read/write/emulate HID iCLASS (legacy + SE) incl. loclass key diversification |
| M642 | Seader (iCLASS SE reader emulation) | bettse/seader | GPL-3.0 | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M318) | ST25R3916 module (~$15) | Flipper study N14 / ex-F8: GAP. Emulates an iCLASS SE reader to interrogate/test cards and credentials (security-element reader emulation) |
| M643 | LF RFID RAW waveform capture (`.raw` record / replay / convert) | Flipper Zero official firmware (`lfrfid` raw mode + `documentation/LFRFIDRaw.md`) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M671 LF RFID flow) | 125 kHz LF front-end module (~$10–15) | Flipper study L2 / ex-F9: GAP. Captures the raw ASK/FSK/PSK waveform for unknown tags | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: LF RAW unknowns kept as a local raw corpus — the source real decoders for the no-public-layout LF protocols get written from (see M671). Producer remains to code.
| M644 | T5577 deep tool (block editor, password set/sniff/wipe) | Unleashed firmware T5577 app (mishamyte) | GPL-3.0 (Unleashed) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M671 LF RFID flow) | LF front-end module (~$10–15) | Flipper study L5 / ex-F10: GAP. Block-level T5577 editor: config block, password set / sniff-off-air / wipe, test mode, config wizard |
| M645 | LF RFID Fuzzer | Unleashed firmware lfrfid fuzzer plugin | GPL-3.0 (Unleashed) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M671 LF RFID flow) | LF front-end module (~$10–15) | Flipper study L7 / ex-F11: GAP. Fuzzes LF readers with dictionary/known UIDs and ID ranges (sequential / random / UID-search modes) |
| M646 | Sub-GHz Frequency Analyzer (CC1101 bands) | Flipper Zero official firmware (Frequency Analyzer scene); Unleashed ClusterM analyzer | GPL-3.0 — in pool / GPL-3.0 | **adopted (Dec 24, 2026 — Flipper parity merge)** | Blue → Airwaves (Tile) | CC1101 module (~$5) | Flipper study S4 / ex-F12: PARTIAL made its own row — M24 Spectrum View is a 2.4 GHz Wi-Fi waterfall; this rows the CC1101-band RSSI peak finder | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: sub-GHz raw unknowns corpus (see M105 note): undecodable captures kept local-only; never exported raw.
| M647 | Sub-GHz Add Manually (protocol key creation) | Flipper Zero official firmware (`set_type` / `txrx_create_protocol_key`) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Sub-GHz & RF (flow-step of M105) | CC1101 module (~$5) | Flipper study S5 / ex-F13: GAP. Creates a working signal by protocol (Gate TX, Nice Flo, CAME, DoorHan, Keeloq with learn/manufacturer key, Security+, FAAC SLH seed entry) without capturing one. Distinct from M505 brute force |
| M648 | Sub-GHz Weather Station decoder | Flipper Zero official firmware (weather-flagged protocols); catalog Weather Station app | GPL-3.0 — in pool; catalog app — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Blue → Airwaves (flow-step of M118 Observe flow) | CC1101 module (~$5) | Flipper study S6 / ex-F14: GAP. Decodes home weather sensors (temp/humidity/pressure/wind): Nexus-TH, Oregon, Acurite, Ambient Weather, LaCrosse, GT-WT03, inFactory, Solight TE44, Vevor, Bresser | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Tier 2: raw unknowns corpus — 7 of this row's 10 weather protocols lack public layouts; the logged raw corpus is the only route to writing those decoders from real signals instead of guessing.
| M649 | Sub-GHz Remote (5-slot `.sub` button remote) | Unleashed firmware Sub-GHz Remote app | GPL-3.0 (Unleashed) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Sub-GHz & RF (Tile) | CC1101 module (~$5) | Flipper study S10 / ex-F15: GAP. Binds up to 5 saved `.sub` files to 5 buttons as a one-screen remote |
| M650 | Sub-GHz Playlist (chained `.sub` playback) | Catalog playlist app (darmiel) | Catalog app — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Sub-GHz & RF (flow-step of M105) | CC1101 module (~$5) | Flipper study S11 / ex-F16: GAP. Chains multiple `.sub` files with delays into one timed playback |
| M651 | Sub-GHz Chat (CC1101 text chat) | Flipper Zero official firmware (`subghz_chat`) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Comms & Mesh (Tile) | CC1101 module (~$5) | Flipper study S13 / ex-F17: GAP. Text chat between two devices over CC1101 |
| M652 | Subdriving (GPS-tagged Sub-GHz wardriving) | Momentum firmware Wardriver app | GPL-3.0 (Momentum) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Blue → Sentry & Missions (flow-step of M86 Wardriving rig) | CC1101 module (~$5) + GPS module (~$10) | Flipper study S14 / ex-F18: GAP — M59/M173 wardriving is Wi-Fi/BLE-side; this rows the Sub-GHz side | **Logging-for-improvement (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET; SPEC-LOCKED.md logging section):** Subdriving joins the wardriving corpus: deduped emitters per pass, best-RSSI position, days-to-weeks retention; sub-GHz raw unknowns also kept (see M646 note).
| M653 | Rolling-code counter control (send with edited counter) | Unleashed firmware counter-mode code/docs | GPL-3.0 (Unleashed) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Sub-GHz & RF (flow-step of M105) | CC1101 module (~$5) | Flipper study S9 / ex-F19: PARTIAL made its own row — M105 covers capture/replay, not counter manipulation (FAAC / BFT / AN-Motors / Alutech) to avoid receiver desync |
| M654 | Rolling-code lab trio (Nice O-Code recovery · Security+ PIN finder · Seed Capturer) | Unleashed firmware built-in apps | GPL-3.0 (Unleashed) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Sub-GHz & RF (flow-step of M105) | CC1101 module (~$5) | Flipper study S17 / ex-F20: GAP. Nice O-Code installer-code recovery, Security+ 2.0 keypad-PIN finder, Seed Capturer (FAAC SLH/BFT seed pairs) |
| M655 | iButton Fuzzer | Community iButton fuzzer (xMasterX set) | Community app — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (flow-step of M256) | 1-Wire probe contact (~$3) | Flipper study B7 / ex-F21: GAP. Fuzzes readers with dictionary/common DS1990 UIDs |
| M656 | 1-Wire sensor reader (Unitemp-class) | quen0n/unitemp | GPL-3.0 | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Apps & Utilities (flow-step of M613 Tools bundle) | Sensors ~$3–8 (DS18B20 etc.) | Flipper study B8 / ex-F22: GAP. Reads 1-Wire/GPIO sensors — 11 sensor types per the navigation assignment |
| M657 | HID remote missing modes (Keynote clicker · TikTok controller · Mouse Clicker) | Flipper Zero official firmware (`hid_app`) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Bus & Bench (flow-step of M103 HID family) | none | Flipper study U4 / ex-F23: PARTIAL made its own row — M255 keyboard, M305 trackpad, M306 jiggler, M220 BLE media were already rowed; these three HID modes were not |
| M658 | Disk-image mount (`.img` over mass storage) | Momentum firmware | GPL-3.0 (Momentum) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Files & Data (flow-step of M181 mass-storage surface) | none | Flipper study U6 / ex-F24: GAP. Mounts `.img` disk images and serves them over USB mass storage |
| M659 | Compiled app packages + on-device catalog (the `.fap` model) | Flipper Zero official firmware (loader + catalog) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Platform — cross-cutting (no tile; surfaces via M359 Native SD app system + M247 JS App Store) | none | Flipper study P4 / ex-F25: PARTIAL made its own row — M359/M361/M247 cover native apps/SDK/JS store; the packaged-app + catalog-install model (API-level versioning, install from on-device catalog / phone / web) is distinct |
| M660 | SD file search | Momentum firmware | GPL-3.0 (Momentum) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Files & Data (flow-step of M181) | none | Flipper study P2 / ex-F26: GAP. Searches file names across the whole SD card |
| M661 | SIM800 GSM companion (calls / SMS / USSD / AT terminal) | Unleashed firmware SIM800 app | GPL-3.0 (Unleashed) | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Comms & Mesh (Tile) | SIM800L module (~$5) | Flipper study G11 / ex-F27: PARTIAL made its own row — M622 covers SIM800L *logging* only; this rows the full GSM companion |
| M662 | Sentry Safe GPIO driver | Catalog Sentry Safe app | Catalog app — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (Tile) | none (GPIO) | Flipper study G9 / ex-F28: GAP. Drives a robot arm/dialer over GPIO to brute-force Sentry Safe locks |
| M663 | Expansion-module ecosystem (Video Game Module class: HDMI out, IMU input, module apps) | Flipper Zero official firmware (expansion service) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Platform — cross-cutting (no tile) | VGM-class module (~$49 — Flipper's own accessory price; Adapter Rule: no cap, recorded honestly) | Flipper study G10 / ex-F29: GAP. Also named on M79 as one of the rows discharging its restored companion-hardware scope; features a module enables get their own rows when scoped |
| M664 | Signal Generator (GPIO PWM / clock out) | Catalog signal-generator app | Catalog app — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Bus & Bench (Tile) | none | Flipper study G5 / ex-F30: GAP. Outputs PWM/clock test signals on GPIO |
| M665 | Barcode generator — linear formats (Code 39/128, EAN-13, UPC-A) | Catalog Barcode Generator (WillyJL) | GPL-3.0 | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Apps & Utilities (flow-step of M249 QR Codes) | none | Flipper study A4 / ex-F31: PARTIAL made its own row — M249 is QR only; this rows the linear formats |
| M666 | Multi Converter (units / currency / resistor codes) | Catalog converter app | Catalog app — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Apps & Utilities (flow-step of M613 Tools bundle) | none | Flipper study A6 / ex-F32: GAP |
| M667 | RTTTL chiptune player + WAV player | Catalog Music Player / WAV Player apps | Catalog apps — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Apps & Utilities (Tile) | none (CYD buzzer/speaker) | Flipper study A1 / ex-F33: GAP — M335 is MP3 playback; RTTTL/WAV not named there |
| M668 | Text viewer + hex editor | Catalog text/hex tool apps | Catalog apps — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Files & Data (flow-step of M181) | none | Flipper study A8 / ex-F34: GAP. Views/edits text and binary files on-device |
| M669 | Vibro notification channel | Flipper Zero official firmware (notification service — modality reference) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Platform — cross-cutting (no tile; surfaces on every alert surface) | Coin vibration motor (~$2) | Flipper study P13 / ex-F35: GAP — the CYD has a buzzer, no vibro motor; this rows vibration as a notification/alert modality |
| M670 | Tally counter | Catalog counter app | Catalog app — **license check at build** | **adopted (Dec 24, 2026 — Flipper parity merge)** | Tools → Apps & Utilities (flow-step of M613 Tools bundle) | none | Flipper study A9 / ex-F36: GAP. Simple count-up tally |
| M671 | LF RFID add-manually + full 25-protocol checklist | Flipper Zero official firmware (`lfrfid` protocol library) | GPL-3.0 — in pool | **adopted (Dec 24, 2026 — Flipper parity merge)** | Red → Keys & Locks (Tile — anchor tile of the LF RFID flow) | LF front-end module (~$10–15) | Flipper study L1/L6 / ex-F49: PARTIAL made its own row — M226 (Bruce "Read 125kHz") exists but Bruce's LF protocol breadth is far thinner, and LF add-manually was named on no row. The 25-protocol checklist: EM4100, HID Prox, H10301, Indala 26, Indala 224, AWID, Pyramid, Viking, Keri, PAC/Stanley, Gallagher, GProxII, IoProx XSF, IDTeck, Jablotron, NexWatch, Noralsy, Paradox, SecuraKey, Electra, FDX-A, FDX-B, HID Generic, HID Extended. Also the front-end correction for study L3: LF emulation rides this row's front-end module, not the PN532 recorded on M235/M227 |
| M672 | BLE pairing-attempt detector | Ours | Original | **built (Dec 24, 2026 — Sentry lane)** | Platform — Sentry layer (no tile; alerts via the notification pop-up surface) | none | NEW ROW Dec 24, 2026 (Sentry lane build): closes the GAP recorded on M20 / in SPEC-LOCKED.md's Sentry block for detection **3** (Bluetooth pairing or connection attempts aimed at the device or nearby assets — M73 covers BLE spam storms, not pairing). Built in `src/features/blue/sentry_detect.cpp`: pairing requests / connection attempts / auth failures; a single attempt alerts, repeats inside 60 s escalate; stays live in Mobile posture. Host-tested (tests/host/test_sentry_layer.cpp) |
| M673 | Live door-sensor trigger alerts | Ours | Original | **built (Dec 24, 2026 — Sentry lane)** | Platform — Sentry layer (no tile; the trigger sub-feature shows grayed in Sentry status surfaces when no sensor is attached) | door sensor adapter (auto-detected; Adapter Detection & Gray-Out Rule — grayed with the general label "needs a door sensor" when absent, never hidden) | NEW ROW Dec 24, 2026 (Sentry lane build): closes the GAP recorded on M54 / in SPEC-LOCKED.md's Sentry block for detection **8** (premises/door sensor triggers — M54/M55 are census/posture, not live trigger alerting). Built in `src/features/blue/sentry_detect.cpp`; triggers dispatch as Sentry evidence bundles + Sentry-tier pop-ups via the layer. Host-tested (tests/host/test_sentry_layer.cpp) |

## Wave 2 addition — Lighting Census (Dec 24, 2026)

One row, added by Joshua's directive (Dec 24, 2026, 5:24 AM ET):
lighting detection BROADLY — residential and commercial, "any type of
lights literally" that can be detected. **Existing-coverage check first
(no duplicates):** no lighting census or lighting-detection row existed
anywhere in this matrix, NAVIGATION-MODEL.md, or NAVIGATION-ASSIGNMENTS.md.
The only prior lighting-adjacent entries are (a) **M464 LED-B-Gone**,
deduped into **M236** — an IR/BLE smart-light *control/offense* variant,
not detection; (b) the generic discovery machinery this row rides:
**M5/M135** BLE scanning, **M149** ARP LAN discovery, **M282** mDNS /
NetBIOS / banner / SNMP discovery suite, **M35** Pocket Shodan LAN
census, **M74/M527** 802.15.4/Zigbee (adapter/board-gated), and the
**DOOR-SIGNATURES.md** fingerprint method (BLE advertisements, Wi-Fi
OUI/hostname, mDNS/SSDP hub announcements, standards-cluster tells —
its Zigbee Door Lock cluster 0x0101 pattern is the direct precedent
for this row's lighting-cluster tells). This row covers ONLY the
lighting-class gap on top of that machinery; it does not re-spec any
of it. **Numbering dependency:** M674 is taken by the sibling
cash-register / POS census lane (`lane/pos-detection-spec`, in flight
Dec 24, 2026); this row takes **M675**. Total of record becomes 675
when both Wave 2 census rows land.

| M675 | Lighting Census — detect and classify lighting devices (residential + commercial) | Ours | Original | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Blue → Home (Tile — the Lights thing-tile; re-homed Dec 24, 2026, 5:40 AM ET under Joshua's Home-category decision, superseding Blue → Premises & Doors; see NAVIGATION-ASSIGNMENTS.md Part 2 + its Home addendum) | none for Wi-Fi/BLE/LAN channels (bare board); ESP32-C6-class 802.15.4 radio for the Zigbee/Thread channel (adapter-gated per M74/M527, grayed + "needs an 802.15.4 sensor" label when absent, Adapter Detection & Gray-Out Rule) | **DETECTION ONLY** — census-family row in the M31/M54 format: per light/controller found — type, make/model where the signals honestly support it, radios, identifiers, first/last seen; snapshots join the M54/M55 census-diff logging pattern. **Per-class detectability, grounded:** (1) **LAN/Wi-Fi lighting (residential + commercial controllers)** — bridges, gateways and Wi-Fi bulbs are LAN hosts: found by M149 ARP + M282 mDNS/SSDP/banner machinery and classified by OUI/hostname/service fingerprints, exactly the hub pattern DOOR-SIGNATURES.md documents ("several hubs and bridges announce services on the LAN"). A hubbed system's *hub* is the network-visible device and its lights are inferred from it — the hub-vs-direct split from DOOR-SIGNATURES.md applies unchanged. (2) **Zigbee/Thread lighting** — the ZCL **On/Off cluster (0x0006)** and **Level Control cluster (0x0008)** are the standards-level tell that a device *is* a light, the same pattern as the Door Lock cluster (0x0101) tell documented in DOOR-SIGNATURES.md; rides M74/M527 802.15.4 machinery, adapter/board-gated as recorded there. (3) **BLE lighting** — BLE-advertising bulbs and BLE-mesh lighting are visible to the M5/M135 BLE scan machinery as advertisements; **vendor-specific service-UUID / manufacturer-data fingerprints are NOT in the sources/ pool (no lighting code of any kind is pooled — checked Dec 24, 2026) and are therefore NOT asserted: they are a definition-pack research item on the M57 pipe, pack-ready only after a passive capture matched against ground truth, per the DOOR-SIGNATURES.md verification rule.** (4) **Commercial control systems (DALI / Lutron / Signify-class)** — DALI is a wired bus with no radio: a DALI fixture emits nothing this device can hear, and it is **not claimed**; what IS detectable is the system's gateway/controller as a LAN host under class (1). Lutron Clear Connect is proprietary RF with **no public implementation-level source in the pool — protocol decode is NOT claimed (Confidence Rule)**; the Lutron bridge/processor is again a class-(1) LAN detection. **HONEST LIMITS, stated plainly:** a dumb fixture — incandescent/fluorescent/LED on a plain switch or dimmer, no radio, no network presence — is **UNDETECTABLE** by this device, full stop; a powered-off or hub-offline smart light that is not advertising is likewise invisible until it speaks. This row detects *lighting devices and their controllers*, never the mere presence of light. **CONTROL SUB-QUESTION — FLAGGED FOR JOSHUA, NOT IN THIS ROW'S SCOPE:** public Hue-class local APIs make *control* of the user's own lights plausible on top of class-(1) detection, but no pool source grounds an implementation and Joshua has not decided scope; the existing census rows' framing (M31/M54/M55) is detection/posture only, so this row is drafted **detection-only** and control waits on his word (see BUILD-LOG-2026-12-24.md, this lane's entry). |

## Wave 2 addition — Refrigerator Control (Dec 24, 2026)

One row, added by Joshua's directive (Dec 24, 2026, 5:27 AM ET):
refrigerator control adopted, scope in his words "any of the local and
available open stuff." Source basis: the refrigerator-control source
hunt in `DEVICE-INSPIRATION-NOTES.md` (Dec 24, 2026) — its findings and
licenses govern. **Numbering coordination:** M674 is taken by the POS
census lane (`lane/pos-detection-spec`) and M675 by the lighting
census lane (`lane/lighting-detection-spec`, this branch's parent);
this row takes **M676**. Total of record becomes 676 when all Wave 2
rows land. Full brief: `docs/ADOPTION-BRIEFS-2026-12-24.md`,
"Refrigerator control — implementation brief." Sources pooled in
`sources/` (outside git) Dec 24, 2026: `localthings` + `smartthings-local`
(MIT), `homeconnect_local_hass` (MIT) + `homeconnect_websocket`
(no LICENSE file — reference-only) + `homeconnect-profile-downloader`
(MIT), `green-bean` + `gea-plugin-refrigerator` (GPL-2.0), `gehome` /
`ha_gehome` (MIT, ERD model), `thinqconnect` (Apache-2.0, ThinQ
profile model), `wideq` + `smartthings` (reference-only).

| M676 | Refrigerator Control — set temperatures/settings on the user's own smart fridges, local channels first | localthings / smartthings-local (Samsung OCF) · homeconnect_local_hass (Home Connect Local) · green-bean + gea-plugin-refrigerator (GE GEA bus) · gehome + thinqconnect (protocol models) | MIT / GPL-2.0 / Apache-2.0 per source — in pool; homeconnect_websocket + veista/smartthings + wideq REFERENCE-ONLY (no license / legacy) | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Red → Home (Tile — the Fridge thing-tile, residential section; assigned Dec 24, 2026, 5:40 AM ET under Joshua's Home-category decision, superseding the provisional Tools → Appliance Control placement; see NAVIGATION-ASSIGNMENTS.md Part 2 + its Home addendum) | none for the LAN channels (bare board); GEA wired-bus channel is adapter-gated (bus adapter on the RJ45 GEA port, grayed + "needs a wired appliance-bus adapter" label when absent, Adapter Detection & Gray-Out Rule) | **CONTROL of the user's OWN refrigerators — four channels, local first.** (1) **Samsung local OCF/CoAP (BUILDABLE CORE):** OCF over CoAP/DTLS (X.509 client cert) direct to the appliance IP — fridge/freezer setpoints, Power Cool/Freeze, exposed modes; older ~2018–2022 units via the local HTTPS-8888 token interface. No cloud, no account after setup. Honest friction: an OCF credential is required and many owners cannot acquire one yet (cert-based units can fetch the public AC14K_M CA cert; PSK units are the gap) — credential state is named in the UI, never faked. (2) **Home Connect Local WebSocket (BUILDABLE CORE):** BSH (Bosch/Siemens/Neff/Gaggenau/Thermador) fridges over the local TLS WebSocket (TLS-PSK/AES per-appliance key) — fridge/freezer setpoints, Super Cool/Freeze, Fresh/Eco/Vacation. One-time setup fetches the appliance profile (with its key) via the cloud profile downloader; runtime is fully local. The official Home Connect cloud API is REFERENCE-ONLY. (3) **GE wired GEA bus (BUILDABLE CORE, adapter-gated):** RJ45 GEA bus port (internal bus, NOT Ethernet) on the GEA-generation GE fridges — state read/subscribe, writable commandFeatures, dispenser calls, and Native-Mode direct load control (compressor/fans/dampers/defrost) under GE's 18-point safety guide. **The OEM setpoint is read-only in the plugin code and is NOT claimed as a one-call write.** (4) **Protocol models (REFERENCE):** GE ERD (`gehomesdk`/`gehome` — setpoints with device limits, Turbo Cool, Sabbath, icemaker) and the LG ThinQ `DEVICE_REFRIGERATOR` profile (per-compartment target temperatures, rapid freeze, express/eco, Sabbath) define the portable control model the UI is shaped on; **both live channels are vendor-cloud-only (SmartHQ account / ThinQ PAT) and are REFERENCE-ONLY — no cloud path ships.** Cross-channel: setpoint bounds always read from the device/profile (model-dependent, never hard-coded); every write verified by read-back before it is shown as applied. **COMMERCIAL REFRIGERATION FOLD-IN LANDED (Dec 24, 2026, 5:35 AM ET):** the commercial hunt landed and folds in as the sibling rows **M678 (control)** and **M679 (detection-only)** directly below, per Joshua's fridge rule ("some of it might just be detection only and that's fine — where we can get control we do it"): control lives at the Modbus case-controller layer (M678), the supervisor layer (Danfoss AK-SM / Copeland-Dixell XWEB class) is detection-only (M679) — no open-source control code exists for it, and nothing commercial beyond M678/M679's stated scope is claimed here. |


## Wave 2 addition — Commercial Refrigeration (Dec 24, 2026)

Two rows, the commercial fold-in M676 named as pending, landed under
Joshua's fridge rule (Dec 24, 2026, 5:35 AM ET): "some of it might just
be detection only and that's fine — where we can get control we do it."
Source basis: the commercial refrigeration source hunt in
`DEVICE-INSPIRATION-NOTES.md` (Dec 24, 2026) — its findings and
licenses govern, Confidence Rule applied. **Numbering coordination:**
M677 is taken by the sibling lighting-control lane
(`lane/lighting-control-spec` @ 590e35f, verified before numbering);
these rows take **M678** and **M679**. Total of record becomes 679
when all Wave 2 rows land. Full brief:
`docs/ADOPTION-BRIEFS-2026-12-24.md`, "Commercial refrigeration —
fold-in brief." Sources pooled in `sources/` (outside git) Dec 24,
2026: `wb-mqtt-serial` (Wiren Board, MIT — the register-map data
tables), `coldframe` + `danfoss-ak-sm-decoy` (MIT — supervisor
fingerprints), `cve-2025-41450-poc` (no LICENSE file — reference-only).

| M678 | Commercial Refrigeration Control — setpoints, defrost and controller parameters on the user's own commercial case / cold-room / rack controllers over Modbus RTU | wb-mqtt-serial templates (Danfoss EKC/AK-CC · Eliwell IDPlus/IDNext/EWCM · Carel ir33/PJ/µC2SE/µRack) — in pool | MIT (MIT-WB) — in pool | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Red → Home (Flow-step of M676 — the Fridge thing-tile's commercial section; assigned Dec 24, 2026, 5:42 AM ET under Joshua's correction that commercial rows home by thing too, superseding the provisional Tools → Appliance Control placement; see NAVIGATION-ASSIGNMENTS.md Part 2 + its Home addendum) | RS-485 serial adapter (MAX485-class transceiver) — adapter-gated for ALL channels: with no adapter attached the controls stay visible but grayed out, labeled in general words only ("needs an RS-485 serial adapter"), Adapter Detection & Gray-Out Rule | **CONTROL, three buildable families, all Modbus RTU over RS-485, register maps carried as DATA TABLES citing their code-level source (`wb-mqtt-serial` template per family, verified in the pooled clone; a map or register without a code-level source is NOT claimed):** (1) **Danfoss EKC / AK-CC:** templates EKC 202B/202D/204A1 (= AK-CC 210), ERC 211/213/214 — setpoint r00 Cutout °C R/W (−50.0…+50.0 °C, 0.1 scale), defrost trigger (PNU 1013), main switch r12, defrost schedule + alarm thresholds as W-flagged parameters; FC03 read / FC06 write, address = PNU − 1, bus address parameter o03; EKC 202 needs the EKA 178A insert card, AK-CC 460 has Modbus built in. **AK-PC pack controllers: DOCS-ONLY-FLAGGED inside this channel** — same PNU family per the AK-SM datasheet, but no AK-PC template individually verified, so no AK-PC map is claimed until verified into the table. (2) **Eliwell IDNext / IDPlus / EWCM:** templates IDPlus 9xx, ID 974 LX, ID 985 LX — parameters FC16 write / FC03 read, setpoint SEt at 32769 (0x8001), diF 32770, probes 4109–4111, status/outputs/alarm words 4115/4120/4121; EWCM rack controllers same scheme, parameter CF54 selects Modbus vs proprietary Televis. (3) **Carel ir33 / PJ / µC2SE / µRack — MODBUS SIDE ONLY:** templates ir33, µRack, PJ Easy/Basic, µC2SE; parameters R/W per Carel's published variable tables; **the proprietary CAREL protocol and pCO are NOT claimed** (no open implementation; pCO maps are application-defined by design). Own equipment on the user's own bus only (Modbus has no authentication — write access is physical bus access, own-devices scope); every write verified by read-back before shown as applied. **NOT IN THIS ROW (docs-only-flagged in the brief, named so they are never silently built): Dixell XR/Prime CX control (partial — no open code, per-model setpoint addresses unpublished), Heatcraft intelliGen (complete published maps, zero code), KE2 Therm (no published map, no code).** |
| M679 | Commercial Refrigeration Supervisor Census — fingerprint and log commercial refrigeration supervisor / head-end units on the user's own LAN | coldframe (AK-SM 800A + XWEB 500 personas) · danfoss-ak-sm-decoy (AK-SM fingerprint) · cve-2025-41450-poc (REFERENCE-ONLY) — in pool | MIT / MIT / no LICENSE file (reference-only) per source — in pool | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Blue → Home (Tile — the Fridge thing-tile, commercial-supervisor section; assigned Dec 24, 2026, 5:42 AM ET under Joshua's correction that commercial rows home by thing too, superseding the provisional Tools → Appliance Control placement; no longer a flow-step of M678 — detection and control of the same thing sit on the same thing's screen, one per team side; see NAVIGATION-ASSIGNMENTS.md Part 2 + its Home addendum) | none (LAN observation, bare board) | **DETECTION ONLY — boundary stated on the row: fingerprinting/detection material only; this row never writes to, logs into, or controls a supervisor.** Per class: **Danfoss AK-SM 800A** — StoreView Web over HTTPS, XML management interface presence (`POST /xml.cgi`), SNMP agent on nonstandard UDP 5136 (enterprise OID 1.3.6.1.4.1.9615), Service Tool port 1041 — grounded in the pooled MIT honeypot/persona code (`coldframe`, `danfoss-ak-sm-decoy`) re-implemented from real units. **Dixell XWEB (EVO/Pro)** — login surface (`/cgi-bin/login.lua`) per the pooled `coldframe` XWEB 500 persona. **Emerson/Copeland E2 / E3 / Site Supervisor** — presence only, weakest-grounded of the three (no open client or fingerprint code; vendor/CVE write-ups only), no deeper claim. **Why detection-only, plainly:** no open-source control client exists for any supervisor in this class; the AK-SM XML `write_value` action exists on paper but the only code touching it is an auth-bypass PoC (CVE-2025-41450, no license — pooled REFERENCE-ONLY, exploit material, not an adoption source), and Copeland Connect+ is an invite-only licensed cloud API (docs, not a source). Census records join the M54/M55 census-diff logging pattern; an exposed supervisor found on the user's own network is a posture finding (this layer was mass-compromised Oct 11–12, 2026 via exposed units, per the hunt). |

## Wave 2 addition — Thermostat + Garage (Dec 24, 2026)

Three rows, the code-prep fold-in for the two Home thing-tiles that
had no dedicated row. **Existing coverage, checked first:**
THERMOSTAT — no thermostat row existed anywhere in the matrix
(verified Dec 24, 2026); BACnet appeared only as docs-only material
inside the M678/M679 commercial-refrigeration brief (Heatcraft
intelliGen, KE2 Therm — both stay docs-only-flagged, below).
GARAGE — detection already exists and is NOT duplicated here:
M54 Door Census already censuses garage openers as a door class
(DOOR-CENSUS.md: "Garage openers — Chamberlain/MyQ, sub-GHz fob
systems — Wi-Fi, 315/390 MHz fob frames (CC1101)"; DOOR-SIGNATURES.md
garage section: Chamberlain/MyQ + Genie Aladdin Wi-Fi hub pattern,
Security+ rolling vs legacy static fob verdict), with M105 sub-GHz
capture/replay, M49/M93-class replay/RKE verdict machinery and
M55 Door Posture around it. The Garage Blue tile is the home-context
view over M54 — no second garage census row is created. What was
missing, and what this fold-in adds, is own-opener CONTROL.
**Numbering coordination:** M674–M679 are taken (POS, lighting x2,
fridge, commercial fridge x2 — verified against the base branch
`lane/nav-home-category` @ 120624b and a search of all sibling
branches/worktrees and BUILD-LOG-2026-12-24.md, Dec 24, 2026);
these rows take **M680**, **M681** and **M682**. Total of record
becomes 682 when all Wave 2 rows land. Full brief:
`docs/ADOPTION-BRIEFS-2026-12-24.md`, "Thermostat + Garage —
code-prep brief". Sources pooled in `sources/` (outside git)
Dec 24, 2026, listed per row.

| ID | Feature | Source | License | Status | Nav | Hardware | Notes |
|---|---|---|---|---|---|---|---|
| M680 | Thermostat Census — detect and classify thermostats (residential + commercial/building) on the user's own networks | aiohomekit (HomeKit discovery/model) · venstar_colortouch (Venstar local-API fingerprint) · zigpy ZCL Thermostat cluster 0x0201 · bacnet-stack (BACnet Who-Is/ReadProperty) — in pool | Apache-2.0 / MIT / GPL-3.0 / GPL-2.0-or-later WITH GCC-exception-2.0 per source — in pool | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Blue → Home (Tile — the Thermostat thing-tile; residential + commercial/building sections on the one screen, per the Home addendum rule in NAVIGATION-ASSIGNMENTS.md) | none for LAN/HomeKit/Zigbee-discovery channels (bare board, LAN/BLE scan machinery); BACnet/IP is LAN (bare board); BACnet MS/TP is RS-485 adapter-gated (grayed + "needs an RS-485 serial adapter" label when absent, Adapter Detection & Gray-Out Rule); Zigbee channel rides the M74/M527 802.15.4 machinery (adapter/board-gated as recorded there) | **DETECTION ONLY** — census-family row in the M31/M54/M675 format: per thermostat found — type, make/model where the signals honestly support it, radios, identifiers, current/target/mode where a code-level local channel exposes them read-only, first/last seen; snapshots join the M54/M55 census-diff logging pattern. **Per-class detectability, grounded in pooled code:** (1) **HomeKit thermostats (Ecobee-class, Honeywell T-series HomeKit models, other HAP thermostats)** — discoverable as HAP accessories on the LAN (mDNS `_hap._tcp`) and identifiable by the Thermostat service UUID `0000004A-0000-1000-8000-0026BB765291` with its required characteristics, exactly as modelled in pooled `aiohomekit` (`model/services/data.py` THERMOSTAT entry; `model/characteristics/data.py` TARGET_TEMPERATURE et al.). Pairing is NOT part of census: an unpaired census records presence + service model only, never characteristics that require pairing. (2) **Venstar ColorTouch (T6800/T6900/T7900/T8900-class)** — LAN HTTP local API: `/query/info` identifies model/firmware and `/query/sensors` reports sensors, per pooled `venstar_colortouch` code — the fingerprint is the API surface itself, verified in-clone. (3) **Zigbee thermostats** — the ZCL **Thermostat cluster (0x0201)** is the standards-level tell that a device *is* a thermostat, the same pattern as the ZCL lighting/door tells in M675/DOOR-SIGNATURES: pooled `zigpy` `zcl/clusters/hvac.py` `class Thermostat` (cluster_id 0x0201; local_temperature 0x0000, occupied_cooling/heating_setpoint 0x0011/0x0012, system_mode 0x001C). (4) **Commercial/building BACnet thermostats/controllers** — BACnet/IP Who-Is discovery + ReadProperty of the Device object, per pooled `bacnet-stack` demo apps (`apps/whois`, `apps/readprop`, `apps/epics`): a BACnet device is a census record; whether it is a *thermostat* is claimed only where its object list / device type honestly says so, never inferred from BACnet presence alone. **NOT CLAIMED / docs-only-flagged (named, not pretended):** Heatcraft intelliGen and KE2 Therm (carried over from the M678/M679 brief — complete/partial published maps, zero code; they remain docs-only inside the commercial section, not buildable channels); Google Nest (no local API in any pooled/open code — the SDM API is a vendor cloud API, REFERENCE-ONLY, no cloud path ships); Honeywell/Resideo Lyric cloud API (cloud-only, REFERENCE-ONLY); Ecobee vendor cloud API (cloud-only, REFERENCE-ONLY — the local HomeKit channel in M681 is the buildable Ecobee path); Radio Thermostat/CT50-class local HTTP (a client was attempted in this pass — the guessed repository does not exist and no verified clone was pooled, so this class is NOT claimed until a code-level source is pooled and verified). **HONEST LIMITS:** a dumb thermostat (relay/wall unit with no radio, no network presence) is UNDETECTABLE by this device, full stop; a thermostat behind a hub is seen as its hub, per the hub-vs-direct split in DOOR-SIGNATURES.md. |
| M681 | Thermostat Control — setpoints, mode and fan on the user's own thermostats, local channels first | venstar_colortouch (Venstar local REST) · aiohomekit + ecobee-local (HomeKit HAP control) · zigpy ZCL Thermostat 0x0201 · bacnet-stack (BACnet WriteProperty) — in pool | MIT / Apache-2.0 + MIT / GPL-3.0 / GPL-2.0-or-later WITH GCC-exception-2.0 per source — in pool | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Red → Home (Tile — the Thermostat thing-tile; residential section + commercial/building section on the one screen; detection summary from M680 sits above the controls on the same thing screen, per the Home model) | none for the LAN channels (bare board); Zigbee channel adapter/board-gated per M74/M527 (grayed + "needs an 802.15.4 sensor" label when absent); BACnet MS/TP RS-485 adapter-gated (grayed + "needs an RS-485 serial adapter" label when absent); BACnet/IP is LAN (bare board) | **CONTROL of the user's OWN thermostats — four channels, local first.** (1) **Venstar ColorTouch local REST (BUILDABLE CORE):** pooled `venstar_colortouch` implements `POST /control` via `set_control()` with `set_setpoints(heattemp, cooltemp)`, `set_mode(mode)` (mode writes must carry both setpoints — the code's own rule) and `set_fan(fan)`, plus `/query/info` + `/query/sensors` reads; local API is unauthenticated plaintext HTTP by default on the device (optional PIN/digest where configured) — that posture fact is named in the UI, never hidden. (2) **HomeKit HAP (BUILDABLE CORE) — Ecobee-class and other HomeKit thermostats:** pooled `aiohomekit` (Apache-2.0) is the HAP controller library (pairing, characteristic get/put on the Thermostat service `0000004A…`: current/target temperature, target heating/cooling state, humidity where exposed); pooled `ecobee-local` (MIT) is a working application of exactly that stack to Ecobee (Ecobee3 lite + Smart Premium tested upstream): pair once with the code shown on the thermostat, then read/control temperature, mode, fan and hold/comfort characteristics the device publishes over HAP. **Honest limits from that code, carried onto the row:** one HomeKit controller pairing at a time (pairing here unpairs Apple Home and vice-versa); scheduling and comfort profiles are NOT HAP features except where the vendor publishes them as characteristics; air-quality on Smart Premium is NOT published over HAP (cloud-only, not claimed). (3) **Zigbee ZCL Thermostat (BUILDABLE CORE, adapter-gated):** pooled `zigpy` Thermostat cluster 0x0201 attributes are typed `rws`/`rw` in code for occupied_cooling_setpoint 0x0011, occupied_heating_setpoint 0x0012, unoccupied setpoints 0x0013/0x0014, setpoint limits 0x0015–0x0018 and system_mode 0x001C — writes ride the user's own Zigbee network/key only, per the M677 Zigbee rule. (4) **Commercial/building BACnet (BUILDABLE CORE, own building systems only):** pooled `bacnet-stack` provides the embedded C stack plus `apps/writeprop` / `apps/readprop` / `apps/whois` — WriteProperty against a thermostat/controller object/property the M680 census actually enumerated, on BACnet/IP (LAN) or MS/TP (RS-485 adapter). **No BACnet object/property map is claimed in the abstract:** the writable target is read from the live device (object list + properties) at runtime, exactly the data-table discipline of M678 — a setpoint property that was not read from the device is not offered as a control. Cross-channel: setpoint bounds always read from the device/profile (never hard-coded); every write verified by read-back before shown as applied; own devices on the user's own network/bus only. **REFERENCE-ONLY / DOCS-ONLY, named so they are never silently built:** Nest SDM and Ecobee/Honeywell vendor cloud APIs (REFERENCE-ONLY — no cloud path ships); Heatcraft intelliGen + KE2 Therm (DOCS-ONLY-FLAGGED, as in M678/M679); Radio Thermostat local HTTP (NOT POOLED this pass — see M680). |
| M682 | Garage Door Control — open/close, light and lockout on the user's own garage door opener, local channels first (detection: M54, not duplicated) | esphome-ratgdo (Security+ 1.0/2.0 + dry contact) · mqtt-ratgdo (Security+ rolling/static code) · OpenGarage-Firmware (OpenGarage local controller) — in pool | GPL-2.0 / GPL-2.0 / GPL-3.0 per source — in pool | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Red → Home (Tile — the Garage thing-tile; the Blue → Home Garage tile is the M54 Door Census home-context view over the same opener, per the Home addendum — detection is NOT re-homed or duplicated) | a wired opener-interface adapter is required for the ratgdo channels (the adapter wires to the opener's own wall-control terminals — with no adapter attached the controls stay visible but grayed out, labeled in general words only ("needs a wired opener adapter"), Adapter Detection & Gray-Out Rule); OpenGarage channel is LAN to the user's own OpenGarage controller (bare board) | **CONTROL of the user's OWN garage door opener — three channels, all local, no cloud.** **DETECTION IS M54 (existing, stated to prevent duplication):** opener census/posture (MyQ/Aladdin Wi-Fi presence, 315/390 MHz fob frames, Security+ rolling vs static verdict) already lives on M54/M55 + DOOR-CENSUS/DOOR-SIGNATURES; this row adds control only, and the Garage thing screen shows M54's detection summary above these controls. (1) **ratgdo Security+ 2.0 (BUILDABLE CORE, adapter-gated):** pooled `esphome-ratgdo` `components/ratgdo` implements the Chamberlain/LiftMaster/Merlin Security+ 2.0 wired serial protocol in C++ (`Secplus2Door` door-control hooks, door state/position from the signal wire, obstruction, light, wireless lockout, motion where the wall panel provides it) — control is through a ratgdo-class board wired to the opener's terminals, spoken to locally (ESPHome native API / MQTT / HomeKit firmware variants upstream); CTF's channel is the local protocol/control surface that code defines, not the MyQ cloud. (2) **ratgdo Security+ 1.0 + dry contact (BUILDABLE CORE, adapter-gated):** the same pooled component's `Secplus1Door` and `DryContactDoor` (`dry_contact.cpp`, reed/limit-switch state for dry-contact openers) cover Security+ 1.0 openers and plain dry-contact openers (other brands); pooled `mqtt-ratgdo` (GPL-2.0) is the second implementation of the same protocols (`src/rolling_code.cpp`, `src/static_code.cpp`) and corroborates the rolling/static code handling. **Explicitly NOT claimed: Security+ 3.0 — upstream states it is not supported, and no pooled code implements it.** (3) **OpenGarage local controller (BUILDABLE CORE, LAN):** pooled `OpenGarage-Firmware` (GPL-3.0) is the open firmware for the OpenGarage controller (ultrasonic distance-based door/vehicle state in `OpenGarage.cpp` `read_distance()` + `main.cpp` door-status logic, local web/JSON controller surface, relay actuation of the opener) — where the user owns an OpenGarage unit, CTF controls/status-reads it over the LAN through that firmware's own local surface; the vendor cloud (Blynk-class) path is NOT used. Cross-channel: door state is always read from the channel's own state source (signal wire / reed switches / OpenGarage distance state) and a command is shown as done only on the resulting state change (verified execution); obstruction state, where the channel exposes it, blocks a close command's "applied" claim and is surfaced, never overridden silently; own opener, own premises wiring only — this is a wired own-device control row, not an RF opener row: **no sub-GHz transmission to an opener is added by this row** (RF replay/self-test stays on M105/M56 under their existing scopes). **REFERENCE-ONLY / NOT CLAIMED, named:** Chamberlain MyQ cloud API (cloud-only and vendor-gated — REFERENCE-ONLY, no cloud path ships; MyQ *detection* remains M54); Genie Aladdin Connect cloud (REFERENCE-ONLY, same); Nexx/Tailwind/Meross-class cloud garage controllers (no verified code-level local source pooled this pass — NOT claimed; a Meross-class local channel enters only when a code-level source is pooled and verified). |

## Wave 2 addition — Lighting Census (Dec 24, 2026)

One row, added by Joshua's directive (Dec 24, 2026, 5:24 AM ET):
lighting detection BROADLY — residential and commercial, "any type of
lights literally" that can be detected. **Existing-coverage check first
(no duplicates):** no lighting census or lighting-detection row existed
anywhere in this matrix, NAVIGATION-MODEL.md, or NAVIGATION-ASSIGNMENTS.md.
The only prior lighting-adjacent entries are (a) **M464 LED-B-Gone**,
deduped into **M236** — an IR/BLE smart-light *control/offense* variant,
not detection; (b) the generic discovery machinery this row rides:
**M5/M135** BLE scanning, **M149** ARP LAN discovery, **M282** mDNS /
NetBIOS / banner / SNMP discovery suite, **M35** Pocket Shodan LAN
census, **M74/M527** 802.15.4/Zigbee (adapter/board-gated), and the
**DOOR-SIGNATURES.md** fingerprint method (BLE advertisements, Wi-Fi
OUI/hostname, mDNS/SSDP hub announcements, standards-cluster tells —
its Zigbee Door Lock cluster 0x0101 pattern is the direct precedent
for this row's lighting-cluster tells). This row covers ONLY the
lighting-class gap on top of that machinery; it does not re-spec any
of it. **Numbering dependency:** M674 is taken by the sibling
cash-register / POS census lane (`lane/pos-detection-spec`, in flight
Dec 24, 2026); this row takes **M675**. Total of record becomes 675
when both Wave 2 census rows land.

| M675 | Lighting Census — detect and classify lighting devices (residential + commercial) | Ours | Original | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Blue → Premises & Doors (Tile — alongside M54 Door Census; see NAVIGATION-ASSIGNMENTS.md Part 2) | none for Wi-Fi/BLE/LAN channels (bare board); ESP32-C6-class 802.15.4 radio for the Zigbee/Thread channel (adapter-gated per M74/M527, grayed + "needs an 802.15.4 sensor" label when absent, Adapter Detection & Gray-Out Rule) | **DETECTION ONLY** — census-family row in the M31/M54 format: per light/controller found — type, make/model where the signals honestly support it, radios, identifiers, first/last seen; snapshots join the M54/M55 census-diff logging pattern. **Per-class detectability, grounded:** (1) **LAN/Wi-Fi lighting (residential + commercial controllers)** — bridges, gateways and Wi-Fi bulbs are LAN hosts: found by M149 ARP + M282 mDNS/SSDP/banner machinery and classified by OUI/hostname/service fingerprints, exactly the hub pattern DOOR-SIGNATURES.md documents ("several hubs and bridges announce services on the LAN"). A hubbed system's *hub* is the network-visible device and its lights are inferred from it — the hub-vs-direct split from DOOR-SIGNATURES.md applies unchanged. (2) **Zigbee/Thread lighting** — the ZCL **On/Off cluster (0x0006)** and **Level Control cluster (0x0008)** are the standards-level tell that a device *is* a light, the same pattern as the Door Lock cluster (0x0101) tell documented in DOOR-SIGNATURES.md; rides M74/M527 802.15.4 machinery, adapter/board-gated as recorded there. (3) **BLE lighting** — BLE-advertising bulbs and BLE-mesh lighting are visible to the M5/M135 BLE scan machinery as advertisements; **vendor-specific service-UUID / manufacturer-data fingerprints are NOT in the sources/ pool (no lighting code of any kind is pooled — checked Dec 24, 2026) and are therefore NOT asserted: they are a definition-pack research item on the M57 pipe, pack-ready only after a passive capture matched against ground truth, per the DOOR-SIGNATURES.md verification rule.** (4) **Commercial control systems (DALI / Lutron / Signify-class)** — DALI is a wired bus with no radio: a DALI fixture emits nothing this device can hear, and it is **not claimed**; what IS detectable is the system's gateway/controller as a LAN host under class (1). Lutron Clear Connect is proprietary RF with **no public implementation-level source in the pool — protocol decode is NOT claimed (Confidence Rule)**; the Lutron bridge/processor is again a class-(1) LAN detection. **HONEST LIMITS, stated plainly:** a dumb fixture — incandescent/fluorescent/LED on a plain switch or dimmer, no radio, no network presence — is **UNDETECTABLE** by this device, full stop; a powered-off or hub-offline smart light that is not advertising is likewise invisible until it speaks. This row detects *lighting devices and their controllers*, never the mere presence of light. **CONTROL SUB-QUESTION — CLOSED (Dec 24, 2026, 5:31 AM ET):** Joshua decided control of the user's own lights IS in scope — "Yeah we want control of the lights." Control is NOT added to this row: M675 stays **detection-only as drafted**, and control lands as the follow-on row **M677 Lighting Control** directly below (own lights, own networks only; per-channel buildable vs reference-only status grounded in the Dec 24, 2026 lighting-control source pass recorded there). |

## Wave 2 addition — Lighting Control (Dec 24, 2026)

One row, the follow-on Joshua ordered when he closed the M675 control
sub-question (Dec 24, 2026, 5:31 AM ET): "Yeah we want control of the
lights." **Numbering:** M676 is taken by the sibling refrigerator-control
lane (`lane/fridge-control-spec`, commit 162d111, landed on the same
ca1cb01 base after this lane branched); this row takes **M677**. Total
of record becomes 677 when all Wave 2 rows land. **Source pass
(Confidence Rule — code-level material only), pulled into `sources/`
Dec 24, 2026 (shallow clones, outside git, pool pattern):**
`phue` — https://github.com/studioimaginaire/phue @
adc15d974e4354fa1c24e38a1e8ed0716c87df1c, MIT (LICENSE file in repo;
`phue.py` `Bridge.set_light` / `Light` state setters implement the Hue
bridge local REST API) · `lifxlan` — https://github.com/mclarkk/lifxlan
@ 3e38d84f8660d3bab163c3cb30a02d69d9717c97, MIT (LICENSE.md in repo;
`lifxlan/light.py` `set_power` / `set_color` / `set_brightness` /
`set_colortemp` implement the documented LIFX LAN UDP protocol) ·
`zigpy` — https://github.com/zigpy/zigpy @
5796880721ae42847eba8c7942676d7dd37b4c85, GPL-3.0 (LICENSE file in repo;
`zigpy/zcl/clusters/general.py` `OnOff` (0x0006) + `LevelControl`
(0x0008), `zigpy/zcl/clusters/lighting.py` `Color` / Color Control
(0x0300) cluster + command definitions) · `mynewt-nimble` —
https://github.com/apache/mynewt-nimble @
afc98b41118294eab80338a009d7c4acd722d816, Apache-2.0 (LICENSE file in
repo; `nimble/host/mesh/src/model_cli.c` Generic OnOff Client +
Generic Level Client, `apps/blemesh_light/` lighting example).
All four licenses are usable (none is reference-only). **Channels with
NO code-level source, named plainly:** BLE Mesh Light Lightness / CTL /
HSL *client* models (the pooled NimBLE mesh code ships Generic OnOff +
Generic Level clients and lighting *server*/example code only — no
Lightness/CTL/HSL client implementation was pooled, so those clients
are NOT claimed) · direct vendor BLE (non-mesh) bulb control, e.g.
Hue Bluetooth bulbs (no source pooled — NOT claimed) · DALI and
Lutron Clear Connect direct control (no public implementation-level
source, same finding as M675 — NOT claimed; their gateways remain
reachable only insofar as they expose one of the buildable channels
below).

| M677 | Lighting Control — control the user's OWN lights (follow-on to M675 Lighting Census) | phue (Hue local API) · lifxlan (LIFX LAN) · zigpy (Zigbee ZCL) · mynewt-nimble (BLE Mesh) — all in pool, commits/licenses in the section head above | MIT / MIT / GPL-3.0 / Apache-2.0 per source — in pool | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Blue → Premises & Doors (Flow-step — M675 Lighting Census; see NAVIGATION-ASSIGNMENTS.md Part 2) | none for the LAN channels (Hue bridge / LIFX, bare board on the user's LAN); Zigbee channel adapter-gated per M74/M527 (ESP32-C6-class 802.15.4 radio, grayed + "needs an 802.15.4 sensor" label when absent, Adapter Detection & Gray-Out Rule); BLE Mesh channel none (bare-board BLE radio) | **CONTROL OF THE USER'S OWN LIGHTS ONLY — scope stated on the row: this row controls lights the user owns, on networks the user owns or is credentialed on (their Hue bridge account/token, their LIFX LAN, their Zigbee network key / coordinator, their BLE Mesh AppKey). It is not a broadcast/offense row: it does not touch other people's lights, and it is distinct from M236 TV-B-Gone / M464 LED-B-Gone (Red, IR/BLE offense against arbitrary devices, deduped into M236).** Acts on the devices M675 finds; every write is credentialed, targeted at a census-known device, and verified by read-back / status before it is shown as applied. **Channels, per-channel status from the source pass:** (1) **Philips Hue bridge local API (BUILDABLE):** REST to the user's own bridge on the LAN per `phue` — on/off, brightness, hue/saturation, colour temperature, groups/rooms, scenes; bridge link-button / token pairing is the user's own credential step, named in the UI, never faked. (2) **LIFX LAN protocol (BUILDABLE):** UDP broadcast/unicast per `lifxlan` — power, colour, brightness, colour temperature, no account, no bridge, no credential beyond being on the user's own LAN. (3) **Zigbee ZCL direct (BUILDABLE, adapter-gated):** On/Off (0x0006), Level Control (0x0008) and Color Control (0x0300) cluster commands per `zigpy`'s cluster definitions, sent over the existing M74/M527 802.15.4 machinery — **referenced, not re-specified here**; requires the device to act on the user's own Zigbee network (their network key / a coordinator they control) — a third-party Zigbee network the user has no key for is out of scope by construction, and Hue/Zigbee bulbs behind the user's own Hue bridge are normally driven via channel (1) instead. (4) **BLE Mesh (BUILDABLE IN PART):** Generic OnOff Client + Generic Level Client per `mynewt-nimble` `model_cli.c` — on/off and level for provisioned mesh lights on a mesh the user holds the AppKey for (their own provisioning); **Light Lightness / CTL / HSL client models are NOT claimed — no code-level client source in the pool (see section head).** **NOT CLAIMED, no code-level source:** direct vendor BLE (non-mesh) bulb control, DALI direct control, Lutron Clear Connect direct control. |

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
Hijack Traffic Announcements, M420 Reverse TCP Tunnel. ~~M442 IMSI
Catcher~~ — **CR-7 flag CLEARED Dec 24, 2026**: Blue pair adopted as
M625 (Rayhunter detection model); see Part L.

## Part N — Dec 24, 2026 POS detection row (Joshua, voice call 5:22 AM ET)

One row, adopted as named. Joshua's boundary, verbatim in substance:
"we're not going to do anything with cash registers but I know you can
detect them — see what we can do about that." **Detection only** — the
boundary is stated on the row itself so no future lane widens it.

| # | Feature | Source project(s) | License / provenance | Disposition | Menu / screen home | Hardware gate | Status evidence |
|---|---|---|---|---|---|---|---|
| M674 | Register / POS Census (cash register & POS terminal detection) | Ours | Original | built — code-built + sim-exercised (FINAL CONSOLIDATION, Dec 24, 2026; verified against the consolidated tree in the cleanup pass) | Blue → Home (Tile — the Registers thing-tile; re-homed Dec 24, 2026, 5:40 AM ET, superseding Premises & Doors — see NAVIGATION-ASSIGNMENTS.md) | none (Wi-Fi LAN + BLE observation) | NEW ROW Dec 24, 2026 (Joshua, 5:22 AM ET). **DETECTION ONLY — HARD BOUNDARY (Joshua): identify and log cash registers / POS terminals present on a network; NO interaction with, connection to, login to, transaction with, printing to, or any other action against a register or terminal, ever — and NO Red pair (no Threshold-Lab analogue), by boundary, not omission.** Signals (feasibility pass in POS-CENSUS.md, Confidence Rule applied — every claim sourced there): vendor OUIs from the IEEE registry via the existing OUI engine (M108/M562/M563) — Verifone (5 MA-L + 3 MA-M China blocks), Ingenico (7 MA-L, exhaustively searched), Epson (`00:00:48` + IEEE-derived list), Toshiba TEC `C8:3A:1B` grounded; receipt-printer service presence (TCP 9100 raw ESC/POS listener, ePOS-over-HTTP) as corroboration only, read from LAN census data (M35) — never a print session. NOT grounded, not claimed: modern NCR blocks (legacy `08:00:0E` only), Toshiba Global Commerce Solutions' specific blocks, POS-specific hostnames/mDNS patterns (Square BLE name pattern excepted, below). **SQUARE REFINEMENT (Joshua, Dec 24, 2026, 5:34–5:35 AM ET, locked in 5:35 AM; POS-CENSUS.md Square section):** Square POS on a regular tablet has no Square network identity, so Square is covered by its two tells — (5) **Square Reader BLE advertised name `Square Reader NNNN`** (last-4 serial; GROUNDED: Fieldwatch fingerprint catalog Catalog 128 + Square's own developer-forum pairing record; passive scan only, never connect/bond; service UUID/manufacturer data NOT grounded, named not claimed), and (6) **Square-server destinations** observed passively on the LAN (GROUNDED endpoints from Square's own network-requirements doc: all subdomains of squareup.com et al., api.squareup.com:443, HTTPS/443 only; observed via DNS/SNI/destination-IP against the M35 host list, M370 SNI machinery — destinations/metadata only, encrypted content never visible; **presence inference, not proof**). (7) CORRECTION to the first pass: Square's own doc grounds a **Square OUI `44:59:25`** (+ 3 older partial prefixes) for DEDICATED Square hardware (Terminal/Register/Handheld/Kiosk) — OUI-detectable via Signal 1; tablet-based Square POS remains OUI-invisible and rides tells 5–6. **Confidence note: Square coverage is inference, weaker than an OUI hit; records carry which Square signal fired and are reported as "Square indicated," never flattened to OUI-grade certainty.** Boundary UNCHANGED: detection/logging only, no interaction ever. No posture grade (grading would require probing). Census snapshots ride the M54 Tier-2 logging pattern (diffed over time). Vendor set ships as an M57 definition pack built from the IEEE registry — no OUI dataset exists in the repo or the sources pool yet |

## Totals

**624 features counted** = 117 original rows (M1–M117: 100 audit rows
+ 17 missed by the audit) + **507 amendment rows (M118–M624)** from the
per-repo enumeration pass, all adopted by Joshua on Dec 23, 2026.

**Dec 24, 2026 update: 634 features counted.** Part L adds 10 rows
(M625–M634) from the Dec 24 adoption; **M79 leaves cut-with-reason**
(cut LIFTED — now adopted — original build); **M442 leaves the held state**
(adopted, OFF HOLD, CR-7 flag cleared via its new Blue pair M625).
Disposition shifts are recorded on the rows themselves; the bucket table
below is the Dec 23 count, with the Dec 24 deltas stated here rather than
silently re-totalled: cut-with-reason 7 → **6** (M13, M77, M78, M115,
M116, M117); adopted rows +11 net (M79 + M625–M634).

**Dec 24, 2026 (3:08 AM ET) — Confidence Rule applied:** Joshua's
Confidence Rule (clean-room reproduction requires code-level source
material; a docs-only basis is cut — see the amendment to the
Clean-Room Build Rule in `SPEC-LOCKED.md`) was applied across the
clean-room briefs and swept over this matrix. Result: **M629
(payload scripting) is CUT** — docs-only basis, no source exists to
read — so cut-with-reason 6 → **7** (M13, M77, M78, M115, M116, M117,
M629) and the Dec 24 adopted delta becomes **+10 net**. Recorded
judgments: CR-1 / M630 survives (hardware integration on vendor SDK
code); CR-6 retained as a substitution note, not a build brief.
Borderline docs-only items found by the sweep (M93, M94, M634, the
M107/M141 Flocku upgrade element, M622–M624) were flagged for
Joshua's decision — **DECIDED Dec 24, 2026 (3:20 AM ET): ALL FOUR
GROUPS KEPT, none cut** (decision record immediately below; the
per-row notes carry the individual dispositions).

**Dec 24, 2026 (3:20 AM ET) — Borderline decisions (Joshua, voice
call).** All four flagged groups are KEPT: M94 VALHALLA posture gate
(effort rating 9/10); M622–M624 Wardriver rev3 rows (8/10); the M107
Flocku offline-database upgrade element + M141 consumption side and
the Blind Spot car-mode screen (7/10); M634 Wired Ethernet assessment
(6/10). Ratings are on Joshua's light-effort bar — write it, test it
a few times, a couple of edits; no benchmark campaigns. **M93 KARR
is KEPT WITH A CONDITION** (effort rating 3/10 — the mechanism is
easy, the database is the work): KARR's fingerprint→verdict database
exists in no source we can pull — it must be built from research, and
the information is scattered across documentation and public sources.
Joshua's acceptance bar: the database must be good enough to catch
~80% of what's on the road (car alarm / keyless systems, weighted by
brand/model prevalence). KARR is gated on a dedicated research
program (separate lane) that scopes and starts that database; the
row is not build-ready until the research program reports its
coverage plan.

**Dec 24, 2026 — Flipper parity merge: 671 features counted. BOOKKEEPING CORRECTION (G10, Dec 24, 2026): the Sentry lane's M672/M673 rows (BLE pairing-attempt detector; live door-sensor trigger alerts — both BUILT on `lane/sentry-layer`) bring the matrix total to **673 rows**; their full row text lands with the Sentry lane's merge, and the total of record is 673 from this correction onward.**

**Dec 24, 2026 (5:22 AM ET) — POS detection row: 674 features counted.** Part N adds **1 row (M674, Register / POS Census — DETECTION ONLY, Joshua's boundary on the row itself)** on `lane/pos-detection-spec`: 673 + 1 = **674 total**. M674 counts under design-only in the bucket table below (recorded here as a delta, per this section's practice, rather than silently re-totalled).

**Dec 24, 2026 — FINAL CONSOLIDATION total: 682 features counted (cleanup-verified).** Parts O/P (Wave 2 Home rows) add **8 rows (M675–M682)** on top of the 674 above: 674 + 8 = **682 total (M1–M682, mechanically re-parsed in the cleanup pass: 682 distinct row IDs, none missing)**. The bucket table below is the Dec 23 / early-Dec 24 count and is NOT re-totalled; the final disposition of record for the Dec 24 rows is: **M674–M682 are code-built + sim-exercised** (their disposition cells now say so; the earlier "design-only (Wave 2 queue)" labels were superseded by the FINAL CONSOLIDATION at `87ae705` — pio RAM 37.8% / Flash 75.4%, LVGL sim walk 645/0, and the per-family suites pos_census 38/0 · lighting 49/0 · fridge 45/0 · thermostat 110/0 · garage 94/0 · home_nav 157/0). **M672/M673** (Sentry lane) are likewise built (sentry suite 120/0). The full final accounting, with no blended percentages, is in `docs/COMPLETION-2026-12-23.md`, final-consolidation addendum.
Part M adds **37 rows (M635–M671)**: the non-game Flipper Zero
parity proposals F1–F36 and F49, merged from the parity study in
`DEVICE-INSPIRATION-NOTES.md` under Joshua's Flipper parity
directive (Dec 24, 2026, 2:46 AM ET). **Count math, auditable:
624 (M1–M624) + 10 (Part L, M625–M634) + 37 (Part M, M635–M671)
= 671; **+ 2 (M672–M673, Sentry lane) = 673 total (G10 correction, Dec 24, 2026).** The 12 Flipper game proposals (F37–F48) were **EXCLUDED
by Joshua (Dec 24, 2026, 3:00 AM ET) and never entered this
matrix** — they are in neither the 634 nor the 671. The study's 16
partial-upgrade requirements were attached to their existing rows
in the same merge (M102, M103, M105, M181, M227, M228, M235, M238,
M256, M258, M318, M319, M329, M347, M374, M576 — requirement text
on each row). In the bucket table below, Part M's 37 rows are
counted as their own disposition group ("adopted — Flipper parity
merge"); the pre-existing buckets stand as recorded above (the
624-row base with the Part L deltas stated in the Dec 24 notes:
Part L's rows are in the 671 via the count math here, and M629's
cut is already reflected in cut-with-reason).

By disposition:

| Disposition | Count | Rows |
|---|---|---|
| original-built | 9 | M1, M2, M3, M5, M12, M28, M30, M31, M37 |
| planned tile | 7 | M14, M15, M16, M18, M24, M29, M80 |
| design-only | 60 | M4, M6–M11, M17, M19–M23, M25–M27, M32–M35, M38–M59, M60–M64, M66–M73, M93, M94, M98, M111, M112 (see table rows for the full enumeration) |
| merged (parity target, incl. reference-tier) | 279 | M81–M84, M86, M88–M91, M95, M96, M99, M100, M101–M109, M113, M114 (25 original) + 254 amendment rows in Part K (see the amendment totals table) |
| adopted — original build (inspiration only) | 13 | M547, M577, M588, M591, M594, M599, M600, M602, M610, M613, M622, M623, M624 (all in Part K; the pre-amendment inspiration-tier rows M73, M93, M94, M98 remain counted under design-only, as originally recorded) |
| adopted — Flipper parity merge (Part M) | 37 | M635–M671 (ex-F1–F36, F49 of the Dec 24, 2026 Flipper parity study; games F37–F48 excluded by Joshua, never entered) |
| deduped into winner (no-duplicates rule) | 243 | M85 (into M15), M92 (into M60), M97 (into M60) + 240 amendment rows in Part K |
| parked | 6 | M36, M65, M74, M75, M76, M110 |
| cut-with-reason | 7 | M13, M77, M78, M115, M116, M117, M629 (M79 removed Dec 24, 2026 — cut lifted; M629 added Dec 24, 2026 — Confidence Rule cut, see Totals note) |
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

**Four locked additions — matrix notes (Dec 24, 2026, 5:01–5:02 AM ET, Joshua — adopted, locked).** (1) **M93/M57** — verdict DB rides the definition-pack pipe (notes on both rows above; brief FA-1). (2) **Sentry labels (M14/M20/M21/M17 classes; M672/M673 rows)** — agent-run bench testing is a label producer: ground-truth labels (confirmed / false alarm) written automatically by the agent-control layer, deliberate and NOT sampled under the ~200/day near-miss cap (brief FA-2). (3) **Dashboard / logging (no new row — platform behaviour)** — silent clock/time sync on dashboard connect; pre-sync timestamps keep the unsynced clock, records never rewritten, Lane 1 monotonic sequence numbers order records (brief FA-3). (4) **Dashboard / Safe Export family (no new row — platform behaviour)** — one-press Bug-Report Bundle (redacted logs + device state + screenshot) on the Safe Export redaction + archive/manifest machinery, distinct from Safe Export and from Corpus Export (brief FA-4). **G3 transport decision (Dec 24, 2026, 5:07–5:08 AM ET) — matrix note:** dashboard transport is MULTI-TRANSPORT by board capability — Wi-Fi serving on board #1, USB-gadget/NCM on native-USB boards (see M253 row); Lane 3's NCM glue stays, nothing is superseded or deleted. No new matrix rows are created by these four; they are connections between existing rows/systems, which is what they were adopted as.

## Part Q - Dec 24, 2026 (~3:10 PM ET): ACTIVE engagement amendment (Joshua, chat)
M674's DETECTION-ONLY boundary is AMENDED by Joshua (his boundary, his
change): receipt printers, registers/POS, shelf-price labels, and gas
pumps move from detect-only to the ACTIVE Red classes below. New rows;
each is built on the same banner-grabber engine (Ban core, this lane).
Payment-instrument facts of record: card-present data paths (EMV/
magstripe readers, PIN pads) are regulated ground and are NOT touched
by these rows; what these rows engage is the PERIPHERAL/CONTROL plane
(printers, displays, shelf labels, forecourt controllers), which is
documented public protocol territory.

| # | Feature | Source | License / provenance | Disposition | Home | Gate | Evidence |
|---|---|---|---|---|---|---|---|
| M683 | ESC/POS + PJL printer control (receipt printers: print/reprint arbitrary jobs, cut, drawer kick, display pole text, config/status query via 9100/IJP/USB) | Public ESC/POS (Epson) + PJL (HP) protocol refs; POSEIDON inspiration | Public protocols - original build | adopted - original build (active) | Red - LAN & Network / Printers | Wi-Fi/Ethernet to inventoried-or-found printer | Public protocol documentation; extends M98/M674 |
| M684 | Register/POS peripheral engagement (customer display poles, cash-drawer kick, terminal status/banner enumeration via POS console ports) | Public ESC/POS / OPOS conventions | Public - original build | adopted - original build (active) | Red - LAN & Network / Registers | LAN reach + M674 census data | Peripheral plane only; no payment-instrument reader access (PCI ground named on row) |
| M685 | Electronic Shelf Label (ESL) engagement - price/tag value alteration on discovered ESL systems (segment price updates on attacker-inventoried ESL networks) | Public research (Nordic/SEG Talks lineage) + reverse-engineered pack formats | Research-grounded - original build | adopted - original build (active) | Red - LAN & Network / ESL | 2.4 GHz radio (nRF52/EFR32 backends per M224 class) | Grounding pass owed before build (ESL vendor protocols vary: Pricer/SES-imagotage/SoluM); Confidence Rule applies |
| M686 | Forecourt/gas-pump controller engagement - dispenser status, price-set and presplit authorization on inventoried forecourt LAN/RS-485 bridges (Wayne/Gilbarco/Tokheim protocol family) | Industrial forecourt-controller docs (publicly documented protocol family) | Docs-grounded - original build | adopted - design-only pending grounding pass | Red - LAN & Network / Forecourt | W5500/ESM bridge + forecourt LAN segment | Grounding pass REQUIRED (vendor-locked variants; Confidence Rule); pump-side payment processors out of scope per M684 note |

Row IDs M683-M686 continue from 682; total 686.

AMENDMENT to Part Q (Joshua, Dec 24, 2026, 3:14 PM ET, chat): for gas
pumps (M686) and registers (M684) there are NO LIMITS - \"we get
everything we can.\" The restricted-scope framing on those two rows is
SUPERSEDED: payment-plane, dispenser-side, and forecourt-controller
surfaces are IN SCOPE wherever a credible technique exists. A
research lane is ORDERED: sweep researcher papers, conference talks,
conference archives, researcher blogs, forum/tracker intel and any
grey-literature traces for POS/jackpotting/forecourt techniques;
findings land in docs/POS-FORECOURT-RESEARCH.md with per-technique
grounding grades. M685/M683 unchanged.

## Part R - Dec 24, 2026 (~5:25 PM ET): On-device AI brain (Joshua, chat)
Two rows adopted as named; platform family "AI Brain" (gated by board
PSRAM/flash class; Capability Declaration pattern like the pack/verdict
system - unfitted boards show the tiles grayed with a truthful
"needs PSRAM board" note, never hidden):

| # | Feature | Source | License | Disposition | Home | Gate | Notes |
|---|---|---|---|---|---|---|---|
| M687 | On-device LLM runtime + easy model install (llama.cpp-class GGUF runner for small models; user uploads any .gguf via dashboard/SD; model picker; tokens/sec honesty shown; board-class gate: PSRAM 8 MB+ / flash budget per model size) | llama.cpp (MIT) design + app-receiver precedent | MIT-derivative - original integration | adopted - design+platform-lane | Tools - AI Brain (gated) | PSRAM8+ boards | Model upload = dashboard drag-drop or SD file; picker lists models with size/RAM-fit warnings; "no restriction" = models run as-is, uncensored by us, user's model user's rules; runtime selection (llama.cpp port vs alternative) deliberately UNDECIDED until board-class bench tests - row records the decision point |
| M688 | AssistiveTouch-style push-to-talk overlay + progress orb (floating draggable button over every screen when a model is detected: tap-hold = record, release = send; while the model thinks/responds the orb becomes the progress indicator - spin = inferring, fill = streaming; tap during inference = cancel) | Original design (Joshua spec: Apple AssistiveTouch analogy) | ours | adopted - design+platform-lane | Overlay (Platform) | Model detected + audio input present (I2S mic class) | Overlay must not steal focus: transparent hit-circle, drag persists position; renders on EVERY screen incl. feature screens; cancels cleanly |

Related existing rows: M36 companion-app (parked) - unaffected; the
orb handles in-device voice; dashboard remains the typed path.

AMENDMENT to M687 (Joshua, Dec 24, 5:26 PM ET): the llama.cpp-class
runtime SHIPS BUILT-IN with the firmware image for boards that can
take it - the user never installs a runtime. UX contract: flash the
firmware -> drop any .gguf onto SD or drag into dashboard -> pick it
in the model picker -> talk. Kernel-ABI stays backend-neutral so a
companion/host proxy remains available for boards below class (the
bundled kernel is the DEFAULT, not the only route). Flash-budget
math is the board-class gate: the runner reserves its partition
share; fit warnings in the picker already warn per model size.

AMENDMENT to Part R (Joshua, Dec 24, 5:34 PM ET): (1) DASHBOARD FIT
ADVISOR - the dashboard queries the CONNECTED BOARD's live class
(PSRAM/flash free/mic) over the pairing connection and displays the
exact model-size envelope ("this board takes up to X MB Q4_K_M /
ctx Y") BEFORE the user downloads anything; per-model upload cards
pre-warn fit/overflow against the sensed envelope. Scope note: AI
Brain is a BOARD-CLASS feature set for the bigger-board builds -
standard CYD-class flashes never carry it and show nothing beyond
the truthful grayed state; flashes are per-board tuned already.

## Part S - Dec 24, 2026 (~6:00 PM ET): ULTIMATE roadmap (Joshua, chat)
Six capabilities LOCKED. Continuity is the LAW: each extends an
existing family (named below) so the system reads as ONE device, not
a toolbox; majority rule tightened to 70% for new offensive rows.

| # | Feature | Family it extends | Majority target | Grounding source | Grade |
|---|---|---|---|---|---|
| M689 | Rolling-code prediction + cracking (KeeLoq/PT2264-Class: capture, brute-classify, predict-next; own-inventory default, hold-to-confirm; pairs Echo Guard + Replay Lab) | Echo Guard / Replay Lab (M46/M52) | >70% of consumer gate/remote RF (KeeLoq + PT2264-class fixed/proto classes = majority of hobby/legacy remotes; Sommer/Came vibes documented) | KeeLoq algorithm is public (Microchip AN742-class docs + acidburn research: keeloq brute-force tools exist in Flipper unitemporal/open class) | [RESEARCH->pull] Flipper Xtreme keeloq application files + acidburn flipper zero tutorials lineage; buildable decrypt/encrypt cores in firmware |
| M690 | BT pairing-exploit teeth (legacy-BT PIN sniff/crack (BT classic, majority of head units/car kits, pre-4.2 devices), BD_ADDR device profily, HID injection from paired position) | Bluetooth Attacks (M454/M495 family) | >70% pre-BLE-secure car head units / legacy BT gadgets (largest exploitable cohort) | BT classic pairing research; Crackandle lineage (public docs) | [RESEARCH->pull] |
| M691 | Swarm/mesh ops (CTF-to-CTF over ESP-NOW: shared sitreps, census merges, distributed decoys; 'Watch Dogs gang' unlock) | Mesh Sensing (M60, Phase 2 = NOW) | all installed CTFs (any two can mesh; 2+ boosts) | esp-now mesh fundamental | [DOC-PUBLIC] ESP-NOW is public protocol; buildable now |
| M692 | Mission framework (arrive>census>fingerprint>posture>report automation chains; agent-controlled or on-device) | Recon Missions (M169 family) + agent bridge | N/A (tie-together feature) | our own dash_agent + capture lane | [BUILD-NOW] |
| M693 | Vehicle CAN analyze (own-vehicle CAN read/decode - speed/RPM/door/battery frames to structured timeline; pairs Car Mode M61) | Car Mode (M61) | >70% of post-2008 vehicles expose OBD-II CAN - MCP2515 5x adapter |SocketCAN/Wireshark OBD DBC baselines public | [DOC-PUBLIC->BUILD] |
| M694 | Signal-pack ecosystem + preloaded starter packs (OUI/banner/RF-signal/bootstrap assets, pack gallery, SPACK-signed) | Pack pipe (M57/Definition packs) | N/A (the moat) | our own signing + M112 | [BUILD-NOW] |

Locked as-a-system rule: each row above updates its FAMILY
(screen families inherit the flow-steps), navigation inherits the
ENTRY-POINT delta; no row ships as an orphan.

## Part T - Dec 24, 2026 (~6:30 PM ET): Stationary auto-acquisition (Joshua, chat)
New row; the dwell-gated automated Wi-Fi acquisition ladder.

| # | Feature | Source | License | Disposition | Home | Gate | Notes |
|---|---|---|---|---|---|---|---|
| M695 | Stationary auto-acquire - dwell gate (significant stationary time feeds the trigger; moving = suspended, never hunts while walking/driving), target ranked by strongest RSSI, METHOD LADDER per security class (open join; WPS Pixie-class per public pixiewps research; PMKID capture -> Hashcat export per M91/M581; default-credential set per pack; Evil Portal catch per M101) with 2-3 tries per target then next-strongest fallback until joined/exhausted; credentials land in saved-networks (M168) and the dashboard/log upload goes live on success | Sentinel posture (M14/M30 stationary engine) + WPS/PMKID rows (M452/M91) + portals (M101) + saved networks (M168) | Public research lineage (pixiewps MIT; PMKID hashcat.md) | adopted - original build (core now, radio ladder bench-owed) | Platform - Acquisition Manager (Settings surface) | BOARD_HAS_WIFI inherent; WPS steps need WPS-enabled targets | Method ladder engine + dwell gate + ledger built this lane; per-method radio execution = device lane (existing bench-owed seam); multi-method concurrency per target = serial ladder (honors M28 hold-to-confirm for sendy steps) |

Total: 695.

AMENDMENT to M695 (Joshua, Dec 24, 6:34 PM ET): manual control tier on
top of the auto-acquirer - (1) MANUAL PICK MODE: user browses the
target list and selects any network explicitly (open auto-joins;
locked prompts for password entry via keyboard/on-screen, or pulls a
credential from saved-networks M168 / definition packs) - user intent
overrides the dwell gate and the strength ranking (an explicit pick
acts immediately, gated only by M28 hold-to-confirm); auto-pilot
switch (Settings) decides whether the ladder may join OPEN networks
without asking (default ON for join-only, OFF when capture steps
would fire) and whether locked-network ladders need a per-network
one-time confirm. (2) NORMAL-LIFE CONNECT: the device behaves like a
regular gadget too - user-configured HOME network profile (SSID+
key stored via the settings-store seam) reconnects automatically at
boot/park, ordinary phone/app coexistence on the same board, and the
companion dashboard traffic runs over it - the same way a phone
manages known networks. Auto-ladder explicitly YIELDS to the home
profile (home join wins over hunting).
