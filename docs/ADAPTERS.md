# Adapter-First Design — the expansion matrix

**Standing rule (Joshua, Dec 23, 2026):** never scope a feature to the
bare board alone. Every feature spec answers one more question — *what
does this become when the user plugs in an adapter?* Users expand these
devices; a feature designed adapter-blind is a feature designed too
small. This file is the matrix the rule produces. Adapters are cheap
($3–$20 class) and user-fitted; the firmware detects them at boot and
lights up what they unlock.

## The adapter shelf

| Adapter | Radio / interface | Cost class | Unlocks |
|---|---|---|---|
| RX5808 | 5.8 GHz analog video RX, SPI + RSSI | ~$12 | FPV Watch (built) |
| CC1101 | sub-GHz (300–928 MHz), SPI | ~$5 | sub-GHz census/replay-class tools, Spectrum View below 1 GHz, key-fob/garage/TPMS territory |
| PN532 | 13.56 MHz NFC/RFID, I2C/SPI | ~$8 | RFID/NFC read/write/emulate-class tools, badge audits |
| SX1276 / SX1262 (LoRa) | 915 MHz LoRa, SPI | ~$8–15 | see LoRa below |
| 802.15.4 module (CC2530/XBee-class) or C6/H2 board | Zigbee/Thread, UART/native | ~$6–15 | see Zigbee below |
| CAN transceiver (SN65HVD230) | CAN bus, ~$3 | ~$3 | Car Mode (listen-only vehicle bus) |
| GPS (u-blox NEO-class) | UART | ~$10 | GPS-tagged logs/wardriving, signed-report locations |
| IR TX/RX | infrared | ~$2 | IR census/replay-class tools (parity union) |
| Ethernet (W5500) | wired LAN, SPI | ~$8 | Camera Census on wired CCTV networks without joining Wi-Fi |

## What each headliner becomes with adapters

- **FPV Watch** — RX5808: built. +GPS: every lock geo-tagged. +LoRa:
  locks relayed to a second unit kilometers away (a true remote drone
  sentry). +directional antenna (passive, no electronics): range and
  bearing.
- **Camera Census** — +Ethernet: wired CCTV networks. +CC1101: the
  wireless-camera census extends to sub-GHz AV senders. +GPS: site-survey
  mode.
- **Mesh sensing (Phase 2)** — Wi-Fi mesh is room-scale; **LoRa mesh is
  neighborhood-scale.** This is the adapter that turns mesh from a demo
  into the product: multi-node detection, cooperative localization, and
  Overwatch links that survive being out of Wi-Fi range.
- **Blue detection** — +CC1101: sub-GHz trackers/beacons join the
  fingerprint packs. +802.15.4: Zigbee/Thread devices join the census —
  hidden smart-home sensors become a detection category.
- **Car Mode** — CAN transceiver is the whole feature's gate; +GPS makes
  it a trip-logged vehicle audit.

## LoRa — what we get (SX1276/SX1262, 915 MHz US)

1. **Real mesh.** Kilometer-class links between units at milliwatts:
   cooperative detection and localization stop being theoretical.
2. **Meshtastic compatibility.** The largest existing LoRa community
   network — a node mode puts our device on their map and their users in
   our funnel. (Meshtastic is GPL-3.0; merge rules apply.)
3. **Off-grid alert relay.** A Sentry unit at a property can report a
   lock/alert to the unit in your pocket with no Wi-Fi, no cell, no cloud.
4. **LoRaWAN census.** Operators and gateways identified from the air
   (already a SquachWatch merge item) — with a LoRa radio we hear the
   traffic itself, not just the Wi-Fi side.

## Zigbee / Thread (802.15.4) — what we get

1. **Smart-home census.** Zigbee bulbs, plugs, locks, and sensors
   announce their presence; a room sweep gains a whole device class the
   Wi-Fi/BLE picture misses — including sensors someone hid.
2. **Network mapping.** PAN IDs, coordinators, routers, end devices —
   the shape of a home's Zigbee/Thread mesh, exportable like the camera
   census.
3. **A runnable home for Minino.** The merge pool's only 802.15.4 source
   (ESP32-C6) becomes a first-class citizen instead of a reference.
4. **Board-path note:** ESP32-C6/H2 carry this radio natively — the
   strongest single argument for a C6 variant in the ~10-board list.
   Classic-ESP32 boards take the UART module instead.

## How features must be specced from now on

Every feature entry in CURATED-FEATURES.md carries an implicit row here.
When a feature is added, its adapter expansions are written into this
matrix in the same pass — a feature with no expansion row is a spec bug,
per Joshua's rule.
