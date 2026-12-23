# Parity Enumeration — per-repo feature pass against upstream sources

**Built:** Dec 23, 2026. **Purpose:** close the caveat carried in
`PARITY-MATRIX.md` — that MERGE-POOL.md never enumerated Marauder, Bruce, and
GhostESP feature-by-feature, so the matrix's 117 rows were only as complete as
our secondary sources. This pass enumerates each pool member's OWN feature
list from its primary source (GitHub README, wiki, or docs site), diffs it
against matrix rows M1–M117, and lists every feature the matrix does not have.

**This file does not edit PARITY-MATRIX.md.** New features below are
candidates for a future matrix amendment pass; dispositions are proposals
with reasons, not decisions.

**Method:** seven parallel enumeration lanes, text fetch only (no repo
clones, no source-code audits). Counts are of upstream-*named* features at
the granularity upstream names them. "Covered" counts are mapping lines —
one upstream feature mapped to one matrix row; several lanes mapped groups
of upstream items through a single line, so per-repo
enumerated ≠ covered + new in every case (noted where it matters).

## Totals

| Repo | License | Enumerated | Covered (mapping lines) | NEW |
|---|---|---:|---:|---:|
| ESP32Marauder | MIT | 97 | 25 | 72 |
| Bruce | AGPL-3.0 | 107 | 25 | 82 |
| GhostESP (Revival) | GPL-3.0 | 162 | 44 | 118 |
| Evil-M5Project | MIT | 111 | 35 | 76 |
| SquachWatch-CYD | GPL-3.0 | 83 | 58 | 25 |
| ESP32-DIV | MIT | 49 | 21 | 28 |
| Minino | AGPL-3.0 (see honesty note) | 63 | 40 | 23 |
| M5Stick NEMO | Custom / NOASSERTION | 25 | 11 | 14 |
| Flock-You | MIT | 18 | 11 | 6 |
| OUI-Spy Unified Blue | MIT | 32 | 14 | 8 |
| Sky-Spy | MIT | 14 | 8 | 3 |
| Chasing Your Tail NG | MIT | 15 | 7 | 4 |
| ESP32 AirTag Scanner | **none stated** | 3 | 2 | 0 |
| Minigotchi | GPL-3.0 (unconfirmed for this repo) | 7 | 2 | 4 |
| risinek WiFi Penetration Tool | MIT | 8 | 5 | 3 |
| POSEIDON | claimed MIT, **no LICENSE confirmed** | 116 named of 163 claimed | 28 (group-level) | 33 |
| ESP32 Bit Pirate | MIT | 6 (truncated — see honesty) | 3 | 3 |
| ESP32 Dual Band Wardriver | not stated in fetched material | 9 | 5 | 2 |
| Wardriver rev3 | undetermined (official repo not located) | 10 | 6 | 3 |
| **Total** | | **935** | **350** | **507** |

**Grand total of NEW features found: 507** (at each upstream's own naming
granularity; includes items proposed as inspiration-only and duplicates of
existing rows, each labeled as such).

## Cross-repo convergent gaps — themes the matrix misses entirely or mostly

These recur across independent upstreams, which makes them the strongest
amendment candidates:

1. **BLE spam attack suite (execution side)** — named by Marauder, Bruce,
   NEMO, ESP32-DIV, POSEIDON, GhostESP. The matrix has only the *detection*
   side (M73 BLE spam-flood Hunter).
2. **Beacon / SSID spam** — Marauder, Bruce, Evil-M5Project, NEMO,
   ESP32-DIV, POSEIDON. No matrix row at all.
3. **NFC / RFID as a full modality** — Bruce (11 lines), GhostESP (10),
   Evil-M5Project (Cap NFC umbrella), ESP32-DIV (8). The matrix has zero NFC
   rows; M54 Door Census detects door *readers*, it does not read cards.
4. **IR as a full modality** — Bruce, GhostESP, Evil-M5Project, ESP32-DIV,
   POSEIDON, NEMO (TV-B-Gone). Zero IR rows in the matrix.
5. **BLE card-skimmer detection** — SquachWatch, ESP32-DIV, Evil-M5Project,
   GhostESP, Minino all name it independently. No dedicated matrix row.
6. **LAN recon / port-scan suite** — Marauder, Bruce, GhostESP,
   Evil-M5Project, POSEIDON. The matrix holds only fragments (M35 Pocket
   Shodan is internet-facing; M83 is SMB only).
7. **Network hijack chain** (DHCP starvation, rogue DHCP, DNS switch) —
   Bruce, Evil-M5Project, GhostESP, POSEIDON.
8. **Firmware OTA as its own feature** — Marauder, Minino, ESP32-DIV,
   Dual Band Wardriver. Matrix M57 is definition/content updates, M63 is
   fleet propagation; plain device firmware OTA is not named.
9. **On-device file manager + WebUI** — Bruce, Marauder, Minino,
   Evil-M5Project, GhostESP. M8 is export only.
10. **On-device scripting runtimes** — Bruce (JavaScript), GhostESP
    (GhostScript/Lua), Bit Pirate (bytecode/Python). No matrix row.
11. **Self MAC randomization / MAC management** — OUI-Spy, POSEIDON, Bruce,
    Marauder, Evil-M5Project. No self-privacy row in the matrix.
12. **MeshCore protocol stack** — GhostESP (full companion stack),
    Evil-M5Project (PoisonCore), SquachWatch (listening). Distinct from
    Meshtastic M65 and SquachMesh M97.

**Corrections to earlier pool claims established by this pass:**

- The Dec 22 claim that everything else in **NEMO** is "duplicated by the
  pool" does **not** hold: of 25 enumerated features only 11 map to matrix
  rows; NEMO's offensive spam/IR half was never in the matrix.
- **POSEIDON's "163 features"** are not publicly enumerable: 116 items are
  named in the README; ~47 are named nowhere in it. License remains
  unperfected — README text claims MIT, no LICENSE file in the repo root.
- **Minino's** upstream license metadata is internally inconsistent (README
  footer says AGPL v3.0; GitHub sidebar reports GPL-3.0).

---

## 1. ESP32Marauder — justcallmekoko (MIT)

**Sources:**
- https://github.com/justcallmekoko/ESP32Marauder
- https://github.com/justcallmekoko/ESP32Marauder/wiki (+ /applications, /wifi-sniffers, /wifi-attacks, /bluetooth-sniffers, /bluetooth-attacks, /wifi-scanners, /wifi-general, /remote-id, /recon, /cli, /menu-navigation)
- https://github.com/justcallmekoko/esp32marauder/blob/HEAD/old_README.md (via search excerpts)

**Enumerated 97 · Covered 25 · NEW 72.** Finding: the current README
contains **no feature list** — the wiki is the authoritative enumeration.

Covered: Raw Sniff → M90 · EAPOL/PMKID Scan → M91 · Channel Analyzer → M24 ·
Packet Monitor → M24 · Signal Monitor → M18 · Fox Hunt → M18 · Detect
Pwnagotchi → M100 · SAE Commit capture → M84 · Remote ID detection → M109 ·
CSI Motion Monitor → M15 · Deauth → M104 · Evil Portal → M101 · Karma → M81 ·
SAE Commit Flood → M84 · Review Attack → M22 · Flipper Sniff → M26 · Flock
Sniff → M107 · Spoof AirTag → M87 · Find My Sound → M87 · View AP Info → M6 ·
Wardrive → M86 · Wardacted Log Redaction → M23 · GPS Tracker → M59 · Censor
setting → M23 · Detect Espressif → M108.

### NEW — Marauder

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Scan APs | Lists nearby APs with SSID/BSSID/channel/RSSI/encryption | MIT | none | parity target — core recon primitive, no row names AP scanning itself |
| Scan Stations | Lists client stations and their AP associations | MIT | none | parity target — core recon primitive distinct from AP scan |
| Scan All | Combined AP + station scan in one mode | MIT | none | parity target — upstream names the combined mode separately |
| Probe Request Sniff | Captures client probe requests revealing sought SSIDs | MIT | none | parity target — named sniff mode, distinct from generic capture M90/M91 |
| Beacon Sniff | Captures AP beacon frames | MIT | none | parity target — named sniff mode |
| Deauth Sniff | Detects/monitors deauthentication packets on all channels | MIT | none | parity target — defensive deauth *detection*; distinct from M104 attack |
| Packet Count | Counts packets without full monitor graph | MIT | none | parity target — upstream names it separately from Packet Monitor |
| Beacon Spam List | Broadcasts fake beacons from a user SSID list | MIT | none | parity target — named attack mode; convergent gap #2 |
| Beacon Spam Random | Broadcasts randomly generated fake SSIDs | MIT | none | parity target — named attack mode, separate from List variant |
| Rick Roll Beacon | Broadcasts Rick Roll lyrics as SSIDs | MIT | none | inspiration-only — themed variant of Beacon Spam Random |
| Probe Request Flood | Broadcasts probe requests with random SSIDs to confuse sniffers | MIT | none | parity target — named attack mode, no row covers probe flooding |
| AP Clone Spam | Clones a real AP's configuration many times over | MIT | none | parity target — distinct from beacon spam and Evil Portal |
| Bad Message | Malformed EAPOL "Bad Msg" attack against AP/station pairs | MIT | none | parity target — named attack mode, no row |
| Association Sleep Attack | Association sleep attack using per-AP station profiles | MIT | none | parity target — named attack mode, no row |
| Channel Switch | Channel Switch attack (named on Wi-Fi Attacks page) | MIT | none | parity target — distinct named attack; detail page not opened (honesty note) |
| Quiet Time | "Quiet Time" attack (named on Wi-Fi Attacks page) | MIT | none | inspiration-only — name verified only; verify before committing to parity |
| Bluetooth Analyzer | BLE analysis view/tool | MIT | Bluetooth radio (no ESP32-S2) | parity target — distinct from a plain BT scan |
| Bluetooth Sniffer | Sniffs/lists nearby Bluetooth devices | MIT | Bluetooth radio (no ESP32-S2) | parity target — core BLE primitive, no row names it |
| Bluetooth Wardrive | GPS-tagged BLE collection while moving | MIT | Bluetooth radio + GPS | parity target — M86 covers Wi-Fi wardriving, not BLE |
| AirTag Sniff | Scans for Apple AirTags / Find My devices | MIT | Bluetooth radio | parity target — tracker *detection*; M87 is advertising, not detection |
| AirTag Monitor | Ongoing monitoring of detected AirTags | MIT | Bluetooth radio | parity target — upstream names Monitor separately from Sniff |
| iBeacon Sniff and Info | Detects iBeacons and shows their info | MIT | Bluetooth radio | parity target — named BLE mode, no row |
| Detect Card Skimmers | Detects Bluetooth-enabled credit-card skimmers | MIT | Bluetooth radio | parity target — convergent gap #5 |
| Flock Wardrive | Wardriving collection specifically for Flock safety devices | MIT | Bluetooth radio + GPS | parity target — collection-mode variant of M107 detection |
| Meta Detect | Detects Meta devices | MIT | Bluetooth radio | parity target — named device-class detection, no row |
| Sour Apple | BLE spam exploiting Apple/iOS pop-up behavior | MIT | Bluetooth radio | parity target — convergent gap #1 |
| Swift Pair Spam | BLE spam generating fake Windows SwiftPair prompts | MIT | Bluetooth radio | parity target — distinct payload/target OS |
| Samsung BLE Spam | BLE spam targeting Samsung devices | MIT | Bluetooth radio | parity target — named variant |
| Flipper BLE Spam | BLE spam variant associated with Flipper-style flooding | MIT | Bluetooth radio | parity target — named variant |
| BT Spam All | Runs/combines all BLE spam generators | MIT | Bluetooth radio | duplicate-of the four spam rows above — aggregate wrapper, build only if those ship |
| Ping scan | ICMP/host discovery after joining a network | MIT | Wi-Fi connection | parity target — convergent gap #6 |
| ARP scan | ARP-based LAN host discovery after joining a network | MIT | Wi-Fi connection | parity target — named scanner distinct from ping scan |
| Port scan | TCP port scanning of discovered hosts | MIT | Wi-Fi connection | parity target — M35 is internet Shodan, not local port scan |
| SSH scan | Probes TCP/SSH service on the joined network | MIT | Wi-Fi connection | parity target — upstream names service scans individually |
| Telnet scan | Probes Telnet service | MIT | Wi-Fi connection | parity target — upstream-named service scan |
| SMTP scan (TCP 25) | Probes SMTP service | MIT | Wi-Fi connection | parity target — upstream-named service scan |
| DNS scan (TCP 53) | Probes DNS service | MIT | Wi-Fi connection | parity target — upstream-named service scan |
| HTTP scan (TCP 80) | Probes HTTP service | MIT | Wi-Fi connection | parity target — upstream-named service scan |
| HTTPS scan (TCP 443) | Probes HTTPS service | MIT | Wi-Fi connection | parity target — upstream-named service scan |
| RDP scan (TCP 3389) | Probes RDP service | MIT | Wi-Fi connection | parity target — upstream-named service scan |
| Add SSID | Add a custom SSID via on-screen keyboard to the SSID list | MIT | display/keyboard | parity target — SSID-list tooling used by beacon attacks |
| Generate SSIDs | Generates 20 random SSIDs into the SSID list | MIT | none | parity target — named SSID-list tool |
| Clear SSIDs | Clears the SSID list | MIT | none | parity target — named SSID-list tool |
| Save/load SSID and AP lists | Persists and reloads target/SSID lists | MIT | SD or SPIFFS | parity target — M8 is export; list persistence is separate |
| Clear APs | Clears the AP list | MIT | none | parity target — named list-management tool |
| Select APs | Select APs as targets for scans/attacks | MIT | none | parity target — target-selection primitive |
| Select Stations | Select stations as targets | MIT | none | parity target — target-selection primitive distinct from AP selection |
| Set MACs | Sets/changes device MAC addresses | MIT | none | parity target — convergent gap #11 |
| Select Evil Portal HTML | Chooses the Evil Portal HTML file/template | MIT | SD/SPIFFS | duplicate-of-row-M101 — sub-feature of Evil Portal |
| Join WiFi | Joins a Wi-Fi network (prerequisite for scanners/uploads) | MIT | none | parity target — named capability other modes depend on |
| Saved Wi-Fi profiles (multiple) | Stores multiple Wi-Fi profiles, auto-reconnects preferring a visible saved network | MIT | none | parity target — distinct from one-off Join |
| Recon — Start WiFi | Durable Wi-Fi collection mission recording APs, stations, probes, relationships, repeat/change sightings to SD | MIT | SD card | parity target — mission-grade collection; M9 is schedules, not missions |
| Recon — Start BLE | Durable BLE collection mission with repeat sightings, signal changes, device-type labels, iBeacon observations | MIT | SD card + Bluetooth radio | parity target — BLE counterpart, upstream-named separately |
| Recon Desktop Tool | Desktop tool to process/review Recon mission files (.rlog/JSON/PCAP) | MIT | host computer | parity target — upstream-named companion; mission data needs it |
| Direct Upload | Sends saved wardrive files to supported services | MIT | Wi-Fi + GPS-tagged logs | parity target — M8 export does not name service upload |
| GPS Data | Shows current GPS fix and receiver data | MIT | GPS module | parity target — M59 is logging, not live fix display |
| NMEA Stream | Streams live NMEA sentences to external tools | MIT | GPS module | parity target — named GPS interface, no row |
| GPS POI | Marks points of interest in GPS logs | MIT | GPS module | parity target — named GPS log feature |
| Wardrive geofences | Configurable circular boundaries constraining wardrive logging | MIT | GPS module | parity target — named wardrive control, no row |
| Device Info | Device/hardware info screen (incl. FCC module ID reporting) | MIT | none | parity target — M6 is target-device detail, not self-info |
| Settings | On-device settings menu (Save PCAP toggle, Censor, brightness links) | MIT | none | parity target — no generic settings row exists |
| Update Firmware | Firmware update via web/OTA or SD | MIT | SD card or Wi-Fi | parity target — convergent gap #8; M57 is definition updates |
| SPIFFS Backup and Restore | Backs up and restores SPIFFS contents | MIT | SPIFFS/SD | parity target — named storage tool, no row |
| SD File Browser | Browses files on the SD card on-device | MIT | SD card | parity target — convergent gap #9 |
| Display brightness | Adjusts display brightness on supported screens | MIT | display | inspiration-only — minor hardware utility |
| Serial CLI | Full serial command-line interface (115200 baud), with help/info | MIT | USB serial/UART | parity target — primary headless interface; distinct from M99 |
| Flipper Zero companion | Companion operation on Flipper Zero expansion boards | MIT | Flipper Zero + expansion board | parity target — named hardware integration |
| Display menu | On-screen display menu interface | MIT | display + input | duplicate-of-row-M3 — menu surface already rowed; do not double-count |
| Headless Mode | Headless operation mode for display-less boards | MIT | display-less target | parity target — named mode; detail page not opened (honesty note) |
| Shutdown WiFi | Shuts down the Wi-Fi interface to save RAM (old_README) | MIT | none | inspiration-only — power/RAM utility from old README, not in current wiki |
| Shutdown BLE | Shuts down the BLE interface to save RAM (old_README) | MIT | Bluetooth radio | inspiration-only — same as above |
| Draw | On-screen doodle/draw app (old_README) | MIT | display + touch/input | inspiration-only — novelty utility |

**Coverage honesty — Marauder:** Wiki index pages (Home, Applications,
Wi-Fi Sniffers/Attacks/Scanners/General, Bluetooth Sniffers/Attacks, Remote
ID, Recon, CLI, Menu Navigation) were read in full; per-feature detail
sub-pages were not individually opened — for Channel Switch, Quiet Time, and
Headless Mode only the upstream *name* is verified. A 429 rate limit stopped
one fetch batch; Fox Hunt / Wardrive / Direct Upload / Settings areas are
enumerated from indexes, not their detail pages. `old_README.md` was read
only via search excerpts; the four items sourced solely from it are marked.
Third-party summaries (DeepWiki etc.) were not counted as sources — a
Google Fast Pair spam variant and a PineScan mode appear there but not in
the wiki pages opened, so they are excluded and flagged here as
unverified-against-primary.

---

## 2. Bruce — BruceDevices/firmware (AGPL-3.0)

**Sources:**
- https://github.com/BruceDevices/firmware
- https://wiki.bruce.computer/ (+ /features/wifi/, /features/ble/, /features/gps/, /features/config/)
- https://bruce.computer/

**Enumerated 107 · Covered 25 · NEW 82.** Primary enumeration is the
current README "List of Features," expanded with wiki WiFi/BLE/GPS/Config
pages. AGPL-3.0: code reuse carries AGPL obligations; parity-target rows
below mean the *feature* is a target — the license governs how code may be
taken.

Covered: Target Atk (Target Deauth / EvilPortal+Deauth) → M104 · Deauth
Flood → M104 · Enhanced/Station Deauth → M104 · Evil Portal → M101 · Karma
Attack → M81 · Responder (LLMNR Poisoning) → M82 · RAW Sniffer → M90
(handshake element also M91) · WiFi Pass Recovery → M91 (partial — M91 is
capture, this is on-device cracking) · Wardriving → M86 (partial — Bruce is
single-device) · Jam Detect → M21 · RF Spectrum → M24 · NRF24 2.4G Spectrum
→ M89 · Sub-GHz Scan/Copy → M105 · Custom SubGhz → M105 · Sub-GHz Replay →
M105 · BadUSB execution → M103 · Bad BLE → M103 · UART Terminal → M102 ·
I2C Bus → M102 · SPI Bus → M102 · JTAG Scanner → M102 · Multimeter → M102 ·
OpenHaystack → M87 · iBeacon/AirTag simulation → M87 · GPS Tracker → M59.

### NEW — Bruce

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Connect to WiFi | Join a chosen network; unlocks connected-network tools | AGPL-3.0 | none | parity target — prerequisite state for Scan Hosts / ARP / TCP tools |
| WiFi AP | Start an access point for up to 4 guests to share files/info | AGPL-3.0 | none | parity target — AP mode is a distinct named mode |
| Disconnect / Turn Off WiFi | Disconnect and shut the WiFi radio down | AGPL-3.0 | none | duplicate-of-row-M2 — radio on/off belongs in mode pick |
| AP Info | Connected-network detail: SSID, PHY, RSSI, gateway/IP, BSSID + manufacturer, ciphers, WPS | AGPL-3.0 | none | parity target — richer than M6 (own link, not sensed devices) |
| Beacon Spam | Flood fake SSIDs (funny / RickRoll / random / single / custom list) | AGPL-3.0 | none | parity target — convergent gap #2 |
| Scan Hosts | ARP scan of connected network + TCP port scan of a chosen host | AGPL-3.0 | none | parity target — convergent gap #6; distinct from M35 and M83 |
| ARP Spoofing | Fake ARP replies to a host + gateway (MITM step) | AGPL-3.0 | none | parity target — M82 covers LLMNR/Responder only |
| ARP Poisoning | Fake ARP replies with random MACs to all hosts + gateway | AGPL-3.0 | none | parity target — upstream lists it separately, different blast radius |
| NetCut | Per-host ARP cut / resume / troll-cycle, persistent VIP exemptions | AGPL-3.0 | none | parity target — granular per-host control, no row |
| DHCP Starvation | Flood DHCP discovers from random MACs to exhaust the pool | AGPL-3.0 | none | parity target — convergent gap #7 |
| MAC Flooding | Flood frames from random source MACs to fill switch CAM table | AGPL-3.0 | none | parity target — named Scan-Hosts attack, no row |
| TelNet client | Connect to Telnet servers and run remote commands | AGPL-3.0 | none | inspiration-only — generic remote-shell client |
| SSH client | Connect to SSH servers and run remote commands | AGPL-3.0 | none | inspiration-only — generic remote-shell client |
| TCP Client | Connect to a remote TCP server by IP/port | AGPL-3.0 | none | inspiration-only — generic socket tool |
| TCP Listener | Listen on a port and handle incoming connections | AGPL-3.0 | none | inspiration-only — generic socket tool |
| SOCKS4 Proxy | Act as a SOCKS4 proxy (default port 1080) | AGPL-3.0 | none | inspiration-only — traffic-proxy utility, outside sensing scope |
| WireGuard Tunneling | Connect through a WireGuard tunnel from wg.conf on SD | AGPL-3.0 | none | inspiration-only — VPN client infrastructure |
| DPWO-ESP32 | Search for default credentials for some router operators | AGPL-3.0 | none | parity target — named credential-audit tool, distinct from M67 |
| Channel Analyzer | Hop channels 1–11 promiscuous, per-channel busy % bar graph with peak hold | AGPL-3.0 | none | parity target — channel-utilisation view distinct from M24 and M110 |
| Change MAC | Set default / custom / random MAC, persisted to bruce.conf | AGPL-3.0 | none | parity target — convergent gap #11 |
| Brucegotchi | Pwnagotchi-peer mode: deauths nearby networks, collects handshakes, interacts with peers | AGPL-3.0 | none | parity target — M100 is *detection*; this is active peer behaviour |
| Pwngrid spam faces & names | Spam Pwngrid peer faces/names incl. DoScreen and peer-ID flooding | AGPL-3.0 | none | inspiration-only — nuisance spam variant of Brucegotchi |
| BLE Scan | Scan for nearby BLE devices | AGPL-3.0 | none | parity target — basic BLE discovery has no row |
| BLE Keyboard | BLE HID keyboard emulation | AGPL-3.0 | Cardputer / T-Deck only per README | parity target — HID variant distinct from wired BadUSB M103 |
| iOS Spam | AirPods Pro / Apple TV popup spam, legacy SourApple, legacy AppleJuice | AGPL-3.0 | none | parity target — convergent gap #1; M73 is detection only |
| Windows Spam | SwiftPair pairing-notification spam with custom name | AGPL-3.0 | none | parity target — separately named upstream |
| Samsung Spam | Galaxy Watch / Buds pairing-notification spam | AGPL-3.0 | none | parity target — separately named upstream |
| Android Spam | Google FastPair pairing-notification spam | AGPL-3.0 | none | parity target — separately named upstream |
| Spam All | Cycle all BLE spam protocols sequentially | AGPL-3.0 | none | duplicate-of the four spam rows above — aggregate mode, not a separate build item |
| Custom Spam | Advertise any device name with HID service | AGPL-3.0 | none | parity target — user-defined spam payload |
| BLE Media Control | Control a paired phone's media (screenshot, play/pause, stop) | AGPL-3.0 | paired BLE device | inspiration-only — phone-remote convenience |
| BLE Suite | BLE security platform: Quick Vuln Scan (HFP CVE-2025-36911, FastPair), Deep Profiling, FastPair/HFP/Audio/HID attack suites, Universal Attack Chain | AGPL-3.0 | none | parity target — whole named suite with no matrix equivalent; largest single BLE gap |
| Jammer Full | Transmit a full square wave on the RF output | AGPL-3.0 | CC1101 or RF433 module | parity target — named jammer mode; no jammer-transmit row exists (M21 is detect) |
| Jammer Intermittent | Transmit a PWM signal on the RF output | AGPL-3.0 | CC1101 or RF433 module | parity target — upstream lists it separately from Jammer Full |
| RF Module support — CC1101 / RF433 T/R | Selectable Sub-GHz transceiver backends, frequency + pin config | AGPL-3.0 | CC1101 / M5Stack RF433 | parity target — backend selection gates all M105-class work |
| Read tag (13.56 MHz) | Read HF RFID/NFC tags | AGPL-3.0 | PN532 / PN532Killer | parity target — convergent gap #3; no NFC row exists |
| Read 125kHz | Read LF tags | AGPL-3.0 | PN532 / PN532Killer | parity target — upstream separates LF from HF read |
| Clone tag | Clone a read tag | AGPL-3.0 | PN532 / PN532Killer | parity target — core RFID workflow, no row |
| Write NDEF records | Write NDEF data to a tag | AGPL-3.0 | PN532 / PN532Killer | parity target — distinct from raw Write data |
| AmiiboLink | Amiibo emulation/link support | AGPL-3.0 | PN532 / PN532Killer | parity target — named distinct module |
| Chameleon | Chameleon tag-emulation support | AGPL-3.0 | PN532 / PN532Killer | parity target — named distinct emulation path |
| Write data | Write raw data to a tag | AGPL-3.0 | PN532 / PN532Killer | parity target — separate from NDEF write |
| Erase data | Erase data on a tag | AGPL-3.0 | PN532 / PN532Killer | parity target — named destructive tag operation |
| Save file (RFID) | Save tag data to file | AGPL-3.0 | SD / LittleFS | duplicate-of-row-M8 — export plumbing |
| Load file (RFID) | Load tag data from file | AGPL-3.0 | SD / LittleFS | duplicate-of-row-M8 — export plumbing |
| Emulate tag | Emulate a tag from device | AGPL-3.0 | PN532 / PN532Killer | parity target — distinct named mode from Chameleon/AmiiboLink |
| TV-B-Gone | Transmit all known TV power-off codes | AGPL-3.0 | IR TX LED | parity target — convergent gap #4; no IR row exists |
| IR Receiver | Receive / capture IR signals | AGPL-3.0 | IR RX | parity target — capture half of the IR workflow |
| Custom IR | Replay custom IR (NEC, NECext, SIRC, SIRC15/20, Samsung32, RC5, RC5X, RC6); Flipper .ir files | AGPL-3.0 | IR TX/RX | parity target — protocol-specific replay incl. IR-side format interop |
| FM Broadcast standard | Broadcast FM on standard frequencies | AGPL-3.0 | FM radio module | parity target — named FM transmit mode, no FM row |
| FM Broadcast reserved | Broadcast FM on reserved frequencies | AGPL-3.0 | FM radio module | parity target — upstream lists it as a separate mode |
| FM Broadcast stop | Stop FM broadcast | AGPL-3.0 | FM radio module | duplicate-of the two FM Broadcast rows above — stop control, not standalone |
| FM Spectrum | View FM spectrum | AGPL-3.0 | FM radio module | parity target — FM-band spectrum distinct from M24 |
| Hijack Traffic Announcements | Hijack FM traffic-announcement broadcasts | AGPL-3.0 | FM radio module | inspiration-only — broadcast-injection attack; flag for Joshua's call before any build target |
| NRF24 Jammer | Jam 2.4 GHz via NRF24 | AGPL-3.0 | NRF24L01 | parity target — distinct hardware path from Sub-GHz jammers |
| Mousejack | MouseJack keystroke injection against wireless mice/keyboards | AGPL-3.0 | NRF24L01 | parity target — named attack; M69 is defensive |
| JavaScript Interpreter | Run JS scripts on-device (MicroQuickJS), Bruce JS API modules | AGPL-3.0 | none (excluded in LITE_VERSION) | parity target — convergent gap #10 |
| JS App Store | Installable JS app store, apps under JS Interpreter → Tools | AGPL-3.0 | WiFi for install | parity target — distribution mechanism for the interpreter |
| Mic Spectrum | Microphone audio spectrum display | AGPL-3.0 | microphone | parity target — audio sensing view, no audio row |
| QR Codes — Custom | Generate custom QR codes | AGPL-3.0 | none | inspiration-only — utility generator |
| QR Codes — PIX | Generate PIX (Brazil bank transfer) QR codes | AGPL-3.0 | none | inspiration-only — region-specific payment utility |
| SD Card Manager | Browse SD: view JPG, file info, view file, play audio, WiGLE upload | AGPL-3.0 | SD card | parity target — convergent gap #9; M8 is export only |
| LittleFS Manager | Browse/manage internal LittleFS storage | AGPL-3.0 | none | parity target — internal-storage counterpart to SD manager |
| WebUI | Web interface: server structure, HTML, SD manager, SPIFFS manager over WiFi | AGPL-3.0 | WiFi | parity target — convergent gap #9; no web-UI row |
| Megalodon | Named "Others" menu entry, no description in README or fetched wiki pages | AGPL-3.0 | unknown | inspiration-only — cannot be a parity target until upstream documents it; enumeration gap, not a spec |
| USB Keyboard | Wired USB HID keyboard emulation | AGPL-3.0 | Cardputer / T-Deck only per README | parity target — manual HID mode distinct from scripted BadUSB M103 |
| iButton | Read / work with iButton (1-Wire) keys | AGPL-3.0 | iButton contact / header | parity target — entire protocol family, no row |
| LED Control | Control device RGB LED | AGPL-3.0 | RGB LED hardware | duplicate-of-row-M3 — device cosmetics/UI layer |
| Clock | RTC support, NTP adjust, manual adjust | AGPL-3.0 | RTC where fitted | duplicate-of-row-M4 — dashboard/system plumbing |
| ESP-NOW Send File | Send a file to another Bruce device over ESP-NOW | AGPL-3.0 | none | parity target — device-to-device transfer, named separately |
| ESP-NOW Receive File | Receive a file over ESP-NOW | AGPL-3.0 | none | parity target — paired with Send File, listed separately upstream |
| ESP-NOW Send Commands | Send commands to another Bruce device over ESP-NOW | AGPL-3.0 | none | parity target — remote-control mode distinct from file transfer |
| ESP-NOW Receive Commands | Receive / execute commands over ESP-NOW | AGPL-3.0 | none | parity target — paired with Send Commands |
| Config menu | Brightness, dim time, orientation, UI colour, boot sound, sleep, restart | AGPL-3.0 | none | duplicate-of-row-M2 — settings belong in mode/UI framework |
| UI Theme loading | Load UI themes from SD / LittleFS, restore default | AGPL-3.0 | SD / LittleFS | duplicate-of-row-M3 — theming is app-grid/UI layer |
| LED Effects | LED colour/effect config (breathe, cycle/wheel, chase, chase-tail, speed/direction) | AGPL-3.0 | RGB LED hardware | duplicate-of-row-M3 — cosmetic LED layer |
| Startup App / InstaBoot | Skip splash/sound, auto-connect WiFi, launch a chosen app at boot | AGPL-3.0 | none | duplicate-of-row-M1 — boot-behaviour configuration is M1's scope |
| Mass Storage mode | Expose device storage as USB mass storage | AGPL-3.0 | USB | parity target — file-transfer path distinct from WebUI |
| PN532 BLE mode | Expose PN532 over BLE | AGPL-3.0 | PN532 | parity target — remote NFC access mode |
| PN532 UART mode | Expose PN532 over UART | AGPL-3.0 | PN532 | parity target — serial NFC access mode, listed separately upstream |
| Companion Apps | Bruce App (desktop/Android) and Bruce Remote for iOS (BLE screen mirror + D-pad, capture/replay, file manager, app store) | AGPL-3.0 | phone / PC | inspiration-only — separate upstream projects, not firmware features; ecosystem note |
| WiGLE Upload | Upload wardriving .csv to WiGLE from the device using an API token | AGPL-3.0 | WiFi + GPS wardriving file | duplicate-of-row-M8 — export destination for M86 output |

**Coverage honesty — Bruce:** README feature list read in full; wiki WiFi,
BLE, GPS, Config pages read in full. Wiki feature pages for RF, RFID, IR,
FM, NRF24, Others, and LoRa were **not** individually opened — headings
match the README, but wiki-only sub-features on those pages (the WiFi/BLE
pages added NetCut, SOCKS4, Channel Analyzer, BLE Suite) are not in the 107
count, so the true upstream total is higher, most likely in RF/RFID/IR/
Others. LoRa: bruce.computer lists LoRa as a supported radio category but
no LoRa tool/mode was enumerated in any source fetched, so no LoRa line is
counted. ProtoPirate is documented as an unreleased PR and is excluded.
OpenHaystack appears in older README revisions, not the current list;
counted once (covered) with that caveat. Megalodon is named with no
description found anywhere fetched.

---

## 3. GhostESP (Revival) — GhostESP-Revival/GhostESP (GPL-3.0)

**Sources:**
- https://github.com/GhostESP-Revival/GhostESP (README, v2.2)
- https://docs.ghostesp.net/latest/index.txt
- https://docs.ghostesp.net/latest/wifi/
- https://ghostesp.net/features
- https://ghostesp.net/compare
- CLI reference (command names only): https://github.com/ghostesp-revival/ghostesp/blob/HEAD/docs/hugo%20docs/content/latest/getting-started/command-line-reference.md

**Enumerated 162 · Covered 44 · NEW 118** — the largest single-repo yield
in the pool. Sections: Wi-Fi 34, BLE 14, USB 10, IR 8, NFC 10, SubGHz 11,
Audio 5, Display & Sensor 22, Apps & Extensibility 13, Additional 25,
LoRa 10.

Covered: Evil Portal → M101 · Reconnect Test (deauth/disassoc) → M104 ·
Karma → M81 · Handshake + PMKID capture → M91 · Wi-Fi capture to SD (PCAP)
→ M90 · USB dongle mode for Wireshark → M99 · WiFi OUI vendor lookup → M108
· WPA3/SAE tests → M84 · Wardriving exports + sweep CSV → M86 ·
Split-channel wardriving via GhostLink → M113 · Dual-band dualwd
wardriving → M114 · Drone/OpenDroneID scan (Wi-Fi) → M109 · Drone/
OpenDroneID scan/list/track (BLE) → M109 · Drone spoofing → M72 · Flock/
surveillance detector → M107 · Capture PWN → M106 · Wi-Fi Airspace Monitor
→ M29 · AirTag spoof/select → M87 · BLE wardriving → M86 · SubGHz capture
and decoding → M105 · SubGHz transmission and replay → M105 · BadUSB
script runner → M103 · Network printer output (powerprinter, PJL) → M98 ·
NRF24 spectrum analyzer → M89 · Zigbee/802.15.4 capture + sweep CSV → M74 ·
Meshtastic-compatible LoRa → M65 · GPS integration (gpsinfo) + WiGLE
upload → M59 · Splash/boot animation → M1 · Apps Gallery/grid launcher →
M3 · Full LVGL UI (carousel/grid/list) → M3 · Confirmation popups for
dangerous actions → M28 · On-device OTA/SD firmware update with
verification and rollback → M111 · Channel congestion analysis → M24 ·
SubGHz frequency analyzer with waterfall → M24 · Ethernet fingerprint scan
→ M10 · Ethernet mode (W5500) toolset → M102 · Live MJPEG camera stream →
M31 · RSSI tracking with live meter → M18 · BLE device-detect tracking →
M17 · GATT/service scan + enumeration + tracking → M17 · PIN Lock screen
with auto-lock → M62 · Flipper Zero app control surface → M3 · SD Browser →
M8 · On-device PCAP browser + hc22000 export → M112.

### NEW — GhostESP

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Channel switch test | Sends channel-switch announcements to test client behaviour | GPL-3.0 | none | parity target — named Wi-Fi test, no row |
| GTK abuse / client isolation testing | Tests whether GTK can bypass client isolation | GPL-3.0 | none | parity target — distinct named attack |
| EAPOL logoff test | Forces logoff of authenticated clients | GPL-3.0 | none | parity target — distinct from deauth M104 upstream |
| Beacon spam (single / list / random / Rickroll) | Floods fake SSIDs in four named modes | GPL-3.0 | none | parity target — convergent gap #2 |
| AP scan / STA scan / scanall | Combined AP and station scanning | GPL-3.0 | none | parity target — core recon mode |
| Multi-select APs and stations | Select multiple targets for attacks/capture | GPL-3.0 | none | inspiration-only — UI selection behaviour |
| Probe request listening (auto-spawned Evil Twin) | Listens for probes and auto-spawns Evil Twin | GPL-3.0 | none | parity target — automation beyond M101 alone |
| Per-frame capture metadata (signal/channel/rate, VLAN tags, RTS/CTS/ACK) | Richer PCAP metadata in v2.2 | GPL-3.0 | none | parity target — capture-fidelity upgrade to M90/M99, separately named |
| DHCP starvation | Floods DHCP requests to exhaust leases | GPL-3.0 | none | parity target — convergent gap #7 |
| ARP / port / SSH / local IP scanners | Four named local-network scanners | GPL-3.0 | none | parity target — convergent gap #6 |
| mDNS discovery / NetBIOS scan / HTTP banner scan / SNMP probe | Service discovery and banner/SNMP probing per-host and per-subnet | GPL-3.0 | none | parity target — distinct from M83; SNMP MIB walk also named upstream |
| Passive local-name sniffer (mdnssniff) | Passive mDNS/LLMNR/SSDP/NetBIOS sniffing per ARP-discovered host | GPL-3.0 | none | parity target — passive sniffing, not active scanning |
| PineAP detection | Detects rogue AP / PineAP / Evil Twin setups | GPL-3.0 | none | parity target — defensive detection, no row |
| WPS detection | Detects WPS-enabled APs | GPL-3.0 | none | parity target — named detection mode |
| Custom channel-hopping plans | User channel-hop plans for attacks, scans, Airspace Monitor | GPL-3.0 | none | inspiration-only — configuration for existing modes |
| DNS Sinkhole | Blocklist-based NXDOMAIN blocking with downloadable blocklists | GPL-3.0 | none | parity target — named network-defence mode, no row |
| Web UI + filesystem + remote command relay | Browser UI, file management, command relay | GPL-3.0 | none | duplicate-of-row-M92 — remote command/control is the Node/Core surface |
| SMB / NetBIOS enumeration & SNMP MIB walk | Named on ghostesp.net/features Wi-Fi suite | GPL-3.0 | none | duplicate-of-row-M83 — SMB enumeration is M83; SNMP walk is the only delta |
| Packet Visualizer | Visual packet display | GPL-3.0 | none | inspiration-only — visualisation of M90/M99 captures |
| BLE scan modes (general, AirTag, Flipper, raw) | Four named BLE scan modes | GPL-3.0 | none | parity target — generic BLE recon has no row |
| BLE advertisement scan with OUI/vendor filtering + RGB match pulses | Filtered BLE adv scan with LED match indication | GPL-3.0 | RGB LED board | inspiration-only — filtering/UI variant of the scan modes |
| BLE spam modes (Apple, Microsoft, Samsung, Google, Random, custom name) | Spoofed BLE advertisement spam | GPL-3.0 | not on ESP32-S2 | parity target — convergent gap #1; M73 is detection only |
| BLE packet capture | Captures BLE packets to file | GPL-3.0 | none | parity target — BLE analogue of M90, separately named |
| BLE stream to Wireshark | Live BLE capture streamed to Wireshark | GPL-3.0 | USB host | parity target — BLE analogue of M99 |
| Flipper finder + RSSI | Finds/tracks a Flipper Zero by BLE RSSI | GPL-3.0 | none | parity target — named device-finder, distinct from generic M17 |
| BLE skimmer detection | Detects payment-card skimmers over BLE | GPL-3.0 | none | parity target — convergent gap #5 |
| BLE device detect scan (bledetect) | Classified BLE detection: Tile, SmartTag, Chipolo, AirPods, Apple Watch, FindMy clones, Fast Pair/Find Hub, hearing aids, exposure beacons, Chameleon Ultra | GPL-3.0 | none | parity target — classified detection list far broader than M17/M87 |
| Aerial (drone) detector with threat classification | Classifies drone/controller threat level | GPL-3.0 | none | parity target — M109 is detection only; threat classification is a distinct layer |
| GhostLink BLE bridge to Android companion app | Bridges GhostLink over BLE to Android app | GPL-3.0 | second ESP32 / Android | duplicate-of-row-M92 — GhostLink sub-feature (see GhostLink row below) |
| USB keyboard host mode | Hosts a USB keyboard | GPL-3.0 | ESP32-S3 builds | parity target — keyboard host distinct from M103 execution |
| USB SD card passthrough | Exposes SD card as USB mass storage | GPL-3.0 | ESP32-S3 with SD slot | inspiration-only — convenience transfer mode |
| Remote keyboard control over GhostLink | Controls peer keyboard via GhostLink | GPL-3.0 | GhostLink peer | duplicate-of-row-M92 — GhostLink sub-feature |
| BadUSB identity options (VID/PID/manufacturer/product/layout/randomize) | Spoofs USB device identity for BadUSB | GPL-3.0 | USB HID board | parity target — identity-spoofing layer on M103 |
| BadUSB trackpad | Touchpad-style cursor control as BadUSB device | GPL-3.0 | USB HID board | parity target — distinct BadUSB mode |
| BadUSB mouse jiggler | Periodic mouse movement to prevent sleep/lock | GPL-3.0 | USB HID board | parity target — named mode, no row |
| BadUSB type_char CLI | Types individual ASCII characters via CLI | GPL-3.0 | USB HID board | inspiration-only — CLI granularity of M103 |
| USB HID keyboard output mode | Forwards on-device keystrokes over USB | GPL-3.0 | USB HID board | parity target — distinct live-output mode |
| Dedicated WebUI BadUSB page | Web page for BadUSB control | GPL-3.0 | none | inspiration-only — UI surface for M103 |
| IR TX/RX | Transmit and receive infrared | GPL-3.0 | IR TX/RX board | parity target — convergent gap #4 |
| IR learn mode | Learns signals from a remote | GPL-3.0 | IR RX board | parity target — IR domain, no row |
| Runtime IR TX/RX pin configuration | Reassign IR pins at runtime via CLI/Settings | GPL-3.0 | IR board | inspiration-only — config for IR TX/RX |
| IR easy learn mode | Guided/auto-naming IR learning | GPL-3.0 | selected boards (e.g. T-Embed) | parity target — distinct named learn mode |
| Flipper .ir file support | Imports/uses Flipper IR files | GPL-3.0 | SD card | duplicate-of-row-M112 — format interop, IR instance |
| Universal library IR transmit | Sends pre-programmed universal remote signals | GPL-3.0 | IR TX board | parity target — IR domain, no row |
| IR CLI tools | Full IR command-line control | GPL-3.0 | IR board | inspiration-only — CLI surface for IR domain |
| IR dazzler (38 kHz high duty) | High-duty 38 kHz IR flooding | GPL-3.0 | IR TX board | parity target — named IR attack, no row |
| PN532 NTAG / MIFARE Classic support | Reads/writes NTAG and MIFARE Classic | GPL-3.0 | PN532 module | parity target — convergent gap #3 |
| ST25R3916 NFC backend (EMV, DESFire, PicoPass, iCLASS) | Second NFC backend with EMV/DESFire/PicoPass/iCLASS | GPL-3.0 | ST25R3916 module | parity target — distinct backend and card families |
| Flipper .nfc import/export | Flipper NFC file interop | GPL-3.0 | SD card | duplicate-of-row-M112 — format interop, NFC instance |
| MIFARE Classic dictionary attack | Key-recovery attack (default + user dictionary + session key reuse / sector sweep) | GPL-3.0 | NFC reader | parity target — named credential attack, no row |
| Full embedded MIFARE Classic dictionary | Built-in key dictionary | GPL-3.0 | NFC reader | inspiration-only — data asset supporting the dictionary attack |
| MIFARE Classic hardnested recovery | Hardnested key recovery | GPL-3.0 | NFC reader | parity target — distinct algorithm from dictionary attack |
| Flipper NFC parser set (25+ formats) | Parses BIP, Clipper, CharlieCard, Troika, Plantain, Zolotaya Korona, WashCity, Social Moscow, Saflok, Gallagher, Disney Infinity, Skylanders, Aime, Hi, HWorld, Two Cities, Umarsh, Microel, MIZIP, MetroMoney, Kazan, SmartRider, et al. | GPL-3.0 | NFC reader | parity target — card-parser library, no row |
| MIFARE DESFire detection | Detects DESFire cards | GPL-3.0 | NFC reader | inspiration-only — detection subset of the ST25R3916 backend |
| Chameleon Ultra support (CLI + UI + BLE control) | Controls Chameleon Ultra emulator | GPL-3.0 | BLE | parity target — external-device control, no row |
| Chameleon Ultra HF/LF RFID scan + reader controls | HF/LF scanning via Chameleon Ultra | GPL-3.0 | Chameleon Ultra | parity target — distinct from the control link |
| SubGHz signal scanning across 64 channels | Wide SubGHz channel scan | GPL-3.0 | CC1101 | parity target — scan mode distinct from M105 capture/replay |
| 20+ SubGHz protocol decoders | Decodes 20+ SubGHz protocols (Flipper Unleashed/xMasterX based) | GPL-3.0 | CC1101 | parity target — decoder library, no row |
| Saved signals as .sub files | Persists SubGHz captures as Flipper .sub | GPL-3.0 | CC1101 + SD | duplicate-of-row-M112 — format interop, SubGHz instance |
| Flipper SubGHz Key File format compatibility | Key-file interop for SubGHz | GPL-3.0 | CC1101 | duplicate-of-row-M112 — format interop instance |
| CC1101 hardware support | SubGHz radio hardware support | GPL-3.0 | CC1101 | inspiration-only — hardware enablement for M105 |
| SubGHz full CLI support | CLI control of SubGHz | GPL-3.0 | CC1101 | inspiration-only — CLI surface |
| SubGHz remote radio support via GhostLink | Uses peer's SubGHz radio via GhostLink | GPL-3.0 | GhostLink peer + CC1101 | duplicate-of-row-M92 — GhostLink sub-feature |
| I2S DAC audio player (MP3, headphone detection, volume) | Plays MP3 audio | GPL-3.0 | I2S DAC board | inspiration-only — media playback, outside security parity scope |
| Audio receiver (TLV320DAC I2S) | Audio input/receiver support | GPL-3.0 | TLV320DAC board | inspiration-only — media hardware |
| T-Deck onboard MAX98357A speaker amp support | Speaker output on T-Deck | GPL-3.0 | LilyGo T-Deck | inspiration-only — board audio support |
| Music visualizer (RGB LED) | LED visualisation of music | GPL-3.0 | RGB LED board | inspiration-only — cosmetic LED mode |
| Microphone spectrum / MIC visualizer | Mic-driven RGB LED effects with modes/sensitivity/smoothing | GPL-3.0 | microphone board | inspiration-only — cosmetic/sensor LED mode |
| Custom asset packs from SD | Loads UI asset packs (icons, colours, backgrounds, themes) | GPL-3.0 | SD + display | inspiration-only — theming system |
| 21 colour themes | Built-in UI themes | GPL-3.0 | display | inspiration-only — theming |
| Toast notification system | On-screen toast notifications | GPL-3.0 | display | inspiration-only — UI chrome |
| Persistent status bar with level badge | Status bar + XP level badge | GPL-3.0 | display | inspiration-only — UI chrome tied to Ghostchi XP |
| Touch drag scroll + tap-to-wake | Touch gestures and wake | GPL-3.0 | touchscreen board | inspiration-only — input behaviour |
| Configurable screen timeout, brightness, orientation | Display settings | GPL-3.0 | display | inspiration-only — settings |
| Country selector, Row Height setting, T-Embed rotary detent mode | Regional/menu/rotary settings (v2.2) | GPL-3.0 | varies | inspiration-only — settings bundle |
| Idle animations (9 named) | Game of Life, Ghost, Starfield, HUD, Matrix, Flying Ghosts, Spiral, Falling Leaves, Bouncing Text | GPL-3.0 | display | inspiration-only — cosmetic |
| On-screen Clock | Clock screen | GPL-3.0 | display | inspiration-only — utility screen |
| Status-bar clock with analog and seven-segment faces | Toggleable status-bar clock, two faces (v2.2) | GPL-3.0 | display | inspiration-only — cosmetic utility |
| Compass screen (magnetometer) | Compass display | GPL-3.0 | magnetometer board | inspiration-only — sensor screen |
| Accelerometer screen | G-force, tilt, orientation, shake, speed display | GPL-3.0 | accelerometer board | inspiration-only — sensor screen |
| ENV-III sensor screen | Temperature, humidity, pressure, dew point, altitude | GPL-3.0 | ENV-III (SHT30+QMP6988) | inspiration-only — sensor screen |
| Trackpad / cursor control | On-device trackpad cursor | GPL-3.0 | display/touch board | inspiration-only — input method |
| Setup wizard with Home Wi-Fi configuration | First-run wizard | GPL-3.0 | display | inspiration-only — onboarding flow; M2 is mode pick, not setup |
| Accessibility settings | Font size, high contrast, reduced motion, input repeat, epilepsy-safe mode | GPL-3.0 | display | parity target — accessibility suite has no row and is a real product requirement |
| Terminal font size control | Terminal text sizing | GPL-3.0 | display | inspiration-only — accessibility/settings subset |
| Rave mode | Animated display party mode | GPL-3.0 | display build | inspiration-only — cosmetic |
| DRV2605 haptic feedback | Haptic motor feedback | GPL-3.0 | S3TWatch / DRV2605 | inspiration-only — board feedback hardware |
| Native SD app system | Sandboxed native apps: load/list/inspect/launch/stop/reset, permissions, scoped storage | GPL-3.0 | PSRAM + display | parity target — app platform itself, distinct from M3 launcher |
| Ghost Build Tool (gbt) | Scaffolds/builds/packages apps and firmware | GPL-3.0 | host PC | inspiration-only — developer tooling, off-device |
| Plugin / app SDK and example apps (Device Inspector, ESP32Finder) | SDK plus two named example apps | GPL-3.0 | PSRAM | parity target — extensibility platform, no row |
| Plugin UI API additions | Plugin UI API surface (v2.2): options list, widget rects, design metrics, page stack, raw touch, batched UI calls, forward_back, GHOSTESP_API_HAS() | GPL-3.0 | PSRAM | inspiration-only — developer API detail of the SDK |
| Cloud Store | On-device store for apps, scripts, asset packs | GPL-3.0 | Wi-Fi | parity target — distribution channel, distinct from M57 |
| GhostScript (sandboxed Lua 5.4 runtime) | Runs Lua scripts from SD | GPL-3.0 | SD card | parity target — convergent gap #10 |
| Ghostchi virtual pet companion | 50-level XP, 27 XP sources, passive/aggressive modes, companion lockscreen, global mood, level-up toasts, status-bar badge; also an autonomous Wi-Fi hunting tamagotchi (overlaps M106) | GPL-3.0 | display | parity target — named flagship feature; the pet/XP system itself has no row |
| Game Boy / Game Boy Color emulator | Retro game emulator app (save states, battery saves) | GPL-3.0 | PSRAM + display | inspiration-only — entertainment app, out of security scope |
| On-device Info screen | Device, runtime, build, credits | GPL-3.0 | display | inspiration-only — UI screen |
| glbench GhostLink throughput benchmark and link statistics | Benchmarks GhostLink link | GPL-3.0 | GhostLink peer | duplicate-of-row-M92 — GhostLink diagnostic |
| Wired + web screen mirroring | Mirrors screen over USB/web | GPL-3.0 | USB | parity target — companion feature, no row |
| TLS SNI / HTTP / FTP credential capture over Ethernet | Captures credentials from wired traffic | GPL-3.0 | W5500 Ethernet | parity target — wired credential capture; distinct from M82 Wi-Fi/LAN responder sniffing, separately named |
| DIAL / Chromecast V2 support (DIAL Connect) | Casts/controls DIAL/Chromecast devices, e.g. YouTube to smart TVs | GPL-3.0 | LAN Wi-Fi | parity target — no matrix row covers it |
| RGB LED modes + neopixel brightness | Normal, Rainbow, Stealth, Knight Rider, MIC Visualizer, custom colours | GPL-3.0 | RGB/neopixel board | inspiration-only — cosmetic/feedback |
| Timezone configuration + NTP time set | Sets timezone and NTP time | GPL-3.0 | none | inspiration-only — system setting |
| Camera motion detection with SD snapshot capture and Discord webhook alerts | Motion-triggered snapshots + webhook alert | GPL-3.0 | XIAO ESP32-S3 Sense / camera board | parity target — M31 is a census; motion detection + alerting is a distinct named mode |
| NRF24 passive 2.4 GHz jamming detection | Detects 2.4 GHz jamming via NRF24 | GPL-3.0 | NRF24 module | duplicate-of-row-M21 — Jam Detect is M21; upstream splits it from M89, flagged so the split is visible |
| 802.15.4 / Zigbee channel capture | Single-channel 802.15.4 capture (second upstream line) | GPL-3.0 | ESP32-C5/C6 | duplicate-of-row-M74 — second line for the same capability |
| GhostLink (dual-device command and display interface) | Pairs two ESP32s so one runs the other's radio, keyboard and display, with split terminal and peer OTA | GPL-3.0 | two ESP32s | duplicate-of-row-M92 (with M60 overlap) — a paired-device link / node-core relationship, not a multi-node mesh-sensing network; its wardriving split maps to M113/M114 and its remote-radio/keyboard sub-features ride this same link |
| Battery monitoring / fuel gauge support (BQ27220) | Battery state monitoring | GPL-3.0 | fuel-gauge board | inspiration-only — power hardware support |
| Sensor / RTC hardware support (PCF8563) | RTC support | GPL-3.0 | PCF8563 board | inspiration-only — hardware support |
| M5 Cardputer / Cardputer ADV keyboard support | Keyboard input support | GPL-3.0 | Cardputer boards | inspiration-only — board input support |
| Android companion app | Android control app | GPL-3.0 | Android phone | parity target — companion control surface, no row |
| Display driver support (CH422G / ST7262 / AXS15231B / APX2102) | Four named display drivers | GPL-3.0 | respective boards | inspiration-only — board support |
| CrowPanel 1.28" rotary display with USB audio volume/mute control | Rotary display + USB audio control | GPL-3.0 | CrowPanel 1.28" Rotary | inspiration-only — board-specific control |
| Light-sleep idle + frequency scaling + Wi-Fi power saving | Power-saving modes | GPL-3.0 | none | inspiration-only — power management |
| SD config backup / restore | Backs up and restores device config | GPL-3.0 | SD card | parity target — config portability, no row |
| MeshCore companion stack | Second LoRa mesh protocol on same radio, switchable at runtime with Meshtastic | GPL-3.0 | SX1262/SX1276/LLCC68 (Heltec V3, T-Deck, CrowPanel) | parity target — convergent gap #12; M65 covers Meshtastic only |
| On-screen LoRa view (node list, map, chat, packet log) | LoRa UI with four named views | GPL-3.0 | LoRa board + display | inspiration-only — UI for M65 / MeshCore stack |
| Encrypted LoRa chat and Ed25519 PKI direct messages | Encrypted chat + PKI DMs over LoRa | GPL-3.0 | LoRa board | parity target — secure messaging layer over M65, no row |
| MeshCore adverts, group and direct text, contacts and channels | MeshCore messaging feature set | GPL-3.0 | LoRa board | parity target — feature set of the MeshCore stack, separately named upstream |

Note: LoRa region/band-plan presets, position/node-info/routing/traceroute
packets, the lora/meshcore CLI, and boot auto-start of the remembered LoRa
protocol are counted in the 162 total and treated as sub-features of M65 /
the MeshCore stack rather than separate NEW rows — the one place upstream
granularity was collapsed, disclosed by the lane.

**Coverage honesty — GhostESP:** Full current README (v2.2) read; docs
index, docs Wi-Fi landing page, ghostesp.net/features and /compare read.
Individual docs sub-pages beyond the Wi-Fi landing page (BLE, NFC, SubGHz,
LoRa, Ethernet, Camera, USB, GhostScript detail pages) were not
individually fetched — feature names came from the README and docs index,
so per-page-only features may be missed. The full CLI reference (hundreds
of commands) was sampled, not exhaustively enumerated. The README
comparison table was only partially fetched. Documentation enumeration
only — counts are of *named* features, not verified-implemented features.

---

## 4. Evil-M5Project — 7h30th3r0n3 (MIT)

**Sources:**
- https://github.com/7h30th3r0n3/Evil-M5Project
- https://github.com/7h30th3r0n3/Evil-M5Project/wiki
- https://github.com/7h30th3r0n3/Evil-M5Project/wiki/Compatibility

**Enumerated 111 · Covered 35 · NEW 76.** All 111 are rows in the wiki
Compatibility page, which upstream calls "the full per-module, per-device
support table" for V2.0.0; the V2 README claims "110+ offensive and
defensive modules" and defers per-module docs to the wiki.

Covered: Karma Attack → M81 · Karma Auto → M81 · Karma Spear → M81 ·
Responder → M82 · SMB Explorer → M83 · WEP Cracker → M84 · WPA3 SAE → M84 ·
Aircrack → M84 (on-device WPA cracking counted inside the attack-set scope;
loosest mapping in this list) · CSI Radar → M85 · Wardriving → M86 ·
Wardriving Master → M86 (also M113) · Wigle → M86 · FindMyEvil → M87 ·
EvilChatMesh → M88 · ESP32C5 Serial → M114 · Start Captive Portal → M101 ·
BadUSB → M103 · Deauther → M104 · Client Sniffing and Deauth → M104 · Cap
Sub-GHz → M105 (umbrella row only; see honesty) · Handshake Master → M91 ·
Handshake/Deauth Sniffing → M91 · Check Handshakes → M91 · WiFi Raw
Sniffing → M90 · Crack NTLMv2 → M67 · WiFi Dead Drop → M68 · Detect Printer
→ M98 · File Print → M98 · Check printer status → M98 · Drone Detector →
M109 · Cap LoRaWAN → M64 · PoisonMesh → M65 · Wall Of Flipper → M26 · Wifi
Channel Visualizer → M24 · Scan Network Full → M35.

### NEW — Evil-M5Project

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Scan WiFi | Discover APs with SSID/BSSID/channel/RSSI/security | MIT | none | duplicate-of-row-M10 — scanning/fingerprinting is the core engine |
| Select Network | Pick a scanned AP as target for follow-on modules | MIT | none | duplicate-of-row-M101/M104 — target selection is a step inside portal/deauth flows |
| Clone & Details | Clone a selected AP's identity and show its details | MIT | none | duplicate-of-row-M101 — AP cloning is the Evil Portal/Evil Twin setup step |
| Set Wifi SSID | Set the device AP SSID | MIT | none | duplicate-of-row-M101 — portal configuration sub-operation |
| Set Wifi Password | Set the device AP password | MIT | none | duplicate-of-row-M101 — portal configuration sub-operation |
| Set Mac Address | Spoof/set the device MAC address | MIT | none | duplicate-of-row-M101 — portal/attack configuration sub-operation (but see convergent gap #11) |
| Stop Captive Portal | Stop a running captive portal | MIT | none | duplicate-of-row-M101 — portal lifecycle sub-operation |
| Change Portal | Swap the captive-portal template in use | MIT | none | duplicate-of-row-M101 — portal configuration sub-operation |
| Check Credentials | View credentials captured by the portal | MIT | none | duplicate-of-row-M101 — portal output sub-operation |
| Delete All Creds | Delete all portal-captured credentials | MIT | none | duplicate-of-row-M101 — portal housekeeping sub-operation |
| Monitor Status | On-device status/monitor screen | MIT | none | duplicate-of-row-M4 — dashboard/status surface already in matrix |
| Probe Attack | Attack using client probe requests | MIT | none | duplicate-of-row-M81 — probe handling is Karma's input mechanism |
| Probe Sniffing | Sniff client probe requests | MIT | none | duplicate-of-row-M81 — probe capture feeds Karma |
| Select Probe | Pick a captured probe as target | MIT | none | duplicate-of-row-M81 — Karma sub-operation |
| Delete Probe | Delete one captured probe | MIT | none | duplicate-of-row-M81 — Karma housekeeping sub-operation |
| Delete All Probes | Delete all captured probes | MIT | none | duplicate-of-row-M81 — Karma housekeeping sub-operation |
| Beacon Spam | Flood fake AP beacons/SSIDs | MIT | none | parity target — convergent gap #2 |
| Auto Deauther | Automated deauthentication mode | MIT | none | duplicate-of-row-M104 — automation variant of deauth (cf. M106) |
| Evil Twin | Cloned AP impersonating a legitimate network | MIT | none | parity target — distinct named attack from captive portal M101 alone |
| Sniff Raw Clients | Raw sniffing of WiFi clients | MIT | none | duplicate-of-row-M90 — raw capture variant |
| Connect to network | Join a WiFi network as a client for LAN modules | MIT | none | duplicate-of-row-M35 — prerequisite step for network scanning |
| SSH Shell | Interactive SSH client/shell from the device | MIT | none | parity target — LAN access tool with no matrix row |
| Scan IP Ports | Port-scan target IPs | MIT | none | duplicate-of-row-M35 — component scan of the LAN-scan capability (but see convergent gap #6) |
| Scan Network Hosts | Discover hosts on the LAN | MIT | none | duplicate-of-row-M35 — component scan of M35 |
| Scan Network List | List/manage previous network scans | MIT | none | duplicate-of-row-M35 — scan-result management sub-operation |
| Web Crawler | Crawl web services found on the network | MIT | none | parity target — distinct recon module, no matrix row |
| PwnGrid Spam | Spam/flood Pwngrid peer discovery | MIT | none | inspiration-only — offensive counterpart to Pwngrid detection M100 |
| Skimmer Detector | Detect BLE card-skimmer devices | MIT | none | parity target — convergent gap #5 |
| Mouse Jiggler | USB mouse-jiggler HID utility | MIT | USB-HID-capable board | inspiration-only — trivial HID utility |
| Bluetooth Keyboard | BLE HID keyboard emulation | MIT | Cardputer only in upstream table | parity target — BLE HID input distinct from BadUSB M103 |
| Reverse TCP Tunnel | Remote C2-style reverse TCP tunnel to the device | MIT | none | inspiration-only — remote-access implant pattern; high misuse surface, no defensive pair |
| DHCP Starvation | Exhaust a network's DHCP pool | MIT | none | parity target — convergent gap #7 |
| Rogue DHCP STA | Rogue DHCP server in station mode | MIT | none | parity target — network-hijack chain component |
| Rogue DHCP AP | Rogue DHCP server in AP mode | MIT | none | parity target — network-hijack chain component |
| Switch DNS | Switch/spoof DNS after DHCP takeover | MIT | none | parity target — network-hijack chain component |
| Network Hijacking | One-command DHCP starvation + rogue DHCP + DNS spoof + portal chain | MIT | none | parity target — upstream names the automated chain itself as a module |
| HoneyPot | Network/WiFi honeypot service | MIT | none | duplicate-of-row-M70 — honeypot concept already in matrix; this is the network variant |
| LLM Chat Stream | On-device LLM chat | MIT | M5 LLM Module | inspiration-only — unrelated AI-chat accessory, hardware-gated |
| SD on USB | Expose the SD card over USB | MIT | USB-capable ESP32-S3 boards | duplicate-of-row-M8 — file export/access mechanism |
| WPAD Abuse | Abuse Web Proxy Auto-Discovery to capture credentials/hashes | MIT | none | duplicate-of-row-M82 — Responder-suite sub-technique |
| Clean NTLMv2 duplicate | Deduplicate captured NTLMv2 hashes | MIT | none | duplicate-of-row-M67 — cracker housekeeping sub-operation |
| FileManager | On-device SD file manager | MIT | SD card | duplicate-of-row-M8 — file handling under export/logging (but see convergent gap #9) |
| UART Shell | Shell/control over UART serial | MIT | none | duplicate-of-row-M99/M102 — serial control surface already represented |
| SIP Toolkit | Audit/attack SIP/VoIP services | MIT | none | parity target — distinct protocol toolkit, no matrix row |
| CCTV Toolkit | Audit CCTV/camera services on the LAN | MIT | none | duplicate-of-row-M34 — LAN camera audit overlaps NVR Audit |
| SSDP Poisoner | Poison SSDP/UPnP discovery responses | MIT | none | inspiration-only — offensive poisoning variant; no defensive row proposed |
| SkyJack | Drone takeover/hijack tool | MIT | none | inspiration-only — offensive counterpart to Remote ID detection M109; takeover is outside our detection posture |
| BLENameFlood | Flood BLE device names/advertisements | MIT | none | inspiration-only — offensive counterpart to BLE spam Hunter M73 |
| Wall Of Airtag | Detect/display nearby AirTags | MIT | none | duplicate-of-row-M17 — tracker/follower detection already in matrix |
| List UPnP Mapping | List UPnP port mappings | MIT | none | parity target — distinct LAN audit module, no matrix row |
| UPnP NAT | Create/manipulate UPnP NAT mappings | MIT | none | inspiration-only — active NAT manipulation |
| LDAPDump | Dump LDAP directory information | MIT | none | parity target — distinct enterprise recon module, no matrix row |
| IMSI Catcher | Cellular IMSI-catcher-style module as named upstream | MIT | none stated in sources fetched (upstream table marks it available on all listed boards) | inspiration-only — cellular interception class, no defensive pair; flag for Joshua before any parity consideration |
| Open Wifi Checker | Check for open/unsecured WiFi networks | MIT | none | duplicate-of-row-M23 — posture check inside Privacy Checkup |
| Autodiscover Abuse | Abuse Exchange Autodiscover to leak credentials/hashes | MIT | none | duplicate-of-row-M82 — Responder-suite sub-technique |
| CIW Zeroclick | Named zero-click exploit module (upstream gives no expansion of "CIW" in sources fetched) | MIT | none | inspiration-only — exploit-specific, no description available to scope a parity version |
| TagTinker ESL | Electronic shelf label research: push images/text/frames to ESL tags | MIT | 2.4 GHz radio; Cardputer/StickS3/StickC-class boards | parity target — entirely new device class, no matrix row |
| Totem Compass | Compass-style pointer to a tracked device | MIT | none | duplicate-of-row-M18 — locate-by-direction is Locate Mode |
| Cap NFC | Full NFC/RFID toolkit: read/emulate/clone, Amiibo, DESFire, ISO15693/FeliCa, BLE NFC relay | MIT | Cap CC1101-NFC (Cardputer) or NFC-capable board | parity target — convergent gap #3; largest single gap found in this repo |
| Chameleon | Control a Chameleon Ultra NFC emulator | MIT | Cap NFC hardware | parity target — named companion-device control inside the NFC family |
| WhisperPair | Sniff/exploit WhisperPair BLE pairing | MIT | none | parity target — named BLE attack with no matrix row |
| Apple BLE Sniff | Sniff Apple BLE continuity advertisements | MIT | none | duplicate-of-row-M73 — Apple-BLE observation is a subset of BLE spam/tracker hunting |
| WPS Auditor | Audit/attack WiFi WPS | MIT | none | parity target — WPS is a distinct attack surface not named in M84's set |
| Beacon Scan | Scan for BLE beacons | MIT | none | duplicate-of-row-M10 — beacon discovery is fingerprinting/scanning core |
| BLE GATT Explorer | Browse/connect to BLE GATT services | MIT | none | duplicate-of-row-M70 — GATT interaction already represented, client side vs server side |
| WiFi Radar | WiFi-based presence/motion radar view | MIT | none | duplicate-of-row-M85 — radar-by-WiFi is the CSI Radar capability under a second name |
| PoisonCore | MeshCore mesh-network attack launcher | MIT | SX1262 LoRa hardware | parity target — convergent gap #12; MeshCore ≠ Meshtastic M65 / SquachMesh M97 |
| IR Remote | Infrared remote control/transmission | MIT | IR-capable board | parity target — convergent gap #4 |
| CSA Attack | Channel Switch Announcement attack against WiFi clients | MIT | none | duplicate-of-row-M104 — CSA is a deauth-family displacement technique |
| MITM Proxy | Man-in-the-middle HTTP proxy on the LAN | MIT | Cardputer/CoreS3/StickS3 only in upstream table | parity target — distinct named network attack, no matrix row |
| Casting Chrome | Cast to / interact with Chromecast devices | MIT | none | inspiration-only — consumer-casting utility |
| Geofences | Geofence alerts tied to wardriving/GPS | MIT | GPS/GNSS | duplicate-of-row-M86 — wardriving sub-feature |
| BitchatPoison | Poison/attack BitChat BLE mesh chat | MIT | none | parity target — BitChat is a distinct mesh system from LoRa chat M88 and Meshtastic M65 |
| Lockpicker | BLE smart-lock picking tool as named upstream | MIT | USB-HID/BLE-capable boards (Cardputer/CoreS3/StickS3) | inspiration-only — offensive lock-bypass, no defensive pair in matrix |
| LED-B-Gone | Turn off TVs / BLE smart lights (TV-B-Gone style) | MIT | IR/BLE depending on variant | inspiration-only — prank/utility class |
| Settings | Device settings module | MIT | none | duplicate-of-row-M3 — system/menu surface, not a capability |

**Coverage honesty — Evil-M5Project:** The V2 README text and the wiki
Home and Compatibility pages were fully accessible; the Compatibility table
is complete in the fetch (111 rows) and is the enumeration source. The V2
README's "What's inside" section is six images only — no module text. The
wiki sidebar listing every module by category did not render in text fetch,
so individual wiki module pages could not be enumerated from it; one wiki
page fetch hit a 429 and was not retried. **Granularity limit:** 111 is the
count of module rows upstream publishes in its V2 Compatibility table — it
is NOT a decomposition of the umbrella rows. Cap Sub-GHz (upstream
elsewhere claims 40+ Sub-GHz decoders, RAW capture/replay, TPMS,
ProtoPirate car-key and gate decoders, spectrum/waterfall), Cap NFC, and
Cap LoRaWAN each hide multiple sub-tools the table does not name
individually, so the true sub-feature count is higher than 111 and cannot
be fully enumerated from the accessible V2 sources. Version skew: pre-V2
sources name additional items (Web Siphoning Cookie, Custom Theming) that
do not appear in the V2 table; excluded as superseded V1 features.

---

## 5. SquachWatch-CYD — skizzophrenic (GPL-3.0)

**Sources:**
- https://github.com/skizzophrenic/SquachWatch-CYD
- https://github.com/skizzophrenic/squachwatch-cyd/blob/HEAD/README.md

**Enumerated 83 · Covered 58 · NEW 25.** The best-covered repo in the pool
— the Dec 22 uniqueness diff had already mined its uniques into the matrix,
and this pass verifies every one of them present in the current README
(RING IT M19 ✓, RECORDER M25 ✓, HACKER M26 ✓, Duress PIN M62 ✓, UPDATE
SQUAD M63 ✓, LoRaWAN operator ID M64 ✓, SNEAK M95 ✓, NEWSROOM + skins M96
✓, SquachMesh M97 ✓, VITALS → covered-by-cut M77 ✓).

Covered (58 mapping lines, grouped): detection types — FLOCK → M107 · AXON
→ M31 · META camera glasses → M31 · AIRTAG → M10 · DRONE (Remote ID, ASTM
F3411 decoded) → M109 · ALPR → M107 · CAMERA → M31 · SAMSUNG_TAG → M10 ·
GOOGLE_TAG → M10 · TILE → M10 · RING → M31 · DEAUTH → M20 · EVILTWIN → M20 ·
HACKER → M26 (also M100) · LISTENER/RECORDER → M25 · LORAWAN → M64 · MY
ALERT → M17. Modes/UI/logging — Normal mode → M2 · NEWSROOM mode → M96 ·
TERMINAL MODE → M4 · Desk mode → M2 · Cold Open boot splash → M1 · SCAN →
M5 · LOG (~1,800 sightings in flash) → M7 · SD daily CSV log → M8 · Alert
card → M6 · INFO/MORE INFO card → M6 · Confidence per signature + ALERT
FILTER → M11 · FOLLOWING verdict → M17 · Tracker OWNER state → M17 ·
Regulars → M17. Alert controls — HUNT MODE → M18 · Watch list/LOCKED ON →
M17 · RING IT → M19 · IGNORE/SNOOZE/AUTO SNOOZE → M11 · TYPE FILTER → M11 ·
Phone labels → M108 · Spam floods coalescing → M73. Security/mesh/
wardriving/sensing/updates — DURESS PIN → M62 · PRIVACY MODE → M23 ·
SquachMesh presence → M97 · SquachMesh encrypted messages → M88 · ADD TO
SQUAD → M97 · Squad roster → M97 · Fox hunt → M97 · HEADS-UP → M97 · UPDATE
SQUAD → M63 · Wardriving (WiGLE log) → M86 · On-board WiGLE upload + AUTO
UPLOAD → M112 (also M59) · HUMAN SENSING → M15 · SCOPE page → M85 · SNEAK →
M95 · VITALS → covered-by-cut M77 · Alert card retro-OS skins (11) → M96 ·
NEWS FEED → M96 · Signed OTA + trial-boot rollback → M57 · LoRa Meshtastic
+ MeshCore listening, LORA CHATS → M65 · 5 GHz scanning (C5 boards) → M74.

### NEW — SquachWatch-CYD

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| SKIMMER detection | Bluetooth card skimmers (HC-05/06/03, RN42, BT04-A) by BLE name + SPP UUID + OUI | GPL-3.0 | none | parity target — convergent gap #5; ESP32-DIV names it too |
| RAVEN detection | Raven gunshot detector via BLE service UUID range 0x3100–0x3500 | GPL-3.0 | none | parity target — named surveillance-device class absent from matrix |
| IBEACON detection | Retail proximity beacons, exact Apple header, off by default | GPL-3.0 | none | parity target — cheap exact-format signature completing beacon coverage |
| PIN lock | 4/6/8-digit PIN, LOCK AT BOOT, AUTO-LOCK, ALERTS LOCKED display levels, WIPE AFTER 10 wrong guesses | GPL-3.0 | none | parity target — M62 Duress PIN presupposes a base PIN lock the matrix never names |
| Focus timer (Desk FOCUS 25) | 25-min focus timer, scene clears, light goes green at end, auto 5-min break | GPL-3.0 | none | inspiration-only — desk UX, not detection parity |
| Status light | RGB/WS2812 LED state language (idle breathe, alert colour hold, message double-blink, update colours) + TEST row | GPL-3.0 | board RGB LED / WS2812 | inspiration-only — board-specific UX hardware varies across target boards |
| Power Saver / Pocket Mode / Charge Mode | Low-power master, screen timeout/dim, idle frame rate, CPU clock; pocket dark mode; radios+screen off while charging | GPL-3.0 | none | inspiration-only — power UX bundle, no matrix row covers power states |
| SquachWatch Theater | Real films + 5 pick-what-happens games from microSD inside NEWSROOM, detector still running | GPL-3.0 | microSD slot | inspiration-only — M96 covers NEWSROOM presentation, not SD media playback |
| Network Goblin Scout visitor interop | A third-party Network Goblin in range visits as a guest character (~45 s, never logged as a detection) | GPL-3.0 | none | inspiration-only — third-party mascot interop; M97 covers own-firmware peers only |
| THEME palettes | 7 colour palettes (VAPRW4VE, CYB3RGR33N, AMB3RTERM, BUBBL3GUM, GH0ST, BL00D, DU5K) | GPL-3.0 | none | inspiration-only — cosmetic; M96 covers alert-card skins specifically |
| BACKGROUND scenes | 10 animated main-screen scenes (DIGITAL RAIN, STARFIELD, FLYING TOASTERS, AQUARIUM, FIRE, SNOWFALL, THE GIBSON, etc.) | GPL-3.0 | none | inspiration-only — cosmetic |
| SEASONAL mode | Auto Dec 1–26 snow, light strings in detection colours, Santa hat, HOLIDAY MODE opt-out card | GPL-3.0 | none | inspiration-only — cosmetic/seasonal |
| OUTFIT system | 21 Squachy costumes, earned by lifetime catches / hidden, growth stages at 25/100/500, Legend aura at 500 | GPL-3.0 | none | inspiration-only — gamification |
| PET companions | Earnable companion pets (VAPOR SHAGGY, THE YETI, C1iPPY, T0@$TY, MOTHMAN, etc.) | GPL-3.0 | none | inspiration-only — gamification |
| FONTS settings | Per-text-kind size sliders, PIXEL/SMOOTH toggle per kind, live preview | GPL-3.0 | none | inspiration-only — cosmetic/accessibility settings granularity |
| CRYPTID FIELD GUIDE | Page per found cryptid + clue for unfound ones; EQUIP as pet | GPL-3.0 | none | inspiration-only — collectible gamification layer |
| SQUACHY-DEX | Card per detection type: lore, habitat, radio, rarity, your record; most-caught (10+) becomes "nemesis" | GPL-3.0 | none | inspiration-only — lore layer over M6 detail, adds no detection |
| RANDOM ENCOUNTERS + FREE ROLL | Timed d20 dice encounters on main screen, free roll every 12 h uptime, FIELD JOURNAL | GPL-3.0 | none | inspiration-only — gamification |
| BINGO | Weekly card of 16 detection types, line = 4 in a row, finished-week streaks | GPL-3.0 | none | inspiration-only — gamification |
| SQUACHY'S DIARY | Lifetime catches, most caught, first catch, best streaks, times petted | GPL-3.0 | none | inspiration-only — stats diary beyond M7 logging |
| SHOW OFF / throw-the-mascot | Pose parade; press-hold-drag-throw Squachy (and some pets), throw counts kept | GPL-3.0 | none | inspiration-only — mascot interaction |
| WIFI NETWORKS manager | Up to 6 saved networks, USE priority, per-network last-join result | GPL-3.0 | none | inspiration-only — infrastructure OTA/Human Sensing need, not a named matrix row |
| Web flasher + PLUG IN & FIND MY BOARD | Browser flashing; flasher reads the chip and auto-picks the board, sets clock/zone after install | GPL-3.0 | none (desktop browser) | inspiration-only — distribution UX, outside the firmware feature matrix |
| PC emulator / sim | Same C++ compiled natively for PC and to WASM so the firmware is driveable in a browser | GPL-3.0 | PC | inspiration-only — dev/test tooling, not a device feature |
| Clock sync plumbing | NTP at boot check, GPS time, clock/zone inherited from a squad hello | GPL-3.0 | none | inspiration-only — plumbing under M59, not separately named as a detector feature |

**Coverage honesty — SquachWatch:** README read in full (2,305 rendered
lines, all sections). NOT accessed: the repo's docs/ files the README
defers to — docs/DETECTIONS.md (per-signature provenance), docs/LORA.md,
docs/FAQ.md, docs/DESIGN.md. Detection-type granularity is therefore at the
README table's granularity; signature-level sub-features inside
DETECTIONS.md are not enumerated. The ~25-board list was read but counted
as hardware support, not features, except where a board unlocks a named
capability.

---

## 6. ESP32-DIV — cifertech (MIT)

**Sources:**
- https://github.com/cifertech/ESP32-DIV
- https://github.com/cifertech/ESP32-DIV/wiki/Features

**Enumerated 49 · Covered 21 · NEW 28** (all 49 from the README Features
tables; the wiki Features page is a subset map and added nothing).

Covered: Packet Monitor → M90 (also M24) · Wi-Fi Scanner → M5 · Deauth
Attack → M104 · Deauth Detector → M20 (origin of the deauth-detector
gadget line) · Captive Portal → M101 · ARP Scanner → M83 · Karma Attack →
M81 · BLE Scanner → M5 · BLE Sniffer → M5 · BLE Rubber Ducky → M103 ·
AirTag Spoofer → M87 · AirTag Sniffer → M10 · 2.4GHz Scanner (NRF24
128-channel) → M89 · Sub-GHz Replay Attack → M105 · Sub-GHz Saved Profiles
→ M105 · Sub-GHz Jamming Detector → M21 · GPS Wardriver → M86 (also M59) ·
Serial Monitor → M99 (TFT mirror, not a capture stream) · SD File Manager
→ M8 · Update Firmware (from SD) → M57 · Settings (incl. background
auto-scan) → M9.

### NEW — ESP32-DIV

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Beacon Spammer | Broadcasts fake SSIDs, custom or random | MIT | none | inspiration-only — convergent gap #2 named here too; offensive flood with no defensive pair (lane disposition; other repos' rows are parity targets — amendment pass should decide once, as a class) |
| Probe Flood | Floods probe requests to stress-test APs | MIT | none | inspiration-only — stress flood, offensive-only |
| Hidden SSID Revealer | Forces hidden networks to expose their SSID | MIT | none | parity target — scanner capability gap |
| WPS Scanner | Detects access points with WPS enabled | MIT | none | parity target — AP posture detail absent from M10 as named |
| BLE Spoofer | Broadcasts fake/custom BLE advertisements (generic) | MIT | none | inspiration-only — generic advert spoofing; matrix spoofing rows are specific (M72, M87) |
| Sour Apple | Spoofs Apple BLE advertisements (AirDrop-style popups) | MIT | none | inspiration-only — convergent gap #1 named here too (lane disposition; class decision owed) |
| BLE Jammer | Disrupts BLE and classic Bluetooth channels | MIT | NRF24 shield (3× NRF24) | inspiration-only — active RF jamming; matrix has jam *detection* (M21) only; upstream itself flags lab/license gating |
| Skimmer Detect | Scans for BLE signatures matching known card skimmer profiles | MIT | none | parity target — convergent gap #5; two independent upstreams name it |
| Protokill | Disrupts Zigbee, Wi-Fi and other 2.4 GHz protocols | MIT | NRF24 | inspiration-only — aggressive jamming pattern, lab-only upstream |
| ESB Sniffer | Passively captures Enhanced ShockBurst NRF24 packets | MIT | NRF24 | parity target — protocol-level NRF24 capture beyond M89's spectrum view |
| ESB Replay | Replays captured ESB packets | MIT | NRF24 | parity target — replay counterpart; M105 covers Sub-GHz replay only |
| MouseJack Scan | Detects vulnerable wireless mice/keyboards | MIT | NRF24 | parity target — named vulnerability-detection class absent from matrix |
| MouseJack Inject | Injects keystrokes into vulnerable wireless receivers | MIT | NRF24 | parity target — distinct RF-HID transport from M103 |
| Sub-GHz Jammer | Disrupts Sub-GHz communication across bands | MIT | CC1101 | inspiration-only — active jamming; matrix has capture/replay (M105) and jam detection (M21) only |
| De Bruijn / Brute Force | Cycles all possible fixed codes for Sub-GHz remotes | MIT | CC1101 | parity target — brute-force transmission is not M105 capture/replay |
| IR Replay Attack | Captures IR presses, visualizes, replays, saves to SD | MIT | IR transceiver | parity target — convergent gap #4 |
| IR Saved Profiles | Browses IR captures, preserves signal + carrier frequency | MIT | IR transceiver + SD | parity target — profile management for the IR modality |
| Universal IR Controller | Built-in IR profiles, SD imports, favorites, remote-style control | MIT | IR transmitter | parity target — universal-remote control goes beyond replay |
| RFID/NFC Card Reader | Reads UID and tag identification | MIT | PN532 (optional per wiki) | parity target — convergent gap #3; M54 detects door readers, it does not read cards |
| RFID/NFC Card Clone | Copies supported writable tags | MIT | PN532 | parity target — part of the RFID modality |
| RFID/NFC Dump | Reads sectors/blocks when keys are available | MIT | PN532 | parity target — part of the RFID modality |
| RFID/NFC Decode Access | Interprets access bits and ACL-style fields from dumps | MIT | PN532 | parity target — analysis layer for dumps, no counterpart row |
| RFID/NFC Erase | Wipes supported writable tags | MIT | PN532 | parity target — part of the RFID modality |
| RFID Jam Reader | Impedes another reader with RF patterns | MIT | PN532 | inspiration-only — disruption flow, authorized-test-only upstream |
| RFID Tag Disrupt | Advanced disruption flows for authorized physical tests | MIT | PN532 | inspiration-only — disruption, no defensive pair |
| RFID Disrupt Emulate | Disruption combined with emulation-style flows | MIT | PN532 | inspiration-only — disruption/emulation hybrid |
| GPS Satellite Scanner | Satellites in view, signal strength, fix diagnostics | MIT | GPS module | inspiration-only — GNSS diagnostics beyond M59 logging |
| Touch Calibrate | Four-corner XPT2046 touchscreen calibration | MIT | XPT2046 touchscreen | inspiration-only — hardware calibration utility |

**Coverage honesty — ESP32-DIV:** README read in full (Features tables:
Wi-Fi 11, Bluetooth 9, 2.4GHz/NRF24 6, Sub-GHz 5, IR 3, RFID/NFC 8, GPS 2,
Device & System 5 = 49). Wiki Features page read in full; it is explicitly
"a map, not a manual," a *subset* of the README, and omits several
README-named tools (Hidden SSID Revealer, WPS Scanner, ARP Scanner, Karma
Attack, AirTag Spoofer/Sniffer, Skimmer Detect, ESB Sniffer/Replay,
MouseJack Scan/Inject, De Bruijn, Jamming Detector) — those are counted
from the README only. Per-tool wiki articles linked from the map were not
opened, so sub-features named only inside a per-tool article are not
enumerated.

---

## 7. Minino — ElectronicCats (AGPL-3.0; upstream metadata inconsistent)

**Sources:**
- https://github.com/ElectronicCats/Minino
- https://github.com/ElectronicCats/Minino/wiki (not needed — README is self-contained)

**Enumerated 63 · Covered 40 · NEW 23.** License note: the README footer
says "Firmware released under a GNU AGPL v3.0 license" while the GitHub
repo sidebar in the same fetch reported GPL-3.0 — upstream's own metadata
is inconsistent; recorded here as found.

Covered (40 mapping lines, grouped): Wardriving (WiFi) → M86 · WiFi
Sniffer/Analyzer → M24 · WiFi Deauther → M104 · Deauth Scan (Detector) →
M20 · Captive Portal → M101 · DroneID Scanner → M109 · DroneID Transmitter
→ M72 · Flock/ALPR Detector (incl. Falcon, Raven) → M107 · Body Cameras &
Skimmers detection → M107 · Wireshark integration (live serial streaming &
.pcap on microSD; BLE ADV Sniffer, WiFi, Zigbee instances) → M99 · BLE
Trackers Scanner → M17 · Zigbee Sniffer → M74 · Zigbee Spoofing → M74 ·
Wardriving (WarBee, Zigbee) → M86 · Thread Sniffer → M74 · Thread
Broadcast → M74 · Wardriving (WarThread) → M86 · Matter protocol support →
M74 · Matter CLI → M74 (duplicate-of M74 in substance — CLI surface on the
same stack) · GPS Location → M59 · GPS Speed → M59 · GPS Date & Time → M59
· GPS Route → M59 (export side M8) · GPS Num Sats → M59 (duplicate-of M59
in substance — diagnostics readout) · I2C Scanner → M102 · UART Bridge →
M102 · File Manager Local → M8 · Spectrum BARS → M24 · Spectrum SCOPE →
M24 · Spectrum WATER → M24 · Fox Hunting Meter → M18 · 2X Peak Tracker →
M24 · Dual-Band & Tri-Channel Sweep → M24 · Smart Anti-Jammer & RF IDS →
M21 · Spectrum Direct PCAP & CSV Logging → M90 · PyCatSniffer
compatibility → M112 · Menu Style → M3 · Logs Output → M7 · SD Card
Settings → M112 · About: Version & License / Credits → M3.

### NEW — Minino

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| DOS Attack (CatDoS) | Wireless denial-of-service / beacon flooding, console- and device-controlled | AGPL-3.0* | none | parity target — named attack distinct from single-target deauth M104 |
| SSID Spammer | Broadcasts thousands of fake WiFi APs simultaneously | AGPL-3.0* | none | parity target — convergent gap #2 |
| Modbus TCP | Industrial IoT / SCADA Modbus TCP endpoint scanner (WiFi menu) | AGPL-3.0* | none | parity target — M102 is wired bus tools; this is a network industrial-protocol scanner |
| Flock Simulator | Transmits test surveillance telemetry beacons for detection auditing | AGPL-3.0* | none | parity target — offensive/test emitter paired with Flock detection M107 |
| BLE Spammer | Floods advertisement popups targeting iOS, Android, Windows, Samsung | AGPL-3.0* | none | parity target — convergent gap #1; M73 is detection only |
| BLE Saturate | Lab-only channel saturation, 20 ms advertising with MAC rotation | AGPL-3.0* | none | parity target — distinct named saturation mode |
| BLE Matter Spoof | Emits Matter commissioning onboarding advertisements (0xFFF6) | AGPL-3.0* | none | parity target — Matter-specific BLE spoof, not covered by M74 |
| BLE HID Spoofing | Emulates BLE HID keyboard, mouse, media remote | AGPL-3.0* | none | parity target — M103 is USB; BLE HID is a different transport |
| Zigbee Mesh Topology | Passive PAN/link map with LQI/RSSI and SD logging | AGPL-3.0* | ESP32-C6 802.15.4 radio | parity target — M60 is mesh *sensing*; this is Zigbee PAN topology mapping |
| File Manager Web | Embedded HTTP web server for WiFi file download/upload from microSD | AGPL-3.0* | none | parity target — convergent gap #9; M8 is export, a served web file manager is a distinct surface |
| GPS Sleep | GPS power-down/sleep mode | AGPL-3.0* | GPS module (ATGM336H) | inspiration-only — power management detail |
| SDR RX I/Q Burst Capture ([IDL]/[RX]) | Native 80 MS/s I/Q capture, 8,192 32-bit I/Q words, physical RSSI, saves .iq to microSD | AGPL-3.0* | ESP32-C6 I/Q dump engine / reserved SRAM | parity target — no SDR I/Q capture row exists |
| SDR 802.11 Raw Packet TX ([TX:PKT]) | Injects bursts of custom raw 802.11 Probe Request frames on tuned channel | AGPL-3.0* | ESP32-C6 | parity target — raw frame injection via the SDR engine, distinct from deauth M104 |
| SDR PHY Continuous Wave Carrier ([TX:CW]) | Unmodulated RF test carrier via C6 PHY synthesizer, 30-second safety timeout | AGPL-3.0* | ESP32-C6 PHY | parity target — CW test-tone transmission has no row |
| ESPARGOS WebSDR Host ([HOST]) | Streams I/Q bursts and on-chip FFT over USB to the ESPARGOS WebSDR browser app | AGPL-3.0* | ESP32-C6 + USB WebSerial host | parity target — external WebSDR hosting is a new interoperability surface, not M99 |
| SDR On-Chip FFT Spectrum (SPEC/SPC1) | Radix-2 Q15 FFT on-chip, 256–2048 bins, DC-offset modes, CRC32, for WebSDR host | AGPL-3.0* | ESP32-C6 | parity target — named sub-capability of the WebSDR host, listed separately upstream |
| Stealth Mode | Disables all LEDs, buzzer sounds and screen animations for silent operation | AGPL-3.0* | none | parity target — no stealth/covert-operation row exists |
| Light Sleep Mode | Low-power light sleep for battery saving | AGPL-3.0* | none | inspiration-only — power state, not a capability |
| Deep Sleep Mode | Deep sleep mode, listed separately from Light Sleep upstream | AGPL-3.0* | none | duplicate-of the Light Sleep row above — second power state of the same feature |
| Display (screensaver style/timeout) | Configures OLED screensaver style and timeout | AGPL-3.0* | none | duplicate-of-row-M3 — generic display/UI settings |
| WiFi Settings | Manages WiFi station credentials and radio settings | AGPL-3.0* | none | duplicate-of-row-M2 — generic configuration under mode/setup |
| OTA Firmware Update | Over-the-air firmware update via WiFi | AGPL-3.0* | 8 MB flash per upstream note | parity target — convergent gap #8; M57/M63 are not device firmware OTA |
| radio_lease resource arbitration | Reference-counted arbiter for mutually exclusive Wi-Fi/802.15.4/BLE radio claims and shared promiscuous RX leases | AGPL-3.0* | ESP32-C6 single-radio arbitration | inspiration-only — internal architecture/design pattern, not a user-facing feature |

\* License as per README footer; see the inconsistency note above.

Not counted (excluded, stated plainly by the lane): umbrella phrases
already decomposed ("Multiprotocol packet sniffing," top-level
"WarDriving," "Surveillance Detection" heading); repeated per-menu
"Wireshark integration" lines (counted once); .pcap/.iq storage as a top
bullet (decomposed); merged-binary generation, open-hardware notes, and
the host unit-test suite — build/license/dev items, not firmware features.

**Coverage honesty — Minino:** Full current README on main read live (628
lines through the License footer), including the Applications menu, deep
SDR/Spectrum/Fox Hunting/BLE Trackers/Surveillance sections. The current
README is substantially expanded versus older cached versions (SDR,
Spectrum, Flock, CatDoS, Modbus are new in it). The wiki was not needed.
Not accessed: source code and the Developer Guide under firmware/ — menu
items present in code but absent from the README would be missed.

---

## 8. M5Stick NEMO — n0xa (custom / NOASSERTION)

**Sources:**
- https://github.com/n0xa/m5stick-nemo/blob/main/README.md
- https://github.com/n0xa/m5stick-nemo/wiki/Features
- https://github.com/n0xa/m5stick-nemo/wiki
- https://github.com/n0xa/m5stick-nemo/wiki/Versions

**Enumerated 25 · Covered 11 · NEW 14.**

**Verdict on the Dec 22 uniqueness-diff claim** ("exactly ONE strong
unique; everything else duplicated by the pool"): **it does not hold.**
Only 11 of 25 enumerated features map to an existing row, and 3 of the NEW
items are themselves duplicates of generic UI rows (M3). The genuinely
un-duplicated core is the whole BLE spam attack suite (5 items), the whole
WiFi SSID spam suite (3 modes), TV B-Gone IR, and PineAP Hunter — NEMO's
offensive spam/IR half was never in the matrix; only its two Hunter
detectors (M69, M73) were.

Covered: BadUSB Hunter → M69 · BLE Hunter → M73 · Deauth Hunter → M20 ·
WiFi NEMO Portal → M101 · WiFi SSID Scanner → M6 · SSID cloning into NEMO
Portal (Evil Twin) → M101 · Portal captured-credentials viewing (/creds) →
M101 · Portal custom SSID (/ssid) → M101 · Portal SD-card credential
logging → M101 (storage side M90) · Battery level/info → M4 · About/
Credits → M3.

### NEW — NEMO

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| PineAP Hunter | Detects a BSSID advertising many SSIDs (Hak5 Pineapple PineAP / KARMA-style rogue AP), lists SSIDs with RSSI | Custom/NOASSERTION — inspiration tier per Joshua's rule | none | parity target — no rogue-AP/many-SSID detection row exists; M81 is Karma *attack*, M20 is generic |
| TV B-Gone | IR transmission of universal power-off codes for TVs, projectors and other IR devices, persistent region setting | Custom/NOASSERTION — inspiration tier | IR LED/transmitter | parity target — convergent gap #4; no IR row exists (feature target; code may not be taken) |
| AppleJuice | iOS BLE pairing-popup spam (AirPods, Beats, AppleTV, HomePod, Vision Pro, selectable device types) | Custom/NOASSERTION — inspiration tier | none | parity target — convergent gap #1; M73 is detection only |
| SwiftPair Spam | Windows BLE pairing-notification spam (random device names) | Custom/NOASSERTION — inspiration tier | none | parity target — platform-specific mode named separately upstream |
| Android Spam | Android BLE pairing-popup spam | Custom/NOASSERTION — inspiration tier | none | parity target — platform-specific mode (added v2.1.0) |
| SourApple Crash | iOS BLE spam variant intended to crash iOS 17-era phones (wiki Features page) | Custom/NOASSERTION — inspiration tier | none | parity target — named separately upstream as a crash exploit, not just popup spam |
| Bluetooth Maelstrom | Cycles AppleJuice + SwiftPair + SourApple at aggressive 20 ms cadence (Versions wiki) | Custom/NOASSERTION — inspiration tier | none | parity target — combined all-platform spam storm is its own named mode |
| WiFi Spam — Funny SSIDs | Beacon spam with humorous SSID list | Custom/NOASSERTION — inspiration tier | none | parity target — convergent gap #2 |
| WiFi Spam — Rickrolling | Beacon spam mode with Rickroll SSIDs | Custom/NOASSERTION — inspiration tier | none | parity target — upstream names it as a distinct spam mode |
| WiFi Spam — Random | Hundreds of randomly-named SSIDs per minute; "aggressive WiFi spam" variant in v2.5.0 | Custom/NOASSERTION — inspiration tier | none | parity target — distinct named mode, highest-volume SSID spam |
| 24-Hour Digital Clock | User-adjustable RTC-backed clock, stable through deep sleep/low battery; Plus2 Clock mode (v2.4.1) | Custom/NOASSERTION — inspiration tier | M5Stick RTC | inspiration-only — convenience tool, not a security capability |
| QR Codes menu (funny/prank URLs) | Menu of prank/funny-URL QR codes, content compiled into source | Custom/NOASSERTION — inspiration tier | none | inspiration-only — display-a-QR utility |
| EEPROM-backed Settings | Persisted rotation, brightness, auto-dim timing and Portal SSID, with defaults/reset ("Clear Settings") | Custom/NOASSERTION — inspiration tier | EEPROM | duplicate-of-row-M3 — generic persisted UI settings |
| Color Themes / custom UI colours | Custom foreground/background colours and UI look-and-feel themes (v2.6.0) | Custom/NOASSERTION — inspiration tier | none | duplicate-of-row-M3 — UI theming of the menu framework |

**Coverage honesty — NEMO:** Full current README on main read live (492
lines) plus wiki Features page (complete), wiki Home, and the wiki
Versions changelog (v0.1–v2.6.0) — the only upstream source for SourApple
as a standalone name in the current docs set, Maelstrom, the QR Codes menu,
Color Themes, and the Plus2 Clock mode. The wiki Features page is stale
(predates the Hunters and PineAP Hunter) and under-lists current NEMO; the
README is the current authority and the two disagree in NEMO's favour. The
task prompt mentioned "timers" among NEMO's small tools — **no timer or
stopwatch feature was found** in the README, wiki Features, wiki Home, or
Versions as fetched; if one exists it is in source-code menus only, out of
scope for this pass. No source-code enumeration was done.

---

## 9. Flock-You — colonelpanichacks (MIT)

**Source:** https://github.com/colonelpanichacks/flock-you (README read in full, 694 lines)

**Enumerated 18 · Covered 11 · NEW 6.**

Covered: Passive Flock OUI detection → M107 · BLE Penguin/Flock/Raven
detection → M107 · IE fingerprinting → M10 · Tiered confidence / false-
positive handling → M11 · SPIFFS logging → M7 · JSON/CSV/KML export → M8 ·
Flask live dashboard → M4, M5 · GPS-tagged wardriving → M59 · Channel
hopping scan → M9 (partial — fixed hop, not scheduled) · Per-detection
device record → M6 (partial) · Standalone + connected dual operation → M2
(partial).

### NEW — Flock-You

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Per-tier distinct audio + heartbeat by strongest tier | Ear-identifiable detection method while driving | MIT | none | parity target — CTF has alerts but no tier-differentiated audio in matrix |
| T-Dongle S3 display idle/detect screen | 5 s detect card on-device | MIT | LilyGO T-Dongle S3 / ST7735 | inspiration-only — hardware-specific display, no build env upstream either |
| Boot sound (SMB World 1-2, XIAO only) | Boot confirmation jingle | MIT | XIAO ESP32-S3 + buzzer | inspiration-only — cosmetic, duplicates Boot splash M1 function |
| USB CDC dump_session live\|prev pull-after-the-fact | Import an offline run into dashboard later | MIT | none | parity target — extends Export M8 / Logging M7 to offline-first capture |
| Python BLE companion bridging a second detector | Second radio's BLE hits merged into same list | MIT | second ESP32 running OUI-Spy Detector | inspiration-only — overlaps Mesh sensing M60 / Node/Core concepts, host-side only |
| Classic BT SDP corroboration tagging | Labels records with Qualcomm SDP Device-ID | MIT | none | inspiration-only — niche corroboration for one camera SoC |

**Coverage honesty — Flock-You:** README complete for this repo. BLE
companion and T-Dongle are explicitly partial/unbuilt upstream — noted as
such, not inflated.

---

## 10. OUI-Spy Unified Blue — colonelpanichacks (MIT)

**Sources:**
- https://github.com/colonelpanichacks/oui-spy (landing repo; README not separately opened — 429 batch; content in search results is a subset/links page for Unified Blue)
- https://github.com/colonelpanichacks/oui-spy-unified-blue (README read in full, 766 lines)

**Enumerated 32 · Covered 14 · NEW 8.** Modes upstream: Detector,
Foxhunter, Flock-You WiFi, PCAP, Sky Spy, BLE Sniff, AXEOFF; plus boot
selector, MAC randomisation per boot, remote ESP-NOW mesh nodes, fleet key
setup, over-mesh firmware update, six Detector signature classes, vendor
OUI Database, config lock/burn-in, web flasher.

Covered: Detector OUI/MAC/name device ID → M108 · Flock-You mode → M107 ·
Sky Spy mode → M109 · Foxhunter RSSI proximity → M18 · Boot selector → M2
· Web dashboards → M4, M5 · PCAP capture / Save PCAP → M90 · BLE Sniff
PCAP → M90 · Vendor OUI database → M10, M57 (partial — browsable DB, not
an update channel) · Meta/Ray-Ban recorder detection → M25 · Axon body-cam
detection (AXEOFF) → M26 (partial) · False-positive composite filtering →
M11 · Remote mesh nodes → M60 · Wardriver remote node → M86 (partial).

### NEW — OUI-Spy Unified Blue

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Six signature classes incl. composite (company ID + UUID in same advert) | Matching beyond OUI/MAC/name | MIT | none | parity target — generalises Fingerprinting M10, no composite row exists |
| OUI Database browsable vendor cards with "add all signatures" | One-tap vendor signature bundles | MIT | none | parity target — no bundled-vendor-signature row; supports M57 |
| Config lock / burn-in, BOOT-hold clears lock, NVS survives reflash | Tamper-resistant locked config | MIT | none | inspiration-only — deployment hardening, not a sensing feature |
| MAC randomisation on every boot | Privacy for the detector itself | MIT | none | parity target — convergent gap #11; no self-privacy randomisation row |
| Remote node fleet key, fingerprint-only display, lock-to-mesh on power-up | Fleet provisioning over USB | MIT | second+ ESP32-S3 | inspiration-only — fleet provisioning detail under Mesh M60 |
| Over-mesh firmware update of remote nodes | App carries node images over ESP-NOW | MIT | ESP-NOW mesh | inspiration-only — update transport variant of Definition Updates M57 |
| AXEOFF buzzer-only UX (boot arpeggio, proximity lub-dub, lost tone) | Headless, no screen/AP at all | MIT | buzzer only | inspiration-only — UX variant of M26/M18, not new sensing |
| PCAP/BLE-Sniff per-frame CSV snapshot from dashboard | Quick tabular export without PCAP | MIT | none | duplicate-of-row-M8 — export format variant |

**Coverage honesty — OUI-Spy:** Unified Blue README complete. The
`oui-spy` landing README was not separately opened (429); its content in
search results is a subset/links page for Unified Blue, so no feature loss
is expected — that is an inference, not a read.

---

## 11. Sky-Spy — colonelpanichacks (MIT; bundled OpenDroneID code Apache-2.0)

**Source:** https://github.com/colonelpanichacks/Sky-Spy (README read in full, 852 lines)

**Enumerated 14 · Covered 8 · NEW 3.**

Covered: Remote ID detection (WiFi + BLE) → M109 · Basic/Location/System/
Operator ID parsing → M109 · Multi-drone tracking → M109 · JSON output /
logging → M7 · Map visualisation → M5 (partial — host-side) · Dual-core
utilisation → M12 · Audio alerts → M19-adjacent (alerting only, not RING
IT) · C5 dual-band variant → M74 (partial) / M114 (partial).

### NEW — Sky-Spy

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Offline map tile caching to MBTiles | Pre-cache an area for air-gapped field use | MIT | none | parity target — no offline-maps row; Grid-Down M38–M45 is device-side, this is host map offline |
| Geofences / tracks drawn in mesh-mapper | Map overlays from own detections | MIT | none | inspiration-only — host visualisation feature |
| Operator/pilot location as a first-class tracked object | Pilot position separate from drone position | MIT | none | parity target — M109 names detection only; pilot tracking is the operationally distinct half |

**Coverage honesty — Sky-Spy:** README complete for named features.
Authentication / Self-ID ODID message types are named in Unified Blue's
Sky Spy summary but **not** in the standalone Sky-Spy Features list read
here — not counted for the standalone repo.

---

## 12. Chasing Your Tail NG — ArgeliusLabs (MIT)

**Source:** https://github.com/ArgeliusLabs/Chasing-Your-Tail-NG (README read in full, 309 lines)

**Enumerated 15 · Covered 7 · NEW 4.** Note: this is a Python/Kismet
**host tool, not ESP32 firmware** — the current README is a rewrite
("experimental alpha, Raspberry Pi first") and is much narrower than the
legacy NG descriptions in secondary sources (WiGLE, persistence scoring,
KML, HTML reports are not claimed in the current README and were not
counted). Planned items (live GPS, encounter notifications, Pineapple
Pager adapter, passive TPMS, passive BLE collection) were not counted.

Covered: Recurrence / follower detection → M17 · Known-address exclusions
→ M11 · Dashboard → M4 · Export (JSON/JSONL) → M8 · GPS join to trip → M59
· Logging/store → M7 · Threshold tuning → M56 (partial — report
thresholds, not a lab UI).

### NEW — Chasing Your Tail NG

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Location-separation recurrence label (recurring_across_locations) | Recurrence only counts across separated places, not one spot | MIT | none | parity target — sharpens M17; matrix has no cross-location gate |
| Ingestion checkpointing / dedupe-on-restart | No manufactured sightings from re-read files | MIT | none | inspiration-only — data-integrity implementation detail under Logging M7 |
| GPS fix-quality rejection in the join | Unusable fixes are rejected, not silently used | MIT | GPS log | parity target — no GPS quality-gating row; supports M59 honesty |
| Passive TPMS tire-sensor reception | Planned experiment, extra receiver required | MIT | additional radio receiver | inspiration-only — planned upstream, unvalidated; do not build parity on a plan |

---

## 13. ESP32 AirTag Scanner — MatthewKuKanich (no license stated)

**Source:** https://github.com/MatthewKuKanich/ESP32-AirTag-Scanner (README read in full, 121 lines)

**Enumerated 3 · Covered 2 · NEW 0.** The entire README feature surface:
scan for AirTag MAC addresses (BLE), scan for AirTag payloads, display MAC
+ payload over UART (via Flipper Zero UART Terminal). No RSSI, logging,
export, or alerting is named.

Covered: AirTag BLE scanning → M17 (partial — tracker presence, no
recurrence/follower logic) · AirTag payload display → M19-adjacent
(identification only; no ring/locate function).

**Coverage honesty — AirTag Scanner:** README complete and genuinely thin
(5 commits, 2024). **No LICENSE file / no license stated in the repo** —
disposition for any reuse is **inspiration-only by default**; do not copy
code.

---

## 14. Minigotchi — dj1ch (license unconfirmed for this repo)

**Source:** https://github.com/dj1ch/minigotchi (search-returned README text; full open blocked by 429, not retried)

**Enumerated 7 · Covered 2 · NEW 4** (2 of the NEW items are from the
related minigotchi-ESP32 port's release notes, unverified for this repo).

Covered: Pwngrid peer detection → M100 · Deauth → M104.

### NEW — Minigotchi

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Pwnagotchi-like advertisement / befriending frames | Transmits peer adverts so real Pwnagotchis greet it | GPL-3.0 per secondary sources for the ESP32 port; not visible in the excerpt for this repo — verify before reuse | none | inspiration-only — advert transmission is the offensive twin of M100 detection (cf. FindMy advertiser M87) |
| Raw arbitrary frame send/receive (80211Raw) | Low-level frame injection substrate | as above | none | duplicate-of-row-M104/M106 — substrate, not a user feature |
| BLE Spam (iOS) — ESP32 port release notes only | BLE advertisement spam | GPL-3.0 (port) | BLE radio | duplicate-of-row-M73 — BLE spam already in matrix (as Hunter); execution side is in Marauder-class rows |
| WebUI whitelist configuration — ESP32 port release notes only | Persistent whitelist via minimal web UI | GPL-3.0 (port) | none | inspiration-only — config UX, not a capability |

**Coverage honesty — Minigotchi:** README thin in the returned excerpt and
the project is archived ("I will no longer continue development"). Full
open was blocked by the 429 batch and not retried. `dj1ch/minigotchi`,
`dj1ch/minigotchi-ESP32`, and `dj1ch/minigotchi-V3` are easily conflated —
features were counted only from the `minigotchi` excerpt. License for this
exact repo could not be confirmed from the material returned.

---

## 15. ESP32 WiFi Penetration Tool — risinek (MIT)

**Source:** https://github.com/risinek/esp32-wifi-penetration-tool (Features list via two independent search results with identical wording; full open blocked by 429)

**Enumerated 8 · Covered 5 · NEW 3.**

Covered: PMKID capture → M91 · Handshake capture → M91 / M106 (partial —
methods are manual, not Auto-Mode) · Deauthentication → M104 · PCAP
formatting → M90 · Management web UI → M4 (partial).

### NEW — risinek

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| HCCAPX export for Hashcat | Handshakes parsed directly into Hashcat-ready file | MIT | none | parity target — Export M8 is generic; no crack-ready format row exists (cf. M112) |
| Rogue duplicated AP handshake method | Clone the target AP to elicit a handshake | MIT | none | inspiration-only — method variant under M91/M101-adjacent AP cloning; offensive |
| DoS attacks | Unspecified denial-of-service methods | MIT | none | inspiration-only — upstream does not name the methods; Jam Detect M21 is the defensive counterpart |

**Coverage honesty — risinek:** Enumeration is from the complete Features
bullet list reproduced identically in two independent search results, so
confidence in the feature list is high despite no full read.
Component-level attack details live in a sub-README not read.

---

## 16. POSEIDON — GeneralDussDuss (claimed MIT, no LICENSE confirmed)

**Source:** https://github.com/GeneralDussDuss/poseidon (README opened in full; cached copy crawled 2026-06-25, ~180 days old at fetch)

**Enumerated 116 named items of 163 claimed · Covered 28 (group-level
mapping lines) · NEW 33.** The README Feature Overview's own section
headers sum to ~109, several sections' named items do not match their
header counts (WiFi header 17 vs 15 named; LoRa header 8 vs 9 named), and
Signature Features adds the NTLMv2 cracker, which is in no numbered
section. **The remaining ~47 of the claimed 163 are not named anywhere in
the README read** and cannot be enumerated without the docs/ folder or
source. License: README text ends "MIT License. Take it, fork it, improve
it," but **no LICENSE file appears in the repo root listing** — the
license stays UNPERFECTED, so per Joshua's rule every row below is
inspiration-tier for code purposes regardless of disposition wording;
"parity target" means target the *feature* and reimplement, never copy.

Covered (group-level): Evil Portal → M101 · Karma (WiFi) → M81 ·
Responder/NTLM → M82 · PMKID + handshake → M91 · Auto handshake hunting
(Argus) → M106 · Deauth / Deauth All → M104 · Deauth Detector + Defensive
Monitor → M21 · Spectrum (WiFi/Sub-GHz/nRF24) → M24 · GPS Wardrive WiGLE →
M59 · Surveillance Hunter (Flock/Raven/body-cam) → M107, M26 · SATCOM
Tracker → M66 · Meshtastic Chat/Nodes/Page/Position → M65 · WiFi Dead Drop
→ M68 · Printer Detection + Raw Print → M98 · NTLMv2 cracker → M67 · RL
channel picker → M110 · Sub-GHz capture/replay → M105 · BadUSB runner →
M103 · Tracker Detect → M17 · Tracker Finder Geiger → M18 · Find My
Emulator → M87 · Drone Remote ID → M109 · BLE Spam → M73 (execution side) ·
TRIDENT Zigbee/Thread sniff → M74 · Wardrive/mesh presence → M60, M86
(partial) · Themes/theme picker → M3 (partial) · Probe Sniff → M10
(partial).

### NEW — POSEIDON

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| CIW Zeroclick | 157 SSID payloads (cmd injection, Log4Shell, XSS, overflow) delivered via SSID | claimed MIT, unconfirmed | none | inspiration-only — offensive payload library, high misuse surface (cf. Evil-M5's CIW Zeroclick row) |
| WhisperPair | BLE pairing probe injection (CVE research) | claimed MIT, unconfirmed | BLE | inspiration-only — exploit, not detection |
| Sour Apple | Apple BLE CVE-2023-42941 attack | claimed MIT, unconfirmed | BLE | inspiration-only — named-CVE exploit |
| BLE GATT Explorer | Enumerate GATT services/characteristics on nearby devices | claimed MIT, unconfirmed | BLE | parity target — no GATT exploration row (cf. GATT honeypot M70) |
| BLE Clone / iBeacon (clone + emit) | Clone and rebroadcast BLE identities/beacons | claimed MIT, unconfirmed | BLE | inspiration-only — impersonation transmission |
| BLE Flood / BLE Karma | Advertisement flooding / karma-style BLE lure | claimed MIT, unconfirmed | BLE | inspiration-only — offensive flooding |
| Bad-KB HID | Malicious Bluetooth keyboard HID | claimed MIT, unconfirmed | BLE HID | duplicate-of-row-M103 — BadUSB execution over BLE transport |
| The Salty Deep | BLE toy-controller feature | claimed MIT, unconfirmed | BLE | inspiration-only — novelty/offensive, no parity value |
| Sub-GHz protocol decoder (Princeton/CAME/NICE/Linear) | Decodes named OOK protocols, not just RAW | claimed MIT, unconfirmed | CC1101 | parity target — M105 is capture/replay; protocol decoding is a distinct named capability |
| Sub-GHz Brute Force (Came/Nice/Linear/Chamberlain/Holtek/Ansonic) | Rolling/static code brute force | claimed MIT, unconfirmed | CC1101 | inspiration-only — offensive code guessing |
| Signal Broadcast Library (3,190+ .sub files) | Bundled replay library by category | claimed MIT, unconfirmed (library provenance is Flipper community) | CC1101 + SD | inspiration-only — content library, not a feature; provenance/licensing murky |
| Sub-GHz Jammer / nRF24 CW + Data Flood Jammer | RF jamming, 7 presets | claimed MIT, unconfirmed | CC1101 / nRF24 | inspiration-only — defensive counterpart is Jam Detect M21 only |
| Hot/Cold Signal Finder (Sub-GHz + nRF24) | RSSI proximity finder for RF signals | claimed MIT, unconfirmed | CC1101 / nRF24 | parity target — generalises Locate Mode M18 beyond BLE |
| Promiscuous ESB Sniffer (nRF24) | Goodspeed-trick ESB sniffing, CRC16-validated | claimed MIT, unconfirmed | nRF24L01+ | parity target — M89 is spectrum only; ESB packet sniffing is distinct |
| MouseJack | Logitech/Microsoft ESB fingerprint + HID injection | claimed MIT, unconfirmed | nRF24L01+ | inspiration-only — HID injection exploit |
| BLE Spam via nRF24 | Synthesised BLE adverts over nRF24 (CRC24 + whitening) | claimed MIT, unconfirmed | nRF24L01+ | inspiration-only — spam transmission via alternate radio |
| LoRa Scan / Beacon TX / LoRa Analyzer | Passive LoRa RX, beacon transmit, bar/waterfall/scope analyser | claimed MIT, unconfirmed | SX1262 hat | parity target — matrix has LoRaWAN ID M64 and Meshtastic M65, no raw LoRa scan/analyse row |
| Port Scan / Ping / DNS / LAN Recon (ARP+port+banner+vendor) | Wired/WiFi LAN reconnaissance suite | claimed MIT, unconfirmed | W5500 hat for wired | parity target — convergent gap #6; Pocket Shodan M35 is internet-facing |
| SSDP/UPnP Scanner | Enumerate UPnP devices | claimed MIT, unconfirmed | LAN | parity target — adjacent to SMB explorer M83, distinct protocol |
| SSDP Poisoner | Poison SSDP responses | claimed MIT, unconfirmed | LAN | inspiration-only — offensive poisoning |
| DHCP Starvation / Rogue DHCP / Network Hijacking (chained MitM) | DHCP attack chain | claimed MIT, unconfirmed | LAN | inspiration-only — convergent gap #7 named here too (lane disposition: offensive MitM chain) |
| WPAD Abuse / Autodiscover Abuse | Credential / NTLM hash capture via WPAD and Exchange Autodiscover | claimed MIT, unconfirmed | LAN | inspiration-only — credential capture; extends Responder M82 family offensively |
| Reverse TCP Tunnel | Outbound reverse tunnel from device | claimed MIT, unconfirmed | LAN | inspiration-only — C2-style capability |
| Telnet Honeypot | Fake Telnet service to log attempts | claimed MIT, unconfirmed | LAN | parity target — honeypot family exists only as GATT honeypot M70; a network honeypot is a genuine new row candidate |
| UART Shell | Serial terminal with auto-baud | claimed MIT, unconfirmed | UART pins | duplicate-of-row-M102 — wired bus tooling |
| TV-B-Gone / Samsung Smart Remote / IR Clone | IR transmit, universal off, full remote, multi-profile clone | claimed MIT, unconfirmed | IR LED (Cardputer built-in) | parity target — convergent gap #4; no IR row exists |
| IR LED Test | Pin/polarity diagnostic verifiable by phone camera | claimed MIT, unconfirmed | IR LED | inspiration-only — diagnostic for the IR feature above |
| Argus mood sprite / gotchi hunt modes | 12-portrait pet UI reacting to hunt state; HUNT/STEALTH/SURGICAL/STORM modes | claimed MIT, unconfirmed | none | inspiration-only — personality layer over M106/M110, not a capability |
| PigSync ESP-NOW presence beacon | Multi-device presence/coordination foundation | claimed MIT, unconfirmed | ESP-NOW | duplicate-of-row-M60 — mesh sensing/presence variant |
| Tools bundle: Flashlight, Stopwatch, Dice/Coin/8-Ball, Morse, Calculator, Screen Test, SD Format | Pocket utility bundle | claimed MIT, unconfirmed | none (Morse may use buzzer/LED) | inspiration-only — utilities, not security features; Morse is the only one with signalling value |
| MAC Randomizer (tool) | Randomise device MAC on demand | claimed MIT, unconfirmed | none | parity target — convergent gap #11; same self-privacy gap noted in OUI-Spy |
| Keyboard-first letter-mnemonic menus + typed parameters | QWERTY navigation model | claimed MIT, unconfirmed | Cardputer keyboard | inspiration-only — UX model for one hardware form factor; M2/M3 are form-factor agnostic |
| TRIDENT remote 5 GHz deauth / dual-band scan via satellite | C5 node controlled over ESP-NOW | claimed MIT, unconfirmed | ESP32-C5 satellite | duplicate-of-row-M114 / M92 — C5 wardriving + Node/Core clustering already cover the satellite pattern |

**Coverage honesty — POSEIDON:** README opened in full, but the cached
copy is 180 days old and the repo has moved since (search results show an
"80+ feature" description and v0.6.x releases). The full 163-feature list
is **not** publicly enumerable from the README (see the count analysis
above). A docs/-folder or source pass would be needed for the remaining
~47 claimed features — out of scope for this README-level pass.

---

## 17. ESP32 Bit Pirate — geo-tp (MIT)

**Source:** https://github.com/geo-tp/ESP32-Bit-Pirate (search-returned README excerpt; full open blocked by 429)

**Enumerated 6 at README-headline granularity · Covered 3 · NEW 3.** This
is the thinnest enumeration in the set relative to the repo's real size.

Enumerated: Interactive CLI via USB Serial · Interactive CLI via WiFi Web
· I2C mode · UART mode · 1-Wire mode · SPI mode — plus "etc." upstream,
and scripting via Bus Pirate-style bytecode and Python. Secondary
summaries name further modes (CAN, JTAG/SWD, GPIO, IR, WiFi, Bluetooth,
Sub-GHz, RFID, LoRa), but those lists come from the project website /
later versions, **not** from the README excerpt returned, so they are not
counted.

Covered: Wired bus tools (I2C/UART/1-Wire/SPI) → M102 · Web CLI → M4
(partial) · Scripting (bytecode/Python) → M102 (partial).

### NEW — Bit Pirate

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| Bus Pirate-style bytecode scripting | Script bus interactions in Bus Pirate syntax | MIT | none | inspiration-only — scripting dialect for M102, not a new bus |
| Python scripting over serial | Automate the device from host Python | MIT | none | inspiration-only — host automation for M102 |
| Web flasher install | Browser-based firmware install | MIT | none | duplicate-of-row-M57 — update/install transport |

**Coverage honesty — Bit Pirate:** Full open blocked by 429. The
search-returned README excerpt **truncates exactly at "Modes for:"** — the
complete mode list could not be read in this pass. **A re-read of this
README (and its Wiki, which upstream says documents every mode) is
required before treating M102 parity as audited.** Highest-priority
re-read owed.

---

## 18. ESP32 Dual Band Wardriver — justcallmekoko (license not stated in fetched material)

**Source:** https://github.com/justcallmekoko/ESP32DualBandWardriver (search-returned README text; full open blocked by 429)

**Enumerated 9 · Covered 5 · NEW 2.**

Enumerated: 2.4 GHz WiFi wardriving (ESP32-C5) · 5 GHz WiFi wardriving ·
BLE wardriving/logging · WiGLE-formatted logs to SD · GPS logging ·
Solo mode · Core mode · Node mode · Firmware update from SD at boot +
Admin web interface for mode configuration.

Covered: Node/Core clustering → M92 · C5 dual-band wardriving → M114 ·
WiGLE wardriving logs → M59, M7 · SD logging → M7 · Admin web config → M4
(partial).

### NEW — Dual Band Wardriver

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| SD-card-at-boot firmware update | Drop a .bin on SD, device updates on next boot | not stated in returned material — verify in repo | SD card | inspiration-only — update transport variant of M57; notable because it needs no host/network |
| Persistent-vs-temporary mode selection | Admin-set mode survives boot, menu-set mode does not | not stated in returned material — verify in repo | none | inspiration-only — config semantics detail under Mode pick M2 |

**Coverage honesty — Dual Band Wardriver:** README excerpt in search
results is cut off mid-Usage section, so the Node/Core mode descriptions
are incomplete in the source material. License was **not** stated in any
returned material — do not assume MIT from the author's other projects.
Display and battery monitoring are mentioned only in secondary summaries,
not counted.

---

## 19. Wardriver rev3 — Joseph Hewitt (license undetermined)

**Sources:**
- https://www.wardriver.uk/_export/xhtml/start
- https://www.wardriver.uk/_export/xhtml/how_it_works_3
- https://github.com/miami6/ESP32-wroom-32u-WardDriver — **fork**, used only for the rev3 introduction text; it is not Joseph Hewitt's repo

**Enumerated 10 · Covered 6 · NEW 3.**

Covered: Dual-ESP32 wardriving rig → M113 · Wardriving master/slave (A/B
split) → M86 · Dual-core scanning → M12 · GPS logs → M59 · SD CSV logging
→ M7 · WiGLE export → M8.

### NEW — Wardriver rev3

| Feature | Description | License | HW gate | Proposed disposition + reason |
|---|---|---|---|---|
| GSM/SIM800L logging | Cellular data logged alongside WiFi/BT | not stated in any source read — official repo not located | SIM800L module | inspiration-only — no GSM/cellular row in matrix; a genuinely different radio, gated on legacy 2G hardware |
| Temperature sensor logging (DS18B20) | Ambient temperature in the wardrive log | not stated in any source read | DS18B20 | inspiration-only — environmental context logging, low parity value |
| Channel-14 WiFi scanning (ESP32 B) | Includes JP channel 14 in the B scan set | not stated in any source read | none | inspiration-only — regional channel detail under M114-class wardriving |

**Coverage honesty — Wardriver rev3:** **The official GitHub repository
was not located in this pass.** Search found the project wiki at
wardriver.uk (which says the source "can be downloaded from the official
GitHub repository" without the URL appearing in the returned text) and a
third-party fork (miami6/ESP32-wroom-32u-WardDriver, which adds BW16 5 GHz
support — that 5 GHz feature belongs to the fork and was **not** counted).
All features above are from the official wardriver.uk wiki pages, not from
a README. License could not be determined. This repo needs a follow-up
pass to find the canonical repo URL before any code-level parity work.

---

## Provenance honesty — global

What this pass did: enumerated **935 upstream-named features across 19
repos** from READMEs, wikis, and docs sites via text fetch on Dec 23,
2026; diffed them against matrix rows M1–M117; recorded **507 NEW feature
entries**. What it did **not** do, stated plainly:

- **No source-code enumeration anywhere.** Every count is of features
  *named in documentation*. Features that exist in code but not in docs
  (e.g. Minino's Developer Guide menus, NEMO post-v2.6.0 additions) are
  missed by design of this pass.
- **Rate-limit (429) blocks, not retried:** full reads of ESP32 Bit Pirate
  (mode list truncated mid-README — highest-priority re-read owed),
  Minigotchi, risinek (feature list recovered identically from two search
  results), Dual Band Wardriver, and the `oui-spy` landing repo. One
  Evil-M5Project wiki page also 429'd. These five repos' enumerations are
  thinner than the others and are flagged in their sections.
- **Wardriver rev3's canonical GitHub repo was not located at all** — its
  section rests on the official project wiki, not a README, and its
  license is undetermined.
- **POSEIDON's claimed 163 features are not publicly enumerable** from its
  README: 116 named, ~47 named nowhere in it; the fetched README copy was
  ~180 days old. Its license remains unperfected (no LICENSE file).
- **Partial reads inside otherwise-covered repos:** Bruce wiki pages for
  RF/RFID/IR/FM/NRF24/Others/LoRa not opened (README-complete only);
  GhostESP docs sub-pages beyond Wi-Fi not individually fetched and its
  CLI reference only sampled; Marauder per-feature wiki detail pages not
  opened (index-level enumeration); SquachWatch docs/ files (DETECTIONS.md
  etc.) not read; Evil-M5Project umbrella modules (Cap Sub-GHz, Cap NFC,
  Cap LoRaWAN) hide sub-tools its Compatibility table does not name, so
  its true sub-feature count exceeds 111.
- **License caveats recorded, not resolved:** AirTag Scanner has no
  license (inspiration-only by default); NEMO is custom/NOASSERTION
  (inspiration tier for code per Joshua's rule); Minigotchi's GPL-3.0 is
  from secondary sources for the ESP32 port, unconfirmed for the named
  repo; Dual Band Wardriver's license was not stated in fetched material;
  Minino's upstream metadata disagrees with itself (AGPL vs GPL sidebar).
- **Dispositions are proposals.** Several cross-repo classes (BLE spam
  execution, beacon spam, jammer transmission) received different
  dispositions from different lanes (parity target vs inspiration-only).
  They are preserved as-laned above; the matrix amendment pass should
  decide each class once, consistently.

**Re-reads owed:** ESP32 Bit Pirate README + wiki (mode list) · Minigotchi
full README · Dual Band Wardriver full README + license · Wardriver rev3
canonical repo · POSEIDON docs/ folder (for the ~47 unnamed claimed
features) · Bruce wiki RF/RFID/IR/FM/NRF24/Others pages · SquachWatch
docs/DETECTIONS.md.
