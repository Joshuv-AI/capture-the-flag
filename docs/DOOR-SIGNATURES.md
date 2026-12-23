# Door Signatures — brand & type fingerprint matrix

**Status: v1 research matrix (Dec 23, 2026).** Companion to
`DOOR-CENSUS.md`. Every row states *which channels* identify the device
and *how the signature gets verified* before it ships in a definition
pack. Nothing ships on a guess: a signature is pack-ready only after a
passive capture matched against ground truth (vendor app / the unit
itself). Joshua's Ring doorbell and Eufy lock are fixtures #1 and #2.

## Signature channels (what we listen to)

- **BLE advertisements** — local name, vendor service UUIDs (often a
  proprietary 128-bit GATT service), manufacturer data, address type
  (random resolvable = privacy-aware stack, public = older/cheaper).
- **Wi-Fi** — MAC OUI, DHCP hostname patterns, probe behavior, cloud
  check-in cadence (visible as traffic shape, never content).
- **mDNS / SSDP** — several hubs and bridges announce services on the
  LAN; doorbells that expose anything locally show up here.
- **Zigbee** (adapter/C6) — the ZCL **Door Lock cluster (0x0101)** is
  a standards-level giveaway: a device speaking it *is* a lock,
  whatever the brand. Manufacturer codes refine it to a maker.
- **Z-Wave** (adapter) — **Door Lock command class (0x62)** is the
  equivalent tell.
- **Sub-GHz** (CC1101) — fob/openers territory: frequency (315 / 390 /
  433 MHz), modulation, rolling vs. static code (Echo Guard verdicts).
- **RFID field** (PN532) — reader presence for hotel/access doors.

## The pattern that matters most: hub vs. direct

Doorbells and locks split into two architectures, and they look
completely different on the air:

- **Direct** (Ring, Nest, most Wi-Fi locks): the door unit itself is
  on Wi-Fi, chatty, cloud-checked — easy census, rich fingerprints.
- **Hubbed** (Eufy + HomeBase, Blink + Sync Module, Arlo + base):
  the door unit talks a private short-range link to its hub; the
  *hub* is the network-visible device. Census must identify the hub
  and infer its doors — and posture questions move to the hub (local
  storage vs. cloud is decided there).

## Brand matrix — locks

| Brand / line | Radios | Strongest signatures | Notes |
|---|---|---|---|
| Eufy (fixture #2) | BLE + Wi-Fi (or HomeBase) | BLE vendor service, Wi-Fi OUI/hostname | Direct and hub variants both exist — census must say which |
| August | BLE + Wi-Fi (bridge) | BLE name/service, bridge on LAN | Yale's sibling platform (both ASSA ABLOY) — shared fingerprint family |
| Yale | BLE / Zigbee / Z-Wave modules | Door Lock cluster/CC, module-dependent | Same hardware, three radios — the adapter-first showcase |
| Schlage (Encode etc.) | Wi-Fi or Z-Wave | Wi-Fi OUI/hostname, or CC 0x62 | Encode = direct Wi-Fi; Connect = Z-Wave |
| Kwikset (Halo, Premis) | Wi-Fi / BLE / Zigbee / Z-Wave | varies by line | Widest radio spread of any lock brand |
| Lockly | BLE + Wi-Fi | BLE service, Wi-Fi | fingerprint/PIN-pad models |
| Ultraloq (U-tec) | BLE / Wi-Fi / Z-Wave | BLE service | bridge-based Wi-Fi |
| Level Lock | BLE only | *almost none* — deliberately stealth | The hard case: looks like a dumb lock, whispers rarely. Census flags "probable smart lock, low confidence" from sparse BLE only — honesty over false ID |
| Aqara | Zigbee | Door Lock cluster + Aqara manufacturer code | hub-centric (Matter/Thread on newer) |
| Nuki (EU) | BLE + bridge | BLE service | bridge is the LAN-visible part |
| Danalock | Z-Wave / BLE | CC 0x62 / BLE | |
| Wyze Lock | BLE + gateway | gateway on Wi-Fi | lock itself is BLE-quiet |

## Brand matrix — doorbells

| Brand / line | Architecture | Strongest signatures | Notes |
|---|---|---|---|
| Ring (fixture #1) | direct Wi-Fi, cloud | Wi-Fi OUI/hostname, BLE during setup, cloud cadence | the canonical direct doorbell |
| Eufy | HomeBase hub (local storage) | the *hub* on Ethernet/Wi-Fi | doorbell itself is RF-quiet by design — posture story is "local, no cloud" |
| Nest (Google) | direct Wi-Fi (Thread on newer) | Wi-Fi OUI, Google mDNS presence | |
| Blink | Sync Module hub | hub on Wi-Fi | battery doors sleep — census sees check-in bursts |
| Arlo | hub or direct | both patterns exist | |
| Reolink | direct Wi-Fi / PoE | ONVIF/RTSP surface | posture = camera rules (unauth RTSP check applies) |
| Amcrest / Lorex | direct, local-first | ONVIF, RTSP | same camera-posture machinery |
| UniFi Protect | local NVR | UniFi discovery on LAN | prosumer outlier: no cloud needed |

## Garage, gates, access, cars

- **Garage:** Chamberlain/MyQ and Genie Aladdin announce on Wi-Fi
  (hub pattern); the *remotes* are the sub-GHz story — Security+
  rolling code vs. legacy DIP-switch static code is the single most
  valuable verdict in this class (Echo Guard already grades it).
- **Gates:** LiftMaster / Mighty Mule / Ghost Controls — sub-GHz
  remotes, controller boxes mostly RF-silent; census = fob traffic +
  any Wi-Fi add-on modules.
- **Access / hotel:** HID-class readers (125 kHz prox, 13.56 MHz),
  MIFARE/EM doors — PN532 hears the reader side; the *panel* is
  usually wired and silent, so census reports "RFID door, reader
  detected" and no more. No invented panel data.
- **Cars:** keyless entry = LF wake (125 kHz) + UHF answer
  (315/433 MHz). Detection and classification only — this class never
  gets a posture probe.

## Verification protocol (how a row becomes a pack entry)
1. Passive capture beside the real unit (fixtures first: Ring, Eufy).
2. Ground-truth check against the vendor app: make, model, firmware,
   radios — the app is the label.
3. Signature written with a confidence field: *verified* (captured +
   ground-truthed), *reported* (public documentation), or *inferred*
   (family resemblance) — the pack and the UI both carry the level,
   and inferred IDs display as "probable."
4. Re-capture on firmware updates during pack maintenance; a changed
   advertisement is a definition update, same as every other pack.
