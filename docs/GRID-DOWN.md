# Grid-Down Suite — survival & infrastructure-failure features

**Status: proposed Dec 23, 2026 (Joshua's prompt), designed, not yet
locked.** The survival audience is where this project started — the anchor
reel was a survival account's gadget post — and this suite is the lane
none of the incumbent firmwares occupy at all.

## Premise

When infrastructure fails, two things matter: **knowing first** and
**communicating last**. Radio is how both happen. Everything in this
suite is detection, information, or communication — nothing here pretends
to predict an attack, and anything that needs the internet is excluded
by definition (it dies with the grid it's warning about).

## The suite

### 1. Outage Sentinel — the flagship, pure software
Know Your Normal already learns a place's RF baseline. The Sentinel
watches the *infrastructure layer* of that baseline: the set of
neighborhood access points and persistent beacons visible from a fixed
post. Individual APs blink out constantly; **a mass disappearance inside
a short window is a power-failure signature** — routers die together
when the grid does, in a pattern nothing else produces.

- Collapse detector: % of baseline infrastructure gone inside 60 s,
  thresholded and trend-confirmed (rides out a single router reboot).
- Event log: timestamp, collapse order, recovery order — the recovery
  sequence is itself information (which blocks came back first).
- Alert path: local screen/tone, and over the LoRa mesh to paired units
  (a unit at home tells the unit in your pocket across town).
- Works on the bare board today; the scan core already produces the raw
  observations. This is an algorithm feature, not a hardware feature.

### 2. Emergency Radio — Si4732/Si4735 adapter (~$12)
AM / FM / shortwave / NOAA weather band (162.4–162.55 MHz) reception on
one common receiver chip family, I2C-controlled, with signal meter and
RDS where present. In an extended outage, broadcast is the last
information network standing; NOAA is the channel that carries official
emergency traffic. Presets for the seven NOAA frequencies + local
emergency-management FM, same-tuner SW bands for regional news when
local stations are down.

### 3. Radiation Monitor — Geiger adapter
CAJOE-class Geiger boards output a logic pulse per detected event —
one GPIO interrupt away from counts-per-minute, a µSv/h estimate
(conversion factor per tube, stated on screen as an estimate), a dose
log with timestamps, and threshold alarms. In the one scenario class
where this reading decides where you travel, a $20 adapter turns the
device into the instrument people otherwise don't own.

### 4. Air Watch — particulate + CO adapters
PMS5003 (UART) particulate counts for smoke events; CO via an MQ-class
sensor for generator/vehicle exhaust in enclosed spaces — the two air
hazards that actually kill people in outages (wildfire smoke and
generator CO are the recurring real-world cases). Trend alarms, not
single-reading panics.

### 5. Beacon & Check-In — LoRa + GPS adapters
- One-tap distress packet: callsign, GPS coordinates, status code,
  battery — relayed unit-to-unit over the LoRa mesh.
- Scheduled check-ins between paired units; a missed check-in raises
  the alert on the *other* unit (the dead-man pattern, without any
  server).
- SOS strobe + tone pattern from the device itself.

### 6. GPS Jam/Spoof Watch — GPS adapter
Loss-of-lock with satellites previously strong, satellite-count
collapse, position teleporting, or GPS clock disagreeing with the
device RTC beyond drift bounds → probable jamming/spoofing flag,
logged with time and place. Pairs with the existing Jam Detect
(Attack-Against-You) — this is its wide-area sibling.

### 7. Offline Reference — SD card (already on the CYD)
First aid, water purification/storage, shelter, radio procedure, and
the device's own emergency checklists, rendered on-device from SD.
Zero radio, zero battery anxiety, works in a Faraday cage if it comes
to that.

## Explicitly cut
- **EMP "detection"** — no sensor at this class measures it; selling the
  claim would be fraud. (Storage guidance — a metal enclosure — is a
  documentation note, not a feature.)
- **Internet-fed warnings** — excluded by the premise.
- **Prediction claims of any kind** — this suite detects and reports.
