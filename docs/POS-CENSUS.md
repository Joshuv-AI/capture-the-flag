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

### Signal 4 — Hostnames / DHCP / mDNS / BLE presence. NOT GROUNDED for POS specifically (Square BLE name pattern excepted — Signal 5 below).

See below. The census record format carries fields for these (the Door
Census record shape already does — `docs/DOOR-SIGNATURES.md` keys on
"MAC OUI, DHCP hostname patterns" per device), but no POS-specific
hostname pattern, mDNS service type, or BLE advertisement/company-ID
for any register or terminal vendor was grounded at code/data level in
this pass, so none is claimed. These fields ship empty until a build
lane grounds them from captures or vendor documentation that meets the
Confidence Rule. **Exception added by the Square refinement below:**
the Square Reader's advertised BLE local name is grounded (Signal 5);
that grounds one vendor's BLE name pattern, not the class.

## Square refinement (Joshua, Dec 24, 2026, 5:34–5:35 AM ET — locked in 5:35 AM)

Joshua's refinement, worked out on the call: Square has no vendor
network identity of its own when the POS is the Square app on a regular
tablet — the tablet carries its maker's OUI, and nothing about its MAC
says "register." Square's tells are instead **(a)** its Bluetooth card
reader advertising nearby, and **(b)** the tablet/register talking to
Square's servers. Joshua confirmed he wants detection to be able to
see/tell both. Grounding pass for the two tells:

### Signal 5 — Square Reader BLE advertisement (tell a). Name pattern GROUNDED; service UUID / manufacturer data NOT GROUNDED.

The Square Reader (contactless + chip, 1st and 2nd generation) is a
BLE peripheral that advertises a local name of the form
**`Square Reader NNNN`** — "Square Reader" plus the last four digits
of the reader's serial. Grounded at code/data level by two
independent sources:

- **Fieldwatch** (open-source BLE/Wi-Fi fingerprint catalog, MIT;
  github.com/OffGridPete/Fieldwatch), CHANGELOG Catalog 128:
  "Square matches Square Reader plus a space and four digits" — the
  catalog's Square signature is exactly this advertised-name pattern.
- **Square's own developer forum** (developer.squareup.com, Android
  Mobile Payments SDK 2.7.0 pairing report): the Android pairing
  notification for the reader reads "Square Reader 1182", the 1182
  being the reader's serial ending — Square's own stack surfacing the
  same advertised name.

The census matches this name pattern in BLE advertisements the
platform already hears (passive scan only — it never connects to,
bonds with, or reads GATT from a reader; connection is interaction
and the boundary forbids it). **Not grounded, named not claimed:**
no Square Reader service UUID, manufacturer-data/company-ID payload,
or advertisement byte layout was found in the sources pool or in
public code-level material in this pass, so none is asserted — the
name pattern is the whole of this signal until a build lane grounds
more from a bench capture of a real reader.

### Signal 6 — Square-server destinations on the LAN (tell b). GROUNDED (endpoints, from Square's own documentation); presence inference only.

A Square POS device — dedicated hardware or the app on a tablet —
must reach Square's servers to work, and Square publishes exactly
what it must reach. Square's official "Set up network requirements
for Square hardware" page (squareup.com/help, article 8348) states
Square devices require allowlisting **all subdomains of
`squareup.com`, `issquareup.com`, `squareup1.com`, `squareup2.com`,
`squarecdn.com`, `cash.me`, `cash.app`, `sqaddons.com`,
`health.afterpay.com`**, and that **all traffic to Square servers is
HTTPS on port 443** with TLS certificate pinning. Square staff's
community answer adds the Register app's specific endpoints:
`squareup.com:443` and `api.squareup.com:443`. The same page also
publishes Square server IP ranges (US `74.122.184.0/21`, APAC
`103.31.216.0/22`, Europe `185.57.56.0/22`).

What the census can passively observe of this, on a LAN the device is
legitimately on, using machinery the platform already carries:

- **DNS queries** for `*.squareup.com` / `api.squareup.com` etc. from
  a LAN host — visible where the platform sees the LAN's DNS traffic
  (the M35 Pocket Shodan LAN census host list is the join key: the
  querying host's MAC/IP).
- **TLS SNI** in the ClientHello of the host's outbound 443 flows —
  the M370 TLS SNI capture machinery (GhostESP-derived, W5500
  Ethernet) already extracts SNI from observed traffic; SNI names the
  destination domain before encryption starts.
- **Destination IPs** in Square's published ranges, from the M35 host
  list / flow observation — weakest of the three (shared AWS/GCP
  hosting blurs IP-only attribution; the published ranges are
  Square's own, so a hit is corroboration, not proof).

**Limits, stated plainly:** the traffic is encrypted and
certificate-pinned — observation yields **destinations and metadata
only, never content**. This signal is **presence inference**: a host
resolving and connecting to Square's endpoints is *probably* running
Square POS (a browser visiting squareup.com, or another Square
product on the same host, can produce the same destinations), and a
Square device on a different network segment, behind encrypted DNS
(DoH/DoT to an outside resolver), or simply idle produces no signal
at all. The census records it as inference beside the host's census
record — never as a register verdict on its own, and it never
intercepts, proxies, or touches the traffic: observation of traffic
already visible on a network the device is legitimately on, nothing
sent.

### Signal 7 — Square OUI for dedicated Square hardware. GROUNDED (correction to the first pass).

Square's network-requirements page (same article 8348) states:
**"Square's MAC OUI: `44:59:25`"** — "this prefix is owned by Square
and should not be used by any other device vendors" — plus three
older partial prefixes for older hardware (`2C:D1:41:D`,
`8C:47:6E:5`, `1C:59:74:6`; 28-bit-style partials, resolve the full
boundary before attributing, same caution as the Verifone MA-M
blocks). This applies to **dedicated Square hardware** (Terminal,
Register, Handheld, Kiosk) and makes those devices OUI-detectable
via Signal 1 like any other vendor — the first pass's "Square
hardware not claimed OUI-detectable" is withdrawn. It does **not**
apply to the Square app on a third-party tablet/phone, which keeps
its maker's OUI; Signals 5–6 are the tells for that (much more
common) case.

### Confidence note for Square as a whole

Square coverage is **inference, weaker than an OUI hit**. A Verifone
OUI match names the device's maker from its factory MAC; the Square
tells name a *peripheral's advertised name* (Signal 5 — strong for
"a Square Reader is nearby," silent on which host it serves) and a
*host's destinations* (Signal 6 — probabilistic, absence proves
nothing). Only Signal 7 (dedicated hardware) reaches OUI-grade
confidence. Census records must carry which Square signal fired and
this confidence distinction with them; a Square record is reported
as "Square indicated (BLE reader / Square-server traffic / Square
OUI)," never flattened into the same certainty as an OUI-identified
terminal.

### Not grounded in this pass (named, not hidden)

- **NCR (modern):** no current NCR Voyix POS-terminal OUI block
  verified; only the legacy AT&T-era `08:00:0E` (Wireshark manuf).
- **Toshiba Global Commerce Solutions:** the registrant exists as a
  separate IEEE entry (named on networklookup's Toshiba page), but its
  specific blocks were not retrieved in this pass — not asserted.
- **Square / Block:** CORRECTED by the Square refinement below
  (Dec 24, 2026, 5:34–5:35 AM ET): this pass missed a Square OUI —
  Square's own network-requirements documentation states one
  (`44:59:25`, dedicated Square hardware only). Tablet-based Square
  POS still has no Square OUI (see Signal 7 note). (Square's supported
  receipt printers — Epson TM-T88 / Star TSP100 class, per IMD's
  ESC/POS write-up — remain detectable as printers via Signals 1–3.)
- **POS-specific hostnames, mDNS service types, BLE advertisements**
  for registers/terminals: ungrounded (Signal 4) — except the Square
  Reader BLE name pattern, grounded by the refinement (Signal 5).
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
