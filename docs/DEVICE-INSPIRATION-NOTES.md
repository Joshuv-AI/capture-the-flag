# Device Inspiration Notes — other devices in the same field, mined for original features
Pulled Dec 22, 2026 from Joshua's Instagram **Useful** collection (71 of 72 retrieved; most recent first) and the **AI** collection already pulled. Goal (Joshua): find devices in the defense / cybersecurity / detection / red-blue team realm whose capabilities the incumbent ESP32 firmwares (Bruce, Marauder, SquatchWatch, GhostESP, HaleHound) have NOT already included — and adopt what's adoptable as original features of ours.

## What was found

### Useful folder — recent
1. **@bubs.garage, Dec 21 — UV-Pro radio + APRS + ATAK (phone)** — off-grid positioning: radio links to a phone over Bluetooth, APRS packets place tracked devices on a map in ATAK; also a FIND tool: a live signal-strength meter (dBm) you walk with to physically locate a Bluetooth device. https://www.instagram.com/reel/DhPORrdSyMZ/
2. **@makewithmax, Dec 4 — "mischief bag"** — a ~20 lb physical kit of lock-picking and surveillance tools. Physical gear, no firmware features to take; context only (the field-kit mindset our users carry).
3. **@phillyrawvision, Oct 22 — Flock cameras used to track a driver across state lines** — case-study material for why Flock/ALPR detection matters; good README/docs storytelling, no new feature.
4. Older Useful items in the realm (context, not recent): @0xasmaa ired.team Red Team Notes (reference library, Apr 2026), @marc.kaz SigDigger (SDR signal analyzer, laptop-class), @mekhy_w AERIS-10 open-source radar (10 GHz hardware, not ESP32-adoptable), @bigkleib34 removing vehicle telematics modems (the "your car is a tracker" angle — supports our vehicle-telematics fingerprint category), 8-common-cyber-tools explainer (Nmap/Metasploit class — desktop tools, not portable to ESP32).

### AI folder — device realm
5. **@jellybeancyber, Nov 19 — HackRF One + PortaPack** (field-kit series wk 6; wk 7 teased M5StickS3 next to a Flipper Zero) — software-defined radio: tune almost anything, ADS-B planes overhead, weather satellites, "watch the airwaves light up live." PortaPack = screen + battery + buttons so the SDR works standalone. Its firmware (Mayhem) is itself a mature open-source app platform. https://www.instagram.com/reel/Df733ruNmbE/
6. **@huwprosser, Nov 5 — Busy Bar (by Flipper Devices)** — programmable LED-matrix status display, Wi-Fi 6/BLE/USB-C, dev-programmable. A companion-display concept, not a scanner. https://www.instagram.com/reel/DfXwuL0izsO/
7. **@cracked.artificial, Sep 30 — "5 GitHub projects that shouldn't be public"** — the gold mine:
   - **RuView** — an **ESP32** using Wi-Fi **CSI (Channel State Information)** to detect people *through walls*: presence, pose estimation, even heart rate / respiration from radio disturbance.
   - **Nearby Glasses** — Android app that BLE-scans for smart glasses recording nearby (same family as our Meta Glasses fingerprinting — validates the category).
   - **SatDump** — weather-satellite reception (needs SDR/dish, not ESP32).
   - Flash-MOE, Lingbot-Map — AI/3D mapping, not device features for us.
   https://www.instagram.com/reel/Dd6W2q5gZJ-/
8. **@hardcorner_podcast, Sep 14 — body cameras betray location** — retired SWAT commander: every police body cam broadcasts the **same unique MAC whenever powered** (recording or not); radios are assigned per-officer; a scanner can alert you when a *specific known device* comes within ~200 yards. https://www.instagram.com/reel/DdSZ3M4EcQM/
9. **@thesurvivalsummit, Dec 21** — the original SquatchWatch reel (already the project anchor).

## ADOPT — original features the incumbents don't ship (ESP32-feasible)

1. **CSI presence / motion sensing (from RuView) — the headline original feature.** The ESP32's Wi-Fi radio exposes Channel State Information; with it the device can sense people moving in a room / through a wall, presence and rough motion, no camera, no microphone. None of Bruce/Marauder/SquatchWatch/GhostESP do this. Blue Team mode: "Room Sense" — a live CSI disturbance graph, presence alert, sensitivity calibration. (Vital-signs-grade claims from the reel are NOT adopted as claims — we ship presence/motion, and label anything more as experimental.)
2. **Locate mode / FIND (from the APRS reel)** — tap any detected device → a full-screen proximity meter (live RSSI, hotter/colder bar + beep rate) to physically walk to a tracker, skimmer, or camera. The incumbents list devices; nobody gives you a homing screen. Directly extends our tap-a-device detail view.
3. **Known-device watchlist alerts (from the body-cam reel)** — because body cams and radios keep persistent identifiers, our fingerprinting gets a watchlist: star a device/fingerprint once, and the device alerts (toast + log) whenever that specific device reappears nearby — powered-on is enough, it doesn't need to be doing anything. Also the reverse: "new persistent device following you" — the same fingerprint seen across multiple scans/locations flags as a possible follower (tracker logic generalized to any persistent radio).
4. **Spectrum view (from PortaPack)** — we can't be an SDR, but on 2.4 GHz we can render a live channel-activity waterfall ("watch the airwaves light up," PortaPack-style) for Wi-Fi channels + a BLE activity strip. Visual, cheap, and it's the screen that makes the device feel alive on a desk.
5. **GPS-tagged detection logs via phone pairing (from the APRS/ATAK map)** — the board has no GPS, but exported logs can be paired with phone location (companion export flow) so a detection is saved with where it happened — wardriving-grade logs, map-ready export (CSV/KML). Incumbents log to SD without place.
6. **Mayhem-style app grid (from PortaPack's firmware)** — as the feature union grows past what menus hold, Red/Blue home screens open into a clean icon grid of tools (PortaPack Mayhem proves this pattern on a small screen). This is the scaling answer for full feature parity + our UI rules.

## NOT adoptable on this hardware (recorded so we don't re-chase)
- True SDR (HackRF/SigDigger/SatDump): ESP32 has no wideband receiver — planes/satellites/full-band scanning are out, period.
- AERIS-10 radar, vehicle-modem removal, desktop tools (Nmap/Metasploit class), Busy Bar hardware — different devices; inspiration/context only.
- Lock-picking/physical kit — not firmware.
