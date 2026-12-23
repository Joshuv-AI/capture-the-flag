# Original Contributions — what nobody in this space is doing yet
Joshua's directive, Dec 22, 2026: in parallel with mining his saved device reels, research the community AND use our own inference — find capabilities these devices have that nobody is tapping, especially things that only became thinkable recently (AI era). Two lanes: (A) Konan's own inference below, written same night; (B) community research lane — results appended when the research pass returns.

## A. Konan's inference — original features, ESP32-feasible, not in Bruce/Marauder/SquatchWatch/GhostESP/HaleHound

### 1. Baseline learning — "know your normal" (the AI-era one)
Every incumbent is a *scanner*: it lists what's out there, right now, dumbly. None of them *learn a place*.
- Ours sits in a home/office/car and builds a baseline RF fingerprint of that environment over days: which devices are normally here, when, how strong.
- After baseline, the UI flips from "47 devices found" (noise) to "**3 things are different**": a new persistent device appeared, a known device vanished, a device is here at an hour it's never here.
- That's the difference between a toy scanner and a security product — and it's only possible with modern on-device statistics/ML habits. On classic ESP32 this is simple stats (counts, schedules, RSSI distributions) — no heavy ML needed; on S3 boards a TinyML classifier can grade device-type confidence.
- Modes it unlocks: Home Sentry, Car Sentry, Office Sentry. This is our flagship original.

### 2. Fingerprint "definition updates" — antivirus-style, OTA
Incumbents hardcode their detection signatures into the firmware: a new tracker model or camera ships, you wait for a whole firmware release.
- Ours separates the fingerprint database from the firmware: a signed, versioned data pack (like antivirus definitions) that updates over Wi-Fi/USB without reflashing, on a cadence the community can move fast on.
- Community-contributed fingerprints (a user finds an unknown persistent device, identifies it, submits the signature) reviewed and pushed to everyone. This is how the project becomes a living community product instead of a static repo — and it's the growth engine for adoption Joshua wants.

### 3. Multi-unit mesh sensing — "bring two, find it exactly"
One device hears signal strength; it can't locate precisely. Incumbents are all single-device.
- ESP-NOW (built into every ESP32, no router needed) lets 2–4 of our units share detections in real time: a tracker seen by three units at different strengths gets *triangulated* on a simple room/area map instead of hotter/colder guessing.
- Team mode for sweeps: units split the work (one parked on BLE, one hopping Wi-Fi channels, one on CSI) and merge one feed. This is what "push the hardware's limits" actually looks like — the limit was never one board, it's the network of boards.
- Also the honest answer to the single-radio problem: instead of time-sharing one radio badly, two cheap boards cover both radios fully, together.

### 4. Sentry mode — weeks, not hours (CORRECTED by community research, Dec 22)
The ESP32 has an ultra-low-power coprocessor nobody in this scene uses — but honesty correction: **the ULP cannot run the Wi-Fi/BLE radio; in deep sleep the radio is off. There is no zero-power RF listening.** Sentry mode is therefore **duty-cycled**: sleep → timer wake → brief scan → log/alert → sleep (or ULP watches a cheap always-on trigger — PIR, or an interrupt from an external receiver in standby — and wakes the main core to scan).
- Sentry mode: device in a room/car on a power bank, waking on a schedule, logging every sighting with timestamps, alerting on watchlist hits.
- Still a product shape no incumbent attempts (they're all screen-on handhelds); battery math just has to be honest duty-cycle math, not "weeks of continuous listening." Practical targets: S2/S3 (ULP-RISC-V) and C5/C6 (LP-Core); classic ESP32's FSM ULP gets the crude version.

### 5. Guided scenario sweeps — for non-experts
Every incumbent assumes you already know what you're doing. The community that would adopt this (the Survival Summit audience) mostly doesn't.
- One-tap guided flows with plain-language steps and a verdict at the end:
  - **Hotel / Airbnb sweep** — cameras, trackers, skimmers, unknown persistent devices; ends with a clean/not-clean summary.
  - **New home / apartment check**, **Car check** (is something tracking this vehicle — the follower logic pointed at your own car), **Am I being followed** walk mode.
- Same engines underneath; the originality is the packaging. This is what makes it a product normal people can use, and nobody ships it.

### 6. Plain-language reports (AI where it belongs: on the phone, not the chip)
The ESP32 can't run an LLM and shouldn't pretend to. But our export flow already touches the user's phone/computer —
- Export generates a human report: what was found, what it means, what to do about it, in plain words ("A device that behaves like a Bluetooth tracker was near your car on three separate days") instead of a raw CSV of MAC addresses nobody reads.
- On-device side stays honest and deterministic; the explanation layer lives in the companion export/web tool. Incumbents give you a text file and wish you luck.

### 7. Attack-against-you detection (Blue Team nobody builds)
Incumbents detect *devices*; almost nobody detects *attacks in progress against the user*:
- **Deauth flood aimed at your network** → alert "someone is actively knocking your Wi-Fi offline" (classic prelude to evil-twin attacks).
- **Evil-twin watch** — an AP appears cloning your home SSID with a different fingerprint → alert.
- **BLE spam storms** (the Flipper-style pop-up floods) → detected, identified as spam, and logged instead of your phone melting down.
- Pure defense, fits Blue Team's identity, and it's mostly pattern-matching on data we already collect for baseline (#1).

### 8. Car mode via the ESP32's built-in CAN controller
The chip has a hardware CAN (TWAI) controller that the security scene ignores:
- With a cheap transceiver, a board from our compat list becomes a vehicle-bus listener: detect unknown modules on the bus, telematics chatter, and pair it with the RF side (is a tracker on this car *and* is something new on its bus).
- Directly serves the audience in Joshua's saved reels (telematics-removal / "your car reports on you" crowd). Feature-gated to a wired car setup — ships as a mode + docs, not a promise for every board.

### 9. Probe-request exposure check — "what is your phone telling strangers?"
Phones and laptops broadcast the names of networks they've joined before. A passive listen shows a user *their own* exposure:
- Blue Team self-check: "Your phone just announced these 6 networks it has connected to — that's how strangers profile you." Educational, personal, and a demo that sells the whole defensive concept in 30 seconds. Incumbents collect this data inside wardriving features; nobody turns it into a user-facing privacy checkup.

### 10. Wi-Fi FTM ranging (newer chips only — CORRECTED by community research, Dec 22)
802.11mc Fine Timing Measurement gives true time-of-flight distance (1–2 m LOS), not RSSI guessing. Research corrections to my first draft: support is **ESP32-S2 / C3 and newer (incl. S3 per UCSD's Wi-PRO) — the original ESP32 in the CYD does NOT support FTM**; and FTM only ranges against a **cooperating FTM responder** (another ESP32, some phones/APs) — it does NOT give distance to an arbitrary tracker or camera.
- Real use for us: precision ranging between our own mesh nodes (feeds #3) and a "distance to my other unit" tool. Supporting feature, not a headline. Wi-PRO (open source) shows CSI-corrected FTM at 1.51 m median error on an S3 — adopt their approach if we build it.

## B. Community research lane — RESULTS (returned Dec 22, 2026, with sources)
Full report preserved in the project conversation; key verdicts and what they change:

- **CSI update from the merge-pool sweep (Dec 22, later):** Evil-M5Project ships CSI Radar + CSI-Beacon modules — so "no firmware has CSI" is no longer accurate. What remains unclaimed is CSI as a *product*: baseline-learned room sensing inside Sentry/guided flows. Our claim is the integration, not the existence.
- **CSI is even more proven than the reel suggested.** Espressif's official `esp-csi` supports the whole family (ESP32/S2/C3/S3/C5/C6), incl. an `esp_wifi_sensing` component with adaptive baseline + on-site training. **ESPectre** does standalone CSI motion detection on ONE ESP32 (incl. classic) and v2.8 even runs a small on-device neural net for it. RuView's vitals/pose need a host companion — our "presence/motion only" claim limit stands. → CSI Room Sense is the #1 differentiator, buildable on Joshua's class of board.
- **On-device ML for RF device classification: genuinely unclaimed.** Tooling proven (esp-tflite-micro + ESP-NN: person detection 2,300 ms → 54 ms on S3; Edge Impulse anomaly detection deploys to ESP32), but NO shipped project applies ML to RF fingerprinting/anomaly scoring — incumbents are all static signature lists. Our baseline-learning (#1) + a spoof-scoring model (does this advertiser's behavior match its claimed device type?) is real open territory. S3-only in practice; the missing work is labeled training data, which our own definition-update community (#2) could collect. Rate: theoretical-to-early, flagship R&D, not a v1 promise.
- **Mesh (#3) narrowed honestly:** Bruce already has ESP-NOW Connect and GhostESP's GhostLink pairs two units — "two units talk" is claimed. **3+ unit cooperative localization is not** (demos exist: 7-mote ESP-NOW BLE localization, K9Mesh CSI life-sign mesh; accuracy unmeasured in demos — we measure ours or don't claim numbers).
- **CAN car mode (#8) fully validated:** CAN Commander (ESP32-S3, built-in TWAI: OBD-II PIDs, VIN, DTCs, replay) and muki01's TWAI OBD-II library prove it; OpenTeslaBatteryESP proves the **listen-only, never-write-to-the-bus** posture — that's our template. Needs a ~$3 transceiver → module feature.
- **Attack detection (#7) validated with a caveat:** ESP32-DIV already does deauth detection as a DIY gadget; nobody productizes a general "you are being attacked right now" alert feed with logging. GhostESP detects PineAP specifically. Lane still open at product level.
- **NEW — ESP32-C5 breaks our oldest hardware truth:** first dual-band ESP32 (2.4 **+ 5 GHz** Wi-Fi 6, shipping since mid-2025, + 802.15.4 and 2× CAN FD). GhostESP partially claims 5 GHz already. → Add a C5 board to the ~10-board compat list deliberation: it's the only way this product line ever sees 5 GHz, and 5 GHz CSI is less congested. Also: **Thread/Zigbee (802.15.4) device detection/classification** as first-class detections — GhostESP sweeps the band in wardriving exports, nobody surfaces classified Thread/Zigbee devices in UI.
- **NEW — signed detection logs:** RuView attests measurements with an Ed25519 witness chain. Portable idea: **tamper-evident, signed detection logs** — matters for Joshua's contract-work ambitions (a log a client can verify wasn't edited). Nobody in the incumbent set does this. Cheap to add to our export format.
- **Sentry (#4) and FTM (#10):** corrected in place above — duty-cycled sentry (no zero-power RF), FTM = newer chips + cooperating responders only.

**Research-ranked differentiators:** (1) CSI sensing, (2) sentry/watch mode with watchlist alerts, (3) CAN/TWAI vehicle mode, (4) cooperative multi-node localization, (5) FTM as support feature. Plus our inference-only items the research didn't surface anywhere: baseline learning, definition updates, guided scenario sweeps, plain-language reports, probe-request self-check — unclaimed as far as both lanes could find.
