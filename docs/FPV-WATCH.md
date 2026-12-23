# FPV Watch — passive FPV downlink detection (Red Team)

**Status: locked feature (Dec 23, 2026). Driver + sweep + UI built the
same night** (module treated as acquired at Joshua's direction — $12 part)
and compile-verified; bench verification against a live VTX is still owed
and is labeled as such wherever it matters. Reference product:
ZARUBA A3 portable passive RF monitoring device ($1,499, zaruba-store.com) —
a tri-band (1.3 / 3.3 / 5.8 GHz) analog-FPV scanner that alerts on drone
video downlinks and displays the feed when the signal is strong. Fully
passive: it only listens.

## What the A3 gets right (and what we take from it)

- **Passive-only posture.** No transmission, nothing to detect, no
  interference. We keep this exactly.
- **Sweep cadence:** full sweep every 4–8 s. Ours: the full 40-channel
  5.8 GHz VTX grid in ~1.3 s (30 ms dwell per channel) plus a short gap —
  faster than the reference product, because the grid is smaller than a
  blind spectrum sweep.
- **Confirmation over beeps:** the A3 shows the video. Our v1 confirms
  differently — channel-grid match + RSSI trend + sync signature — and
  says so honestly (see Video below).
- **Field practicality:** sealed housing, swappable cells, USB-C,
  6–8 h runtime, works out of the box with zero setup. Our equivalents:
  module auto-detection at boot, Sentry duty-cycling, no calibration step.

## Hardware reality

Analog FPV video is FM-modulated RF on 1.3 / 3.3 / 5.8 GHz. **No ESP32
radio can receive it** — Wi-Fi/BLE silicon does not demodulate analog
video, and the ESP32-C5's 5 GHz Wi-Fi is a different signal entirely.
The capability therefore ships as a **plug-in module**, same pattern as
CC1101 (sub-GHz) and PN532 (RFID):

- **Module:** RX5808-class 5.8 GHz FPV receiver (SPI channel control,
  analog RSSI output, composite video out). ~$10–15, the receiver used in
  FPV goggles and diversity rigs.
- **Coverage:** 5.8 GHz first — it carries the overwhelming majority of
  analog FPV (racing, freestyle, cinewhoop). 48+ channels across the
  standard bands (A / B / E / F / R / L / H). 1.3 GHz and 3.3 GHz receiver
  modules are niche parts; they are matrix rows marked *future*, not v1.
- **Antenna is the range lever.** A3-class claims (up to ~2.5 mi) assume a
  strong VTX and clear line of sight. Realistic planning numbers for us:
  hundreds of meters on a 25 mW racing VTX, 1–2 km on a 600 mW–1 W VTX,
  omni antenna; a directional patch extends both. The UI shows RSSI and
  trend, never an invented distance.
- **Capability flag:** `BOARD_HAS_FPV_RX` in the board header; the tile
  hides on boards without the module, per the board-matrix rules.

## Real-time UX (the part that decides whether it's useful)

Detection that arrives late or cries wolf gets switched off. Design:

1. **Three alert tiers.**
   - *Tier 0 — log only.* Weak/transient locks are written to the feed
     silently. No beep for a maybe.
   - *Tier 1 — lock.* A channel holding a video signature for a full
     second gets tone + flash + a feed card: band/channel, frequency,
     RSSI, "FPV video" classification.
   - *Tier 2 — approaching.* RSSI climbing across consecutive sweeps
     escalates the alert cadence (the Geiger pattern from Spectrum View):
     the drone is getting closer or powering up. Falling RSSI de-escalates
     automatically.
2. **Classification, not just energy.** 5.8 GHz is busy, but analog Wi-Fi
   doesn't exist on this receiver — what it hears is FM video and AV
   senders. VTX channels sit on a standardized frequency grid, so a lock
   *on-grid* with sync present classifies as FPV; off-grid energy is
   labeled "AV sender / unknown video" (baby monitors, wireless AV
   extenders) instead of being silently dropped or mislabeled.
3. **Walk-the-signal.** Tapping a lock opens the proximity view: big RSSI
   bar + trend arrow, designed to be read while rotating/walking —
   Locate Mode's interaction, reused. Body-shadowing the antenna gives a
   crude bearing; two mesh units give a real one (Mesh Phase 2).
4. **Sentry integration.** On battery, the receiver duty-cycles
   (sweep → sleep → sweep) exactly like Sentry Mode; a Tier 1 lock wakes
   the device to continuous tracking.
5. **No setup.** Module detected at boot → tile appears → it's already
   sweeping. The A3's "works out of the box" is a feature; we match it.

## Video display — stated plainly

Showing the pilot's feed requires demodulated composite video on a
display. The CYD has no video-input path, so **v1 does not show video** —
it detects, identifies, and locates, and the screens say that. A future
board variant pairing the receiver with an AV-input LCD (the architecture
FPV goggles use) is the roadmap item; it will be labeled when it exists,
not before.

## Pairing with Blue

Blue Team already detects drones by Remote ID (Wi-Fi/BLE). FPV Watch is
the complement: analog FPV drones typically broadcast **no** Remote ID at
all — this module is how you see the ones the rules-exempt and DIY
machines don't announce. A Blue drone alert and an FPV Watch lock on the
same bearing corroborate each other in the feed.

## Wiring on board #1 (CYD ESP32-2432S028) — pin budget, verified Dec 23, 2026

Per the datasheet review (Joshua, Dec 23, 2026; datasheets in
`~/workspace/esp32-firmware-project/datasheets/`): the CYD's spare
GPIOs broken out on connectors are **GPIO22, GPIO27, and GPIO35
(input-only) — only those three**. The RX5808 needs three outputs
(DATA, CLK, LE) plus one analog input (RSSI), so the connector budget
cannot cover it:

| RX5808 line | Pin | Connector spare? |
|---|---|---|
| DATA | GPIO27 | yes (P3/CN1) |
| CLK | GPIO22 | yes (P3/CN1) |
| RSSI | GPIO35 | yes — input-only, ideal for analog RSSI |
| LE | GPIO17 | **NO — LED-line tap required** |

**LE on GPIO17 is not a connector spare.** GPIO17 is the RGB LED's
green line; using it for LE means physically tapping that line, and
the green LED channel is shared/unavailable while FPV Watch runs.
LE **cannot** be re-mapped inside the 22/27/35 budget: 27 and 22 are
DATA/CLK, and 35 is input-only while LE must be driven. This is
recorded explicitly (per the Dec 23 reference update) rather than
assumed: **bench verification owed** — (1) the GPIO17 LED-line tap
works for LE and the shared-LED side effect is as expected, and
(2) the RX5808 RSSI divider math (already owed from the original
bench list). Pin defines live in `include/boards/cyd_2432s028.h`
(`BOARD_FPV_RX_*`); `src/features/fpv_watch.cpp` consumes them and
contains no pin numbers of its own.
