# Curated Originals — Konan's cut decisions (Dec 22, 2026)
Joshua's instruction: compile, from ALL lanes (his locked improvements, the merged-parity union, the device-reel mining, Konan's inference, the community research), the originals actually worth including — and make the cut calls on the rest. Everything below sits ON TOP of (a) the full incumbent feature union (parity directive) and (b) the locked improvement list + UI craft rules. This file is only about the ORIGINALS.

## INCLUDE — Blue Team (defensive)
1. **Baseline Learning — "Know Your Normal" (flagship original).** Learns an environment's normal RF fingerprint over days; after baseline, the device reports *changes* (new persistent device, missing device, wrong-hour device), not raw lists. Nobody ships this. Simple statistics on classic ESP32; richer scoring on S3. Powers Sentry, follower detection, and attack detection below.
2. **CSI Room Sense.** Through-wall presence/motion from Wi-Fi Channel State Information (Espressif's official esp-csi; ESPectre proves standalone on one board). Presence/motion only — no vitals/pose claims.
3. **Sentry Mode + Watchlist.** Duty-cycled leave-it-there watching (honest math: radio sleeps between scans) on a power bank, timestamped logging of every sighting, instant alert on a watchlist hit. Watchlist = star any persistent fingerprint (body cams/radios keep static IDs); **follower detection** = same fingerprint surfacing across multiple places/times gets flagged.
4. **Locate Mode.** Tap a detection → full-screen RSSI homing meter + rising beep rate; walk straight to the tracker/skimmer/camera.
5. **Attack-Against-You Detection.** Deauth flood aimed at your network, evil-twin clone of your SSID, BLE spam storm → detected, named, logged, alerted. (ESP32-DIV proves deauth detection as a gadget; nobody productizes the feed.)
6. **Guided Scenario Sweeps + Privacy Checkup.** One-tap flows — Hotel/Airbnb, New Home, Car Check, Am I Being Followed — plain steps, clean/not-clean verdict. Includes the **probe-request self-check**: "here's what your own phone is announcing to strangers."
7. **Spectrum View.** Live 2.4 GHz channel waterfall + BLE activity strip. Cheap to build, it's the screen that sells the device in every screenshot and demo.

## INCLUDE — Red Team (offensive)
Red Team's base offering is the parity union itself (that's the point of parity). Its originals are force-multipliers on top:
8. **Overwatch Mode.** While Red tools run, a mesh-paired second unit (or the second core, within radio limits) keeps a Blue watch running — logging who noticed, who reacted, what changed around you while you worked. Nobody pairs offense with a live defensive witness log.
9. **Hold-to-confirm execution** (from the UI reels) — every Red action arms on a filling press-and-hold, drains back on release. Counted as a Red original in practice: it's our safety signature, and the incumbents' tap-and-it-fires menus are how accidents happen.
10. **ATM Malware Wall** (added Dec 23, 2026 at Joshua's direction, from https://atm.cybercrime-tracker.net/index.php — the Global ATM Malware Wall, cybercrime-tracker.net). Its own standalone Red Team feature: an on-device, searchable intel library of known ATM malware families — name, first-seen date, sample hashes, and what each family does (jackpotting, dispensing, skimming, card-data theft). Seeded from the Wall's public listing (145 samples, 2009–2023: Ploutus family, Tyupkin, Skimer, WinPot, Alice, Cutlet, Atmosphere, FiXS, and the rest) and kept current through **Definition Updates** like every other signature pack. Positioned as the Red side's reference brain: before testing an ATM-class target in a lab, you can pull up exactly which malware families exist for it, how they work at the family level, and what defenders look for. Reference/intel only — no samples, no code, hashes are indicators for recognition, not material.

### Red Team expansion — camera / CCTV lane (LOCKED Dec 23, 2026 at Joshua's direction as its own feature: **Camera Census & Posture**)
The angle the community actually rewards in this space is *camera accountability tooling*: enumerate, fingerprint, and posture-check cameras — the offensive mirror of our Blue camera detection. Full design: `docs/CAMERA-CENSUS.md`. Status Dec 23: ONVIF discovery core (probe builder + response parser) built and host-tested; network runner and UI are next.
11. **Camera Census.** ONVIF WS-Discovery + RTSP/HTTP fingerprinting across the local subnet: every camera/NVR answers with make, model, firmware, stream paths, and whether the stream demands auth. Shodan's method, run locally and live instead of from a cloud index.
12. **Pocket Shodan (LAN census).** General service enumeration of the local network — ports, banners, device classification — with camera/NVR/DVR classes highlighted and an exportable report. The ESP32 does UDP discovery + TCP connects fine on Wi-Fi; wired CCTV networks are reached by joining the same LAN.
13. **Camera Posture Check.** For cameras in your own inventory: unauthenticated RTSP, default/unchanged credentials (checked against a small built-in list, hold-to-confirm, own gear), stale firmware flags, UPnP exposure. Ends in a per-camera grade, same plain-language style as the Blue verdicts.
14. **Blind Spot Test.** The honest product form of "temp-stop a camera": run against *your own* Wi-Fi cameras, it drops the link briefly (the deauth primitive already exists in the parity union) and measures what the camera does — keeps recording locally? alerts? goes blind and loses the footage? Deliverable is a resilience report on your own gear, with Overwatch logging the whole test.
15. **NVR/DVR Audit.** ONVIF profile checks, per-channel recording-gap detection, time-drift and retention reporting on your own recorder.
16. **Shodan Companion Lookup** (parked, phone-side): with the user's own Shodan API key, show their public IP the way the internet sees it — their exposed cameras/services, from the real Shodan. Not on-device; belongs to the companion/export tool.

## INCLUDE — Platform (serves both teams, and the product itself)
10. **Definition Updates.** Fingerprint database ships separately from firmware — signed, versioned, updated over Wi-Fi/USB without reflashing; community-contributed signatures reviewed and pushed to everyone. This is the adoption engine.
11. **Signed, plain-language reporting.** Ed25519-signed tamper-evident detection logs (contract-grade evidence) + a companion export that explains findings in plain words with GPS tags and map-ready files (CSV/KML). Incumbents hand you a raw text file.
12. **Mesh sensing (Phase 2).** 3+ units over ESP-NOW pooling detections, splitting radio duties, and localizing by combined RSSI (FTM between our own nodes where chips support it). Phase 2 because it needs the single-unit product solid first — but designed-in from day one so units are mesh-ready.
13. **Car Mode (module-gated).** Listen-only CAN/TWAI via a cheap transceiver: unknown-module and telematics-chatter detection on the vehicle's bus, paired with the RF follower check. Never writes to the bus. Ships as a mode + module docs, not a base-board promise.

## CUT — decided out, with reasons
- **FTM as a standalone feature** — only ranges cooperating responders, unsupported on classic ESP32; demoted to an internal mesh technique (see #12), never a marketed feature.
- **CSI vitals / pose (heart rate, breathing, keypoints)** — host-computer-grade claims; on-device it's experimental. We ship presence/motion and stay believable.
- **On-device ML device-classification as a committed feature** — genuinely unclaimed territory, but the labeled RF training data doesn't exist yet; promising it now would be a made-up stat with extra steps. → moved to the R&D track below, fed later by the definition-update community (#10).
- **SatDump / SDR dreams, radar, Busy Bar companion hardware** — different physics, different products. Already recorded; stays out.

## PARKED — not cut, not committed; one decision unblocks each
- **ESP32-C5 / 5 GHz + Thread/Zigbee detection** — real and valuable (first dual-band chip; nobody classifies Thread/Zigbee devices in UI), but it lives or dies with the board list. Unblocks when we pick the ~10 boards.
- **ML spoof-scoring (R&D track)** — unblocks if/when definition-update submissions give us a labeled dataset worth training on.

## Inspired by the restricted tier (Joshua's proprietary rule, applied Dec 22)
Uniques found in firmwares whose code we can't take — these enter as OUR original designs, never recreations (full diff: `MERGE-POOL.md`):
- **From SquachWatch (now GPL-3.0 — actually mergeable, listed here because it arrived via this lane):** Duress PIN (silent-wipe second PIN) · RING IT inside Locate Mode (make the found tracker ring itself) · **Recorder detection** as a first-class Blue category ("what in here is recording?" — AI voice recorders, smart speakers) · **Pentest-hardware detection** (Flipper/Pwnagotchi/Pineapple as an alert type) · LoRaWAN operator ID · UPDATE SQUAD fleet OTA (feeds Mesh, Phase 2).
- **From HaleHound (proprietary — inspiration only):** passive exploitability verdicts in the device detail view (KARR pattern, generalized: fingerprint → known-vuln verdict, zero transmission) · BLE GATT honeypot clone + GATT fuzzing (Red) · Remote-ID spoofing (Red) · **RF jam detection** (sub-GHz + 2.4 GHz) inside Attack-Against-You · posture-gate concept (validates our hold-to-confirm direction).
- **From NEMO (inspiration only):** USB peripheral vetting mode — S3 boards with OTG only; the one NEMO idea worth our own build.
- **From POSEIDON (license unperfected — inspiration only until a LICENSE file exists):** SATCOM Tracker (offline satellite passes — cheap, delightful, Tools section) · on-device NTLMv2 cracker (Tools) · WiFi Dead Drop · Meshtastic client (parked with the LoRa/module decisions) · RL channel picker (feeds the ML R&D track).

## The one-line shape of the product
Parity so nobody loses anything · Blue Team that *learns your normal* and watches when you're not holding it · Red Team with a witness · signatures that update like antivirus · logs a client can verify.
