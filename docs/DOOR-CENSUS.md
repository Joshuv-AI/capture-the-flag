# Door Census & Posture — smart doors, locks, and doorbells

**Status: locked feature (Dec 23, 2026).** First test fixtures are
Joshua's own units: a Ring doorbell and a Eufy smart lock. The
Paired-Feature Rule was applied at birth: Blue census/posture, Red
self-test counterpart (Threshold Lab).

## Why doors

A smart door is a computer that guards a physical opening, and it
advertises itself like every other computer: BLE beacons, Wi-Fi
presence, Zigbee/Z-Wave chatter, sub-GHz fob traffic. Before anyone can
trust or test a door, they have to *know it's there and what it is*.
That census — plus an honest grade of how the door protects itself —
is the feature. It is the Camera Census pattern applied to the
perimeter, and it reuses the same machinery: fingerprint packs,
detail views, posture grades, signed reports.

## Detection & classification (Blue)

| Door class | Examples | How it's seen |
|---|---|---|
| Smart deadbolts / knob locks | Eufy, August, Yale, Schlage, Kwikset | BLE advertisements, GATT service UUIDs, vendor OUIs, Zigbee/Z-Wave (adapter) |
| Video doorbells | Ring, Eufy, Nest, Blink, Arlo | Wi-Fi presence + cloud check-ins, BLE setup beacons, mDNS |
| Garage openers | Chamberlain/MyQ, sub-GHz fob systems | Wi-Fi, 315/390 MHz fob frames (CC1101) |
| RFID doors | hotel locks, access badges | PN532 field detection, reader beacons |
| Access control | maglocks, keypads, Wiegand/OSDP panels | panel radios, keypad BLE/Wi-Fi, fob traffic |
| Gate openers | residential/commercial | sub-GHz fob frames, loop/controller radios |
| Car keyless entry | fob + LF wake systems | detection/classification only |

Per door, the census records: class, make/model where the signals
honestly support it (and "unknown smart lock" when they don't — no
guessing), radios and channels, identifiers (MAC, BLE address type,
Zigbee IEEE), RSSI/location-in-place, first/last seen. Doors join
Know Your Normal like everything else: a *new* door device appearing
at a place is a Blue alert category of its own.

## Door Posture (Blue)

Per-door checks, graded in the same plain language as cameras:
- Link encryption on the control channel (BLE LE Secure Connections
  vs. legacy pairing vs. none)
- Authentication demanded before state changes — or not
- Fob type: rolling code vs. static code (Echo Guard's Replay Watch
  verdicts feed straight in here)
- Firmware currency vs. the definition pack
- Known-vulnerability verdicts from the packs (passive fingerprint →
  verdict, zero transmission — the pattern locked from the HaleHound
  study)
- Doorbell-specific: is the video stream authenticated and encrypted
  end to end, is any LAN stream exposed unauthenticated, does the
  unit announce itself to the whole network

## Threshold Lab (Red pair — self-test only)

Against doors in the user's **confirmed inventory** (starting with
Joshua's own Ring and Eufy), behind hold-to-confirm, the device runs
the attempts a stranger's tool would try first — unauthenticated
connection, unauthenticated read, state-change request without
pairing — and records the only acceptable result: **refused**. A door
that answers something it shouldn't have fails loudly, with the
exchange logged as evidence for the report (and for a vendor support
ticket or a return decision). The test proves resistance; it never
performs the action — no unlock command exists in this feature, no
stream-interruption exists in this feature, against any door,
including ours. That absence is the design, the same way the ESM
board's missing transmit chain is.

## Test plan on the real fixtures
1. Census pass at home: both units detected and classified from
   advertisements alone; fields verified against the units' actual
   make/model before the fingerprints ship in a pack.
2. Posture pass: grades generated; each check's claim verified against
   the vendor app/settings on the same units.
3. Threshold Lab pass: probes refused by both units; refusals logged.
   Anything else stops the line and gets written up before any pack
   ships.
