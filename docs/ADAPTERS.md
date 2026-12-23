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

## Board #1 pin map — CYD ESP32-2432S028 (verified Dec 23, 2026)

Source: ShillehTek DS-AJ001 §5.1 (V0.1 schematic) + ESP32 / ESP32-S
datasheets, cross-checked in `docs/DATASHEET-AUDIT.md`. This is the
budget every adapter plan on board #1 must fit — no other pins exist.

**Already owned by the board (never free):**

| Lines | Owner |
|---|---|
| GPIO14/13/12/15/2, RST=EN | Display SPI (SCK/MOSI/MISO/CS/DC) |
| GPIO21 | Backlight gate (Q2) — it sits on P3 pin 1 but is **not** a free GPIO |
| GPIO25/32/39/33/36 | XPT2046 touch (CLK/MOSI/MISO/CS/IRQ). GPIO36 PENIRQ has a board-fitted external 10 kΩ pull-up (R3); GPIO34–39 have **no internal** pull-ups/downs |
| GPIO18/19/23/5 | microSD SPI (SCK/MISO/MOSI/CS) |
| GPIO4/16/17 | RGB LED cathodes (LOW = on). **GPIO17 is RESERVED for the RGB LED (Joshua, Dec 23, 2026) — it is not available to any adapter, in any plan, reduced form included. "The LED colour stays."** |
| GPIO26 | Speaker amplifier input (DAC2) |
| GPIO34 | Light sensor divider (input-only, ADC1_CH6) |
| GPIO1/3 | UART0 — CH340C USB-serial, also on the P5 header |

**Adapter ports (Joshua, Dec 23, 2026):**

- **CN1 is the STANDARD primary adapter port** — GND, GPIO22, GPIO27,
  3V3: two bidirectional lines plus power. Every adapter standardises
  on CN1 first.
- **P3 is the companion port.** Its unique line is GPIO35,
  **input-only**, for analog / interrupt / status duties (RSSI, GDO,
  pulse counting). P3 carries **no power pin**, so **no adapter
  standardises on P3 alone** — P3 only ever accompanies CN1.
- **GPIO17 is RESERVED for the RGB LED** (see above). It appears in no
  adapter allocation below; earlier plans that borrowed it (RX5808 LE,
  LoRa CS, W5500 CS) were re-planned Dec 23, 2026 — see each row.

**The whole expansion budget:**

| Line | Where | Direction | Notes |
|---|---|---|---|
| GPIO22 | CN1 (also on P3) | in/out | CN1 primary line; fully free |
| GPIO27 | CN1 | in/out | CN1 primary line; board-fitted external 10 kΩ pull-up (R18) — idles high |
| GPIO35 | P3 | **input only** | companion-port line only; no pull-up/down; ADC1_CH7; analog/interrupt/status duties (RSSI, GDO, pulse counting) |
| GPIO17 | board trace | output | **RESERVED — RGB LED only; never an adapter line** |

**What that means, stated plainly: board #1 fits ONE bus adapter at a
time.** Every SPI adapter below wants the same 22/27/35 lines, and the
CC1101's chip-select is tied low (permanently selected), so no second
SPI device may share its lines at all. The adapter shelf above is the
product line across all boards; on board #1 the fits are alternatives,
not a stack. Per-adapter verdicts:

| Adapter | Board #1 wiring | Verdict |
|---|---|---|
| CC1101 | **CN1-first:** 22=SCLK, 27=SI on CN1, power from CN1; 35=SO on companion P3 (input-only line carrying an input — correct direction), CSn tied GND, GDO unwired (RSSI polled) — as built in `src/features/scan/subghz_scan.cpp` | ✅ fits; owns 22/27/35 while fitted |
| RX5808 (FPV) | **CN1:** 27=DATA, 22=CLK; **P3 companion:** 35=RSSI (analog in). **LE is NOT a GPIO** — GPIO17 is reserved for the RGB LED, GPIO35 is input-only and cannot drive LE, and a fixed-level LE does not work (RTC6715 datasheet: LE must be LOW while bits shift, then pulse to latch; tied LOW never latches, tied HIGH violates the transfer condition). LE is therefore **derived on the adapter** from CLK by an idle-detect (missing-pulse) circuit: LE stays LOW while clocks arrive and pulses after CLK goes idle; firmware guarantees an inter-frame idle gap after every write (see `docs/FPV-WATCH.md`) | ⚠ fits only with the derived-LE adapter carrier — a plain direct-wired RX5808 no longer fits board #1; mutually exclusive with CC1101 (same lines); derived-LE circuit is design/bench-owed, not verified |
| PN532 | **I2C mode**: 22=SCL, 27=SDA, IRQ=35; RST not wired (reset via I2C config / power cycle) | ✅ fits; exclusive with UART adapters on 22/27 |
| Si4732/Si4735 (Grid-Down Emergency Radio) | I2C on 22=SCL, 27=SDA | ✅ fits — and unlike the SPI fits, I2C is a true bus: it can **share** 22/27 with the PN532 (different addresses) |
| LoRa SX1276/SX1262 | SPI would be CN1 22/27 + P3-companion 35, but there is **no legal CS line**: GPIO17 is reserved, GPIO35 is input-only, and — unlike the CC1101 — no documented tied-low NSS configuration is claimed for SX1276/SX1262 (NSS frames each transaction; its rising edge terminates it), so the CC1101 GND-tie trick is **not** borrowed here | ❌ **does not fit board #1** in any form after the GPIO17 reservation. LoRa is a board-variant adapter: it needs a board with a real driven CS output (RST/DIO0 budgeting is then that board's question). The earlier CS-on-GPIO17 reduced form is withdrawn, not reduced further |
| GPS (UART) | UART2 remapped: 22=TX, 27=RX — or the P5 UART0 header (shared with the CH340C: debug/upload contention, documented) | ✅ fits; exclusive with PN532-I2C and CAN on 22/27 |
| PMS5003 (UART, Grid-Down) | same UART pool as GPS | ✅ fits; GPS and PMS5003 cannot both use 22/27 |
| CAN transceiver (SN65HVD230) | TWAI TX/RX on 22/27 | ✅ fits; same UART-pool contention |
| W5500 Ethernet | SPI class: CN1 22/27 + P3-companion 35, but it needs a real, toggling CS (each SPI frame is CS-framed) — GPIO17 is reserved and no tied-low CS is claimed for the W5500 | ❌ **does not fit board #1** after the GPIO17 reservation; Ethernet is a board-variant adapter for boards with a real driven CS output. The earlier CS-on-GPIO17 form is withdrawn |
| IR TX/RX | TX on 27, RX on 35 | ✅ fits when no SPI adapter is fitted |
| Geiger counter (Grid-Down) | pulse input on GPIO35 (P3 companion — pulse counting is a named GPIO35 duty); power/ground come from CN1, so this is **not** a P3-alone standardisation; the tube board's output must be push-pull or externally pulled (no internal pull on 34–39) | ⚠ third claimant on GPIO35 (CC1101 SO / RX5808 RSSI / PN532 IRQ) — one at a time |
| ESM daughterboard | interface pins **unassigned** in its spec | ⚠ must be budgeted from this map when designed, CN1-first with P3 as companion only and GPIO17 reserved; nothing is reserved |

## How features must be specced from now on

Every feature entry in CURATED-FEATURES.md carries an implicit row here.
When a feature is added, its adapter expansions are written into this
matrix in the same pass — a feature with no expansion row is a spec bug,
per Joshua's rule.
