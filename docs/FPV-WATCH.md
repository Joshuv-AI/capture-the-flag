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
(input-only) — only those three**. **CN1 is the standard primary
adapter port** (GND, GPIO22, GPIO27, 3V3) and **P3 is the companion
port**: its unique line GPIO35 is input-only and P3 carries no power,
so no adapter standardises on P3 alone. The RX5808 needs three
outputs (DATA, CLK, LE) plus one analog input (RSSI), so the
connector budget cannot cover LE directly:

| RX5808 line | Pin | Where |
|---|---|---|
| DATA | GPIO27 | CN1 (primary) |
| CLK | GPIO22 | CN1 (primary) |
| RSSI | GPIO35 | P3 (companion) — input-only, ideal for analog RSSI |
| LE | **no GPIO** | **derived on the adapter** (see below) |

**LE re-plan (Joshua, Dec 23, 2026).** GPIO17 is **RESERVED for the
RGB LED** — "the LED colour stays" — and is not available to this or
any adapter, in any form. LE cannot be re-mapped inside the
22/27/35 budget either: 27 and 22 are DATA/CLK, and **GPIO35 is
input-only while LE must be driven, so LE cannot go there**. A
fixed-level LE does not work: the RTC6715 datasheet requires LE to
be **LOW while data is transferred into the shift register**, then
pulse to latch it — tied LOW the frame never latches (no tuning at
all), tied HIGH the transfer condition itself is violated. The
honest scheme is therefore **adapter-derived LE**: the adapter
carrier carries an idle-detect (missing-pulse) circuit on CLK that
holds LE LOW while clocks arrive and pulses LE once CLK has been
idle past its timeout. Firmware's part of the contract is in
`src/features/fpv_watch.cpp`: intra-frame clock gaps stay at 2 µs
(far below the timeout) and every write ends with a 500 µs
inter-frame idle gap so the LE pulse fires and completes before the
next frame — otherwise two frames would merge in the shift register.

**Cost, stated plainly:** a plain direct-wired RX5808 no longer fits
board #1 — FPV Watch now requires the derived-LE adapter carrier (a
small amount of extra logic on the adapter, no extra GPIO). The
500 µs per-write gap is negligible against the 30 ms per-channel
dwell. No channel, sweep, or RSSI functionality is lost *if* the
derived-LE circuit works as designed — and that is not yet proven.

**Bench verification owed** — (1) the adapter-derived LE circuit:
its timeout sits between the intra-frame clock gaps and the
firmware's inter-frame idle gap, it latches every frame exactly
once (no merged or missed frames), and tuning lands on the intended
channel grid across a full sweep; and (2) the RX5808 RSSI divider
math (already owed from the original bench list). The earlier
GPIO17 LED-line tap item is **off** the bench list — that tap no
longer exists in any plan. Pin defines live in
`include/boards/cyd_2432s028.h` (`BOARD_FPV_RX_*`, with
`BOARD_FPV_RX_LE` = −1: no GPIO, derived on the adapter);
`src/features/fpv_watch.cpp` consumes them and contains no pin
numbers of its own.
