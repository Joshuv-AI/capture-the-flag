# Navigation Model — Capture The Flag firmware

**Built:** Dec 23, 2026. **Governed by:** THE WEIGHT RULE in `SPEC-LOCKED.md`
(Joshua, Dec 23, 2026 — standing, top design constraint): *the full union
lives in the parity matrix; the device surface stays small; complexity is
hidden under combined flows, never deleted and never dumped in menus.*

**Designed against the real inventory:** `PARITY-MATRIX.md` — 117 rows
(M1–M117) plus the 507 enumeration features folded in by the amendment
pass as M118–M624 = **624 features**, every one assigned a home in
`NAVIGATION-ASSIGNMENTS.md` (see §12). Plus `CURATED-FEATURES.md` (the originals and the locked
suites) and design screens 1–28 in `docs/screens/`.

**Device reality:** 240×320 portrait, resistive touch, LVGL, CYD-class.
No hover, no cursor, no reliable swipe (see `UI-REEL-NOTES.md` DROPs).
Every mechanic below survives those facts or it is not in this model.

---

## 1. The shape at a glance

| Surface | Categories | Reached from |
|---|---|---|
| Blue Team (defensive) | **8** | Mode-pick home → Blue (top) |
| Red Team (offensive) | **8** | Mode-pick home → Red |
| Tools | **6** | Either side home → Tools |
| Settings | **6 groups** | Either side home → gear |

624 features resolve into **28 category entry points**. No user ever scrolls
the inventory. The matrix is the warehouse; this model is the storefront,
and the storefront has 28 doors.

Boot flow (locked, Joshua Dec 22): branded splash → **mode-pick home**
(two big icons, Blue top / Red) → side dashboard. Tap counting in every
budget below starts at the mode-pick home.

---

## 2. What counts as a "home" — the five home types

"Every feature has exactly one home" is only checkable if *home* is defined
tightly. A feature's home is exactly one of:

| Type | Meaning | Examples |
|---|---|---|
| **Tile** | A named flow entry in one category grid | Live Feed (Blue/Live), Evil Portal (Red/Wi-Fi Attacks) |
| **Flow-step** | A named step or option inside a parent flow; the parent is the counted home | Blind Spot Test (step inside Camera Census), Select APs (step inside every attack flow), per-vendor spam payloads (options inside the BLE Spam flow) |
| **Detail element** | A field/verdict/action inside the tap-a-device detail view or a feature's own detail screen | Signal Integrity score (M50), passive exploitability verdicts (M27), KARR verdict (M93), RING IT (M19, inside Locate's target view) |
| **Settings entry** | A named row inside one Settings group | Definition Updates (M57), MAC randomize-on-boot, alert themes (M96) |
| **Platform** | Not a user feature at all: a rule or pattern that surfaces at named points and must never become a tile | Verified-Write Rule (M111 — surfaces on dashboard status + every capture result), format interop (M112 — surfaces at export), hold-to-confirm / VALHALLA (M28/M94 — the pattern every Red action uses), dual-core split (M12) |

A feature assigned **Platform** is accounted for, not lost: its surfacing
points are named in its assignment, and the coverage check (§12) verifies
the surfacing points exist in the relevant feature designs.

---

## 3. Assignment rules — how any feature gets its one home

Applied in order. The first rule that decides, decides.

1. **Side by primary verb.** Detects / observes / warns / verifies → Blue.
   Acts on a target / transmits / impersonates / disrupts → Red. Serves the
   device or the user's own data (files, references, comms, bench gear) →
   Tools. Configures the product itself → Settings.
2. **Passive primitives home Blue, even when Red consumes them.** Scan,
   sniff, and monitor modes that only *read* the air (Scan APs/Stations,
   probe/beacon/deauth sniff, packet count, BLE scan) live in Blue → Live.
   Red flows invoke the same engines in-context (target picker, live view)
   without a second menu entry. One engine, one home, many callers.
3. **Target selection and list management are never homes.** Select
   APs/Stations, Add/Generate/Clear SSIDs, save/load lists, Clear APs —
   these are flow-steps inside whichever flow is running (§2). The
   enumeration names ~15 of them; none gets a tile.
4. **Variants of one user job collapse into one flow.** Per-vendor BLE spam
   payloads (Sour Apple / Swift Pair / Samsung / Android / iOS / Flipper /
   custom / All) are one **BLE Spam** flow with a payload picker. Per-service
   port scans (SSH/Telnet/SMTP/DNS/HTTP/HTTPS/RDP) are one **Service Scan**
   flow with a service picker. Per-band sweeps, per-protocol decoders, and
   per-format NFC parsers likewise. This is the single biggest weight
   lever: the enumeration's 507 rows collapse hardest here, and nothing is
   lost — every variant is a named option inside its flow, and the matrix
   still names each one.
5. **Radiated-at-targets toolkits home Red; wired bench tools home Tools.**
   Sub-GHz replay, NFC/RFID clone-and-emulate, IR control of other people's
   devices act on the world → Red toolkits. UART/I2C/SPI/JTAG terminals and
   listen-only CAN plug into the user's own gear by wire → Tools.
6. **Reference material homes in Tools → Intel Library.** Libraries the user
   *consults* (SATCOM Tracker, NTLMv2 cracker, EW intel, OUI vendor
   database) are read, not executed — SATCOM/NTLMv2/EW intel were already
   assigned to Tools by the matrix (M66, M67, M51), and one intel home
   beats two. **Named exception — the ATM Malware Wall (M30) stays on
   Red** (Joshua's direct decision, Dec 23, 2026, overruling this model's
   original relocation of the Wall to Tools): it shipped as a working Red
   tile and Joshua wants it there. The appendix homes it as a Red Tile in
   LAN & Network (the closest Red fit; no Red category is an intel home).
   The rule stands for every other intel library; the Wall is the
   exception, recorded here so the exception is a decision, not a drift.
7. **Locked suites keep their hub.** Grid-Down (M38), Echo Guard (M46),
   Camera Census (M31), and Door Census (M54) are single category entries;
   their members are rows/steps inside the hub screen, never separate
   tiles (design screens 21, 22, 18, 26 already draw them this way).
8. **Self-tests home as steps inside their parent flow.** Blind Spot Test
   (M33) inside Camera Census, Replay Lab (M52) inside Echo Guard's detail
   surface, Threshold Lab (M56) inside Door Posture — the matrix already
   places all three as buttons on their parents' screens. The Paired-Feature
   Rule is satisfied by the pair cross-link (§8.5), not by extra tiles.
9. **Companion / host-side items still get a home.** Recon Desktop Tool,
   the web flasher, the PC simulator home under their Tools category with
   home-type *Tile (host-side)*. They count in the assignment table; they
   are never silently dropped for living off-device.
10. **Novelty never enters a team side.** Emulators, draw apps, mascot/pet
    systems, clocks-as-toys home in Tools → Apps & Extras. They are parity
    citizens and R&D neighbors (SNEAK, M95, is the exception that proves
    the rule: it is the *onboarding/calibration* flow, homed in the
    first-run path, §10).
11. **No "Other."** If a feature fits no category, the taxonomy is amended
    (a category is renamed, split, or — within the caps of §9 — added).
    Dumping is a spec violation under THE WEIGHT RULE.

---

## 4. Taxonomy — Blue Team (8 categories)

The Blue dashboard (design screen 3) is the side home: baseline status,
live counts, active alerts, then the category grid.

| # | Category | The user's question | Member flows (matrix anchors + enumeration families) |
|---|---|---|---|
| B1 | **Live** | "What's around me right now?" | Live Detection Feed (M5) · Spectrum View (M24) · CSI Room Sense (M15, incl. M85's radar-sweep + beacon requirements) · Observe flow (Scan APs / Stations / All, probe + beacon sniff, packet count/monitor, channel analyzer — rule 2) · BLE Observe flow (Bluetooth sniffer/analyzer, iBeacon info) |
| B2 | **Guard** | "Learn my normal. Watch while I can't." | Baseline Learning / Know Your Normal (M14) · Sentry Mode (M16) · Watchlist + follower detection (M17, incl. trusted-device ignore list) · Mesh sensing surface (M60 — node status, pooled detections; the *sensing* face of the mesh) · Recon missions (enumeration: durable Wi-Fi/BLE collection missions to SD) |
| B3 | **Threat Watch** | "What's watching, following, or attacking me?" | Attack-Against-You (M20, incl. Jam Detect M21 + spam-flood Hunter M73) · Tracker Hunt (AirTag/FindMy/Tile sniff + monitor, tracker scan family) · Camera & Mic Hunt (recorder detection M25, Flock/ALPR detection M107, skimmer detection — §5) · Drone Watch (Remote ID detection M109, aerial detector) · Pentest-hardware detection (M26, incl. Pwngrid peer detection M100) · FPV Watch cross-link (homed Red per Joshua's lock — §5 note) |
| B4 | **Locate** | "Walk me to it." | Locate Mode (M18: RSSI homing, signal monitor, fox-hunt variants) · RING IT (M19, detail element inside the target view) |
| B5 | **Checkups** | "Check this place / this thing." | Guided Scenario Sweeps (M22: Hotel/Airbnb, New Home, Car Check, Am I Being Followed) · Privacy Checkup (M23, incl. probe-request self-check, Wardacted-style redaction of own identifiers) · Door Census & Posture (M54/M55, Blue face) |
| B6 | **Echo Guard** | "Is someone replaying or faking signals at me?" | Echo Guard hub (M46): Mesh Anti-Replay (M47) · Meaconing Guard (M48) · Replay Watch (M49) · Signal Integrity (M50, also a detail element in every device view) |
| B7 | **Grid-Down** | "Infrastructure just failed. What do I know?" | Grid-Down hub (M38): Outage Sentinel (M39) · Emergency Radio (M40) · Radiation Monitor (M41) · Air Watch (M42) · Beacon & Check-In (M43) · GPS Jam/Spoof Watch (M44) · Offline Reference (M45) |
| B8 | **Logs & Reports** | "What happened — and prove it." | Readable log viewer (M7) · Signed Reports (M58, design screen 16) · Export to SD/phone (M8, incl. M112 format interop: WigleWifi-1.6, pcap→22000, `.sub`) · GPS-tagged logs (M59) |

Detail-view elements homed here by reference: tap-a-device detail (M6) is
reached from Live/Threat Watch results, never from a tile; exploitability
verdicts (M27) and Signal Integrity (M50) render inside it.

## 5. Taxonomy — Red Team (8 categories)

The Red dashboard is the side home: Overwatch status (M29 renders here as
the side's witness toggle — a mode, not a tile) + category grid. Every
executing flow arms through hold-to-confirm (M28/M94) — a platform pattern,
not a per-feature decision.

| # | Category | The user's job | Member flows (matrix anchors + enumeration families) |
|---|---|---|---|
| R1 | **Wi-Fi Attacks** | Break, clone, or flood Wi-Fi | Deauth flow (M104 + target/flood/station variants) · Evil Portal (M101, incl. template library + HTML picker as flow-steps) · Evil Twin / Karma (M81, probe-driven twin variants) · Beacon Spam flow (list / random / Rickroll / AP-clone / probe-flood variants — rule 4) · WEP/WPA3 attack set (M84) · Named single attacks as one **More Attacks** flow (Bad Message, Association Sleep, Channel Switch, Quiet Time, CSA) |
| R2 | **Capture** | Record handshakes & traffic for offline work | Handshake/PMKID capture (M91) · Auto-Mode handshake capture (M106) · PCAP packet monitor (M90) · Wireshark-over-serial live capture (M99) · Capture-to-file family (per-frame metadata, HCCAPX export — flow options under the Silent-Failure/Verified-Write rule, M111) |
| R3 | **Bluetooth Attacks** | Flood, spoof, or fuzz BLE | BLE Spam flow (§3 rule 4 — the execution suite, convergent class 1) · Spoof & Clone flow (BLE clone/iBeacon emit, BLE spoofer, FindMy advertiser M87) · GATT Attacks (honeypot clone M70, SkeletonKey fuzzing M71, GATT explorer-as-attack-surface) · BLE Flood/Karma |
| R4 | **LAN & Network** | Map and hijack the joined network | LAN Recon flow (§7: ping/ARP/port/service scans, host scan, mDNS/NetBIOS/SNMP enumeration, banner grab) · Pocket Shodan (M35) · Hijack Chain flow (§7: DHCP starvation, rogue DHCP, DNS switch, ARP spoof/poison, NetCut, MAC flooding — one chained flow, staged) · Responder & Poison (M82, SSDP/WPAD/autodiscover poisoners) · SMB Explorer (M83) · Tunnels & Clients (reverse TCP tunnel, SSH/Telnet/TCP clients, SOCKS proxy, WireGuard) · ATM Malware Wall (M30 — Joshua-directed exception to §3 rule 6: the Wall stays on Red) |
| R5 | **Cameras** | Enumerate and test cameras | Camera Census (M31) → Posture Check (M32) → Blind Spot Test (M33, flow-step) · NVR/DVR Audit (M34) · camera detail surfaces (screens 19, 23) |
| R6 | **RF Toolkit** | Sub-GHz, ESB, and the FPV bands | Sub-GHz Capture & Replay (M105, incl. protocol decoders, brute-force family, `.sub` library) · FPV Watch (M37 — passive; homed Red by Joshua's lock, cross-linked from B3) · ESB & MouseJack flow (ESB sniff/replay, MouseJack scan/inject) · NRF24 spectrum (M89) · RF jamming family — **detection homes in B3 (M21); transmission variants are matrix rows whose disposition the amendment pass must settle — this model gives them no tile until it does** |
| R7 | **NFC & RFID** | Read, clone, emulate cards & tags | The full modality as one toolkit with mode flows (§7): Read · Clone · Dump · Decode · Erase · Emulate · NDEF write · dictionary/hardnested recovery · Chameleon/Chameleon Ultra control · Flipper `.nfc` import/export |
| R8 | **IR & Remotes** | Control anything with an IR eye | IR flow family (§7): TV-B-Gone · universal remote library · IR learn/receive · clone & replay · saved profiles · LED-B-Gone variant |

Remote-ID spoofing/transmission (M72) homes in R6 as a flow-step beside
FPV Watch (its detection pair, M109, is B3) — one tap of pair cross-link
between them (§8.5).

## 6. Taxonomy — Tools (6 categories) and Settings (6 groups)

### Tools

| # | Category | Member flows |
|---|---|---|
| T1 | **Bus & Wired** | Wired bus tools (M102: UART/I2C/SPI/JTAG terminals + scanners, multimeter) · Car Mode (M61, listen-only CAN; KARR verdict M93 renders in its detail view) · USB vetting / BadUSB Hunter (M69, S3-gated) · BadUSB/ducky execution (M103, S3-gated — radiated-at-targets exception: it is a *wired* attack, but its job is executing payloads on a target machine; homed here with the wired tools it physically resembles, cross-linked from R3) |
| T2 | **Files & Data** | File manager + WebUI (convergent class 9: on-device SD/LittleFS managers, WebUI with filesystem + remote command relay) · SD file browser · Direct Upload (WiGLE/service upload of wardrive files) · Recon Desktop Tool (host-side) · screen mirroring / USB SD passthrough (host-side) |
| T3 | **Intel Library** | SATCOM Tracker (M66) · NTLMv2 cracker (M67) · EW intel entries (M51) · OUI vendor database (browsable cards behind M108's identification engine) · WiFi Dead Drop (M68 — a deployable, homed here as a plant-and-retrieve utility) · (ATM Malware Wall is NOT here — it stays on Red by Joshua's exception, §3 rule 6) |

**Tools placement decision — RECORDED Dec 23, 2026 (Lane 6, BUILD-ORDER
item 5; Joshua can veto, but these do not stay undecided):**

- **SATCOM Tracker (M66) → Tools → Intel Library, Tile.** It is
  consulted, not executed against a target: offline TLE pass
  predictions the user *reads* (§3 rule 6 — reference material homes
  in the Intel Library).
- **On-device NTLMv2 cracker (M67) → Tools → Intel Library, Tile.**
  It works on captures the user already holds, on the user's own
  data, at the user's desk — a bench utility beside the reference
  material it pairs with (responder/NTLM material is consulted
  here), not a radiated-at-targets toolkit (§3 rules 1 and 5). Its
  Red-side inputs (captured hashes) arrive from R4 flows; the
  cracker itself homes here.
- **WiFi Dead Drop (M68) → Tools → Intel Library, Tile.** A
  plant-and-retrieve utility the user deploys and later collects —
  it serves the user's own data (§3 rule 1, Tools), and the Intel
  Library is where the model's deployable utilities sit (the T3
  table above already carried it here; this record makes the home a
  decision, not a table accident).

All three are also recorded in `NAVIGATION-ASSIGNMENTS.md` (M66–M68,
Tools → Intel Library, Tile). The Tools *screens* for T3 are still
undesigned — that is a design debt (FEATURE-COMPLETENESS gap #6),
not an undecided home.
| T4 | **Mesh & Comms** | Meshtastic client (M65) · MeshCore stack (convergent class 12 — a *protocol*, distinct from Meshtastic; the two are flows side by side, never merged into one entry) · EvilChatMesh (M88) · ESP-NOW transfer (send/receive files + commands) · GhostLink companion bridge · LoRa chat view (node list, map, chat, packet log) |
| T5 | **Scripts & Apps** | Scripting runtimes (convergent class 10: JavaScript interpreter, GhostScript/Lua, Bus Pirate-style bytecode, Python-over-serial — one **Scripts** flow, runtime picker inside) · app/plugin system (SD apps, plugin SDK, app store) · Apps & Extras (emulator, draw, utilities bundle: flashlight/stopwatch/dice/morse/calculator/screen test) |
| T6 | **GPS & Maps** | GPS Data / live fix (enumeration) · NMEA Stream · GPS POI · wardrive geofences · offline map tile cache (MBTiles) · operator/pilot location tracking (mesh-mapper family) |

### Settings (one screen of groups; Settings is a surface, not a feature dump)

| # | Group | Member entries |
|---|---|---|
| S1 | **Updates** | Definition Updates (M57) · firmware OTA (convergent class 8: web/OTA + SD-card-at-boot) · UPDATE SQUAD (M63 — rides Definition Updates per the M97 dedupe) |
| S2 | **Identity & Privacy** | MAC management (convergent class 11: set/change/randomize, randomize-on-boot) · Stealth mode · PIN lock + Duress PIN (M62) · config lock / burn-in |
| S3 | **Display & Sound** | Alert themes (M96 NEWSROOM + retro-OS skins) · UI themes/palettes · brightness · screen timeout/orientation · LED effects · boot sound · fonts |
| S4 | **Radios & Power** | Join Wi-Fi + saved profiles · radio on/off (Shutdown Wi-Fi/BLE as settings, not features) · power saver / pocket mode · light/deep sleep · country/channel plan |
| S5 | **Storage & Backup** | Config backup/restore (SD + SPIFFS) · SD format state & mount status (the user-visible half of M111) · storage usage |
| S6 | **About & Board** | Device Info (model, FCC ID, firmware) · touch calibration · board detection status · SNEAK calibration game (M95 — also the first-run path, §10) |

A feature may not be hidden in Settings to dodge the category caps: if a
user would say "do it" rather than "set it," it is a feature and homes in
Blue/Red/Tools (§3 rule 1).

---

## 7. The twelve convergent classes — spot-assigned by name

From `PARITY-ENUMERATION.md`'s cross-repo gaps. Each gets exactly one home;
the enumeration's per-lane disposition disagreements are settled here once.

| # | Class | Home | Form |
|---|---|---|---|
| 1 | BLE spam **execution** suite | **R3 Bluetooth Attacks** | One BLE Spam flow, payload picker (rule 4). Its detection pair is M73 in B3. |
| 2 | Beacon / SSID spam | **R1 Wi-Fi Attacks** | Variants inside the Beacon Spam flow; SSID-list tooling is flow-steps (rule 3). |
| 3 | NFC/RFID full modality | **R7 NFC & RFID** | One toolkit, mode flows: read/clone/dump/decode/erase/emulate. (Blue's M54 door *reader detection* stays in B5 — detecting a reader is a checkup; wielding the modality is R7.) |
| 4 | IR full modality | **R8 IR & Remotes** | One flow family: TV-B-Gone, universal library, learn, clone/replay, profiles. |
| 5 | BLE card-skimmer detection | **B3 Threat Watch → Camera & Mic Hunt** | A detector inside the hunt flow, beside recorder/Flock detection — one "what's preying on people here" surface, not a fifth detector tile. |
| 6 | LAN recon / port-scan suite | **R4 LAN & Network → LAN Recon flow** | One flow: ping → ARP → port → service pickers → banner/name enumeration. M35 Pocket Shodan is its census face, same category. |
| 7 | Network hijack chain | **R4 LAN & Network → Hijack Chain flow** | One staged flow (starve → rogue → redirect), because upstream names them as a chain and users run them as one job. |
| 8 | Firmware OTA | **S1 Updates** | Beside Definition Updates; the two update kinds are labeled distinctly (signatures vs firmware) — same home, no duplicate-feeling entries. |
| 9 | File manager + WebUI | **T2 Files & Data** | On-device managers + WebUI are one category with the SD browser and upload flows. |
| 10 | Scripting runtimes | **T5 Scripts & Apps** | One Scripts flow, runtime picker (JS / Lua-GhostScript / bytecode / Python-serial). |
| 11 | Self MAC randomization / management | **S2 Identity & Privacy** | Settings entries (set/change/randomize-on-boot). The Marauder "MAC Randomizer (tool)" naming does not make it a tile. |
| 12 | MeshCore protocol stack | **T4 Mesh & Comms** | Its own flow beside Meshtastic (M65) — distinct protocol, distinct entry, never a merged "mesh chat" blob. |

Other enumeration families, assigned by the same rules (spot list, not
exhaustive): wardriving rigs (M86, M113, M114 + geofences/POI) → B2 Guard
collection flows with GPS surfaces in T6 · headless mode + serial CLI →
Platform-adjacent surfaces under T2 (host-side) · camera motion-detection
webhook alerts (GhostESP) → B5 Checkups flow-step · TPMS passive reception
→ B1 Live decoder family · weather/POCSAG-style passive decoders → B1 ·
802.15.4/Zigbee capture (Minino/GhostESP) → B1 Observe flow (detection),
with the parked C5/C6 detection item (M74) joining it when the board list
lands · personalization systems (SquachWatch outfits/seasons/diary) →
S3 themes + T5 extras, never a team side.

---

## 8. Navigation mechanics (240×320, resistive touch, LVGL)

### 8.1 Structure
Splash → mode-pick home → side dashboard → category grid → flow. Back is
always top-left, always the same place, and always returns to the exact
list position left (reserved-space layout, `UI-REEL-NOTES.md`). Category
grids are 2-across text tiles (design screens 5/7 pattern) — big targets
for resistive touch; no icon-only tiles below the dashboard level, because
624 features cannot be iconned honestly.

### 8.2 Search
A search entry sits on every side home (and the mode-pick home). On-device
keyboard is large-key; search also accepts the companion/serial path.
The index covers: our feature names, **upstream names as aliases**
(a migrating user searching "TV-B-Gone," "Sour Apple," or "deauth" lands
on our flow), and category names. Results are features — one tap goes to
the feature, with its category shown as a breadcrumb so the user learns
where it lives. Search is a bypass, never a home: a feature reachable
only by search is a taxonomy bug (§3 rule 11).

### 8.3 Favorites + recents
Community evidence (`COMMUNITY-RESEARCH.md` #10): users forked Bruce
(BruceIRF) specifically to get favorites (long-press), a recents grid,
and searchable browsing. So: **hold a tile to favorite it** (hold-to-confirm
mechanics reused, harmless direction); each side home pins a Favorites row
(max 6 shown, overflow opens the full favorites list) and a Recents row
(last 6 opened on that side). Favorites survive reboots and database
resets (the Meshtastic Preserve-Favorites expectation). Favorites and
recents are shortcuts layered over the taxonomy — they never change a
feature's home, and the coverage check ignores them.

### 8.4 Hardware-gated features — SHOWN with a requirement note. Never hidden.
**Decision: shown-with-requirement.** Three reasons, in order of weight:
1. `SPEC-LOCKED.md`'s parity directive already commits to openness: a
   hardware gate "ships on every board/module combo that CAN run it, and
   the board-support matrix says so openly. A hardware fact, not a feature
   cut." Hiding contradicts the locked spec.
2. The Adapter-First Rule: users plug adapters in later. A hidden FPV
   Watch cannot be discovered the day the RX5808 arrives; a shown tile
   with "Needs: RX5808" *teaches* the adapter ecosystem before purchase.
3. Community evidence: silent absence is the incumbents' most-hated
   failure class (the Silent-Failure Rule exists because of it). A missing
   tile reads as a bug; an honest note reads as a roadmap.
Mechanics: the gated tile renders in place with a small requirement tag
("Needs: CC1101" / "Needs: S3 board" / "Needs: 2nd unit"). Tapping it
opens the feature's explainer — what it does, what the module is, what it
unlocks — never a dead end and never a fake run. When the adapter is
detected, the tag clears on its own. Board-impossible and module-missing
use the same treatment with different words.

### 8.5 Pair cross-links
Every feature detail view carries a **Pair row** (Paired-Feature Rule):
Red feature → "Detect this:" (its Blue countermeasure); Blue feature →
"Test this:" (its Red validation). One lateral tap; pair hops do not
count against the §9 tap budget. Standing pairs include: Deauth ↔
Attack-Against-You · BLE Spam ↔ spam-flood Hunter (M73) · Replay Lab ↔
Echo Guard · Threshold Lab ↔ Door Posture · Blind Spot Test ↔ Camera
Census · Remote-ID spoofing (M72) ↔ Remote ID detection (M109) · sub-GHz
replay (M105) ↔ Replay Watch (M49). A feature with no pair yet shows no
Pair row — never a placeholder link (no filler, `UI-REEL-NOTES.md`).

### 8.6 Alerts and background completion
Detections found while the user is elsewhere surface as a queued toast
(never stacked popups) and a badge on the owning category — background
completion alerts are a locked UI pattern (`UI-REEL-NOTES.md`). Badges
carry real counts only (no made-up stats, ever).

---

## 9. Hard budgets — numbers the simulator can test

| Budget | Number | Test sketch (host sim, `tests/host/sim/`) |
|---|---|---|
| Taps, mode-pick home → any feature's own screen | **≤ 3** | Scripted tap-walk over the UI tree: for every tile/flow in the assignment table, assert path length ≤ 3 |
| Taps, home → flow-step feature (parent = counted home) | **≤ 4** | Same walk, steps counted from parent flow open |
| Taps, any side home → feature via search or favorites | **≤ 2** | Search-walk + favorites-walk assertions |
| Categories per team side (Blue / Red) | **≤ 8 each** | Count category nodes in each side's grid definition |
| Tools categories / Settings groups | **≤ 6 each** | Same count, Tools grid / Settings root |
| Tiles visible per grid screen without scrolling | **≤ 12** (2-across × 6 rows under the header) | Render each grid at 240×320; count fully visible tiles |
| Direct feature tiles in one category | **≤ 24** — beyond this the category must split into named sub-flows | Count tiles per category node; >24 fails the build review |
| Favorites shown per side home | **≤ 6** (+ overflow list) | Render side home with 8 favorites seeded; assert 6 + overflow entry |
| Recents per side | **6** | Open 8 features; assert recents row holds the last 6 |
| Pair cross-link depth | **1 tap**, lateral, unbudgeted | From any paired feature's detail, assert pair reachable in 1 tap |

A build that breaks a budget fails acceptance the same way a dropped
feature does (THE WEIGHT RULE). The monkey/sim lanes add these as
assertions alongside the existing coverage items; until they are wired,
the budgets are verified by the §12 document check.

---

## 10. Progressive disclosure — first run vs the full surface

Disclosure changes **order and emphasis, never availability**. Nothing is
ever unlocked, purchased, or settings-gated into visibility.

- **First run:** setup wizard (Wi-Fi, calibration — SNEAK, M95, is the
  calibration game woven into it) → mode-pick home. Blue home leads with
  **Guided Scenario Sweeps** (B5) as the front door — "Hotel room,"
  "New home," "Am I being followed" — because a new user has a *situation*,
  not a feature name. Red home shows its categories with a one-time,
  dismissible orientation line: every Red action is hold-to-confirm.
  Tools leads with Files and Intel.
- **Default surface (every run after):** the full category grids of §4–§6,
  favorites + recents rows populated, search live. This *is* the full
  surface for team features — there is no deeper team menu.
- **Deep surface:** flow-internal variants, Apps & Extras (T5), scripting
  runtimes, headless/CLI surfaces. Reached through their category like
  everything else — depth lives inside flows (rule 4), not in extra menu
  layers, so the tap budget holds at every level of experience.

## 11. Anti-patterns — banned

From `UI-REEL-NOTES.md` and THE WEIGHT RULE. Any one appearing in a build
is a review failure:

- **The 624-tile scroll** — an endless grid/list of everything, in any
  side, under any name ("All Tools" is this with a hat on).
- **Duplicate-feeling entries** — two tiles for one job; a variant (Rick
  Roll Beacon, per-service scan) promoted to its own tile; the same flow
  reachable under two names.
- **Made-up stats** — invented counts, fake "threats blocked," placeholder
  numbers on the dashboard or in docs. Measured or absent.
- **Filler copy** — generic two-word labels, "quiet/real"-style padding,
  tile text that names nothing specific. A label names a job or it is cut.
- **Provenance as navigation** — categories or tiles named after source
  projects ("Marauder tools"). Provenance lives in the matrix, never in
  the user's face.
- **The slop pile-up** — sparkle icons, arrows on every button,
  pulsing-green-dot clichés, blurry decorative glows, everything-in-a-card,
  colored left-border callouts everywhere.
- **Swipe-dependent actions** — device-impossible on resistive touch;
  hold replaces swipe everywhere.
- **Settings dumping** — parking a feature in Settings to dodge the caps.
- **Dead-end gating** — a gated tile that opens nothing, or a "coming
  soon" tile. Gated opens the explainer (§8.4); unbuilt opens its design
  state honestly (planned tiles are labeled planned, per the scaffold's
  existing honesty rule).

## 12. Coverage self-check — proving every row has exactly one home

A reviewer (human or agent) runs this whenever the matrix or this model
changes. It is a method, not a hand-wave:

1. **Build the row list.** Extract every feature ID from
   `PARITY-MATRIX.md` (today M1–M117; after the amendment pass, M1–M624)
   plus, until the amendment lands, every NEW-row name from
   `PARITY-ENUMERATION.md`. This is the denominator. (624 today.)
2. **Build the assignment table.** The taxonomy sections (§4–§7) are the
   human-readable form; the checkable form is a flat list, kept as the
   appendix file `docs/NAVIGATION-ASSIGNMENTS.md`:
   `ID | name | side | category | home-type | parent (if flow-step)`.
   Every taxonomy member flow named in §4–§7 must appear in it.
3. **Reconcile counts.** `assignments == denominator`, checked three ways:
   (a) every ID appears **exactly once** — sort the ID column; duplicates
   and gaps both fail (`sort ids | uniq -d` must be empty; `comm` of the
   two ID lists must be empty in both directions);
   (b) every category named in an assignment exists in §4–§6 and every
   §4–§6 category holds ≥1 assignment (no dangling homes, no empty
   categories);
   (c) per-category tile counts respect §9 (≤24 direct tiles; flow-step
   assignments name a parent that itself has a Tile home).
4. **Spot-verify the named classes.** The 12 convergent classes of §7 are
   checked by name, individually — each must appear in the assignment
   table with the home §7 states.
5. **Sample the flow-steps.** Pick 10 flow-step assignments at random;
   for each, open the parent flow's design/spec and confirm the step is
   actually specified there. A step that exists only in the assignment
   table is a design debt — log it in `FEATURE-COMPLETENESS.md` style,
   do not silently pass it.
6. **Re-run on every amendment.** A matrix row added without an
   assignment fails step 3(a) by construction. The check is therefore
   self-enforcing: the matrix cannot grow past the model unnoticed.

**State of the check (Dec 23, 2026 — the self-check HAS now run):** the
matrix amendment pass folded the 507 in as M118–M624, the flat assignment
appendix (step 2) is written as `docs/NAVIGATION-ASSIGNMENTS.md`, and the
mechanical reconciliation (steps 1–4) ran over the full inventory.
Headline numbers: **624 matrix rows − 243 deduped (each inheriting its
winner's home) = 381 live features, each assigned exactly once** — 102
Tiles · 199 Flow-steps · 19 Detail elements · 23 Settings entries · 27
Platform · 7 cut-with-reason (no home by decision) · **4 rows
DISPOSITIONED with reasons (Dec 23, 2026, Lane 6 — formerly UNPLACED,
never force-placed): M53** (ESM Daughterboard — **hardware-track**: a
board, tracked in the board-support matrix, no software home), **M80**
(parity-union meta-row — **meta, no home by design**; the §11-banned
"Parity tools" tile is rejected and to be removed from the scaffold),
**M254** (Megalodon — **held**: upstream documents nothing about its
function, so rule 1 cannot be applied), **M442** (IMSI Catcher —
**held**: placing it needs a rule-11 taxonomy amendment plus a
documented cellular hardware basis; neither exists). Full reasoning:
`NAVIGATION-ASSIGNMENTS.md`, Reconciliation. Per-category Tile counts
all respect the §9 cap of ≤24 (largest: Tools → Files & Data, 13) — **no
sub-flow split is required**. The 12 convergent classes of §7 spot-check
12/12 in their specified homes. Full counts and the unplaceable
conflicts: `docs/NAVIGATION-ASSIGNMENTS.md`, Reconciliation section.
Still owed: step 5 (the random 10-flow-step design sampling) is a manual
step and has not been run; this record claims the mechanical
reconciliation only.

---

## 13. What this model does not decide

- The RF jamming **transmission** variants (R6 note): matrix disposition
  unsettled; no tile is promised here.
- Board list (~10 boards, TBD): category structure is board-independent,
  but which gated tags appear depends on it.
- The ATM Wall's *data pack* plumbing (the Wall itself stays on Red per
  the §3 rule 6 exception) — a build decision, not a navigation one.
- Visual design of the category grids beyond the screens already drawn;
  screens for Tools and Settings categories do not exist yet and are owed
  (M57's gap: no Settings screen has ever been designed).
