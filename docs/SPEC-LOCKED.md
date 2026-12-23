# ESP32 Own-Firmware Project — Locked Spec
Locked by Joshua, Dec 22, 2026 (voice call). "All of that implemented. Don't forget any of it."

## Goal
Build our own ESP32 firmware, not just flash a premade. Learn cybersecurity hands-on (home / own devices), build a product on par with — and better in its niche than — SquatchWatch / Marauder / Bruce / HaleHound, with a portfolio Joshua can show.

## Paired-Feature Rule (Joshua, Dec 23, 2026 — standing, prospective only)
Blue Team and Red Team are equals. **Every NEW feature added from this point forward ships as a pair:** a Red capability gets its Blue countermeasure/detection, and a Blue capability gets its Red test/validation counterpart. Applies only to features added after this rule — the existing feature set is not retroactively gated or reworked under it.

## Adapter-First Rule (Joshua, Dec 23, 2026 — standing)
Never scope a feature to the bare board alone; users plug in adapters. Every feature is specced with its adapter expansions in the same pass (matrix: `docs/ADAPTERS.md` in the repo). LoRa (SX1276/1262) = neighborhood-scale mesh, Meshtastic compatibility, off-grid Sentry relay. Zigbee/Thread (802.15.4, native on ESP32-C6/H2) = smart-home census + network mapping + a runnable home for Minino. First application: FPV Watch built as-if the $12 RX5808 module is fitted.

## Silent-Failure / Verified-Write Rule (locked platform rule, Dec 23, 2026 — planned; requirement, not yet implemented)
The device must never claim a capture or log it did not write. Community evidence: the most corrosive incumbent complaint is 0-byte pcap files while the on-screen log claims packets were captured (ESP32Marauder issue #249; ElectronicCats/flipper-addons issue #3), and SD cards outside the supported size/filesystem mounting without error but silently failing to log (PINGEQUA microSD guide, citing Marauder FAQ and issues #227/#95). Requirements:
- A capture/log is reported as saved only after the file is written and verified (exists, expected non-zero size / record count where data was claimed); on-screen counts reflect verified writes, not packets seen.
- Empty-capture detection: a capture that produced an empty or truncated file is surfaced to the user as a failure, never presented as success.
- SD mount/format problems are surfaced, not swallowed: unsupported card size or filesystem, mount failure, and write failure are stated on the dashboard/status surface, and logging-dependent features show their not-logging state plainly instead of failing silently.

## Feature parity directive (Joshua, Dec 22) — migration must lose NOTHING
- The intention: **any user of any incumbent firmware can migrate to ours and lose zero features.** Target = the full feature UNION of all the platforms we merge (Bruce, Marauder, SquatchWatch, GhostESP, HaleHound, + PortaPack Mayhem patterns), not a subset.
- This supersedes improvement-list item 11's "focused niche instead of every feature" framing as the *goal* (phased build order is still fine; the union is the destination — nothing gets cut for being hard, the incumbents already wrote the code, our job is wiring + presentation).
- Hardware-gated exception, stated plainly: a feature that needs hardware a given board lacks (sub-GHz without CC1101, RFID without PN532, 5 GHz on a 2.4-only radio) ships on every board/module combo that CAN run it, and the board-support matrix says so openly. A hardware fact, not a feature cut.
- The feature comparison matrix must account for EVERY feature of EVERY source repo by name — a feature not in the matrix = a feature we failed (Joshua's no-lumping rule).
- **Format interop (planned requirements, Dec 23, 2026 — parity includes file formats, not just features):** wardriving output must be exact **WigleWifi-1.6 CSV** (14 columns + metadata line) or WiGLE rejects the upload (LORA-Tunnel EXPORTS.md, reverse-checked against WiGLE's Android exporter; PINGEQUA wardriving guide); handshake captures must be standard **pcap (LINKTYPE_IEEE802_11)** that hcxtools accepts, for the pcap → hcxpcapngtool → **hashcat mode 22000** workflow users actually run (hashcat wiki, "Cracking WPA/WPA2"); sub-GHz RAW captures must import/export the Flipper **`.sub`** format, the ecosystem's de-facto interchange format (Flipper docs, "Reading RAW signals"; third-party analysis such as Kaiju accepts `.sub` uploads). A parity feature whose files other tools cannot read is not parity.

## THE WEIGHT RULE — 624 features, two grids (Joshua, Dec 23, 2026 — standing, top design constraint)
Joshua, Dec 23, 2026: the simplicity directive is "huge and very important" — extra attention, always. UI, menu navigation, and the user's experience of the surface are governed by this rule with the same force as the parity directive itself.

- **The full union lives in the parity matrix; the device surface stays small.** The matrix (117 rows + 507 enumeration features = ~624) is the inventory of record. The device never presents the inventory — it presents two grids (Blue / Red), a Tools side, and Settings. A user must never feel the 624.
- **Every feature is reachable within the tap budget:** ≤3 taps from the mode-pick home to any feature's own screen (home → side → category → feature); ≤4 only where a feature is a named step inside a combined flow, with the parent flow as its counted home. Search and favorites/recents are shortcuts (≤2 taps from any side home), never a feature's only path.
- **Complexity is hidden under combined flows, never deleted and never dumped in menus.** Variants of one user job (per-vendor spam payloads, per-service port scans, per-band sweeps) are one flow with in-flow options — one tile, one home. Target selection and list management are steps inside flows, never menu entries. No category is named after a source project; categories are user jobs, and there is no "Miscellaneous / Other" bucket — a feature that fits nowhere means the taxonomy is wrong, not that the feature gets dumped.
- **Hard caps (testable in the simulator):** ≤8 categories per team side, ≤6 Tools categories, ≤6 Settings groups; ≤12 tiles visible on any grid screen without scrolling; no category holds more than 24 direct feature tiles — beyond that it splits into named sub-flows. Hardware-gated features are **shown with a requirement note** ("Needs: CC1101"), never hidden — the board-support matrix already says hardware gates openly, and a missing tile reads as a bug while an honest note teaches the adapter ecosystem (Adapter-First Rule).
- **Progressive disclosure is ordering, never removal.** First-run users meet the guided/scenario front door and the lead flows; the full surface is the normal category grids, reachable from a fresh boot within budget with no unlock. Favorites + recents + searchable browsers are first-class navigation (community evidence: users fork incumbents to get them).
- The concrete model — taxonomy, assignment rules, budgets, and the coverage self-check that proves every matrix row has exactly one home — lives in `docs/NAVIGATION-MODEL.md`. **Violating these budgets is a spec violation on par with dropping a feature:** a build that makes the union feel like 624 features fails acceptance even if every feature is present.

## Original features — beyond parity (Joshua, Dec 22; full notes: `DEVICE-INSPIRATION-NOTES.md` + `ORIGINAL-CONTRIBUTIONS.md`)
Mined from device reels in Joshua's Useful + AI saved folders:
1. **CSI Room Sense** — Wi-Fi Channel State Information presence/motion sensing through walls (from RuView, which runs on ESP32). No incumbent ships this. Presence/motion only; no vital-sign claims.
2. **Locate mode** — tap a device → full-screen RSSI proximity/homing meter with rising beep rate to physically walk to it (from the APRS FIND tool).
3. **Watchlist + follower detection** — star a persistent fingerprint (body cams/radios keep static identifiers, per the Hard Corner reel) → alert on reappearance; same fingerprint across multiple places → possible-follower flag.
4. **Spectrum view** — live 2.4 GHz Wi-Fi channel waterfall + BLE activity strip (PortaPack-style "airwaves lighting up," within ESP32 physics).
5. **GPS-tagged logs** — phone-paired location attached to exported detections (CSV/KML, map-ready).
6. **Mayhem-style app grid** — Red/Blue homes open into icon grids so the full feature union stays navigable.
Not adoptable (SDR/radar/desktop-class hardware): recorded in the notes file so they aren't re-chased.
Additions from the community research lane (Dec 22, full results in `ORIGINAL-CONTRIBUTIONS.md` §B): **ESP32-C5 board candidate** for the compat list (first dual-band 2.4+5 GHz ESP32; also 802.15.4 Thread/Zigbee detection as first-class detections) and **signed/tamper-evident detection logs** (Ed25519, from RuView's witness chain). Corrections locked with it: sentry mode is duty-cycled (ULP cannot run the radio — no zero-power RF listening), and FTM ranging works only on S2/C3/S3-class chips against cooperating responders (feeds mesh-node ranging; never distance-to-a-tracker).

## Method — merge, don't reinvent (Joshua, Dec 22)
- Pull from ALL relevant open-source projects, not one base only. The pool is a living list (`MERGE-POOL.md`): Bruce, Marauder, SquatchWatch, GhostESP, HaleHound (⚠ license flagged proprietary in a community credits file — REFERENCE only until verified in-repo), plus the Dec 22 second sweep: ESP32-DIV, M5Stick NEMO, Evil-M5Project, Flock-You, OUI-Spy, Sky-Spy, Chasing Your Tail NG, AirTag Scanner, Minigotchi V3, risinek's WiFi Penetration Tool, POSEIDON, ESP32 Bit Pirate. A verification lane (license/activity/unique features per candidate) was dispatched Dec 22.
- When two projects implement the same feature, analyze BOTH implementations, pick the better one, or merge the best parts of both.
- Deduplicate: no duplicate features / duplicate menu entries for the same job.
- Keep their optimizations and hard-won fixes — that work is adopted, not discarded or rewritten worse.
- Respect each upstream license in the merged result (Marauder = MIT, Bruce = AGPL-3.0, GhostESP = GPL-3.0, etc.) — track provenance per module, because AGPL/GPL parts affect how the combined work can be distributed.

## Board compatibility — narrow, not universal (Joshua, Dec 22)
- Do NOT chase Bruce's 60+ board support.
- Target a short list — on the order of ~10, exact list TBD by popularity/coverage — a couple of core ESP32 boards + the most popular few others, so a majority of likely users can run it, without the maintenance burden of every board.
- Board #1 is Joshua's Cheap Yellow Display (ESP32-2432S028, confirmed in hand Dec 23, 2026) — it is BOTH his development board and his main board; the firmware must run on it first. (Dec 23, 2026: Joshua removed the desk Bitcoin miner from the project entirely — it is no longer a target board and its model no longer needs confirming.)

## Konan's improvement list — ALL locked in, none optional (from Dec 22 feasibility answer, approved verbatim by Joshua)
1. **Better UI, their weakest point** — clean LVGL touchscreen UI on CYD-class displays instead of deep clunky engineer menus.
2. **Proper dashboard** — at-a-glance home screen / status, not buried menus.
3. **Live detection feed** — detections streaming in real time, readable at a glance.
4. **Tap-a-device detail view** — tap any detected device for full details (type, identifiers, signal, history).
5. **Readable logging** — logs a human can actually read, on-device.
6. **Export** — export logs/results to SD card and/or phone.
7. **Better scanning schedules** — clever time-sharing of the single 2.4GHz radio between WiFi and Bluetooth so coverage feels simultaneous.
8. **Better fingerprinting** — stronger signatures for Flock/ALPR cameras, Axon body cams, Meta Glasses, Bluetooth skimmers, AirTags / FindMy / Samsung / Google / Tile trackers, drones (Remote ID), etc.
9. **Better filtering / fewer false positives** — detection quality over raw count.
10. **Better use of the dual core** — split scanning vs UI/rendering across the ESP32's two cores so the UI stays smooth while scanning.
11. **Focused niche excellence** — detection + UI + logging done better than the incumbents is the win condition, rather than shallow copies of every feature they have.

## Hardware truths (do not design against these)
- Classic ESP32 (CYD): 2.4GHz only, no 5GHz; one radio (WiFi/BT time-share); ~4MB flash, ~520KB SRAM; no native USB, so no BadUSB on CYD; sub-GHz/RFID needs external modules (CC1101, PN532) via GPIO.
- ESP32-S3 boards on the compat list lift some of these (native USB, more RAM/flash) — feature-gate per board, don't assume parity.

## UI craft rules mined from Joshua's saved AI reels (Dec 22)
Full notes: `UI-REEL-NOTES.md` in this folder (7 reels found in the AI collection, last ~3 weeks; each idea filtered for a 240×320 resistive-touch ESP32, not a webpage).
Adopted, in short: streaming results, honest progress, no-white-flash transitions, reserved-space layout, optimistic tap feedback, background-completion alerts, preload-next-screen; hold-to-confirm for Red Team/destructive actions, gliding Blue/Red pill selector, button-to-progress, skeleton handoff, origin-aware detail view; boot-only text-decode, counter odometer, checkmark-draw success, delete-collapse, toast queue; concentric corner radius (inner = outer − border − padding, floor = half outer); the AI-slop anti-pattern checklist (no tell pile-up, no made-up stats, no filler copy) for device UI and repo/flasher pages; specificity-as-process (every UI element named with parameters); no docstring justifications for quick fixes in the merged code (goes in CONTRIBUTING).
Dropped as device-impossible: hover/cursor effects, blur/image tricks, swipe actions, carousel depth, and the rest listed in the notes file.

## Brand & presentation (Joshua, Dec 22)
- **Open source is the ideology, not just a license** — Joshua: "I only believe in open source." Project stays fully open source, no worrying about AGPL copyleft; provenance/credits still tracked.
- **Full professional treatment, end to end** — this is a proper open-source product with real community-adoption potential, not a personal hack. Everything polished and professional from the moment someone finds it: repo presentation, README, download, web flasher, setup/onboarding, docs, in-device UI. Incumbents have done much of this scaffolding already — adopt their best patterns, reskin/rebrand to ours.
- **Working name: "Capture The Flag"** — Joshua likes this name. Note (Konan, Dec 22): CTF is the generic name of the whole competition genre in cybersecurity, so plain "Capture The Flag" will be hard to search/trademark and collides with existing CTF projects (e.g. hackgnar/ble_ctf) — keep as working title, final call needs a distinct stylization/handle so the repo is findable.
- **Boot + home UI concept (Joshua, Dec 22):**
  - Boot / loading animation on power-up, branded.
  - Main screen = immediate mode pick, two big icons:
    - **Blue Team (top) = defensive** — detection, scanning, SquatchWatch-side tools.
    - **Red Team = offensive** — Marauder/Bruce-side tools.
  - One tap from boot to "what am I doing" — no digging through menus to choose a mode. This is the front door of the whole UI in the improvement list above.

## Curated originals — the cut decisions (Konan, at Joshua's instruction, Dec 22)
Full reasoning: `CURATED-FEATURES.md`. The committed originals, on top of parity + the locked improvements:
- **Blue:** Baseline Learning ("Know Your Normal", flagship), CSI Room Sense, Sentry Mode + Watchlist/follower detection, Locate Mode, Attack-Against-You detection, Guided Scenario Sweeps + Privacy Checkup, Spectrum View.
- **Red:** Overwatch Mode (mesh/second-core defensive witness while Red tools run), hold-to-confirm execution, **ATM Malware Wall** (standalone intel library of known ATM malware families — name/first-seen/hashes/behavior — seeded from cybercrime-tracker.net's Global ATM Malware Wall and updated via Definition Updates; added Dec 23, 2026 at Joshua's direction).
- **Camera Census & Posture** (locked Dec 23, 2026): ONVIF census → per-camera posture grade → Blind Spot Test → signed report; discovery core built + host-tested. **FPV Watch** (locked Dec 23, 2026): passive 5.8 GHz analog-FPV detection via RX5808 adapter, built as-if-fitted.
- **Grid-Down Suite** (locked Dec 23, 2026): Outage Sentinel (RF-baseline collapse = local grid failure), Emergency Radio (NOAA/AM/FM/SW adapter), Radiation Monitor (Geiger adapter), Air Watch, Beacon & Check-In (LoRa), GPS Jam/Spoof Watch, Offline Reference (SD).
- **Echo Guard** (locked Dec 23, 2026): DRFM/replay *countermeasures* — mesh anti-replay windows, GPS meaconing detection, sub-GHz/Wi-Fi/BLE Replay Watch, Signal Integrity scoring, EW intel entries. True offensive DRFM is out of hardware class (GHz bandwidth + FPGA) and is not a feature; detection is.
- **Platform:** Definition Updates (antivirus-style, community-fed), signed plain-language reporting with GPS-tagged map-ready exports, Mesh sensing (Phase 2, designed-in from day one), Car Mode (listen-only CAN, module-gated).
- **Cut:** standalone FTM (mesh-internal only), CSI vitals/pose claims, ML device-classification as a committed feature (→ R&D track), all SDR/radar/companion-hardware ideas.
- **Parked:** ESP32-C5 5 GHz + Thread/Zigbee detection (waits on the board list), ML spoof-scoring (waits on a labeled dataset from Definition Updates).

## Status
Spec locked Dec 22, 2026. **Build started Dec 22, 2026 at Joshua's go.** GitHub repo created Dec 22, 11:21 PM ET: **https://github.com/Joshuv-AI/capture-the-flag** (public, Joshuv-AI account; created via browser after the Muse GitHub App proved unable to create repos — 403 integration permission; Joshua completed 2FA himself). Local scaffold (PlatformIO/CYD, Blue/Red home, dual-core split, repo furniture) building in `~/workspace/esp32-firmware-project/repo/` for the first push. Still open: flash/study the incumbents, build the repo-by-repo feature comparison matrix.

## RGB LED — semantic colour language (Joshua, Dec 23, 2026 — design directive, not scheduled)
The board's RGB LED is a KEY feature element, not decoration: specific colours are bound to specific states/features (a deliberate colour language the user can read at a glance), never random flashing. This is why GPIO17 is reserved for the LED and unavailable to adapters. Design the colour bindings when the relevant features are built; it depends on the bench-verified pin→colour mapping (audit open item: which colour GPIO17 actually drives on the two-USB unit).

### The full language (Joshua approved Dec 23, 2026 — implemented by the LED lane)

The LED speaks in three independent dimensions, so any signal can be
read even when one dimension is missed:

- **Colour = category.** Blue = Blue Team (defensive), red = Red Team /
  danger, green = all-clear, amber = caution / unknown, purple =
  mesh / comms, white = system.
- **Pattern = urgency.** Steady = state (it is so, for as long as it
  shows), slow breathe = noticed, no action needed, slow pulse =
  noticed, worth a look, fast pulse = act now, **strobe = reserved for
  an active attack against you ONLY** — nothing else may strobe, ever.
- **Brightness = proximity / confidence.** In Locate Mode the LED is a
  hot–cold gauge: dim/far → bright/close. Elsewhere brightness is the
  confidence of the state (a dim signal is a weak signal).

#### Bindings (normative — every row is asserted by host tests)

| Signal | Colour | Pattern | Brightness |
|---|---|---|---|
| Sentry armed & quiet | green | slow breathe | dim |
| New device seen | blue | slow pulse | medium |
| Locate closing in | blue | steady | rises with proximity (hot–cold) |
| Unclassified device, or posture grade drop | amber | slow breathe | medium |
| Watchlist / tracker hit | red | slow pulse | high |
| Active attack against you | red | **strobe** | full |
| Confirmed outage (Grid-Down) | red | fast pulse | full |
| Mesh check-in received | purple | slow pulse | medium-high |
| Boot / updates running | white | steady | medium |

Priority when several states compete: active attack > outage >
watchlist hit > caution > system > mesh check-in > new device >
Locate > Sentry quiet > off. Transient events (new device, mesh
check-in) show for a few seconds, then the underlying state returns.

#### Rules (normative)

- **GPIO17 stays RESERVED for the LED** — never an adapter line, no
  exceptions (see ADAPTERS.md; the RX5808 LE re-plan stands).
- **Night auto-dim:** the light sensor dims the LED after dark using
  the same ambient curve as the Blue backlight dimming
  (`blue_backlight_pct()` in `src/features/blue/alert_io.cpp`). A dark
  room never gets a full-bright LED. No lux feed = no dimming applied
  (never faked sensor data).
- **Colour is never the only signal.** Pattern carries the urgency on
  its own, so the language stays readable to a colour-blind user:
  strobe always means attack, breathe always means no action, steady
  always means state, whatever the colour.
- **Settings legend screen** ("LED Legend", registry screen
  `led_legend`) mirrors the live LED state in plain words — state name
  plus what it means — and updates live. If the LED and the legend
  ever disagree, that is a bug.
- **Settings LED test / calibration screen** ("LED Test", registry
  screen `led_test`) steps through every colour and pattern one at a
  time so the bench can verify the pin→colour mapping against this
  table.
- **Pin→colour mapping is a bench-verified config, not a hard-coded
  assumption.** The mapping lives as a config table in the board
  header (`BOARD_LED_PIN_*` / `BOARD_LED_GPIO17_COLOUR` in
  `include/boards/cyd_2432s028.h`), defaulting to the DS-AJ001
  attribution (R=GPIO4, G=GPIO16, B=GPIO17) and marked BENCH-VERIFY:
  datasheet-audit open item 19 records that project ground truth
  called GPIO17 green while DS-AJ001 calls it blue. The bench lights
  each channel via the LED Test screen, records which colour each pin
  actually drives, and the config — not feature code — is corrected.
- **Features never touch raw GPIO or raw RGB.** Features call the
  semantic LED service (`src/features/led/led_service.h`) by meaning —
  `led_sentry_quiet()`, `led_new_device()`, `led_locate_proximity()`,
  `led_caution()`, `led_watchlist_hit()`, `led_active_attack()`,
  `led_mesh_checkin()`, `led_system()` — and the service owns colour,
  pattern, brightness, priority, and the pin sink. The Blue alert
  channel (`alert_io`) delegates its LED half to this service; its
  speaker and backlight halves are unchanged.
