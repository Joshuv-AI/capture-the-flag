# Functional Test Cases — Capture The Flag (oracle lane)

**Written Dec 23, 2026.** The monkey/sim lane (`tests/host/sim/`) proves the
UI survives being pressed. This doc proves the product gives the *right
answers*: scripted cases with explicit expected results, for every feature
that is working or complete-on-paper per `FEATURE-COMPLETENESS.md` (the 17
complete-on-paper features plus the working UI shell).

**How to read a case.** Each case states an observable expectation — exact
label text, state, or count — and the doc + section it comes from. Two
levels:

- **IMPLEMENTED** — runnable today against the current build / sim harness.
- **SPEC** — the feature is designed but unbuilt; the case is the oracle
  the build must satisfy before the feature may be called working.

Where no doc defines the expected behavior, the case says
**ORACLE GAP: spec silent on X** instead of inventing an expectation. The
gap list at the end is a primary output of this doc — every gap is a
product decision that is currently unmade, and until it is made, that
behavior is untestable in principle, not just untested.

**Not duplicated here:** the ONVIF parser and the ATM data pack already
have executable oracles — `tests/host/census_fuzz.cpp` (unit mode) and
`tools/validate_atm_wall_pack.py` + `tests/host/pack_mutate.py`. Cases
FT-27…FT-30 and FT-25 reference them as the oracle implementations.

---

## A. Boot, home, navigation shell

**FT-01 · Boot splash** — IMPLEMENTED
- Preconditions: device (or sim) powered from cold; `ui_init()` runs.
- Steps: observe the first screen; wait without touching anything.
- Expected: first screen shows the title "CAPTURE / THE FLAG" with the
  subtitle "working title - v0.1 scaffold"; after 1,200 ms the device
  advances to the Home (mode pick) screen automatically, with no input.
- Source: `src/app/ui.cpp` `build_splash()` / `splash_done_cb`;
  SPEC-LOCKED.md, Brand & presentation (boot concept).
- DECIDED (Dec 23, 2026, Lane 6 — gap #17 CLOSED): the text-decode
  boot animation's observable contract is: title glyphs cycle through
  random characters and resolve left-to-right into "CAPTURE / THE
  FLAG"; the **end-state is the fully resolved title + subtitle,
  held complete at 1,200 ms**, at which point the device advances to
  the Home (mode pick) screen with no input — the same 1,200 ms
  advance the placeholder already implements. Any tap after the
  animation starts skips straight to the resolved end-state. No
  unresolved/scrambled glyph may be visible at or after 1,200 ms.
  (Konan default, Joshua can override.)

**FT-02 · Home / mode pick layout** — IMPLEMENTED
- Preconditions: Home screen displayed.
- Steps: read both mode buttons, top to bottom.
- Expected: the top button is Blue and reads "BLUE TEAM" /
  "defense - detect, watch, locate"; the bottom button is Red and reads
  "RED TEAM" / "offense - authorized testing only". Blue is always on
  top (defensive first).
- Source: `src/app/ui.cpp` `build_home()`; SPEC-LOCKED.md, Brand &
  presentation ("Blue Team (top) = defensive").

**FT-03 · Mode pick navigation** — IMPLEMENTED
- Preconditions: Home screen displayed.
- Steps: tap BLUE TEAM; tap Back; tap RED TEAM; tap Back.
- Expected: BLUE TEAM opens the Blue Team grid; Back returns to Home;
  RED TEAM opens the Red Team grid; Back returns to Home. No other
  screens appear in the sequence.
- Source: `src/app/ui.cpp` `go_blue_cb` / `go_red_cb` / `go_home_cb`.

**FT-04 · Sub-screen header pattern** — IMPLEMENTED
- Preconditions: any of Live Feed, ATM Wall, FPV Watch reachable.
- Steps: open each sub-screen; read its header; tap Back.
- Expected: each sub-screen header shows a "Back" button and the screen
  title ("Live Feed", "ATM Malware Wall", "FPV Watch"); Back returns to
  the grid the screen was entered from (Feed → Blue; ATM, FPV → Red).
- Source: `src/app/ui.cpp` `make_header()` and per-screen callbacks.

## B. App grids

**FT-05 · Blue grid contents** — IMPLEMENTED
- Preconditions: Blue Team grid displayed; grid scrolled to top, then to
  bottom.
- Steps: read every tile's name and state label.
- Expected: exactly 12 tiles, in order: Live Feed (working), Baseline
  (planned), CSI Room Sense (planned), Sentry (planned), Locate
  (planned), Spectrum (planned), Watchlist (planned),
  Attack-Against-You (planned), Guided Sweeps (planned), Echo Guard
  (planned), Door Census (planned), Grid-Down (planned).
- Source: `src/app/ui.cpp` `build_blue()`.

**FT-06 · Red grid contents** — IMPLEMENTED
- Preconditions: Red Team grid displayed; board has `BOARD_HAS_FPV_RX`.
- Steps: read the note above the grid and every tile.
- Expected: the note reads "Red actions require hold-to-confirm."; a
  hold-to-confirm demo button labeled "HOLD: demo action (stub)" is
  present above the grid; tiles in order: ATM Wall (working),
  Camera Census (planned), FPV Watch (working), Overwatch (planned),
  Parity tools (planned), Replay Lab (planned).
- Source: `src/app/ui.cpp` `build_red()`.

**FT-07 · Planned tiles are inert and honest** — IMPLEMENTED
- Preconditions: either grid displayed.
- Steps: tap each tile labeled "planned".
- Expected: no navigation, no dialog, no action, no crash — the grid
  stays on screen; every unimplemented tile carries the visible state
  label "planned" (a tile that does nothing says so).
- Source: `src/app/ui.cpp` `make_tile()` (no callback for planned
  tiles); tests/host/sim/TEST-PLAN.md, Tiles sections.

**FT-08 · Grid scrolling** — IMPLEMENTED
- Preconditions: Blue Team grid displayed (12 tiles exceed the visible
  grid height).
- Steps: drag the grid upward until it stops.
- Expected: the grid scrolls vertically and the bottom tile (Grid-Down)
  becomes fully visible and tappable (inert, per FT-07).
- Source: `src/app/ui.cpp` `make_grid()`; tests/host/sim/TEST-PLAN.md
  item I5.

## C. Live Feed (Blue, working)

**FT-09 · Feed initial state** — IMPLEMENTED
- Preconditions: scan core running; no scan results delivered yet.
- Steps: open Live Feed.
- Expected: the count label reads "scanning..." and the list is empty.
- Source: `src/app/ui.cpp` `build_feed()`.

**FT-10 · Feed row format** — IMPLEMENTED
- Preconditions: scan core delivers one result: SSID "HomeNet",
  RSSI −44, channel 6, secured network.
- Steps: open Live Feed; wait for the row; repeat with an open network.
- Expected: the row's text is "HomeNet" on the first line and
  "-44 dBm  ch 6" on the second; for an open network the second line
  ends with "  OPEN". No OPEN marker appears for a secured network.
- Source: `src/app/ui.cpp` `feed_poll_cb` (line format);
  `src/core/scan_core.h` `ScanResult` fields.

**FT-11 · Feed count label counts distinct networks** — IMPLEMENTED
- Preconditions: scan core delivers results for 3 distinct BSSIDs.
- Steps: open Live Feed; let all results arrive.
- Expected: the count label reads "3 networks seen" and the list shows
  exactly 3 rows.
- Source: `src/app/ui.cpp` `feed_poll_cb` (`feed_count` increments only
  for a new BSSID).

**FT-12 · Re-sighting refreshes in place (F-2 fix)** — IMPLEMENTED
- Preconditions: one AP in the feed (row shows −44 dBm).
- Steps: the same BSSID is re-reported with RSSI −61; observe the list.
- Expected: still exactly 1 row for that BSSID; the row's text now
  shows −61 dBm; the count label does not increment.
- Source: `src/app/ui.cpp` FeedRow table comment (Fix F-2,
  docs/STRESS-TESTS.md).

**FT-13 · Feed cap and LRU eviction (F-2 fix)** — IMPLEMENTED
- Preconditions: feed empty.
- Steps: deliver results for 51 distinct BSSIDs, in a known order,
  without re-sighting any.
- Expected: the list never exceeds 50 rows; after the 51st distinct
  BSSID the list holds 50 rows and the least-recently-seen (first
  delivered) BSSID's row is the one evicted.
- Source: `src/app/ui.cpp` `kFeedMaxRows = 50` + FeedRow comment.

**FT-14 · Feed stability under continuous re-reporting** — IMPLEMENTED
- Preconditions: scan core re-reports the same AP set on the real ~8 s
  sweep cadence (sim: accelerated equivalent).
- Steps: leave the feed running for the equivalent of ≥10 minutes of
  device runtime, then navigate away and back.
- Expected: row count stays constant at the distinct-BSSID count; no
  crash; LVGL pool free space shows no downward trend (the Walk-B
  evidence standard: free space flat in a ~3 KB band).
- Source: docs/STRESS-TESTS.md, Finding F-2 and Walk-B results.

**FT-15 · Feed accumulates while off-screen** — IMPLEMENTED
- Preconditions: Live Feed opened once (its poll timer exists); user
  navigates back to the Blue grid.
- Steps: deliver 2 new scan results while the Feed screen is not
  active; reopen Live Feed.
- Expected: both results are present as rows on reopening — the poll
  timer drains the scan queue regardless of which screen is active.
- Source: `src/app/ui.cpp` `build_feed()` (timer created once) and
  `feed_poll_cb` (no active-screen check).
- DECIDED (Dec 23, 2026, Lane 6 — gap #5 CLOSED): **the design
  screens govern.** Screen 8 is the expectation the firmware feed
  must reach; FT-10's SSID/RSSI/channel/OPEN row is the interim
  build state, not the target. The governing feed row is: line 1 =
  display name (SSID, BLE name, or classified device name, e.g.
  "Meta Glasses", "Drone (Remote ID)"); line 2 = last-seen time
  (12-hour) · radio detail (Wi-Fi: "ch <n> · <security label>",
  where the security label is OPEN / WEP / WPA / WPA2 / WPA3 as
  detected; BLE: "BLE · <signature match | randomized MAC | service
  summary>"; sub-GHz/adapter detections: band + classification
  note); a badge — KNOWN (in the current place's baseline or seen
  before today), NEW (first sighting ever), or ALERT (watchlist hit
  or alert-class classification); right-aligned RSSI in dBm. Rows
  sort newest-first by last-seen time. The count label counts
  distinct devices across all radios.
- DECIDED (Dec 23, 2026, Lane 6 — feed-row tap, part of gap #5):
  tapping a feed row opens the tap-a-device detail view (screen 4)
  for that device. Until the detail view is built, the interim
  behavior is: the tap is inert (no navigation, no dialog) — a
  known build gap tracked in FEATURE-COMPLETENESS row 6, not a
  spec choice.

## D. Hold-to-confirm (Red safety mechanism, working)

**FT-16 · Partial hold does not fire** — IMPLEMENTED
- Preconditions: Red Team screen; demo hold button visible.
- Steps: press and hold the button for ~600 ms of its 1,200 ms hold
  time; release.
- Expected: the progress bar fills to roughly half; the action never
  fires; no confirmation dialog appears.
- Source: `src/app/hold_confirm.cpp` (fires only at `elapsed >=
  hold_ms`); tests/host/sim/TEST-PLAN.md item I1.

**FT-17 · Release drains at twice the fill rate** — IMPLEMENTED
- Preconditions: Red Team screen.
- Steps: hold ~600 ms (bar ≈50%); release; time the drain.
- Expected: the bar returns to 0 in about half the time it took to
  fill (~300 ms); the action never fires.
- Source: `src/app/hold_confirm.cpp` `tick_cb` (drain step =
  `kStepMs * 2`, "drains faster than it fills"); sim TEST-PLAN I2.

**FT-18 · Full hold fires exactly once, and the stub says so** —
IMPLEMENTED
- Preconditions: Red Team screen.
- Steps: press and hold continuously for the full 1,200 ms; keep
  holding for a further second.
- Expected: at 1,200 ms the action fires exactly once: a dialog titled
  "Hold confirmed" appears with the body "Red action stub - nothing
  executed." Continued holding does not fire it again.
- Source: `src/app/ui.cpp` `red_demo_confirmed()`;
  `src/app/hold_confirm.cpp` (`fired` latch); sim TEST-PLAN I3.

**FT-19 · Re-arm after full drain** — IMPLEMENTED
- Preconditions: FT-18 completed; dialog dismissed.
- Steps: release the button and wait for the bar to reach 0; then hold
  the full 1,200 ms again.
- Expected: the second full hold fires the confirmation dialog a
  second time — the mechanism re-arms only once the bar has fully
  drained.
- Source: `src/app/hold_confirm.cpp` (`fired` resets when
  `!pressing && elapsed == 0`); sim TEST-PLAN I4.

**FT-20 · Press-lost behaves as release** — IMPLEMENTED
- Preconditions: Red Team screen.
- Steps: press the hold button, then slide the finger off the button
  mid-hold (press lost) before 1,200 ms.
- Expected: filling stops, the bar drains, and the action never fires
  — identical outcome to a normal release.
- Source: `src/app/hold_confirm.cpp` `event_cb` (LV_EVENT_PRESS_LOST
  handled with LV_EVENT_RELEASED).

## E. ATM Malware Wall (Red, working v1)

**FT-21 · Wall header counts** — IMPLEMENTED
- Preconditions: Red Team grid displayed.
- Steps: tap ATM Wall; read the subtitle under the header.
- Expected: the subtitle reads "145 sample indicators - 18 families -
  intel only".
- Source: `src/app/ui.cpp` `build_atm()`;
  `src/features/atm_wall.cpp` (`kAtmWallSampleRecords = 145`);
  docs/ATM-MALWARE-WALL.md §4.

**FT-22 · Family list rows** — IMPLEMENTED
- Preconditions: ATM Wall screen open.
- Steps: read the list rows.
- Expected: one row per family (18 rows); each row shows the family
  name on the first line and "<first-seen year>  <tag>" on the second
  (e.g. "Ploutus" / "2013  jackpot,dispense" per the pack's tag
  string).
- Source: `src/app/ui.cpp` `build_atm()` row format;
  docs/ATM-MALWARE-WALL.md §4 (list shows name, first-seen year,
  behavior tag).

**FT-23 · Family profile** — IMPLEMENTED
- Preconditions: ATM Wall screen open.
- Steps: tap any family row; read the dialog; close it.
- Expected: a dialog titled with the family name appears; its body
  begins "First seen <full ISO date> - <tag>", followed by a blank
  line and the family's plain-language summary; closing returns to the
  list with scroll position intact.
- Source: `src/app/ui.cpp` `atm_family_cb`.

**FT-24 · All-18 family oracle table** — IMPLEMENTED
- Preconditions: data pack `data/atm_malware_wall.json` as shipped.
- Steps: for each row of the table below, open that family's profile
  and compare name, first-seen date, and tags.
- Expected: every family matches this table exactly — this table *is*
  the oracle, generated from the shipped pack:

  | Family | First seen | Tags |
  |---|---|---|
  | Ploutus | 2013-08-28 | jackpot, dispense |
  | Tyupkin | 2014-04-09 | jackpot, dispense |
  | Skimer | 2009-03-21 | card-data, skimming |
  | GreenDispenser | 2015-06-04 | jackpot, dispense, wiper |
  | Alice | 2014-11-25 | jackpot, dispense |
  | Cutlet | 2016-08-04 | jackpot, dispense |
  | ATMii | 2017-04-12 | jackpot, dispense |
  | ATMripper | 2016-08-26 | jackpot, card-data |
  | ATMSpitter | 2016-08-02 | jackpot, dispense |
  | ATMitch | 2016-06-27 | jackpot, remote |
  | Atmosphere | 2017-03-14 | jackpot, dispense |
  | WinPot | 2018-03-16 | dispense-ui, jackpot |
  | DispCash | 2017-03-02 | dispense, jackpot |
  | Prilex | 2016-02-11 | card-data, pos |
  | Suceful | 2015-09-11 | card-data, jackpot |
  | Ligsterac | 2009-03-18 | card-data |
  | NeoPocket | 2014-04-29 | card-data |
  | FiXS | 2023-02-11 | jackpot, dispense |

- Source: `data/atm_malware_wall.json` (pack v1, 18 families).

**FT-25 · Pack contract (oracle implementation referenced, not
duplicated)** — IMPLEMENTED
- Preconditions: maintainer environment.
- Steps: run `tools/validate_atm_wall_pack.py` on the shipped pack;
  then run `tests/host/pack_mutate.py`.
- Expected: the validator passes the real pack ("OK: 18 families,
  pack v1") — it asserts pack id "atm-malware-wall", ≥10 families,
  per-family keys (name, variants, first_seen, summary, tags), name a
  non-empty string, summary a string of ≥40 chars, first_seen a full
  ISO date, tags within the allowed set, and no duplicate names. All
  60 seeded mutations per run are rejected (exit 1/2), none accepted,
  none crash or time out.
- Source: `tools/validate_atm_wall_pack.py`;
  `tests/host/pack_mutate.py`; docs/STRESS-TESTS.md Runs 1–2.

**FT-26 · Intel only — no executable content** — IMPLEMENTED
- Preconditions: shipped pack + firmware build.
- Steps: inspect the pack and the on-device family table.
- Expected: neither contains malware samples or code; sample SHA256
  values appear only as recognition indicators in the full pack; the
  pack's posture field states the no-samples position (the validator
  asserts it).
- Source: docs/ATM-MALWARE-WALL.md, "What it is not";
  `tools/validate_atm_wall_pack.py` posture assertion.
- DECIDED (Dec 23, 2026, Lane 6 — gap #6 CLOSED): **the doc
  governs** — ATM-MALWARE-WALL.md's profile contents win over the
  shipped build. The family profile dialog shows, in order: family
  name (title), "First seen <full ISO date> - <tag>", the variants
  list from the pack ("Variants: <count> — <variant names as listed
  in the pack>"), a blank line, then the plain-language summary.
  FT-23's expected text is amended accordingly; the build must add
  the variants line.
- DECIDED (Dec 23, 2026, Lane 6 — list sort, part of gap #6): the
  family list sorts by **first-seen date ascending (oldest first),
  ties broken by family name A–Z**. Pack order is not the display
  order. (Konan default, Joshua can override.)

## F. Camera Census — discovery core (parser built + host-tested)

**FT-27 · Probe construction (oracle referenced)** — IMPLEMENTED
- Preconditions: host test environment.
- Steps: run `tests/host/census_fuzz.cpp` in unit mode.
- Expected: UNIT OK — the built WS-Discovery Probe carries the ONVIF
  NetworkVideoTransmitter type and the caller-supplied urn:uuid
  message ID. The unit suite is the oracle implementation for this
  behavior; this case references it rather than restating its
  assertions.
- Source: `src/features/camera_census.h` `build_onvif_probe`;
  docs/CAMERA-CENSUS.md, Implementation state.

**FT-28 · Parser extraction (oracle referenced)** — IMPLEMENTED
- Preconditions: host test environment.
- Steps: run the unit suite against its representative ProbeMatches
  document.
- Expected: the parser returns true and extracts the device service
  URL into `xaddr` and the name / hardware / location scopes into
  their fields, exactly as the unit suite asserts (its known-good
  document yields xaddr "http://192.168.1.64/onvif/device_service",
  name "My Cam", hardware "IPC-HDW", location "porch").
- Source: `src/features/camera_census.h` `parse_onvif_response`;
  `tests/host/census_fuzz.cpp` unit mode.

**FT-29 · Parser rejection** — IMPLEMENTED
- Preconditions: host test environment.
- Steps: feed the parser XML that carries no XAddrs element (e.g. a
  non-device SOAP message).
- Expected: `parse_onvif_response` returns false and produces no
  device record — a message without a service address is not a
  usable device announcement.
- Source: `src/features/camera_census.h` (documented contract).

**FT-30 · Parser robustness (oracle referenced)** — IMPLEMENTED
- Preconditions: host test environment, ASan/UBSan build.
- Steps: run the fuzz lane (`census_fuzz` fuzz mode fed by
  `tests/host/gen_fuzz.py`): every truncation of the known-good
  document, plus seeded mutations (span deletions, token insertions,
  byte flips, entity/CDATA fragments).
- Expected: zero crashes across the batch — a crash *is* the finding.
  (Runs 1–2 standard: 300–600 cases per round, 0 crashes.)
- Source: `tests/host/census_fuzz.cpp`, `tests/host/gen_fuzz.py`;
  docs/STRESS-TESTS.md Runs 1–2.

**FT-31 · Census output record** — SPEC
- Preconditions: device joined to a LAN with at least one ONVIF
  camera; census run from the Camera Census screen.
- Steps: run a census; open each discovered camera's record.
- Expected: each camera's record carries IP/MAC, make, model,
  hardware ID, firmware (where the device reports it), ONVIF service
  URL, stream paths, and whether the stream demands auth.
- Source: docs/CAMERA-CENSUS.md §1 (Census output list).
- DECIDED (Dec 23, 2026, Lane 6 — gap #12 CLOSED): **collection
  window** = 10 s total: WS-Discovery probes are sent at t = 0, 1,
  and 2 s; responses are collected until t = 10 s, when the list is
  final for the run. If a *new* device (dedupe key not yet seen)
  answers in the final 2 s, the window extends once by 5 s (15 s
  hard cap). **Dedupe key** = MAC address; if no MAC is obtainable,
  the ONVIF endpoint reference UUID. A camera answering twice, or on
  two interfaces with the same MAC, is ONE record carrying every
  observed IP. **Stream paths** are discovered only by asking the
  device: ONVIF GetStreamUri per reported media profile, plus an
  RTSP OPTIONS probe of the returned URI. Paths are listed exactly
  as the device reports them; a path the device does not report is
  never guessed or shown. "Found them all" therefore means: every
  device that answered a standard probe inside the window, deduped
  by the key above. (Konan default, Joshua can override.)

## G. Camera Posture & Blind Spot Test (designed; engine unbuilt)

**FT-32 · Posture check set** — SPEC
- Preconditions: a camera in the user's confirmed inventory.
- Steps: run the Posture Check on it; read the results.
- Expected: exactly these checks are run and each is reported in
  plain language: unauthenticated RTSP, ONVIF anonymous access,
  default/unchanged credentials, stale firmware vs. the definition
  pack, UPnP exposure, cloud-relay (P2P) enabled.
- Source: docs/CAMERA-CENSUS.md §2.

**FT-33 · Clock-skew flag** — SPEC
- Preconditions: inventoried camera whose clock is offset from the
  device clock by more than ~60 s.
- Steps: run the Posture Check.
- Expected: a clock-skew finding is reported for that camera (the
  source threshold is written "~60 s" — quoted as written).
- Source: docs/CAMERA-CENSUS.md §2, planned additions (Dec 23, 2026).

**FT-34 · Unauthenticated device-info exposure** — SPEC
- Preconditions: inventoried camera that answers ONVIF
  GetDeviceInformation without credentials.
- Steps: run the Posture Check.
- Expected: an information-disclosure finding is reported, naming
  what was exposed (make/model/firmware/serial class of data).
- Source: docs/CAMERA-CENSUS.md §2, planned additions.

**FT-35 · Credentials tried exactly once** — SPEC
- Preconditions: inventoried camera; posture credential check armed;
  attempt counting observable (camera log or network capture).
- Steps: run the default-credential check with the built-in list.
- Expected: each credential on the list is attempted exactly once
  against that camera — no retries, no expansion beyond the built-in
  list, no dictionary behavior; the check cannot lock the owner out
  of their own camera.
- Source: docs/CAMERA-CENSUS.md §2, credentials-tried-once rule.

**FT-36 · Credential checks are gated** — SPEC
- Preconditions: a discovered camera NOT in the confirmed inventory.
- Steps: attempt to reach the credential check for it.
- Expected: the credential check is unreachable for a
  non-inventoried camera; for an inventoried one it sits behind
  hold-to-confirm, like every Red action.
- Source: docs/CAMERA-CENSUS.md §2 and Boundaries section.

**FT-37 · Blind Spot Test outputs** — SPEC
- Preconditions: user's own Wi-Fi camera, inventoried; test run
  behind hold-to-confirm with Overwatch logging.
- Steps: run the Blind Spot Test; read the result.
- Expected: the result states all three outputs: seconds of
  blindness, the local-buffer verdict (kept recording locally, or
  not), and the alert verdict (the camera/platform alerted, or not).
- Source: docs/CAMERA-CENSUS.md §3.
- DECIDED (Dec 23, 2026, Lane 6 — gap #1 CLOSED): the A–F rubric is
  defined in docs/CAMERA-CENSUS.md, "Posture grade rubric". Testable
  form: assign each FAIL a severity (Critical: unauthenticated RTSP,
  default credentials accepted, ONVIF anonymous access · Major: UPnP
  exposure, unauthenticated device-info exposure, firmware ≥2
  versions behind · Minor: firmware exactly 1 behind, clock skew
  > 60 s, P2P relay enabled); with C/J/N the counts — F if C ≥ 2, or
  C = 1 and J ≥ 1, or J ≥ 3; D if C = 1 or J = 2; C if J = 1 or
  N ≥ 3; B if N = 1–2; A if C = J = N = 0. A NOT CHECKED Critical
  check caps the grade at B, shown "(partial — N checks not run)".
  Screen 19's example (2 Critical FAILs) grades F under this rubric,
  matching the design record.
- DECIDED (Dec 23, 2026, Lane 6 — gap #14 CLOSED): "brief" = a
  **10-second** link drop, counted from the deauth burst to link
  restoration, timed and logged by Overwatch. (Konan default,
  Joshua can override.) The results presentation is the posture
  screen pattern (screen 19 layout): a result screen titled "Blind
  Spot Test" showing exactly the three outputs as verdict rows —
  "Blind for <N> seconds", the local-buffer verdict ("Kept
  recording locally" / "Did not record locally"), and the alert
  verdict ("Alert sent" / "No alert") — plus the camera name/IP
  header. No grade is computed from the Blind Spot Test.

## H. FPV Watch (Red, working — bench verification owed)

**FT-38 · Board gating** — IMPLEMENTED
- Preconditions: two builds — one with `BOARD_HAS_FPV_RX` set, one
  without.
- Steps: open the Red grid in each.
- Expected: the FPV Watch tile appears only in the build with the
  module flag; the tile hides on boards without the receiver.
- Source: docs/FPV-WATCH.md, Hardware reality (capability flag);
  `src/app/ui.cpp` `build_red()` (`#if BOARD_HAS_FPV_RX`).

**FT-39 · Sweep startup states** — IMPLEMENTED
- Preconditions: FPV module fitted (or sim stubs); no sweep completed
  yet.
- Steps: open FPV Watch; observe the status label before the first
  sweep completes.
- Expected: the status first reads "starting sweep..."; while the
  first sweep is incomplete it reads "sweeping 5.8 GHz grid...".
- Source: `src/app/ui.cpp` `build_fpv()` / `fpv_poll_cb`.

**FT-40 · Zero-lock state** — IMPLEMENTED
- Preconditions: a full sweep has completed with no locks.
- Steps: read the FPV screen.
- Expected: status reads "no FPV video found - still sweeping"; the
  RSSI bar is at 0; the lock list is empty.
- Source: `src/app/ui.cpp` `fpv_poll_cb` (n == 0 branch).

**FT-41 · Lock header and trend words** — IMPLEMENTED
- Preconditions: a sweep returns locks; the strongest is E4,
  5665 MHz, RSSI 72%.
- Steps: read the status line and bar for three trend values of the
  strongest lock: trend +5, trend 0, trend −5.
- Expected: header reads "LOCK E4 5665 MHz - approaching" for
  trend > 3, "- steady" for −3…+3, "- leaving" for trend < −3; the
  bar shows 72 (the strongest lock's RSSI %) in all three.
- Source: `src/app/ui.cpp` `fpv_poll_cb` (trend thresholds ±3).

**FT-42 · Lock list rows** — IMPLEMENTED
- Preconditions: a sweep returns 3 locks of differing strength.
- Steps: read the lock list.
- Expected: one row per lock, strongest first, each formatted
  "<band><index>  <freq> MHz  <rssi>%" (e.g. "E4  5665 MHz  72%");
  with more than 8 locks the list shows at most 8.
- Source: `src/app/ui.cpp` `fpv_poll_cb` (snapshot capped at 8,
  strongest-first per `fpv_watch_snapshot` contract in
  `src/features/fpv_watch.h`).

**FT-43 · Channel grid table** — IMPLEMENTED
- Preconditions: host or code-level check of the driver table.
- Steps: enumerate `kFpvChannels`.
- Expected: exactly 40 channels — bands A, B, E, F, R × 8 — spanning
  5645–5945 MHz, each frequency matching the standard VTX grid
  (e.g. A1 5865, E4 5645, E8 5945).
- Source: `src/features/fpv_watch.cpp` `kFpvChannels`;
  docs/FPV-WATCH.md (40-channel grid).

**FT-44 · Sweep cadence** — SPEC
- Preconditions: module fitted on the bench (or driver timing
  harness); sweep running.
- Steps: time one full pass over the 40-channel grid.
- Expected: a full sweep completes in ~1.3 s (30 ms dwell per
  channel), plus a short inter-sweep gap.
- Source: docs/FPV-WATCH.md, What the A3 gets right (sweep cadence).
  Bench verification is owed and labeled as such in the source doc.

**FT-45 · Tier-1 lock alert** — SPEC
- Preconditions: a VTX transmitting on a grid channel within range.
- Steps: let the signal hold for a full second; observe.
- Expected: at the 1-second hold the lock escalates to Tier 1 —
  tone + flash + a feed card stating band/channel, frequency, RSSI,
  and the classification "FPV video". A transient lock shorter than
  a full second stays Tier 0 (log only, no tone).
- Source: docs/FPV-WATCH.md, Real-time UX §1 (three alert tiers).
  Note: the current firmware screen shows the lock list (FT-41/42);
  the tone/flash/feed-card path is specified here as the build
  oracle.

**FT-46 · Leaving stops the sweep** — IMPLEMENTED
- Preconditions: FPV Watch open and sweeping.
- Steps: tap Back to the Red grid; re-enter FPV Watch.
- Expected: leaving stops the sweep task; re-entering restarts it
  (start is idempotent — no duplicate task, no error state).
- Source: `src/app/ui.cpp` `go_fpv_cb` / `go_red_stop_fpv_cb`;
  `src/features/fpv_watch.h` ("Start is idempotent").

**FT-47 · No invented distance** — IMPLEMENTED
- Preconditions: FPV Watch showing a lock.
- Steps: read every field on the screen.
- Expected: the screen shows RSSI and trend only — no distance
  estimate (meters/miles) appears anywhere.
- Source: docs/FPV-WATCH.md, Hardware reality ("The UI shows RSSI
  and trend, never an invented distance").
- DECIDED (Dec 23, 2026, Lane 6 — gap #7 CLOSED, off-grid path):
  after each on-grid sweep, the receiver samples 8 off-grid midpoint
  frequencies (one between each pair of adjacent grid channels in
  the active band, rotating bands per sweep). Energy at a midpoint
  above the lock threshold with no on-grid lock within ±10 MHz in
  the same sweep is an **off-grid event**: it appears in the lock
  list and in the feed as a row whose classification field reads
  exactly "AV sender / unknown video", with frequency and RSSI; it
  follows the same Tier 0/1 rules as a grid lock. That row and label
  are the observable UI path for the §2 verdict.
- DECIDED (Dec 23, 2026, Lane 6 — gap #7 CLOSED, Tier-2 cadence):
  Tier 2 engages when the strongest lock's RSSI rises across 3
  consecutive sweeps (per-sweep trend > +3, the FT-41 threshold).
  In Tier 2 the device beeps at an interval set by the strongest
  lock's RSSI %: < 60% → every 2 s; 60–74% → every 1 s; 75–89% →
  every 0.5 s; ≥ 90% → continuous tone. De-escalation is symmetric:
  after 2 consecutive falling sweeps (trend < −3) the interval
  steps back down one band per 2 sweeps; when RSSI falls below the
  lock threshold the lock returns to Tier 0 (log only). (Konan
  default, Joshua can override.)
- DECIDED (Dec 23, 2026, Lane 6 — gap #7 CLOSED, proximity view):
  tapping a lock row opens the proximity view, which is a distinct
  full screen containing ONLY: the lock's band/channel + frequency,
  a giant RSSI % number, a full-width RSSI bar, and the trend word
  ("approaching" / "steady" / "leaving", FT-41 thresholds) — no
  lock list, no other locks, no other controls except Back. It
  refreshes every sweep (~1.3 s). That minimal content set is
  exactly how it differs observably from the main FPV screen. (The
  RSSI %-from-analog conversion remains uncalibrated until the owed
  bench pass; the view's *behavior* is now fully specified.)

## I. Baseline Learning — "Know Your Normal" (Blue, designed)

**FT-48 · Change-only reporting** — SPEC
- Preconditions: a place with a completed baseline; the environment
  unchanged since.
- Steps: run the device at the baselined place; then introduce each
  change in turn: a new device that persists, a baselined device
  removed, a baselined device appearing at an unusual hour.
- Expected: while nothing changes, no change reports are produced
  (the device does not re-report the raw environment); each
  introduced change is reported as its type — new persistent device,
  missing device, wrong-hour device.
- Source: docs/CURATED-FEATURES.md, Blue #1 (Baseline Learning).

**FT-49 · New door device is its own alert category** — SPEC
- Preconditions: baselined place; a smart-lock-class device appears
  that was not in the baseline.
- Steps: let the device be detected.
- Expected: a Blue alert of the door category is raised for the new
  door device, distinct from a generic new-device change.
- Source: docs/DOOR-CENSUS.md ("a *new* door device appearing at a
  place is a Blue alert category of its own").
- DECIDED (Dec 23, 2026, Lane 6 — gap #9 CLOSED): **learning
  period** = 7 days AND at least 20 scan sessions at that place,
  whichever completes later; until both are met the place shows
  "learning" and produces no change reports. **Persistent** = a
  device seen in ≥ 3 separate sessions on ≥ 2 different days.
  **Missing** = a baselined (persistent) device absent from 3
  consecutive sessions at the place spanning ≥ 24 h. **Wrong-hour**
  = a baselined device appearing in an hour block (00–23) in which
  it was present in fewer than 1 in 20 baseline sessions. Baselines
  are **per-place**: each place has its own baseline, learning
  state, and thresholds above. Management surface: the Baseline
  screen lists places; per place it offers Train/Extend learning
  (adds sessions without resetting) and Reset baseline
  (hold-to-confirm; clears that place only). (Konan defaults,
  Joshua can override.)

## J. CSI Room Sense (Blue, designed)

**FT-50 · Presence/motion only — never vitals** — SPEC
- Preconditions: CSI Room Sense running in an empty room; then a
  person enters and walks.
- Steps: read the screen in both states.
- Expected: the screen reports presence/motion on its three-step
  scale — STILL / WALKING / ACTIVE — with presence timing (e.g.
  "presence started <time>"); at no point does it display a heart
  rate, breathing rate, or pose — those claims are cut by design.
- Source: docs/screens screen 10 (CSI Room Sense design record);
  docs/CURATED-FEATURES.md Blue #2 and CUT list (CSI vitals/pose
  claims cut).
- DECIDED (Dec 23, 2026, Lane 6 — gap #15 CLOSED): the motion
  level is a disturbance index 0–100: the normalized CSI amplitude
  variance over a rolling 1 s window, scaled against the room's
  calibration (a 30 s empty-room calibration runs on first enable
  per room and sets the noise floor). **STILL < 10 · WALKING
  10–45 · ACTIVE > 45.** A state change requires the new band to
  hold for 5 s (hysteresis) before the display switches. Room
  assignment: CSI Room Sense binds to the AP the device is
  associated with; the room is the user-named place for that AP,
  one room per associated AP — switching APs switches rooms.
  Thresholds are Konan defaults pending the owed bench calibration
  (Joshua can override); the bands and hysteresis are the testable
  contract.

## K. Sentry Mode + Watchlist (Blue, designed)

**FT-51 · Sentry sighting log** — SPEC
- Preconditions: Sentry Mode armed at a fixed post; devices pass
  through range over a sentry period.
- Steps: after the period, read the sentry log.
- Expected: every sighting is in the log with a timestamp; the radio
  duty-cycled between scans (it did not transmit/listen
  continuously) while no sighting was missed that a continuous scan
  of the same period would have caught at the same post.
- Source: docs/CURATED-FEATURES.md, Blue #3 (Sentry Mode +
  Watchlist).

**FT-52 · Watchlist hit alerts** — SPEC
- Preconditions: a persistent fingerprint (e.g. a body-cam's static
  ID) starred on the watchlist; the device out of range.
- Steps: bring the starred device into range (Sentry running or
  normal scanning).
- Expected: an instant alert fires on the reappearance, identifying
  the starred fingerprint.
- Source: docs/CURATED-FEATURES.md, Blue #3; docs/SPEC-LOCKED.md,
  Original features #3.

**FT-53 · Trusted devices never alert** — SPEC
- Preconditions: the user's own phone (and car/tags) marked
  trusted/owned on the ignore list; watchlist and follower detection
  active.
- Steps: let the trusted devices appear, disappear, and reappear
  across places and times, including alongside a starred fingerprint.
- Expected: no watchlist alert and no follower flag is ever raised
  for a trusted-listed fingerprint; alerts for the starred
  fingerprint still fire (FT-52).
- Source: docs/CURATED-FEATURES.md, Blue #3 — trusted-device ignore
  list requirement (Dec 23, 2026).

**FT-54 · Follower flag** — SPEC
- Preconditions: follower detection active; the same unstarred
  persistent fingerprint is observed at multiple distinct places at
  different times, shadowing the user's movements.
- Steps: complete the multi-place pattern; read the flags.
- Expected: the fingerprint is flagged as a possible follower —
  the same fingerprint surfacing across multiple places/times is
  the flag condition.
- Source: docs/CURATED-FEATURES.md, Blue #3.
- DECIDED (Dec 23, 2026, Lane 6 — gap #8 CLOSED): **duty cycle** =
  the design record's own number (screen 9): Sentry wakes **every
  2 minutes** and scans for 10 s (full Wi-Fi sweep + BLE scan),
  screen off and radio asleep between wakes; WAKE NOW forces an
  immediate scan. The Sentry screen shows the live battery estimate
  in hours of watching, as screen 9 draws it. **Follower flag** =
  the design record's own pattern (screen 13): the same unstarred
  persistent fingerprint sighted at **≥ 3 distinct places within
  24 h** — "three places, one day". **Watchlist-hit alert modality**
  = both: tone + screen wake to the full alert screen (screen 13
  pattern, with LOCATE IT and SEE HISTORY actions); in Sentry sleep
  the hit wakes the device to that same screen. **Star action
  home** = the tap-a-device detail view (screen 4), a star toggle
  on the device's header; the Watchlist screen lists starred
  fingerprints and can unstar them. Trusted-listed fingerprints
  never alert and never count toward a follower flag (FT-53).

## L. Locate Mode (Blue, designed)

**FT-55 · RSSI homing with rising beep rate** — SPEC
- Preconditions: a detectable target (tracker/camera) selected for
  locating; operator free to walk.
- Steps: open Locate Mode on the target; walk toward it, then away.
- Expected: a full-screen RSSI homing meter is shown; the beep rate
  rises as RSSI climbs (approaching) and falls as RSSI drops
  (retreating), continuously enough to walk straight to the target.
- Source: docs/CURATED-FEATURES.md, Blue #4;
  docs/SPEC-LOCKED.md, Original features #2.

**FT-56 · RING IT** — SPEC
- Preconditions: a found tracker of a type that supports
  play-sound, selected in Locate Mode.
- Steps: invoke RING IT.
- Expected: the tracker itself plays its sound (the command makes
  the *found tracker* ring, not the device).
- Source: docs/CURATED-FEATURES.md, inspired list (SquachWatch
  uniques: "RING IT inside Locate Mode").
- DECIDED (Dec 23, 2026, Lane 6 — gap #10 CLOSED): **beep-rate
  mapping** (stepwise, evaluated on the latest RSSI reading):
  ≥ −50 dBm → 8 beeps/s; −55 → 6/s; −60 → 4/s; −65 → 3/s; −70 →
  2/s; −75 → 1.5/s; −80 → 1/s; −85 → 1 per 1.5 s; −90 → 1 per 2 s;
  below −90 → 1 per 3 s (floor, while any advertisement is heard
  at all). **RING IT scope**: shown only for ecosystems whose
  play-sound command the device can issue — Apple FindMy
  accessories (AirTag and FindMy-network trackers) and Tile.
  For every other tracker type the RING IT control is absent (not
  greyed, not stubbed). **Target goes silent**: after 30 s with no
  advertisement from the target, beeping stops and the screen shows
  "Signal lost — last seen <time>, last RSSI <value>"; homing
  resumes automatically on the next sighting, with no user action.
  (Konan defaults, Joshua can override.)

## M. Spectrum View (Blue, designed)

**FT-57 · Spectrum display contents** — SPEC
- Preconditions: Spectrum View open in an environment with Wi-Fi
  networks on channels 1, 6, and 11, including the user's own
  network on channel 6, plus active BLE devices.
- Steps: read the screen.
- Expected: a live 2.4 GHz channel waterfall is displayed with
  channel markers; the user's own network's channel is marked as
  theirs ("CH 6 · YOUR WI-FI" in the design record); a BLE activity
  strip runs alongside; a summary line counts the networks and BLE
  devices seen (design record form: "23 networks · 41 BLE
  devices").
- Source: docs/CURATED-FEATURES.md, Blue #7; docs/screens screen 11
  (Spectrum View design record).
- DECIDED (Dec 23, 2026, Lane 6 — gap #16 CLOSED): **refresh** =
  the waterfall redraws once per completed channel sweep, at most
  every 2 s. **RSSI-to-color scale** (per channel, strongest AP on
  that channel): ≥ −50 dBm bright; −51…−70 mid; −71…−85 dim;
  < −85 or none = floor/background. The user's own network's
  channel is drawn in the accent color with the "YOUR WI-FI"
  marker, as screen 11 shows. **Count semantics**: the summary line
  counts **unique devices** — distinct BSSIDs for networks,
  distinct BLE addresses for BLE devices — seen within the last
  60 s, in screen 11's form ("<N> networks · <M> BLE devices").
  Sightings of the same device never double-count. (Konan
  defaults, Joshua can override.)

## N. Replay Watch — Echo Guard (Blue countermeasure, designed)

**FT-58 · Static-frame replay at wrong geometry/time** — SPEC
- Preconditions: a legitimate static-code signal (e.g. the user's
  fob) fingerprinted at a place; Replay Watch active.
- Steps: retransmit a bit-identical copy of that frame at a time or
  from an RSSI/bearing geometry that does not match the owner's
  pattern.
- Expected: the retransmission is flagged as a replay.
- Source: docs/ECHO-GUARD.md §3.

**FT-59 · Same frame twice inside the window** — SPEC
- Preconditions: a legitimate device that transmits a given frame
  once per event, fingerprinted; Replay Watch active.
- Steps: cause the identical frame to arrive twice inside the
  window where the legitimate device transmits once.
- Expected: the second arrival is flagged as a replay.
- Source: docs/ECHO-GUARD.md §3.

**FT-60 · Verdict carries the plain-language fix** — SPEC
- Preconditions: a replay flagged per FT-58 or FT-59.
- Steps: read the verdict.
- Expected: the verdict states the fix in plain language — for a
  static-code device, that it uses static codes and should be
  replaced with rolling-code; for an unauthenticated beacon, what
  that means. A bare "replay detected" with no fix does not pass.
- Source: docs/ECHO-GUARD.md §3 ("Verdicts come with the fix in
  plain language").
- DECIDED (Dec 23, 2026, Lane 6 — gap #11 CLOSED): **window
  (FT-59)** = 60 s: the identical frame arriving twice within 60 s
  from a device enrolled as once-per-event flags the second arrival.
  **Geometry tolerance (FT-58)**: an arrival mismatches its owner
  when its RSSI is ≥ 15 dB below OR ≥ 15 dB above the enrolled
  median RSSI for that signal at that place, or when it arrives in
  an hour block where the enrolled signal was active in fewer than
  1 in 20 enrolled observations (the baseline wrong-hour rule).
  Either mismatch + bit-identical frame = replay flag (screen 25's
  "RSSI weak · street side" vs. "RSSI strong · driveway side" is
  this rule in words). **Enrollment flow**: from the device detail
  view or the Echo Guard hub, "Enroll this signal" starts capture;
  the user triggers the legitimate device; enrollment completes
  after 3 captures of the identical frame, recording frame hash,
  median RSSI, place, and active hours. Fewer than 3 matching
  captures = not enrolled, stated on screen. (Konan defaults,
  Joshua can override.)

## O. Outage Sentinel — Grid-Down (Blue, designed)

**FT-61 · Mass collapse inside 60 s raises an event** — SPEC
- Preconditions: a fixed post with a learned infrastructure
  baseline (neighborhood APs and persistent beacons); grid power
  then fails for the surrounding block.
- Steps: let the baseline infrastructure vanish en masse inside a
  60-second window; read the Sentinel.
- Expected: an outage event is created, timestamped, with the
  collapse order of the infrastructure recorded.
- Source: docs/GRID-DOWN.md §1.

**FT-62 · Single dropout / single reboot does not trigger** — SPEC
- Preconditions: same baseline as FT-61.
- Steps: (a) drop one baseline AP permanently; (b) separately,
  reboot one router (gone ~1 minute, then back).
- Expected: neither produces an outage event — the detector is
  trend-confirmed and rides out a single router reboot.
- Source: docs/GRID-DOWN.md §1 ("Individual APs blink out
  constantly"; "thresholded and trend-confirmed (rides out a
  single router reboot)").

**FT-63 · Recovery order is logged** — SPEC
- Preconditions: an outage event per FT-61 in progress.
- Steps: let power return block by block; read the event.
- Expected: the same event records the recovery order — which
  infrastructure came back, in what sequence.
- Source: docs/GRID-DOWN.md §1.

**FT-64 · Alert paths** — SPEC
- Preconditions: an outage event per FT-61; a second unit paired
  over the LoRa mesh (adapter fitted).
- Steps: observe the local unit and the paired unit.
- Expected: the event alerts locally (screen/tone) and is relayed
  over LoRa to the paired unit.
- Source: docs/GRID-DOWN.md §1 (alert path).
- DECIDED (Dec 23, 2026, Lane 6 — gap #4 CLOSED): **infrastructure**
  = the place baseline's persistent devices (FT-48's persistence
  rule) that are network infrastructure by class: access points and
  persistent beacons — excluding the user's own/trusted devices and
  excluding client devices (phones, laptops, trackers).
  **Collapse threshold** = ≥ 50% of the infrastructure set unseen
  inside a 60 s window, with a floor condition: the baseline must
  hold ≥ 8 infrastructure devices for the % rule; below 8, an event
  requires ≥ 4 devices gone AND ≥ 50%. **Trend confirmation** = at
  the next scan 30 s after the window closes, the missing fraction
  is still ≥ 50% — a set that has already recovered does not raise
  an event, and a single device dropping or rebooting can never
  reach 50% of a ≥ 8-device baseline (FT-62 holds by construction).
  The design record is consistent: screen 24's event (41 → 7
  networks in 40 s = 83% gone) clears the threshold. (Konan
  defaults, Joshua can override.)

## P. Door Census & Posture (Blue, designed)

**FT-65 · Census record fields** — SPEC
- Preconditions: door devices in range across the classes below.
- Steps: run a door census; open each door's record.
- Expected: each record carries class (one of: smart deadbolt/knob
  lock, video doorbell, garage opener, RFID door, access control,
  gate opener, car keyless entry), make/model where the signals
  honestly support it, radios and channels, identifiers (MAC, BLE
  address type, Zigbee IEEE as applicable), RSSI/location-in-place,
  and first/last seen.
- Source: docs/DOOR-CENSUS.md, Detection & classification (class
  table + per-door record list).

**FT-66 · Honest identification — no guessing** — SPEC
- Preconditions: a smart lock whose advertisements do not support a
  make/model identification.
- Steps: run a door census; read its record.
- Expected: the record identifies it at class level — "unknown
  smart lock" — and never displays a guessed brand or model.
- Source: docs/DOOR-CENSUS.md ("'unknown smart lock' when they
  don't — no guessing").

**FT-67 · Signature confidence is carried and shown** — SPEC
- Preconditions: door identifications of each confidence class.
- Steps: read the census records.
- Expected: every make/model identification carries its confidence
  — verified, reported, or inferred — and an inferred
  identification is displayed as "probable", never as certain.
- Source: docs/DOOR-SIGNATURES.md, verification protocol
  (confidence field carried by pack and UI).

**FT-68 · Posture check set per door** — SPEC
- Preconditions: a door in the census.
- Steps: open its posture.
- Expected: each of these is stated for the door: link encryption
  on the control channel (LE Secure Connections vs. legacy pairing
  vs. none), whether authentication is demanded before state
  changes, fob type (rolling code vs. static code), firmware
  currency vs. the definition pack, and the known-vulnerability
  verdict from the packs (passive — zero transmission). For a
  video doorbell, additionally: whether the video stream is
  authenticated and encrypted end to end, whether any LAN stream is
  exposed unauthenticated, and whether the unit announces itself to
  the whole network.
- Source: docs/DOOR-CENSUS.md, Door Posture.

**FT-69 · Fixture acceptance — Ring doorbell + Eufy lock** — SPEC
- Preconditions: Joshua's own Ring doorbell and Eufy smart lock in
  place; census run at home.
- Steps: (1) run the census from advertisements alone; compare the
  records against the units' actual make/model. (2) generate
  posture for both; verify each check's claim against the vendor
  app/settings on the same units.
- Expected: both units are detected and classified correctly from
  advertisements alone, with fields matching the real units; every
  posture claim agrees with the vendor app/settings. (This is steps
  1–2 of the source doc's own fixture test plan.)
- Source: docs/DOOR-CENSUS.md, Test plan on the real fixtures.
- DECIDED (Dec 23, 2026, Lane 6 — gap #2 CLOSED): doors use the
  same ladder as cameras, with door check severities defined in
  docs/DOOR-CENSUS.md, "Door Posture grade rubric" (Critical: no
  auth before state changes, unencrypted control channel, high /
  exploitable known-vuln verdict, an answered Threshold Lab probe,
  doorbell LAN stream exposed unauthenticated, doorbell stream not
  authenticated + encrypted end to end · Major: legacy pairing,
  static-code fob, medium known-vuln verdict, firmware ≥2 behind ·
  Minor: firmware exactly 1 behind, low/info verdict · NOTE findings
  such as "announces itself to the whole LAN" never affect the
  grade). The rubric reproduces both design examples: screen 27
  (one Minor) = B; screen 28 (NOTE only) = A.
- DECIDED (Dec 23, 2026, Lane 6 — hubbed doors, part of gap #2):
  the census record is the hub's; each inferred door is a child row
  labeled "via <hub name>" with confidence *inferred* ("probable").
  Hub-level checks grade the hub record; unobservable door-level
  checks are NOT CHECKED on the child record and the partial cap
  applies (see DOOR-CENSUS.md).

## Q. Signed reporting, export, verified-write (platform, designed)

**FT-70 · Signed log verifies; tampering fails** — SPEC
- Preconditions: a detection log exported from the device; the
  device's public key available to the verifier.
- Steps: verify the export's Ed25519 signature; then alter one byte
  of the log and verify again.
- Expected: the unaltered log verifies; the altered log fails
  verification — the log is tamper-evident.
- Source: docs/CURATED-FEATURES.md, Platform #11 (Ed25519-signed
  tamper-evident logs); docs/SPEC-LOCKED.md, Original features
  (signed/tamper-evident detection logs).

**FT-71 · Plain-language companion + GPS-tagged exports** — SPEC
- Preconditions: detections logged with GPS available (adapter or
  phone pairing).
- Steps: export the log.
- Expected: the export includes the signed log, a companion that
  explains the findings in plain words, GPS tags on the findings,
  and map-ready CSV/KML files.
- Source: docs/CURATED-FEATURES.md, Platform #11;
  docs/SPEC-LOCKED.md, Original features #5 (GPS-tagged logs,
  CSV/KML).

**FT-72 · Verified-write rule** — SPEC
- Preconditions: a capture or logging feature running; storage
  writable.
- Steps: produce a capture; read the on-screen saved confirmation
  and counts.
- Expected: "saved" is reported only after the file is written and
  verified (exists, expected non-zero size / record count where
  data was claimed); on-screen counts reflect verified writes, not
  packets seen.
- Source: docs/SPEC-LOCKED.md, Silent-Failure / Verified-Write
  Rule.

**FT-73 · Empty capture is surfaced as failure** — SPEC
- Preconditions: a capture run that produces an empty or truncated
  file.
- Steps: read the result presentation.
- Expected: the empty/truncated capture is surfaced to the user as
  a failure — never presented as a successful capture.
- Source: docs/SPEC-LOCKED.md, Silent-Failure / Verified-Write
  Rule (empty-capture detection).

**FT-74 · SD problems are stated, not swallowed** — SPEC
- Preconditions: three setups in turn: an SD card of unsupported
  size or filesystem; a mount failure; a write failure.
- Steps: boot / attempt logging under each.
- Expected: each problem is stated on the dashboard/status
  surface, and logging-dependent features show their not-logging
  state plainly instead of failing silently.
- Source: docs/SPEC-LOCKED.md, Silent-Failure / Verified-Write
  Rule.
- DECIDED (Dec 23, 2026, Lane 6 — gap #13 CLOSED, report template):
  every signed report contains, in order: (1) header — report ID,
  device ID, firmware version, definition-pack versions, generation
  timestamp, place name (or "no place"); (2) summary — counts by
  category (devices seen, alerts, watchlist hits, posture grades
  issued); (3) one row per finding — timestamp, place, category,
  device identity (name/identifiers as recorded), verdict in plain
  language, GPS coordinates or the literal "no fix"; (4) signature
  block — Ed25519 signature over the canonical log + the device's
  public-key fingerprint. The plain-language companion carries the
  same findings in sentence form, same order. CSV carries the
  finding rows as columns in the same field order; KML carries one
  point per finding that has a fix.
- DECIDED (Dec 23, 2026, Lane 6 — gap #13 CLOSED, no-GPS + key):
  **no GPS fix never blocks an export**: findings export with
  "no fix" in the report, empty lat/lon in CSV, and are omitted
  from KML points (counted in the KML header comment as
  unlocated). Coordinates are never invented or back-filled.
  **Signing key**: an Ed25519 keypair is generated on-device at
  first run and stored in NVS; the signature's identity *is* that
  key — its fingerprint (first 16 hex of the public key's SHA-256)
  is shown in Settings → About & Board and printed in every report
  header. There is no cloud identity and no key escrow.

## R. Definition Updates (platform, designed — no UI exists)

**FT-75 · Unsigned/forged packs are rejected** — SPEC
- Preconditions: an update pack with an invalid signature offered
  over Wi-Fi or USB.
- Steps: attempt the update.
- Expected: the pack is rejected and not applied — packs are
  signed and versioned, and only signed packs ship to devices.
- Source: docs/CURATED-FEATURES.md, Platform #10 (Definition
  Updates: signed, versioned packs).
- DECIDED (Dec 23, 2026, Lane 6 — gap #3 CLOSED): Definition
  Updates lives at **Settings → S1 Updates** (NAVIGATION-MODEL §6).
  Its defined behavior: (a) **version display** — the screen lists
  every installed pack by name with its version and pack date, plus
  "last checked <time>"; the same per-pack versions appear in
  Settings → About & Board. (b) **Flow** — Check for Updates (over
  Wi-Fi; or stage a pack file from SD/USB) → the device shows the
  offered pack's name, version, and size → user confirms → download
  with progress % → signature verification (FT-75) → atomic apply:
  the new pack replaces the old only after it verifies and loads.
  (c) **Failure behavior** — bad signature: pack rejected, current
  pack untouched, screen states "signature check failed — update
  not applied". Download interrupted: partial file discarded,
  current pack untouched, retry offered. (d) **Rollback** — the
  previous pack version is retained on SD until the new pack has
  loaded successfully once; if the new pack fails to load, the
  device reverts to the retained previous version automatically
  and the Updates screen states that a rollback happened and to
  which version. A successful update deletes the retained previous
  version only after the first successful load. Firmware OTA
  (convergent class 8) shares the S1 screen but is labeled and
  versioned separately from definition packs. (Konan defaults
  where a choice was arbitrary, Joshua can override.)

---

## Totals

**75 functional test cases.**

| Feature area | Cases | IDs |
|---|---|---|
| Boot, home, navigation shell | 4 | FT-01…FT-04 |
| App grids | 4 | FT-05…FT-08 |
| Live Feed | 7 | FT-09…FT-15 |
| Hold-to-confirm | 5 | FT-16…FT-20 |
| ATM Malware Wall | 6 | FT-21…FT-26 |
| Camera Census (discovery core) | 5 | FT-27…FT-31 |
| Camera Posture & Blind Spot Test | 6 | FT-32…FT-37 |
| FPV Watch | 10 | FT-38…FT-47 |
| Baseline Learning | 2 | FT-48…FT-49 |
| CSI Room Sense | 1 | FT-50 |
| Sentry Mode + Watchlist | 4 | FT-51…FT-54 |
| Locate Mode | 2 | FT-55…FT-56 |
| Spectrum View | 1 | FT-57 |
| Replay Watch | 3 | FT-58…FT-60 |
| Outage Sentinel | 4 | FT-61…FT-64 |
| Door Census & Posture | 5 | FT-65…FT-69 |
| Signed reporting / export / verified-write | 5 | FT-70…FT-74 |
| Definition Updates | 1 | FT-75 |
| **Total** | **75** | |

Level split: 31 IMPLEMENTED (runnable against the current build/sim
today) · 44 SPEC (oracles for designed-but-unbuilt features).

## ORACLE GAP list — ALL 17 CLOSED Dec 23, 2026 (Lane 6)

Every gap below was closed by a decision recorded inline at its test
case (marked "DECIDED (Dec 23, 2026, Lane 6)") and, for the two
rubrics, in the owning feature doc. Arbitrary choices are marked
"Konan default, Joshua can override" at the decision site. This list
is kept as the record of what was decided, in the original order:

1. **Camera Posture A–F rubric** (FT-32/37) — CLOSED: severity
   table + deterministic count ladder in CAMERA-CENSUS.md.
2. **Door Posture grade rubric** (FT-68/69) — CLOSED: same ladder,
   door severities + hubbed-door treatment in DOOR-CENSUS.md.
3. **Definition Updates behavior** (FT-75) — CLOSED: Settings → S1
   screen, per-pack version display, confirm → download → verify →
   atomic apply flow, signature/download failure behavior, and
   retain-previous-version rollback. See FT-75.
4. **Outage Sentinel thresholds** (FT-61/62) — CLOSED:
   infrastructure defined; collapse = ≥ 50% gone in 60 s (floor:
   baseline ≥ 8 devices, else ≥ 4 gone and ≥ 50%); trend
   confirmation = still ≥ 50% missing at the +30 s re-scan.
5. **Live Feed governing expectation** (FT-15) — CLOSED: the design
   screens govern; governing row contents (name / time · radio
   detail / KNOWN-NEW-ALERT badge / RSSI) and tap → device detail
   (screen 4) defined; inert tap is the interim build state only.
6. **ATM Wall profile + sort** (FT-26) — CLOSED: the doc governs —
   profile shows the variants list; list sorts first-seen ascending,
   ties by name.
7. **FPV Watch observability** (FT-45/47) — CLOSED: off-grid
   midpoint sampling produces lock-list/feed rows labeled "AV
   sender / unknown video"; Tier-2 cadence numbered (2 s / 1 s /
   0.5 s / continuous at RSSI 60/75/90%); proximity view contents
   fixed to band/channel + giant RSSI + bar + trend word only.
8. **Sentry/Watchlist quantifiers** (FT-51/54) — CLOSED: wake every
   2 min, 10 s scan (screen 9); follower = ≥ 3 distinct places in
   24 h (screen 13); watchlist alert = tone + screen wake to the
   alert screen; star lives in the device detail view.
9. **Baseline thresholds + management** (FT-48) — CLOSED: learning
   = 7 days AND ≥ 20 sessions; persistent = ≥ 3 sessions on ≥ 2
   days; missing = absent 3 consecutive sessions over ≥ 24 h;
   wrong-hour = < 1-in-20 baseline presence for that hour block;
   per-place baselines with Train/Extend and hold-to-confirm Reset.
10. **Locate mappings** (FT-55/56) — CLOSED: stepwise beep table
    (−50 dBm → 8/s down to < −90 → 1 per 3 s); RING IT only for
    FindMy accessories + Tile, control absent otherwise; silent
    target = beeps stop at 30 s, "Signal lost" state, auto-resume.
11. **Replay Watch windows/tolerances/enrollment** (FT-58/59) —
    CLOSED: window 60 s; geometry mismatch = RSSI ≥ 15 dB either
    side of the enrolled median, or wrong-hour arrival; enrollment
    = 3 identical captures via "Enroll this signal".
12. **Census completeness** (FT-31) — CLOSED: 10 s window (probes
    at 0/1/2 s, one 5 s extension, 15 s cap); dedupe key = MAC,
    fallback ONVIF endpoint UUID; stream paths only as the device
    reports them via GetStreamUri + RTSP OPTIONS.
13. **Report template + no-GPS + signing key** (FT-71/74) — CLOSED:
    field list fixed (header / summary / per-finding rows /
    signature block); no fix never blocks export ("no fix" in
    report, empty CSV coords, omitted from KML points); key is
    generated on-device at first run, fingerprint is the identity.
14. **Blind Spot Test duration + results** (FT-37) — CLOSED:
    "brief" = 10 s link drop; results on a screen-19-pattern result
    screen with the three outputs as verdict rows; no grade.
15. **CSI motion thresholds** (FT-50) — CLOSED: disturbance index
    0–100 vs. 30 s empty-room calibration; STILL < 10, WALKING
    10–45, ACTIVE > 45; 5 s hysteresis; room = associated AP's
    named place.
16. **Spectrum scales** (FT-57) — CLOSED: redraw per sweep, ≤ 2 s;
    color bands at −50 / −70 / −85 dBm; counts = unique BSSIDs /
    BLE addresses in the last 60 s.
17. **Boot animation end-state** (FT-01) — CLOSED: glyphs resolve
    left-to-right; end-state = fully resolved title + subtitle held
    at 1,200 ms, then auto-advance to mode-pick; any tap skips to
    the end-state.

## Four locked additions + G3 transport — spec-level cases (Dec 24, 2026, 5:01–5:07 AM ET; Lane 9 follow-up list)

Spec-level (SPEC) cases for the four locked connections (SPEC-LOCKED "Four locked connections"; briefs FA-1…FA-4) and the decided dashboard transport. They join the Lane 9 follow-up list in `BUILD-LOG-2026-12-24.md`.

| ID | Case | Expected |
|---|---|---|
| FA-T1 | Verdict pack delivery | A signed `karr-verdicts` pack offered via the dashboard update flow applies atomically; KARR verdicts change to the pack's DB with no firmware change |
| FA-T2 | Verdict pack signature gate | An unsigned / bad-signature verdict pack is NOT loaded; KARR keeps the last verified pack; the refusal is stated plainly |
| FA-T3 | Verdict pack rollback | A failed apply leaves the previous verified pack in force (old DB or new DB, never a mix) |
| FA-T4 | Contribution round trip | Corpus Export → reviewed verdict pack → update channel → a second device's KARR shows the new verdict; coordinates absent and peer IDs hashed in the exported corpus |
| FA-T5 | Agent label write | A bench run whose scenario ground truth is an evil-twin AP produces a CONFIRMED SentryLabel carrying run_id + sequence_ref + checkpoint_ref |
| FA-T6 | Agent label false alarm | A run with ground truth "no attack present" whose detector fires produces a FALSE_ALARM label with the same refs |
| FA-T7 | Labels not sampled | Agent labels beyond the ~200/day near-miss volume are all written; the near-miss sampler's count/cap is unaffected by them |
| FA-T8 | Run-outcome taxonomy | PASS / FAIL / CRASH / ASSERT_FAIL run outcomes are recorded distinctly and a label can be audited back to its checkpoint trace |
| FA-T9 | Silent sync on connect | Dashboard connect sets the device clock from host time with no user action and no pop-up; a clock-sync marker record is written |
| FA-T10 | Pre-sync honesty | Records written before sync keep their unsynced timestamps after sync (byte-identical); ordering across the sync point follows monotonic sequence numbers |
| FA-T11 | Backward host time | A connect whose host time is earlier than the device clock writes a sync marker and rewrites NO records |
| FA-T12 | Bug-report bundle contents | One press produces one archive with manifest + SHA-256 per file, redacted logs, state.json (versions, storage state, last reset reason), versions.txt, and screenshot |
| FA-T13 | Bundle redaction inheritance | The bundle contains none of the user's own devices, networks, or location — same strip result as a Safe Export of the same data |
| FA-T14 | Bundle distinctness | The bundle action is presented/named separately from Safe Export and from Corpus Export in the dashboard |
| FA-T15 | Screenshot failure honesty | With the frame transfer forced to fail, the bundle still completes and the manifest names the screenshot as missing (no silent omission, no placeholder frame) |
| FA-T16 | Dashboard Wi-Fi discovery (G3 decided) | The device screen shows a QR code and the plain local URL; scanning/typing from a same-network host opens the dashboard with zero install and no account |
| FA-T17 | Multi-transport by board capability (G3 decided, corrected 5:08 AM ET) | Board #1 serves the dashboard over Wi-Fi and agent control/flashing still work over serial; a native-USB board target serves the dashboard over USB-gadget/NCM; both routes present in the tree, neither removed |
