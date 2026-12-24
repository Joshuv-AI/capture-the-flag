# Register / POS Census — Blue Team premises census (DETECTION ONLY)

**Status: design-only (Dec 24, 2026). New item from Joshua (Dec 24, 2026,
5:22 AM ET), matrix row M674.** Sibling of the Door Census (M54, Blue)
and the Camera Census (M31, Red): same census shape — discover,
identify, log — pointed at cash registers and point-of-sale terminals.

## The boundary (Joshua, Dec 24, 2026 — locked, stated on the row itself)

> "We're not going to do anything with cash registers but I know you
> can detect them — see what we can do about that."

**Detection and logging only.** This feature identifies POS/register
systems present on a network and records them in the census log. It
does **not** connect to, log into, transact with, print to, probe for
posture, or take any action against a register or terminal — and,
unlike the Door Census, it has **no Red pair and never will**: there is
no Threshold-Lab analogue for registers. Any future lane proposing
interaction with a detected register is out of scope by this boundary,
not by omission.

## What is actually detectable — feasibility pass (Dec 24, 2026)

Confidence Rule applied: every fingerprint claim below cites a
code/data-level source. Anything not grounded that way is listed under
"Not grounded" and is **not** asserted.

### Signal 1 — Vendor OUI (MAC prefix). GROUNDED, primary signal.

Registers and payment terminals are overwhelmingly wired Ethernet or
Wi-Fi devices with factory MACs, and the major POS vendors hold their
own IEEE MA-L/MA-M blocks. The census matches observed MACs against the
POS-vendor subset of the IEEE registry — the same OUI engine the
project already carries (M108 OUI-based device identification, M562
signature classes, M563 OUI Database; merge source OUI-Spy Unified
Blue, MIT, in `MERGE-POOL.md`). Per-vendor blocks verified against the
IEEE registry in this pass (via networklookup.com's IEEE-registry
vendor pages, which reproduce the MA-L/MA-M assignments):

| Vendor | Grounded blocks | Source |
|---|---|---|
| **Verifone** | MA-L: `00:0B:4F`, `60:C7:98`, `88:BF:35`, `A4:60:11`, `E8:05:DC`. MA-M (28-bit, VeriFone Systems (China)): `50:FA:CB:8`, `18:C3:F4:6`, `C8:2C:2B:8` — 28-bit blocks are shared allocations; resolve the full 28-bit boundary before attributing | networklookup.com/mac/vendor/verifone/ (IEEE MA-L + MA-M) |
| **Ingenico** | MA-L ×7: `54:7F:54`, `54:E1:40` (INGENICO, Valence FR); `38:EF:E3`, `B4:00:16`, `10:1E:DA`, `44:D4:7F` (INGENICO TERMINALS SAS, Suresnes FR); `00:03:81` (Ingenico International, AU). Source states MA-M/MA-S were exhaustively searched: zero further blocks | networklookup.com/mac/vendor/ingenico/ (IEEE MA-L; MA-M/MA-S negative result) |
| **Epson** (receipt printers — the register's most visible peripheral) | `00:00:48` Seiko Epson Corporation in both nmap-mac-prefixes (generated from the IEEE OUI listing) and the Wireshark `manuf` file; further Seiko Epson blocks are listed by udger.com's IEEE-derived vendor page (e.g. `00:26:AB`, `38:1A:52`) — udger is a secondary compilation, so blocks beyond `00:00:48` are pack-build inputs to re-verify against the IEEE listing, not asserted here | nmap-mac-prefixes (svn.nmap.org); Wireshark manuf; udger.com/resources/mac-address-vendor-detail?name=seiko_epson_corporation |
| **Toshiba TEC** (POS/printers; Toshiba Global Commerce Solutions is the ex-IBM POS line) | `C8:3A:1B` registered to Toshiba TEC Corporation Inc, named as a separate IEEE registrant on the Toshiba vendor page. The plain-"Toshiba" 12 MA-L blocks on the same page are identified there as predominantly laptop/notebook NICs (Dynabook) — **not** POS evidence, and the census must not count them as such. Legacy `00:00:39` Toshiba Corporation appears in nmap-mac-prefixes / IEEE-derived lists | networklookup.com/mac/vendor/toshiba/ (IEEE MA-L); nmap-mac-prefixes |
| **NCR** | Legacy only: `08:00:0E` "Ncr/At&T" in the Wireshark `manuf` file. **No current NCR / NCR Voyix POS-terminal block was grounded in this pass** — see Not grounded | Wireshark manuf (git.launchpad.net mirror) |

### Signal 2 — Receipt-printer service presence (port 9100). GROUNDED as a class signal.

Network receipt printers (Epson TM series, Star TSP series, Bixolon)
listen on raw TCP **9100** (the JetDirect convention) for ESC/POS jobs:
itsPOS's installer documentation for the Epson TM-T20III states the
protocol outright ("ESC/POS on raw TCP port 9100", USB VID `04B8`),
and practitioner write-ups for the Epson TM-T82 confirm a network TM
printer "listens on TCP port 9100 and accepts one raw print session at
a time". **Boundary application:** the census records port-9100
presence only as already observed by the platform's LAN census data
(M35 Pocket Shodan machinery) — it never opens a print session, sends
ESC/POS bytes, or prints anything. A 9100 listener corroborates a
printer; it is not proof of a register (office printers share the
convention), so it scores as corroboration beside an OUI/hostname hit,
never as a standalone register verdict.

### Signal 3 — ePOS / web service presence. GROUNDED as a class signal.

Network-capable Epson TM printers accept Epson's ePOS-Print over HTTP
(Epson's own XML/SDK calls sent over HTTP to the printer — described in
the TM-T82 driver comparison, matthewswong.com). As with 9100: presence
observed in LAN census data corroborates an Epson POS printer; the
census sends it nothing.

### Signal 4 — Hostnames / DHCP / mDNS / BLE presence. NOT GROUNDED for POS specifically.

See below. The census record format carries fields for these (the Door
Census record shape already does — `docs/DOOR-SIGNATURES.md` keys on
"MAC OUI, DHCP hostname patterns" per device), but no POS-specific
hostname pattern, mDNS service type, or BLE advertisement/company-ID
for any register or terminal vendor was grounded at code/data level in
this pass, so none is claimed. These fields ship empty until a build
lane grounds them from captures or vendor documentation that meets the
Confidence Rule.

### Not grounded in this pass (named, not hidden)

- **NCR (modern):** no current NCR Voyix POS-terminal OUI block
  verified; only the legacy AT&T-era `08:00:0E` (Wireshark manuf).
- **Toshiba Global Commerce Solutions:** the registrant exists as a
  separate IEEE entry (named on networklookup's Toshiba page), but its
  specific blocks were not retrieved in this pass — not asserted.
- **Square / Block:** no Square/Block OUI grounded. Block's own 10-K
  describes Square Register/Terminal as dedicated Android-class
  hardware; any MAC on one would carry the silicon/module maker's OUI,
  not a Block block, so OUI detection of Square hardware is **not
  claimed feasible** on this pass's evidence. (Square's supported
  receipt printers — Epson TM-T88 / Star TSP100 class, per IMD's
  ESC/POS write-up — remain detectable as printers via Signals 1–3.)
- **POS-specific hostnames, mDNS service types, BLE advertisements**
  for registers/terminals: ungrounded (Signal 4).
- **Sources pool:** the in-pool `sources/` tree contains **no** nmap
  checkout and **no** OUI registry file (grep pass, Dec 24, 2026) —
  the POS vendor pack must be built from the IEEE registry at pack
  build time and delivered as a definition pack over M57, exactly like
  the KARR verdict pack (M93/FA-1). `data/` today holds only
  `atm_malware_wall.json` and `karr_verdicts.json`; there is no OUI
  dataset in the repo yet.

## Shape of the feature (when built)

- **Collector:** the census pattern the siblings already use — passive
  observation (ARP/DHCP/mDNS/BLE advertisements the platform already
  hears) plus the LAN host list the M35 census machinery produces;
  dedupe by MAC, one record per device, every observed IP carried
  (mirrors the Camera Census collector's DECIDED window/dedupe shape
  in `src/features/camera_census.h`, without its active probes — this
  census sends **no** POS-directed traffic of its own).
- **Matching:** OUI/signature matching rides the existing fingerprint
  engine (M10/M108/M562 classes); the POS vendor set is a signed
  definition pack (M57 pipe), so new vendor blocks land as data, not
  firmware.
- **Record:** per device — MAC, IPs, vendor (when an OUI matches),
  class (register / payment terminal / receipt printer /
  POS-peripheral-unknown), which signals fired, first/last seen.
  Confidence follows the Door Census ladder (class-level → reported);
  an unmatched device is logged as an unknown LAN host by the regular
  census, never guessed into a register.
- **Logging:** census snapshots ride the logging-for-improvement Tier 2
  pattern already recorded on M54 (snapshots diffed over time — a
  register appearing/disappearing between snapshots is the signal).
- **No posture grade.** Camera/Door censuses grade posture; grading a
  register would require probing it. This census reports presence and
  identity only. That omission is the boundary, applied.

## Navigation

Blue → **Premises & Doors**, Tile, beside the Door Census (M54) — the
Blue census family home: M54/M55 live there in the Dec 24 revamp
taxonomy (`NAVIGATION-MODEL.md` revamp §, category 6), and the Camera
Census's Red home (Red → Cameras) is the offensive mirror this feature
deliberately does not have. Assignment line: `NAVIGATION-ASSIGNMENTS.md`
Part 2, M674.
