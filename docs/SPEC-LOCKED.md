# ESP32 Own-Firmware Project — Locked Spec
Locked by Joshua, Dec 22, 2026 (voice call). "All of that implemented. Don't forget any of it."

## Goal
Build our own ESP32 firmware, not just flash a premade. Learn cybersecurity hands-on (home / own devices), build a product on par with — and better in its niche than — SquatchWatch / Marauder / Bruce / HaleHound, with a portfolio Joshua can show.

## Paired-Feature Rule (Joshua, Dec 23, 2026 — standing, prospective only)
Blue Team and Red Team are equals. **Every NEW feature added from this point forward ships as a pair:** a Red capability gets its Blue countermeasure/detection, and a Blue capability gets its Red test/validation counterpart. Applies only to features added after this rule — the existing feature set is not retroactively gated or reworked under it.

## Adapter-First Rule (Joshua, Dec 23, 2026 — standing)
Never scope a feature to the bare board alone; users plug in adapters. Every feature is specced with its adapter expansions in the same pass (matrix: `docs/ADAPTERS.md` in the repo). LoRa (SX1276/1262) = neighborhood-scale mesh, Meshtastic compatibility, off-grid Sentry relay. Zigbee/Thread (802.15.4, native on ESP32-C6/H2) = smart-home census + network mapping + a runnable home for Minino. First application: FPV Watch built as-if the $12 RX5808 module is fitted.

## Adapter Assumed Rule (Joshua, Dec 24, 2026 — standing)
Adapters and add-on components for the ESP boards are **assumed acceptable**. The design must fit any and all cases and be ready for any user. If a feature needs an extra component under ~$20 (a module, dongle, adapter board, sensor), assume the user will get it — a hardware add-on need is **never** a blocker, a cut reason, or a limitation in any brief, matrix note, or fit assessment. Where an add-on is needed, the brief simply names the component and its approximate price as part of the build ("needs X add-on (~$Y)"). No limitation thinking on hardware fit anywhere in this project. This extends the Adapter-First Rule: adapters are not just specced alongside features, their purchase is assumed.

**Amendment (Joshua, Dec 24, 2026, 2:52 AM ET): there is NO price limit on adapters/add-ons.** The ~$20 figure in the original rule was an assumption of cheapness, never a cap — add-ons cost what they cost. A component priced above ~$20 is recorded by its price in the brief like any other; it is never flagged as above-band, never treated as a blocker, and never a reason to cut or defer a feature.

## Adapter Detection & Gray-Out Rule (Joshua, Dec 24, 2026, 3:29 AM ET — standing, platform-wide)
Applies to **every feature and every user of the device**. Wherever a capability depends on an adapter or sensor:
1. **Auto-detect:** the device senses whether the adapter/sensor a capability needs is actually attached, and gates on that sensed state.
2. **Gray out, never hide:** any part of a feature that needs a missing adapter stays visible in place, shown **grayed out**, at **sub-feature granularity** — parts of a feature gray individually while the rest of the feature stays live. Nothing disappears for lack of hardware.
3. **General labels only:** a grayed part carries a plain label naming the **type** of thing needed in general words — "needs a sub-GHz sensor", "needs this type of detector" — **never** a specific model, part number, or brand. (Specific part names live in build docs and briefs under Adapter-First speccing, not on the device screen.)
4. **Baseline keeps working:** whatever the feature can do without the adapter works normally; only the adapter-dependent parts gray out.

This rule extends the Weight Rule's "hardware-gated shown not hidden" element from mere visibility into a full interaction rule: detection + gray-out + general labeling. **Worked example:** KARR (M93) — BLE verdicts work on the base device; the sub-GHz channel shows grayed with a "needs a sub-GHz sensor" label until the CC1101 adapter is attached, then goes live.

## Clean-Room Build Rule (Joshua, Dec 24, 2026, 2:52 AM ET — REVISES the old "proprietary = inspiration only" rule)
Joshua's order: for any source whose code is visible or available but sits under proprietary or commercial-restricted terms so it can't be used as open source, **still go through it, analyze it, and reverse-engineer it so CTF gets a proper build of that capability.** The old rule (proprietary = inspiration only, never code/design) is superseded by this one wherever the two conflict.

How it works — the analysis is **behavioral and functional only**: what the feature does end-to-end, its inputs and outputs, the protocols and data formats it speaks, its observable behavior, and its public documentation and interfaces. The deliverable of that analysis is an **original functional spec**, and CTF's build is written from that spec — our own code, our own design. **Never copied into this project or its documents:** proprietary source code (no verbatim excerpts from restricted sources in any brief or file), assets, UI text, or design files. Clean-room means the build is ours; the behavior is the reference. First applications: the Pineapple Pager capabilities with no open implementation (clean-room briefs in `ADOPTION-BRIEFS-2026-12-24.md`, Dec 24 clean-room section) and the OpenStick node (CTF's own equivalent node behavior, no OpenStick images or code).

**Amendment — the Confidence Rule (Joshua, Dec 24, 2026, 3:08 AM ET):** clean-room reproduction requires **code-level source material** — visible source read at implementation level, or open code that can be pulled and analyzed. A **docs-only basis is NOT enough confidence to reproduce a feature**: if there is no source-code-level material to pull and analyze — no visible code, nothing code-like to work from — the item is **cut from reproduction**, with the reason recorded on its matrix row. Joshua's words: "we're not here to make too much original shit." The project's spine is adopt-don't-invent; a brief written from documentation alone is invention wearing a spec's clothes. **First application: CR-5 / M629 (Pager payload scripting system) is CUT** — docs-only basis, no source exists to read. Judgment calls recorded with the rule: **CR-1 / M630 SURVIVES** (hardware integration on Espressif silicon via Espressif's own open ESP-IDF SDK code plus open Linux mac80211 drivers; the Espressif datasheet supplies a hardware fact, not behavior to reproduce — reasoning in brief CR-1); **CR-6 SURVIVES AS A SUBSTITUTION NOTE, not a build brief** (it reproduces nothing — it records where each Linux-base capability lives instead: CTF's own shell/module system and the code-grounded M626 node). Code-read briefs CR-2, CR-3, CR-4, CR-7 and open-source CR-8 are unaffected. Borderline docs-only items found in the sweep are flagged for Joshua, not silently cut or kept (list in the Dec 24, 2026 Confidence Rule pass over `PARITY-MATRIX.md` / `ADOPTION-BRIEFS-2026-12-24.md`).

**Borderline decisions (Joshua, Dec 24, 2026, 3:20 AM ET, voice call):** the four docs-only borderline groups flagged by the Confidence Rule sweep are **ALL KEPT, none cut** — M94 VALHALLA posture gate (effort rating 9/10), M622–M624 Wardriver rev3 rows (8/10), the M107 Flocku offline-database upgrade element (+ M141 consumption side) and the Blind Spot car-mode screen (7/10), and M634 Wired Ethernet assessment (6/10). Ratings are on Joshua's light-effort bar: write it, test it a few times, a couple of edits — no benchmark campaigns. **M93 KARR is KEPT WITH A CONDITION:** its fingerprint→verdict database exists in no source we can pull — it must be built from research, and the information is scattered across documentation and public sources. Joshua's acceptance bar: the database must be good enough to catch ~80% of what's on the road (car alarm / keyless systems, weighted by brand/model prevalence). KARR is gated on a dedicated research program (separate lane) that scopes and starts that database; the row is not build-ready until the research program reports its coverage plan. (KARR effort rating on the call: 3/10 — the mechanism is easy; the database is the work.) **KARR sub-GHz expansion (Joshua, Dec 24, 2026, 3:27 AM ET):** KARR is a **two-channel feature** — BLE native, plus a **sub-GHz channel as a sub-feature within M93** (not a new row): passive RKE fingerprinting via the **CC1101 adapter**, feeding the same fingerprint→verdict database as the BLE channel; records declare their detection channel. The adapter rules apply (Adapter-First; no price limit). The ~80% acceptance bar is **combined BLE + sub-GHz coverage** of what's on the road.

## Silent-Failure / Verified-Write Rule (locked platform rule, Dec 23, 2026 — planned; requirement, not yet implemented)
The device must never claim a capture or log it did not write. Community evidence: the most corrosive incumbent complaint is 0-byte pcap files while the on-screen log claims packets were captured (ESP32Marauder issue #249; ElectronicCats/flipper-addons issue #3), and SD cards outside the supported size/filesystem mounting without error but silently failing to log (PINGEQUA microSD guide, citing Marauder FAQ and issues #227/#95). Requirements:
- A capture/log is reported as saved only after the file is written and verified (exists, expected non-zero size / record count where data was claimed); on-screen counts reflect verified writes, not packets seen.
- Empty-capture detection: a capture that produced an empty or truncated file is surfaced to the user as a failure, never presented as success.
- SD mount/format problems are surfaced, not swallowed: unsupported card size or filesystem, mount failure, and write failure are stated on the dashboard/status surface, and logging-dependent features show their not-logging state plainly instead of failing silently.

## Logging & export architecture (Joshua, Dec 24, 2026 — platform-wide)
How every feature's records are stored and pulled off the device. This is the mechanism the Sentry evidence/export requirement (Sentry block, below) runs on — it applies to the whole platform, not Sentry alone.
1. **SD card = the full log store.** Any feature's logs can be pulled from the SD card; pulling the card is a first-class export path (Joshua: "super important"). Features write their logs to the card when one is present.
2. **USB companion dashboard.** When the device is plugged into a computer, a simple companion dashboard opens automatically — deliberately uncomplicated, matching the project's theme and vibe — where the user can browse and export/pull anything any feature has logged.
3. **Provenance on every record.** Every log entry carries its source feature and detection context — which feature logged it, what it detected and where — so both the dashboard and the card's contents are intuitively browsable by origin; the user can always tell where a record came from.
4. **Tiered logging by storage** (the device's internal memory is small):
   - **Always-on tier:** Sentry logs continuously even with no SD card, into internal storage under **rotation** — a capped store that overwrites the oldest records, so logging can never fill or overload the device.
   - **SD-gated tier:** other features' detailed logs persist only when an SD card is detected; no card, no persistent detailed log for that tier.
   - **Honesty:** what is and isn't being logged follows the platform's honesty rules (and the Silent-Failure / Verified-Write Rule above) — a feature whose logging is SD-gated shows that state; nothing pretends to be recording when it isn't. When the device says so, it says so as a **notification pop-up** (Notification pop-ups rule, below) — never as text buried inside the feature's screen.
5. **Coordinates on records when available (Joshua, Dec 24, 2026).** Log records include GPS coordinates whenever a position source is available (Joshua: "very very valuable later"). Coordinates come from the GPS adapter when fitted — adapter-gated like other hardware; when no position is available the coordinate field is absent/empty — never estimated or fabricated (honesty rule). Coordinates extend the provenance rule (point 3): source feature + detection context + coordinates when available. They feed KML export and timeline/map views, and are covered by redact-on-export's location stripping (dashboard requirement 6, below).

### Logging-for-improvement — structured observations & corpora (adopted in full, Joshua, Dec 24, 2026, 4:36 AM ET)

Joshua adopted the Dec 24 logging-for-improvement analysis **in full — both tiers** ("I like both. We can get both included."). This subsection is the spec of record for it; the analysis itself lives in `BUILD-LOG-2026-12-24.md` (Dec 24, 4:32 AM ET entry). It extends the architecture above: logs stop being only an audit trail and become the data the detectors improve from.

**The new record — structured observation record (beside `LogRecord`, not replacing it).** Every capture below writes a structured observation record with **typed fields**, not free-text detail: RSSI, channel, peer identity, detector score/features, a raw-evidence reference, an **outcome/label slot** a label can later fill, an **unknown class** (an observation that matches nothing is *kept as unknown*, never discarded by the detector), and **longitudinal per-identity linkage** (sightings of one identity form a series, not isolated events). Tiering follows the architecture above: the **SD tier holds full records**; the **internal ring holds summaries and labels only**. Peer identity is a salted hash by default; raw peer IDs live only on the SD detailed tier.

**Tier 1 captures (in scope for the running build):**
1. **M93 KARR — unknown-fingerprint capture, BLE + sub-GHz channels.** Every vehicle-keyless-class observation that does NOT match the verdict DB is logged (channel, full advert / RKE frame bytes or evidence ref, manufacturer/company ID, name pattern, service UUIDs, RSSI, GPS when available, timestamp; sub-GHz adds frequency, modulation guess, pulse-timing summary, raw capture ref), plus match confirmations (matched-sighting counts give the prevalence weighting the ~80% bar is measured against). This capture program IS phase 2 of the KARR research program.
2. **Sentry outcome labels + sampled near-misses (M14/M20/M21/M17 detectors, det classes 1–12).** (a) Every alert carries a label slot the user can fill in **one tap from the pop-up's dismissal path** (confirmed / false alarm / expected-device); unlabeled stays unlabeled, never auto-guessed. (b) Near-miss records: detector score in a band just under threshold (default 70–99% of trigger), score + top contributing features only, **sampled, capped at ~200/day**, ring-aggregated when no SD is present. This is what makes false-alarm rate per class measurable and thresholds tunable from evidence.
3. **M17 Watchlist + follower detection — longitudinal sighting series.** Per observed BLE identity: first/last seen, sighting count, RSSI min/median/max, advert-interval estimate, identity-change linkage (same emitter, rotated address — stored as inference, see the honesty rule below), co-travel score inputs. Aggregated series (one row per identity per day), not raw adverts; raw frames only in evidence bundles on alert. The Dec 24 rotation-rate fingerprint is impossible without this series — this is its precondition.
4. **Wardriving corpus (M86/M113/M136 Wi-Fi+BLE, M141 Flock, M652 Subdriving, M622–M624 Wardriver rows) — accumulation with dedup discipline.** One deduplicated record per unique emitter per pass: SSID/BSSID or BLE/Sub-GHz fingerprint, channel/frequency, **best RSSI + position at best RSSI**, first/last seen in pass; M623 temperature rides as a context field on the same record; M141 logs Flock-fingerprint hits **and near-hits** (partial matches) with position. Repeat passes yield change detection; the corpus grows/verifies the on-device DeFlock-format DB M107's offline proximity mode warns from.
5. **Definition packs — unknown-signature capture (feeds M57 pack loading, M625 Rayhunter model, M20 evil-twin, M73 spam hunter).** Anomalous-but-unmatched observations are kept as candidate signatures: pattern bytes/hash, occurrence count, first/last seen, context — **no payload contents beyond the fingerprint**. This is the supply side of the definition-pack flywheel; Safe Export / Corpus Export (below) is its sharing path.

**Tier 2 captures (also adopted, same scope decision):**
6. **M15 CSI Room Sense + LD2450 — calibration aggregates only.** Per-place, per-zone aggregate statistics (CSI variance percentiles, radar track counts, user-labelled still-room periods). **Raw CSI streams are explicitly NOT logged** — aggregates carry the signal.
7. **M21 RF Jam Detect + M44 GPS Jam/Spoof Watch — environment history.** Periodic noise-floor percentiles per band (2.4 GHz; sub-GHz via CC1101) and GPS C/N0 + satellite-count summaries (~one summary record/minute). This history is the baseline Sentry detection 7 ("sudden RF change") is judged against.
8. **M442/M625 cellular — per-tower longitudinal log.** Per observed cell: cell ID, band, RSRP series summary, SIB/timing changes between sightings, downgrade events. The M442 scanner side and the M625 detection side consume **the same per-tower series shape** (coordination recorded in the build log). Adapter-gated (NoModem node) and receive-only, as the row is scoped.
9. **M107 Flock detection — range-trend + confirmations.** RSSI series per camera fingerprint during an encounter (the Blind Spot screen's input) + a user confirmation ("camera seen / not seen") when prompted at stop. Adopted confirmation rule from the fold-in build: **POLICE DETECTED requires ≥2 hits within a 10 s window**; a single hit stays ALL CLEAR.
10. **M54/M55 Door Census & Posture — census-diff + unknown-fob corpus.** Each census is logged as a snapshot and snapshots are **diffed over time** (posture drift — a lock changed, a new fob appeared — is the signal); unknown fob captures (CC1101 raw + timing summary) grow `DOOR-SIGNATURES.md` the way item 1 grows KARR.
11. **Sub-GHz / LF raw unknowns (M105/M643/M646/M648 family).** Raw captures of undecodable signals are kept as a corpus — the only way the missing public-layout decoders (7 of M648's 10 weather protocols, 18 of M671's 24 LF protocols) ever get written from real signals instead of guessed.
12. **M632 unicast Beacon Response — probe corpus, privacy-flagged.** **Session-scoped only, SSIDs hashed, auto-expires with the session.** No other extra logging on M632/M633 credential-capture flows beyond this scoped rule (see the no-gain list).

**Cross-cutting rules (binding, ship with the captures):**
- **Corpus Export is a DISTINCT export** — separate from redact-on-export (dashboard requirement 6). A corpus export shares **patterns / hashes / counts only**: **coordinates are dropped, peer IDs are hashed**. It never carries raw sighting histories. Redact-on-export alone is NOT sufficient for sharing a corpus.
- **Per-corpus retention caps are set at build time** — no corpus defaults to forever. **M17 sighting series and wardrive tracks default to days-to-weeks.** (Lane 1B's built policy table: Generic 7 d/2,000 · KARR unknowns 90 d/5,000 · Sentry labels 30 d/5,000 · M17 series 14 d/10,000 · Wardrive 21 d/20,000 · DefPack unknowns 90 d/5,000 · Cellular tower 28 d/10,000 · Flock trend 14 d/5,000; count + age enforced on write.)
- **Inferences are stored as inferences, WITH confidence — never as facts.** Inferred linkages (M17 rotation inference, near-miss scores, candidate signatures) carry `is_inference` + a confidence value in the data itself; there is no promote-to-fact path. The verdict/pack DBs built from these corpora inherit whatever honesty the log kept.
- **Cardless = not-logging, shown honestly.** Observation corpora are SD-tier by design; with no card present the corpus features show their not-logging state (notification pop-up rule), the internal ring holds summaries/labels only, and several Tier 1 items honestly degrade — the UI says which.
- **No-gain list stands (no extra logging):** deterministic tools/utilities, one-shot active scanners (the scan result IS the product), node services (M60/M626/M627 — the node keeps its own logs), UI/display/LED surfaces, key-recovery rows (their gaps are owed solver code, not data), and **credential-capture flows M632/M633 beyond item 12's scoped rule — explicitly no**.

**Code state vs remaining (as of this consolidation, Dec 24, 2026):**
- **Built:** Lane 1 log store — `log_store` (`lane/platform-logging`, f0ee1ba): `LogRecord`, verified-write SD store, Sentry ring, redact-on-export, export primitives. Lane 1B structured observation record — `observation_record` (`lane/observation-record`, 2fbbb24): typed fields, outcome/label, unknown-class retention, fact/inferred linkage (inferred confidence must be <1000 — no promote-to-fact API), per-corpus retention table above, distinct `build_corpus_export()` (patterns/hashes/counts only; no coordinate field exists in its schema; peer IDs salted SHA-256); 38 host checks green. Lane 6R producers + bridge — `obs_adapter` (`lane/upgrades`, 0484669, over fold-in 9d2e019): M93 unknowns → KARR corpus, M17 series points + inferred links, M442 tower points (same TowerSeries shape for M625), M44 C/N0 history, M107 trend/confirmations. Lane 2 Sentry fold-in (`lane/sentry-layer`, f64e98e): outcome labels, sampled near-misses under the 200/day cap, unknown-signature capture for tracker kinds, M21 noise-floor history. Lane 3R dashboard Corpus Export as a distinct dashboard action (`lane/dashboard3`, 65d13a5).
- **Remains to code:** (a) merge/integration of the lanes above into one tree, including swapping Lane 2's `sentry_observe_record` stub onto Lane 1B's canonical header (Lane 6R's adapter is the worked example; Lane 2's call sites were built stub-compatible); (b) producers not yet built: M15 calibration aggregates, M54/M55 census-diff + unknown-fob corpus, sub-GHz/LF raw-unknown corpus (item 11), M632 session-scoped probe corpus (item 12), wardrive accumulation/dedup producer (item 4 — Lane 1B's Wardrive corpus type + retention exist; the per-pass dedup/best-RSSI producer does not), definition-pack unknown-signature capture for the M625/M20/M73 classes (Lane 2 covers the tracker class only); (c) retention-policy entries for the M15 / door / sub-GHz-LF corpora (Lane 1B's table has no dedicated corpus type for them yet — they currently fall under Generic); (d) Lane 9 test additions from the adoption entry: observation-record round-trip + field typing, unknown-class retention, corpus-export distinctness (coordinates absent, peer IDs hashed), retention-cap enforcement, M632 session scope + auto-expiry, inference-confidence labeling, cardless honesty for the new tiers.


On-device, the same records surface in Blue → Logs & Reports and Tools → Files & Data; the USB companion dashboard is the off-device companion surface for them. No navigation change.

### USB companion dashboard — requirements (Joshua, Dec 24, 2026, 3:59 AM ET — approved)
Point 2's dashboard is a requirement set of its own:
**The quick-action trio (Joshua, Dec 24, 2026, 4:01 AM ET):** three actions sit front and center as the dashboard's headline connect-and-act-fast actions — the main things someone plugging in quickly wants to do: **Update** (point 7), **Wipe** (point 8), and **Safe Export** (point 6's redact-on-export, promoted to a headline one-press action). The trio is a priority/placement grouping, not an exclusion: everything else in this set (timeline, live view, control room) stays fully required.
1. **Zero-install, device-served — identical on every OS (cross-platform clarification, Joshua, Dec 24, 2026, 4:04 AM ET).** The dashboard is served from the device itself over USB (the Meshtastic web client / Kismet model): plug in and it opens — any computer, any OS, no installer, no account, and it works offline/air-gapped. Deliberately simple, matching the project's theme (point 2). The connect experience is a hard requirement, **identical on Windows, Mac, and Linux**: no OS-specific installs, drivers, or accounts on any of them. Honest implementation note: modern OSes have auto-run from USB devices disabled OS-wide for security, so zero-click auto-open is not achievable on current OSes and is **not** promised; "just pops up" is specified as: the device presents itself over USB using only mechanisms every OS supports natively (e.g. a USB network gadget with the dashboard served from the device), and the dashboard is reachable with **at most one click** after plugging in — one click, zero install, the same everywhere — and that IS the requirement.
2. **Standard formats, no lock-in.** Exports use the formats the community's tools already consume: **PCAP/PCAPNG** for frame captures (opens in Wireshark), **JSON + CSV** for logs, **KML** for location-tagged detections. A single **export everything** action produces one archive with a hash manifest (ties to **M58** signed-log integrity).
3. **Unified timeline.** All features' records on one time axis, filterable by feature, detection type, and device; selecting an event opens its evidence bundle (Wireshark's follow-the-stream model). The provenance rule (point 3) is what makes this possible.
4. **Live view.** While connected, a live tail of what the device is seeing and logging in real time (Kismet-style) — the dashboard is a bench tool, not only an archive viewer.
5. **Control room for state & integrity.** Storage state (SD card present or not, what is logging, what is rotating), a **verify-integrity** action that checks the signed logs and states plainly whether the evidence is untouched, and the management home for community definition packs — packs are loaded and updated here.
6. **Safe sharing — redact-on-export.** One action strips the user's own devices, networks, and location from an export, so captures can be shared with the community safely. Safe sharing is what feeds the definition-pack flywheel. As **Safe Export**, this action is one of the three headline quick actions (the quick-action trio, above): one press produces a share-ready export with the user's own devices, networks, and location stripped.
7. **One very easy update button.** A single prominent, obvious update action — "very very easy" is the requirement's own words; one button is the bar. On connect, the dashboard checks what on the device needs updating (firmware and definition packs), shows plainly what is available, and applies the proper updates — no command line, no hunting through menus. Firmware updates follow the standing **USB-only** rule (updates arrive over this USB connection; no OTA exists in the design), and update images are verified before flashing (signed / verified-write principles).
8. **Wipe button — one of the three quick actions (Joshua, Dec 24, 2026, 4:00 AM ET; trio grouping 4:01 AM ET).** Alongside the update button sits a **wipe button**; update and wipe are two of the dashboard's three most easily accessible actions (with Safe Export, point 6 — the quick-action trio, above), front and center for someone who connects and needs to act fast. The wipe clears the device's stored data — logs, captures, baselines, personal data; this is the one-tap wipe from the Sentry *Professional & community requirements* watcher-privacy item (below), now given its dashboard home. Confirmation is deliberate: **press-and-hold to confirm** (Joshua's mechanism) — fast to reach, impossible to trigger by accident. Easy to find, hard to misfire: that pairing is the requirement.

### Tuning — the dashboard's FOURTH headline surface (catalog approved in full, Joshua, Dec 24, 2026, 4:46 AM ET)

The per-feature tuning catalog (analysis in `BUILD-LOG-2026-12-24.md`, Dec 24, 4:37–4:46 AM ET entries) is **approved in full** — principles, per-family knob lists, NOT-a-knob exclusions, window shape, profiles, real-apply gate, script upload, and the revert-to-recommended addition. No later lane re-litigates it. The full per-family knob lists (HV / NTH / NOT per family) live in **one canonical home: the tuning catalog appended to `ADOPTION-BRIEFS-2026-12-24.md`** ("Tuning catalog — per-family knob lists"). This subsection is the binding requirement set a builder codes against.

**The surface.** Tuning is the dashboard's **fourth headline surface**, beside Timeline / Live View / Control Room — a **dedicated tuning window** (Joshua, 4:39 AM ET: "that's pretty important"), not knobs scattered through other surfaces. Layout: left rail (profile switcher at top, search, feature tree) + one panel. The tree groups **exactly as the device groups features** (Blue / Red / Tools, the device's own categories, features by their device names; S1–S6 appear as a "Device Settings" branch holding the deep halves of those groups; cross-feature platform knobs live under a "Platform" branch — still one panel per owner, never a misc bucket). Search matches feature names, knob labels, **and upstream names**. Same theme/tokens, feature names, and organization as on-device — an extension of the device, not a separate admin tool.

**The knob-declaration system.** Every feature declares its knobs **once, in firmware**: id, label, type, bounds (min/max/step), factory default, apply-mode (live / after-restart), scope (profile-scoped or global) — and, per the script-upload requirement below, its scriptable capability in the same declaration. The dashboard **renders panels from the declaration** (`GET /api/tuning/tree`); the UI carries no knob knowledge of its own, bounds are identical on both surfaces, and config export/import/profiles are mechanical. A knob whose bounds cannot be defended does not ship. Controls cannot express an out-of-range value (sliders/steppers/validated inputs; the API rejects out-of-range with the bounds — never clamp-and-smile).

**Per-feature panels.** One feature in focus at a time. The panel header is the **feature's identity**: icon, device name, team/category breadcrumb in device wording, one-line "what this does" from its device screen — it must be immediately obvious every option on screen belongs to that one feature, and no other feature's settings bleed in. Each knob row: label, control, current value, factory default (shown when different), apply-mode tag, per-knob reset. Footer: "Reset this feature" + changed-count + the revert button below. Adapter-gated sub-features appear **grayed with the same general-words label as on-device** ("needs a sub-GHz sensor"), visible always, tunable only when the hardware is present (Adapter Detection & Gray-Out Rule, applied to the dashboard too). Deep links: a "Tune" link on a feature's timeline view / control-room row opens its panel (the window is the home; links are shortcuts).

**Profiles — ≥3, user-named, REAL-APPLY ACCEPTANCE GATE (Joshua, 4:40–4:41 AM ET).** The tuning window supports **at least three saved profiles**. A profile is a complete saved set of per-feature tunes; profiles are **user-named and user-purposed — no imposed semantics, no preset purposes** (Joshua's example: one could be a "home base" profile; the rest is the user's business). Factory state = one profile named "Default" holding factory defaults (copyable/renameable; "reset all tuning" restores it). Profiles **persist on-device** (NVS, verified-write; mirrored to SD when present, joining the existing S5 config backup — no second backup system); a knob with no override costs zero storage ("reset" = delete the override). The **active profile name is always visible**: tuning-window header, dashboard control room (`/api/state` gains `active_profile`), and on-device (Settings → About & Board line + small indicator where the theme allows). **ACCEPTANCE GATE (binding): profile switching must actually change everything on the device** — a switch applies the profile's full tune set to the device for real (live where live; restart-pending changes listed in one place in the window — "N changes waiting on restart" — and revertible before the restart), and **every tuning write is verified by device read-back**: the dashboard shows the device's read-back value, never the value it sent; a failed write says so and never shows a phantom setting. **No tuning feature counts as landed on dashboard state alone; a knob must produce its verified real effect on the device.** Lane 9 test additions: profile-switch verification (switch → read back EVERY overridden knob → confirm applied + behavioral effect where host-testable) and per-knob apply-verification of the `/set` read-back path.

**REVERT-TO-RECOMMENDED (Joshua, Dec 24, 2026, 4:46 AM ET).** Every feature's tuning panel carries a **small, obvious, named REVERT-TO-RECOMMENDED button**: one click returns **that feature's** knobs to the recommended settings — the defaults shipped in the firmware declarations. It applies to the **active profile's** values for that feature, and like every tuning write it is **verified by device read-back** before the dashboard shows it as reverted. Per-knob reset and per-feature "Reset this feature" stay as well. Lane 9 test addition: revert restores declaration defaults for that feature and ONLY that feature.

**Apply semantics & persistence.** Default apply-mode: live, next detection cycle. A knob that needs a restart says so **on the knob, before the change**. Tuning state is stored data: **Wipe clears tuning profiles with everything else**.

**The NOT-a-knob list (standing exclusions — honesty is not tunable).** No knob may: disable verified-write or weaken signed-log integrity (M58); turn a not-logging state silent; un-gray an adapter-gated part; suppress the reduced-coverage notice; let a detector report a class it cannot currently hear; disable Sentry or a required Sentry detection class (quieter ≠ off, and the panel says so); delay the active-attack override; bypass the country/channel plan or exceed legal TX power / transmit outside the regional sub-GHz plan; make the M632 probe corpus persistent (session-scoped/hashed/auto-expiring is fixed by the logging adoption); log MORE M632/M633 credential material than the features already keep; export raw key-fob captures; present an inferred linkage as a confirmed identity; include unverified fingerprints in the M107 warning DB as confirmed; weaken census-report signing or backdate a snapshot; remap the LED semantic colors (brightness cap + night dimming are the knobs); make Sentry banners look like routine notices or vice versa; offer unverified update images; set a corpus retention to "forever" (the logging adoption's days-to-weeks bound stands for M17/wardrive); or change corpus-export contents (patterns/hashes/counts only is a privacy decision, not a setting). The per-family NOT items in the briefs catalog carry the same force.

**Config export/import.** Full tuning state exports as **one JSON file** (hash manifest included, same spirit as the export-everything archive) and imports back: import is validated knob-by-knob — unknown keys ignored **and reported**, out-of-range values clamped **and reported**, never a silent partial apply; the import returns a per-knob report. One file can carry all profiles + which is active. **Import never carries identity material** (own-device lists, watchlist entries, baselines, corpora) unless the user separately opts into the data side — tuning and data are different files. A good tune is a file someone can post: this is the community sharing mechanism, and it is the same file flow scripts and packs ride (below).

**Config API (design level, extension of the dashboard router).** `GET /api/tuning/tree` (declaration) · `GET /api/tuning/values?profile=N` (effective values + differs-from-default + restart-pending list) · `POST /api/tuning/set` ({profile, feature, knob, value} → response carries the device's **read-back** value + apply state; out-of-range = 400 with bounds) · `POST /api/tuning/reset` (per-knob / per-feature / all) · `GET/POST /api/tuning/profiles` (list/create-by-copy/rename/switch/delete — not the active one, not "Default" while it is the last profile) · `GET /api/tuning/export` / `POST /api/tuning/import`. All tuning routes follow the router's honesty pattern: where a backing store doesn't exist yet they refuse plainly (the existing 409 pattern).

**What this does NOT change.** The on-device UI gains nothing but the active-profile indicator line; no on-device screens are added, no Weight Rule budgets move. Definition packs stay the control room's job. The split stands: on-device keeps mid-operation controls, safety interlocks, and honest state displays; dashboard-only is anything with a number, a curve, a list, or a per-feature scope — *if you'd set it once and forget it, it's a knob; if you'd do it standing in a parking lot, it stays a feature on the device.*

### Script & file upload per feature (Joshua, Dec 24, 2026, 4:43–4:44 AM ET — approved with the tuning catalog)

**Per-feature scriptable capability declaration.** Scriptability is declared **per feature in the same firmware-side declaration system as the knobs**: scriptable yes/no + accepted type(s) + size cap(s). The declaration drives the panel: a scriptable feature's tuning panel gets the drop zone; a **non-scriptable feature shows NO drop zone (or grayed per the platform pattern) — never a fake one**.

**Drag-and-drop on the feature's tuning panel.** The user drops a script/file onto the feature's panel and the feature can deploy/run it. **Pipeline (every stage's state visible and honest):** drop → **validate** (size cap, interpreter syntax check) → **verified-write** to storage → **listed** on the feature's panel (name, size, **run / remove**) → **deploy/run state shown honestly**. Bad files are rejected with a plain reason, never half-loaded.

**Feature-scoped execution.** Scripts run through the existing scripting path — **the M246 engine seam** — scoped to that feature: **a script can only do what its feature can do; no privilege beyond the feature's own surface.**

**Sharing.** Scripts are shareable files like configs and definition packs: export/import rides the **same config/pack file flow** as tuning config (above).

**Community formats first (Joshua, 4:44 AM ET — stressed twice).** The upload is **not scripts-only**: per feature, accept the file types this community already works in, designed around what they actually use — not around what's convenient for us. A user should be able to drop the file they already have from their Flipper/Marauder workflow and have it just work; native community formats are first-class, and any conversion happens on the dashboard side and is stated. If a popular community format can't be honored with code-level confidence, the map says so — never silently accept-and-mangle. **FORMAT MAP (landed during this consolidation):** the feature → accepted-formats MAP (per scriptable/asset-accepting feature: which community formats it takes, what the device does with each — run / load as data / deploy — and size caps) was produced by a separate lane as the community format survey + map in `ADOPTION-BRIEFS-2026-12-24.md` ("Community format survey + feature → accepted-formats map", §§A–E). Per-feature accepted types in the declarations are filled from its §C map; its §D NOT-HONORED list carries Confidence-Rule force (never silently accept-and-mangle); formats marked *(repo-doc evidence)* in the survey must be re-verified against a Marauder/Bruce clone before a parser is built from them (neither is cloned in `sources/`). Builders code the declaration + pipeline above against that map — no format list is duplicated here.

**The M629 DISTINCTION (recorded explicitly, binding).** This upload is **user-supplied scripts on the existing interpreter (M246)**. It does **NOT revive M629** — the Pager payload scripting system, **cut under the Confidence Rule** (docs-only basis, no code-level source exists to read). No lane may conflate them.

**Tests (Lane 9 list additions).** Upload → validate → deploy → run → remove happy path; rejection cases (oversize, syntax error, non-scriptable feature shows no/fake-free drop zone).


### Dashboard visual design — brief (Joshua, Dec 24, 2026, 4:02 AM ET)
The functional requirements above stand as written; this brief governs how the dashboard **looks and feels** when built. Source: the design principles mined from Joshua's saved UI reels (Dec 22, 2026 — full notes in `UI-REEL-NOTES.md`, summary in "UI craft rules mined from Joshua's saved AI reels" below), applied to the dashboard at full strength. Honest adaptation note: those notes were filtered down for a 240×320 resistive-touch device, so some techniques were simplified or dropped for hardware reasons only. The dashboard is a real web surface on a real computer — the original reel advice applies here nearly whole. Items dropped because they are AI-slop tells stay banned; the "whoa" comes from craft — motion, loading, spacing, type — never from decoration.
- **The bar (Joshua's words):** impressive, clean — a "whoa" when somebody connects. If a first-time user opening it doesn't feel that, the design isn't done, however complete the features are.
- **One product, two surfaces:** the dashboard uses the **same theme and color scheme as the on-device UI** — the shared tokens from the device screens/mockups, not a new palette: dark slate surfaces (`#151b25` background, `#232a36` panels), light text (`#e8ecf1` / `#c8d2e0`), muted blue-gray secondary text (`#8b94a3`), Blue Team accent `#3d9bff`, Red/destructive `#ef4444`–`#fb7185`, warning amber `#fbbf24`. Same family on the device and off it.
- **Loading is designed, never blank (reels #1–#2):** no white/blank flash on connect or on any view change — the current frame holds until the next is drawn. Records **stream** in as they arrive from the device; never wait for a full sync to show anything. Sync/export/update show **honest progress** — a real value and stage, never a bare spinner. Starting views use the **skeleton handoff**: placeholder rows that morph into real records, no hard swap, no empty screen.
- **Motion is high-craft and named (reels #2–#3, #5):** every transition is specified by name, with duration and easing parameters — "make it smooth" is not an instruction that ships. Required set: **button-to-progress** (Update / Export / Wipe-adjacent actions morph into their own progress, then back), **checkmark-draw** on completed export/update, **delete-collapse** when a record is removed from a list, **counter odometer** on headline counts (records, detections), and a **toast queue** for completions and alerts — toasts queue, never pile up as overlapping popups. The Wipe press-and-hold (point 8) fills as it is held and drains if released early — that fill is part of this motion set.
- **Reserved space (reel #1):** fixed layout grid — rows, counters, and buttons never jump or reflow when values load or change.
- **Optimistic feedback (reel #1):** every click responds instantly, even when the device round-trip takes a moment; the interface never waits silently on the hardware.
- **Corner-radius math, everywhere (reel #7):** nested elements follow **inner radius = outer radius − border − padding**, floored at half the outer radius; at large separations (≈2× outer) the inner element returns to its own radius. Same-radius nested corners are banned — that is the "always looks slightly off" tell.
- **The AI-slop ban list applies verbatim (reel #4):** no sparkle icons, no arrows on every button, no pulsing-green-dot cliché, no blurry decorative glows, not everything in a card, no colored left-border callouts everywhere. **No made-up stats, ever** — every number on the dashboard is device-measured or absent. No generic two-word-sentence copy and no filler words: every label says a specific thing or it gets cut. Any one tell is survivable; the pile-up is what screams "AI made this," and the pile-up is banned.
- **Process rules carry over (reels #5–#6):** every dashboard element is specified with named techniques and parameters before it is built (specificity-as-process), and dashboard code follows the docstring rule — no comments justifying quick fixes; bad patterns get fixed, not documented into permanence.

## Build / merge gate status (Dec 24, 2026 — coordinator record)

- **PlatformIO is installed** (Joshua authorized; PlatformIO Core 6.2.0 in `~/workspace/esp32-firmware-project/.pio-venv`, Dec 24, 2026, ~4:24 AM ET).
- **The firmware-build merge gate is NOT yet in force.** The first verification build (`pio run -e cyd_2432s028` on main @ a0be31a, clean worktree) failed before compiling: PlatformIO died during project library installation with `FileExistsError` on `.pio`. Root cause by inspection: **`.pio` is a git-committed SYMLINK (mode 120000) pointing outside the repo** to `/home/hatch/tmpbuild/ctf-tools2-pio`. No Dec 24 flash % exists; the last verified figure on record is **Dec 23, 2026: RAM 36.8% / Flash 72.1% at `6e79854`**.
- **Until this is resolved, lanes stay on host tests** — host-test results are the evidence of record, and no lane claims a flash %. Resolution needs a parent/Joshua decision (candidate routes recorded in the build log: replace the committed `.pio` symlink with a real directory in build worktrees, or set the PlatformIO core/project build dir elsewhere). **Flagged as a decision item in the Dec 24 spec-consolidation report — not papered over here.**

## Notification pop-ups — one surface for transient notices (Joshua, Dec 24, 2026, 3:51 AM ET — standing, platform-wide)
ALL transient notices anywhere in the firmware are delivered ONE way: as **phone-style notification pop-ups**.
- **Small overlay panels** — Apple-style notification feel — that float over whatever screen the user is in. The Sentry alert pop-up (small overlay; Joshua's example placement: top-left corner) is the model.
- **Two tiers, one surface (Joshua, Dec 24, 2026, 3:54 AM ET):** Sentry alert banners are **visually distinct** from regular notification pop-ups — same design family, one system, but a Sentry banner carries its own distinct treatment and weight, recognizable at a glance as the higher tier. Sentry alerts are more important than routine notices, and the surface must say so: a user must never mistake a Sentry alert for a minor footnote, or a minor footnote for a Sentry alert.
- **Quick-footnote character:** the user sees it, registers "okay, noted," and it goes away on its own. Non-obstructive, never annoying, never a wall of words.
- **Clean content discipline (Joshua, Dec 24, 2026, 3:54 AM ET — both tiers):** a pop-up carries **all the information it needs to say — and nothing more**. Never dense, never complicated-looking, never overbearing; clean layout with the Apple-feel polish above. Density is a defect: if the content doesn't fit cleanly, the pop-up says less and the detail lives in the log/dashboard, not in the banner.
- **This replaces inline text for this class of information:** no footnote paragraphs or text sections buried inside feature screens, and no obstructive dialogs, for transient state.
- **Scope — every transient notice in every feature:** Sentry alerts (already specified this way — Sentry block, below), logging-state notices (a feature not logging because no SD card is present — the Logging & export architecture's "device says so" instances take THIS form), degraded-coverage notices, state changes, and anything else of that class. One notification surface for the whole platform.
- **Boundary — persistent state is NOT a pop-up:** adapter-gated grayed-out sub-features (Adapter Detection & Gray-Out Rule, above) and similar standing states stay as UI state. This rule governs transient notices only; the two rules do not blur.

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
- **Cut:** standalone FTM (mesh-internal only), CSI vitals/pose claims, ML device-classification as a committed feature (→ R&D track), all SDR/radar/companion-hardware ideas. **AMENDED Dec 24, 2026: the radar/companion-hardware part of this cut is LIFTED by Joshua (see the Dec 24 adoption record below) — radar and companion hardware are in scope; per the Adapter Assumed Rule, companion hardware is an add-on case, not a cut.**
- **Parked:** ESP32-C5 5 GHz + Thread/Zigbee detection (waits on the board list), ML spoof-scoring (waits on a labeled dataset from Definition Updates).

## Dec 24, 2026 adoption record (Joshua, voice call ~2:43 AM ET)
ALL 15 items from the Dec 24 Instagram AI-collection refresh (`DEVICE-INSPIRATION-NOTES.md`, "Dec 24, 2026 — AI collection refresh") are **ADOPTED — nothing skipped**:
1. **Cellular pair IN.** Matrix row M442 (IMSI Catcher) is **OFF HOLD**. Documented cellular basis: **NoModem** (github.com/jonathanmuller/NoModem) — ESP32-S3 software 4G; the adopted scope is its **receive-only cell-tower scanner** (towers, band, signal, network + lock/signal-meter mode). Blue pair: **EFF Rayhunter** as the detection-model reference (runs on Qualcomm diag hardware — reference/model only, not mergeable code), recorded as matrix row M625.
2. **OpenStick IN.** Network-side features are in scope: OpenStick (Debian on a ~$10 MSM8916 4G stick) + AdGuard Home DNS filtering — matrix rows M626/M627.
3. **The M79 cut is LIFTED.** Joshua verbatim: "Fuck that. That's not cut anymore. We want all that type of stuff." Radar/companion-hardware is back in scope; the @sudo_solder handheld **LiDAR** unit is adopted (matrix row M628), and M79 itself is re-scoped as adopted.
4. **Hak5 WiFi Pineapple Pager capabilities IN** — any capability it has that CTF can do gets adopted (capability rows M629+; fingerprint added to M26). The Pager's firmware is proprietary: ~~inspiration only, never code/design~~ — **REVISED Dec 24, 2026 (2:52 AM ET) by the Clean-Room Build Rule above:** capabilities with an open implementation are re-implemented from it; capabilities with NO open implementation get a clean-room build from behavioral analysis of the documented/observable behavior (briefs in `ADOPTION-BRIEFS-2026-12-24.md`). No Hak5 code, assets, or UI text is ever copied. **Qualified Dec 24, 2026 (3:08 AM ET) by the Confidence Rule amendment to the Clean-Room Build Rule above:** a capability whose only basis is documentation, with no code-level source material anywhere, is cut instead of reproduced — first application: M629 (payload scripting), cut-with-reason on its matrix row; CR-1 and CR-6 survive on recorded judgments (see the amendment).
5. **Upgrades adopted:** M15 + LD2450 24 GHz radar adapter (~$5–8) and the multi-room floorplan presentation; BLE sniffing + Nordic nRF Sniffer firmware on an nRF52840 dongle (~$10) as an Adapter-First sniffer node (requirements on M5/M99); Flocku offline-database proximity mode (requirements on M107/M141; DeFlock data); Blind Spot car-mode alert screen (requirement on M107); M87/M17 AirTag intel incl. key-rotation-rate fingerprinting (OpenHaystack pulled).
6. **Already-have items verified against the pool:** TagTinker ESL (M446 — IR transport added to its requirement list), NRF24 jammer build (M244/M222/M497), hotel deauther (M104), USB IR blaster (IR TX/RX parity).
Implementation briefs: `ADOPTION-BRIEFS-2026-12-24.md`. Sources pooled under `sources/` with records in `MERGE-POOL.md`.

## Sentry Mode — required detection coverage (Joshua, Dec 24, 2026, 3:33–3:37 AM ET)

**What Sentry is, per the documents before this decision:** Sentry Mode is matrix row **M16** (Blue, planned tile, design screen 9; `CURATED-FEATURES.md` #3) — duty-cycled leave-it-there watching (radio sleeps between scans) on a power bank, timestamped logging of every sighting, instant alert on a watchlist hit. It is powered by **M14 Baseline Learning** ("Know Your Normal": reports new persistent device, missing device, wrong-hour device), **M17 Watchlist + follower detection** (incl. the trusted-device ignore list), **M20 Attack-Against-You Detection** and **M21 RF Jam Detect**, with **M15 CSI Room Sense** as the premises presence/motion feed; its LED state is `led_sentry_quiet()` (green, slow breathe, dim). Navigation homes it in Blue → **Sentry & Missions**. That is the whole of it — no other Sentry definition exists in the documents.

**ALWAYS-ON DECISION (Joshua, Dec 24, 2026, 3:37 AM ET) — supersedes the mode/tile framing above:** Sentry is **not a feature you tap into**. It is an **always-on background layer**, running constantly from boot, in **every** context. The idle / home-base case ("sitting still at a home base or a secure location, never get caught lacking") was Joshua's example; the rule is always, everywhere. Sentry has **no on/off entry point and no home tile as a mode**. **Alert presentation:** when a detection fires while the user is in any other menu or feature, the alert surfaces as a **small overlay pop-up** (Joshua's example placement: top-left corner) sitting over the current screen, carrying a tiny message. That pop-up is the alert surface — the user never has to "be in" Sentry to be protected. This presentation is the platform **Notification pop-ups** rule (platform rules, above): Sentry alerts are one instance of the single notification surface every transient notice in the firmware uses — and within that surface, Sentry banners are the **distinct higher tier**, visually distinct from routine notices, because Sentry alerts are more important.

**Required detection coverage (Joshua, Dec 24, 2026 — "definitely needs to be able to do all that as well. That's very important"):** Sentry MUST cover all nine:
1. **New Wi-Fi networks appearing** in the environment.
2. **Rogue / evil-twin access points** — an AP impersonating a known network.
3. **Bluetooth pairing or connection attempts** aimed at the device or nearby assets.
4. **Repeated probing** — repeated knocks / connection attempts; someone testing the perimeter.
5. **Unfamiliar Bluetooth trackers/tags** (follower devices) appearing or lingering.
6. **Devices lingering near, or approaching,** the guarded asset (car, door, the device itself).
7. **Sudden radio-environment changes** (possible jamming indicators).
8. **Premises/door sensor triggers** — where sensors are attached; adapter-gated (below).
9. **A known device suddenly disappearing and returning** (tamper / removal pattern).

**Mapping (which rows carry which detection; the requirement is recorded on each named row):**
- 1 → **M14** Baseline Learning (new persistent device vs baseline) + **M5** Live Detection Feed, surfaced by the Sentry layer (M16).
- 2 → **M20** Attack-Against-You Detection (evil twin is a named M20 detection).
- 3 → **M20** family — requirement recorded on M20. **GAP CLOSED (Dec 24, 2026): dedicated row M672 (BLE pairing-attempt detector) was created and BUILT by the Sentry lane** (`lane/sentry-layer`, `src/features/blue/sentry_detect.cpp`, host-tested) — M73 covers BLE spam storms, not pairing; M672 is the pairing detector. The M672 matrix row lands with that lane's merge.
- 4 → **M20** (deauth flood / repeated-attempt patterns), fed by **M121** Probe Request Sniff and **M123** Deauth Sniff.
- 5 → **M17** Watchlist + follower detection (incl. the Dec 24 key-rotation-rate fingerprint).
- 6 → **M17** (lingering fingerprint) + **M15** CSI Room Sense / LD2450 (premises approach + presence) + **M14** (wrong-hour / persistent presence); car case: **M107** proximity mode.
- 7 → **M21** RF Jam Detect (inside M20), + **M44** GPS Jam/Spoof Watch for the GPS side.
- 8 → **M15** (premises motion/presence) + **M54/M55** Door Census & Posture (door inventory + posture; hardware CC1101 / PN532 / 802.15.4). **GAP CLOSED (Dec 24, 2026): dedicated row M673 (live door-sensor trigger alerts) was created and BUILT by the Sentry lane** (`lane/sentry-layer`, `src/features/blue/sentry_detect.cpp`, host-tested) — M54/M55 are census/posture, not live trigger alerting; M673 is the live trigger surface. The M673 matrix row lands with that lane's merge. **Adapter-gated:** where the needed sensor is not attached, this coverage follows the **Adapter Detection & Gray-Out Rule** — shown grayed with a general label ("needs a door sensor"), never silently absent.
- 9 → **M14** Baseline Learning (missing-device reporting; disappearance + reappearance read as one tamper pattern), logged by the Sentry layer (M16) with **M58** signed-log integrity.

**Engineering constraint (flagged, not solved):** always-on scanning shares the radio with active features. When another feature owns the radio, Sentry's coverage **degrades** — and the device must say so honestly (reduced-coverage state surfaced to the user — as a notification pop-up, per the platform Notification pop-ups rule) rather than pretend full coverage. Duty-cycling honesty from the original M16 definition ("radio sleeps between scans") carries over: Sentry never claims a detection class it is not currently able to hear.

**Open question for Joshua (recorded, not decided):** what becomes of the existing Sentry tiles in Blue "Sentry & Missions" now that Sentry is a platform layer, not a destination? Candidate answer: they become alert status / log surfaces (e.g. under Logs & Reports), while **Missions stays a destination**. The taxonomy is NOT restructured until he decides; `NAVIGATION-MODEL.md` carries an annotation only.

**Boot & baseline behavior (Joshua, Dec 24, 2026 — approved 3:40 AM ET, "yes that's perfect"):** This is the boot/relocation behavior of **M14 Baseline Learning** — not a new feature; M14 carries it.
1. **Baseline window at boot:** on power-up, Sentry alerts on nothing in the "new thing appeared" class while it builds its baseline picture of the environment (networks, devices, normal signal levels). Everything present during the window IS the baseline. Only changes after the baseline closes can alert.
2. **Adaptive close:** the window closes when the environment picture stops changing materially, with a minimum and a maximum duration — slow-beaconing devices must have a chance to be heard into the baseline.
3. **Honest state:** while settling, the device displays that Sentry is settling/learning (e.g. "Sentry is learning the room") — it never pretends full coverage during the window.
4. **Active-attack override:** the window suppresses appearance-class alerts only. Active-attack signatures (jamming, deauth flood, evil-twin of a known network) alert immediately, baseline or not.
5. **Relocation re-baseline:** the same settling runs again when the device arrives somewhere new (wholesale environment change), instead of flooding alerts.
6. **Saved per-place baselines:** known places settle fast from their saved baseline; a brand-new place gets the full window.

**Stationary & mobile postures (Joshua, Dec 24, 2026 — approved 3:41 AM ET, "This all sounds great"):** The always-on Sentry layer runs in one of two postures and **selects between them itself** — there is no user toggle to reach for.
1. **Two postures:** *Stationary* — anchored at a place, full detection coverage judged against that place's baseline. *Mobile* — in motion, judging by persistence instead of appearance.
2. **How it knows:** the anchor is the boot point / last settled place (**M14**'s per-place baselines). With a GPS adapter fitted: distance from the anchor. Without GPS: the RF environment is the motion sensor — wholesale turnover of visible networks/devices means moving; an environment that no longer resembles the anchor means away. Posture changes require **sustained** change (hysteresis) — no flapping at the boundary.
3. **Mobile alert logic:** appearance-class alerts (a new network or device seen) are **suppressed** while mobile — that is scenery, not signal. What stays live while mobile: **persistence signals** — a device that stays with the user across changing scenery (**M17** follower detection, which mobility makes *more* reliable, not less), watchlist hits, Bluetooth pairing attempts against the user, and active attacks (jamming, deauth flood, evil-twin of a known network).
4. **Re-settling:** when the user stops somewhere new and the environment stabilizes, Sentry runs the boot baseline window (see *Boot & baseline behavior* above) and returns to Stationary posture for that place.
5. **Posture indicator:** one small on-screen indicator shows the current posture, so the user always knows how Sentry is judging. The coverage-honesty rule above applies in both postures: degraded coverage is stated, never hidden.

**Professional & community requirements (Joshua, Dec 24, 2026 — approved 3:47 AM ET):** What Sentry owes the security professionals, tech people, and hackers who will actually run this firmware — in Joshua's priority order.
1. **Evidence, not just alerts.** Every Sentry alert captures an **evidence bundle**: the raw advertisements/frames around the event, timestamps, and signal levels. Logs export over USB in standard structured formats, and **M58** signed-log integrity (Ed25519) makes the evidence tamper-evident — an alert must be showable in a client/professional report, not just a pop-up the user once saw. The export mechanism is the platform **Logging & export architecture** (above): the SD-card log store plus the USB companion dashboard, with provenance on every record.
2. **Stack integration** (Joshua: "huge — that should be like second"). Alert forwarding via **MQTT and webhooks** through the companion node, so Sentry feeds the tools professionals already run — Home Assistant, SIEMs, dashboards — instead of being an island.
3. **Corroboration scoring.** An alert corroborated by **two independent channels** (e.g. radio + motion sense, Bluetooth + Wi-Fi) ranks above a single-channel detection. Corroboration is the primary false-alarm control, alongside baselining.
4. **Community definition packs.** Shareable, **signed** signature packs — tracker fingerprints, evil-twin patterns, verdict data (the KARR pack model, generalized) — that the community contributes captures to and loads like antivirus definitions.
5. **The watcher's own privacy — a headline feature for this audience.** Sentry's logs are **local-only** (no cloud), with **configurable retention limits** and a **one-tap wipe**. (The wipe's dashboard home and its press-and-hold confirm live in the **USB companion dashboard — requirements**, point 8, above.)

**DECIDED — NOT FEATURES (Joshua, Dec 24, 2026):** two exclusions, same standing as the Flipper games exclusion — do not re-propose either. (a) A built-in **self-test / sparring drill mode is NOT adopted**. Joshua's reasoning: users can test the device themselves — it turns on and it works; no dedicated self-test feature is needed. (b) **On-device battery math / runtime estimates are NOT adopted**. Joshua's reasoning: the device runs off the user's own battery bank (that's how people keep it mobile), and battery health is read on the bank itself — the device has no battery of its own to do math about, so no on-device runtime estimate is needed.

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

## Dec 24, 2026 — Flipper games exclusion · SES-imagotag stock protocol cut · Navigation revamp

- **Flipper games EXCLUDED (Joshua, Dec 24, 2026, 3:00 AM ET).**
  The 12 game rows from the Flipper parity study — F37–F48 (Snake,
  Doom, Arkanoid, Asteroids, Minesweeper, Tetris, Flappy Bird, 2048,
  Chess, Blackjack, Zombiez, Heap Defence) — are NOT adopted. The
  F-row merge into `PARITY-MATRIX.md` skips F37–F48 entirely.
  Everything else in the study stands: F1–F36, F49, and all 16
  partial-upgrade requirements. (The playable-Game-of-Life
  requirement on M347 is an idle-animation requirement, not a game
  row; it stands.) Decision note also appended to
  `DEVICE-INSPIRATION-NOTES.md`.
- **SES-imagotag stock protocol CUT (Joshua, Dec 24, 2026, ~3:06 AM
  ET).** The stock SES-imagotag 2.4 GHz ESL protocol element (CC2510
  tags) of M446 is cut: too complicated, no public
  implementation-level documentation, and it would need a bench RF
  capture. Scope of the cut is that element only — **M446 survives**
  on TagTinker IR rewrite, the Hanshow/Telink open BLE route, and
  the OpenEPaperLink reflash route. The cut is noted on the M446
  row in `PARITY-MATRIX.md`.
- **Navigation model — category hierarchy (Joshua, Dec 24, 2026,
  3:00 AM ET; refined 3:02 AM ET).** Home = **Blue Team / Red
  Team**; inside each team, **main categories are parent folders**
  and features live inside them. Categories blend Joshua's target
  buckets (seeds: **Keys, Cameras, Routers**) with
  cybersecurity-domain functions (live detection,
  counter-surveillance, attack detection, monitoring, capture).
  Every feature has exactly one canonical home. The taxonomy and
  the complete per-row assignment table (634 matrix rows + 37
  non-game F-rows + 16 requirement lines = 687 lines, zero
  unassigned) live in `repo/docs/NAVIGATION-MODEL.md` ("Dec 24,
  2026 — Category-hierarchy revamp") and
  `repo/docs/NAVIGATION-ASSIGNMENTS.md` Part 2; they supersede the
  flat 28-entry-point presentation of Dec 23 where the two
  conflict. **Entry-point count AMENDED from 28 to 29 category
  entry points** (Blue 9 + Red 8 + Tools 6 + Settings 6) under 3
  home destinations (Blue / Red / Tools) + the Settings gear — the
  +1 is Blue's Threat Watch splitting into Under Attack /
  Counter-Surveillance / Cameras & Recorders while Locate folds
  into Counter-Surveillance. The WEIGHT RULE's tap budgets are
  unchanged: ≤3 taps home → team → category → feature (≤4 for
  flow-steps whose parent Tile is the counted home), ≤24 direct
  Tiles per category, search including upstream names. Tools
  remains a third home destination — flagged for Joshua in the
  model doc. The assignment table also reflects: **M629 CUT**
  under the Dec 24 confidence rule (docs-only, no source) and
  **M630's home CONFIRMED** — Red → Wi-Fi Attacks, Tile (CR-1
  verdict Dec 24, 2026: SURVIVES under the Confidence Rule).
