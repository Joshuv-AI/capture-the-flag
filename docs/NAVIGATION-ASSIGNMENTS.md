# Navigation Assignments — Capture The Flag firmware

**Built:** Dec 23, 2026. **The flat assignment appendix to
`NAVIGATION-MODEL.md` §12 step 2.** Every non-deduped row of
`PARITY-MATRIX.md` (M1–M624) appears exactly once below, with its one
home under the navigation model: side → category (the model's exact
category names, §4–§6), home type (§2), and — for flow-steps — the
parent flow, which is always a row that itself holds a Tile home.

**The denominator, verified against the matrix's own totals:**
624 matrix rows − 243 deduped rows = **381 live features**. The 243
deduped rows are not separate assignments: each inherits its winner's
home (the winner is named in its matrix disposition), per the model's
no-duplicates rule. Assignments were made under model rules 1–11
(§3), the §7 spot assignments, and one Joshua-directed exception
(M30, below).

**Joshua-directed exception — M30 ATM Malware Wall:** Joshua overruled
the model's §3 rule 6 relocation on Dec 23, 2026. The Wall stays on
**Red** as a Tile in LAN & Network (the closest Red fit; no Red category
is an intel home). The exception is recorded in `NAVIGATION-MODEL.md`
§3 rule 6; the rule stands for the other intel libraries (SATCOM
Tracker, EW intel, NTLMv2 cracker stay in Tools → Intel Library).

| ID | Feature | Side | Category | Home type | Parent / surfacing point |
|---|---|---|---|---|---|
| M1 | Branded boot splash / boot animation | Shell | Boot & home surfaces | Platform | is the surface (boot splash / mode-pick / grids / dashboard) |
| M2 | Blue/Red mode pick home | Shell | Boot & home surfaces | Platform | is the surface (boot splash / mode-pick / grids / dashboard) |
| M3 | Mayhem-style app grids (Blue/Red) | Shell | Boot & home surfaces | Platform | is the surface (boot splash / mode-pick / grids / dashboard) |
| M4 | Dashboard (at-a-glance home) | Shell | Boot & home surfaces | Platform | is the surface (boot splash / mode-pick / grids / dashboard) |
| M5 | Live Detection Feed | Blue | Live | Tile | — |
| M6 | Tap-a-device detail view | Blue | Live | Detail element | the detail surface itself; reached from Live / Threat Watch result rows (model §4) |
| M7 | Readable on-device logging | Blue | Logs & Reports | Tile | — |
| M8 | Export to SD / phone | Blue | Logs & Reports | Tile | — |
| M9 | Smart scan schedules (Wi-Fi/BLE time-sharing) | Platform | Cross-cutting | Platform | scan-scheduling engine; surfaces inside B1/B2 scan flows |
| M10 | Fingerprinting quality (signature packs) | Platform | Cross-cutting | Platform | signature-pack capability; surfaces in detail views + B3 detectors |
| M11 | False-positive filtering | Platform | Cross-cutting | Platform | filtering behavior across all detectors |
| M12 | Dual-core split (scan core 0 / UI core 1) | Platform | Cross-cutting | Platform | dual-core split (named Platform in model §2) |
| M13 | "Focused niche excellence" framing (improvement #11) | — | — | — (cut-with-reason) | no home by decision: the matrix cut this feature; assigning one would contradict its disposition |
| M14 | Baseline Learning — "Know Your Normal" | Blue | Guard | Tile | — |
| M15 | CSI Room Sense | Blue | Live | Tile | — |
| M16 | Sentry Mode | Blue | Guard | Tile | — |
| M17 | Watchlist + follower detection | Blue | Guard | Tile | — |
| M18 | Locate Mode (RSSI homing) | Blue | Locate | Tile | — |
| M19 | RING IT (command found tracker to play its sound) | Blue | Locate | Detail element | inside M18 Locate target view (model §2) |
| M20 | Attack-Against-You Detection (deauth flood / evil twin / BLE spam) | Blue | Threat Watch | Tile | — |
| M21 | RF Jam Detect (sub-GHz carrier + broadband 2.4 GHz) | Blue | Threat Watch | Flow-step | M20 Attack-Against-You |
| M22 | Guided Scenario Sweeps | Blue | Checkups | Tile | — |
| M23 | Privacy Checkup / probe-request self-check | Blue | Checkups | Flow-step | M22 Guided Scenario Sweeps |
| M24 | Spectrum View (2.4 GHz waterfall + BLE strip) | Blue | Live | Tile | — |
| M25 | Recorder detection ("what in here is recording?") | Blue | Threat Watch | Tile | — |
| M26 | Pentest-hardware detection (Flipper / Pwnagotchi / Pineapple alerts) | Blue | Threat Watch | Tile | — |
| M27 | Passive exploitability verdicts (device detail element) | Blue | Live | Detail element | tap-a-device detail view (M6) |
| M28 | Hold-to-confirm execution | Platform | Cross-cutting | Platform | hold-to-confirm pattern every Red action uses (model §2) |
| M29 | Overwatch Mode | Red | Red dashboard (side home) | Detail element | Overwatch witness toggle on the Red side home (model §5: a mode, not a tile) |
| M30 | ATM Malware Wall | Red | LAN & Network | Tile | JOSHUA-DIRECTED EXCEPTION (Dec 23, 2026): the Wall stays on Red, overruling the model §3 rule 6 relocation to Tools → Intel Library. No Red category is an intel home; LAN & Network is the closest fit (ATM terminals are LAN endpoints, and the Wall shipped as a working Red tile). Recorded as a named exception in NAVIGATION-MODEL.md §3 rule 6; the rule stands for the other intel libraries. |
| M31 | Camera Census (ONVIF census) | Red | Cameras | Tile | — (Camera Census hub) |
| M32 | Camera Posture Check | Red | Cameras | Flow-step | M31 Camera Census |
| M33 | Blind Spot Test | Red | Cameras | Flow-step | M31 Camera Census |
| M34 | NVR/DVR Audit | Red | Cameras | Flow-step | M31 Camera Census |
| M35 | Pocket Shodan (LAN census) | Red | LAN & Network | Tile | — |
| M36 | Shodan Companion Lookup | Tools | Intel Library | Tile | host-side companion (phone-side; parked) |
| M37 | FPV Watch | Red | RF Toolkit | Tile | — |
| M38 | Grid-Down suite hub | Blue | Grid-Down | Tile | — (Grid-Down hub) |
| M39 | Outage Sentinel | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M40 | Emergency Radio | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M41 | Radiation Monitor | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M42 | Air Watch | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M43 | Beacon & Check-In | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M44 | GPS Jam/Spoof Watch | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M45 | Offline Reference | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M46 | Echo Guard hub | Blue | Echo Guard | Tile | — (Echo Guard hub) |
| M47 | Mesh Anti-Replay | Blue | Echo Guard | Flow-step | M46 Echo Guard hub |
| M48 | Meaconing Guard (GPS replay detection) | Blue | Echo Guard | Flow-step | M46 Echo Guard hub |
| M49 | Replay Watch | Blue | Echo Guard | Flow-step | M46 Echo Guard hub |
| M50 | Signal Integrity score | Blue | Echo Guard | Detail element | tap-a-device detail view (M6) — renders in every device view (model §4) |
| M51 | EW intel entries (definition packs) | Tools | Intel Library | Detail element | content inside the Intel Library (definition-pack entries; model §6) |
| M52 | Replay Lab (Red pair to Echo Guard) | Blue | Echo Guard | Flow-step | M46 Echo Guard hub (button lives on M49 Replay Watch detail; model §3 rule 8) |
| M53 | ESM Daughterboard (receive-only FPGA front end) | DISPOSITIONED — hardware-track | — | Hardware (no software home) | see Reconciliation — dispositioned rows (Dec 23, 2026, Lane 6) |
| M54 | Door Census | Blue | Checkups | Tile | — |
| M55 | Door Posture | Blue | Checkups | Flow-step | M54 Door Census |
| M56 | Threshold Lab (Red pair to Door Census) | Blue | Checkups | Flow-step | M54 Door Census (buttons live on M55 Door Posture screens; model §3 rule 8) |
| M57 | Definition Updates | Settings | Updates | Settings entry | — |
| M58 | Signed plain-language reporting (Ed25519 logs) | Blue | Logs & Reports | Tile | — |
| M59 | GPS-tagged logs | Blue | Logs & Reports | Detail element | element of the M58/M8 reports surface (design screen 16) |
| M60 | Mesh sensing (Phase 2) | Blue | Guard | Tile | — |
| M61 | Car Mode (listen-only CAN) | Tools | Bus & Wired | Tile | — |
| M62 | Duress PIN | Settings | Identity & Privacy | Settings entry | — |
| M63 | UPDATE SQUAD (fleet-propagated OTA) | Settings | Updates | Settings entry | — |
| M64 | LoRaWAN operator ID (NetID attribution) | Blue | Threat Watch | Flow-step | M25 Camera & Mic Hunt flow |
| M65 | Meshtastic client / node mode | Tools | Mesh & Comms | Tile | — |
| M66 | SATCOM Tracker (Tools) | Tools | Intel Library | Tile | — |
| M67 | On-device NTLMv2 cracker (Tools) | Tools | Intel Library | Tile | — |
| M68 | WiFi Dead Drop | Tools | Intel Library | Tile | — |

> **M66–M68 homes confirmed as a recorded decision Dec 23, 2026
> (Lane 6, BUILD-ORDER item 5)** — see NAVIGATION-MODEL.md §6, "Tools
> placement decision". SATCOM Tracker and the NTLMv2 cracker home in
> Intel Library per §3 rule 6 / rules 1+5 (consulted reference and
> own-data bench utility); WiFi Dead Drop homes there as the model's
> plant-and-retrieve utility. Joshua can veto; the homes are decided,
> not pending. (The T3 Tools screens remain undesigned — a design
> debt, not an open placement.)
| M69 | USB peripheral vetting (BadUSB Hunter) | Tools | Bus & Wired | Tile | — |
| M70 | BLE GATT honeypot clone (Red) | Red | Bluetooth Attacks | Flow-step | M454 GATT Attacks flow |
| M71 | SkeletonKey GATT fuzzing (Red) | Red | Bluetooth Attacks | Flow-step | M454 GATT Attacks flow |
| M72 | Remote-ID spoofing / transmission (Red) | Red | RF Toolkit | Flow-step | M37 FPV Watch (flow-step beside it, model §5; pair M109) |
| M73 | BLE spam-flood Hunter | Blue | Threat Watch | Flow-step | M20 Attack-Against-You |
| M74 | ESP32-C5 5 GHz + Thread/Zigbee detection | Blue | Live | Flow-step | M118 Observe flow |
| M75 | ML spoof-scoring | Blue | Echo Guard | Detail element | M50 Signal Integrity scoring — parked R&D |
| M76 | On-device ML device classification | Blue | Live | Detail element | tap-a-device detail view (M6) — parked R&D |
| M77 | CSI vitals / pose claims | — | — | — (cut-with-reason) | no home by decision: the matrix cut this feature; assigning one would contradict its disposition |
| M78 | Standalone FTM ranging | — | — | — (cut-with-reason) | no home by decision: the matrix cut this feature; assigning one would contradict its disposition |
| M79 | SDR / radar / companion-hardware ideas (incl. SatDump, Busy Bar) | — | — | — (cut-with-reason) | no home by decision: the matrix cut this feature; assigning one would contradict its disposition |
| M80 | Parity union itself (every incumbent feature, by name) | DISPOSITIONED — meta | — | Meta (no home by design) | see Reconciliation — dispositioned rows (Dec 23, 2026, Lane 6) |
| M81 | Karma attack | Red | Wi-Fi Attacks | Tile | — |
| M82 | Responder / NTLM sniffing | Red | LAN & Network | Tile | — |
| M83 | SMB explorer | Red | LAN & Network | Tile | — |
| M84 | WEP / WPA3 attack set | Red | Wi-Fi Attacks | Tile | — |
| M86 | Wardriving master/slave rig + offline-map wardriving | Blue | Guard | Tile | — |
| M87 | FindMy advertiser | Red | Bluetooth Attacks | Flow-step | M495 Spoof & Clone flow |
| M88 | EvilChatMesh LoRa chat | Tools | Mesh & Comms | Tile | — |
| M89 | NRF24 128-channel spectrum | Red | RF Toolkit | Flow-step | M500 ESB & MouseJack flow |
| M90 | PCAP-to-SD packet monitor | Red | Capture | Tile | — |
| M91 | PMKID / handshake capture components | Red | Capture | Tile | — |
| M93 | KARR passive car-alarm verdict (as a named feature) | Tools | Bus & Wired | Detail element | inside M61 Car Mode detail view (and the device detail view; model §6) |
| M94 | VALHALLA posture gate | Platform | Cross-cutting | Platform | VALHALLA posture-gate pattern behind hold-to-confirm (model §2) |
| M95 | SNEAK calibration game | Settings | About & Board | Settings entry | — |
| M96 | NEWSROOM mode + retro-OS alert skins | Settings | Display & Sound | Settings entry | — |
| M98 | Printer discovery + raw print jobs | Tools | Intel Library | Tile | — |
| M99 | Wireshark-over-serial live capture | Red | Capture | Tile | — |
| M100 | Pwngrid peer detection | Blue | Threat Watch | Flow-step | M26 Pentest-hardware detection |
| M101 | Evil Portal / captive portal + template library | Red | Wi-Fi Attacks | Tile | — |
| M102 | Wired bus tools — UART/I2C/SPI/JTAG (Bus Pirate-style) | Tools | Bus & Wired | Tile | — |
| M103 | BadUSB / ducky script execution | Tools | Bus & Wired | Tile | — |
| M104 | Wi-Fi deauthentication attack | Red | Wi-Fi Attacks | Tile | — (anchor tile of the Deauth flow) |
| M105 | Sub-GHz capture & replay (CC1101) with `.sub` interop | Red | RF Toolkit | Tile | — |
| M106 | Auto-Mode handshake capture | Red | Capture | Flow-step | M91 Handshake/PMKID capture |
| M107 | Flock / ALPR camera detection | Blue | Threat Watch | Flow-step | M25 Camera & Mic Hunt flow |
| M108 | OUI-based device identification | Blue | Live | Detail element | tap-a-device detail view (M6) |
| M109 | Drone Remote ID detection | Blue | Threat Watch | Tile | — |
| M110 | RL-learned channel picker (gotchi mode) | Platform | Cross-cutting | Platform | parked R&D; channel-picking behavior inside scan/capture engines |
| M111 | Silent-Failure / Verified-Write Rule | Platform | Cross-cutting | Platform | Verified-Write Rule; surfaces on dashboard status + every capture result (model §2) |
| M112 | Format interop requirements (WigleWifi-1.6 CSV · pcap → hashcat 22000 · Flipper `.sub`) | Platform | Cross-cutting | Platform | format interop; surfaces at export (B8) and .sub import (R6) (model §2) |
| M113 | Dedicated dual-ESP32 wardriving rig | Blue | Guard | Flow-step | M86 Wardriving rig |
| M114 | Dual-band wardriving via C5 slave nodes (5 GHz) | Blue | Guard | Flow-step | M86 Wardriving rig |
| M115 | EMP "detection" | — | — | — (cut-with-reason) | no home by decision: the matrix cut this feature; assigning one would contradict its disposition |
| M116 | Internet-fed attack warnings | — | — | — (cut-with-reason) | no home by decision: the matrix cut this feature; assigning one would contradict its disposition |
| M117 | Prediction claims (any feature) | — | — | — (cut-with-reason) | no home by decision: the matrix cut this feature; assigning one would contradict its disposition |
| M118 | Scan APs | Blue | Live | Tile | — (anchor tile of the Observe flow) |
| M119 | Scan Stations | Blue | Live | Flow-step | M118 Observe flow |
| M121 | Probe Request Sniff | Blue | Live | Flow-step | M118 Observe flow |
| M122 | Beacon Sniff | Blue | Live | Flow-step | M118 Observe flow |
| M123 | Deauth Sniff | Blue | Live | Flow-step | M118 Observe flow |
| M124 | Packet Count | Blue | Live | Flow-step | M118 Observe flow |
| M125 | Beacon Spam List | Red | Wi-Fi Attacks | Tile | — (anchor tile of the Beacon Spam flow) |
| M128 | Probe Request Flood | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow |
| M129 | AP Clone Spam | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow |
| M130 | Bad Message (malformed EAPOL) | Red | Wi-Fi Attacks | Flow-step | M132 More Attacks flow |
| M131 | Association Sleep Attack | Red | Wi-Fi Attacks | Flow-step | M132 More Attacks flow |
| M132 | Channel Switch attack | Red | Wi-Fi Attacks | Tile | — (anchor tile of the More Attacks flow, model §5) |
| M133 | Quiet Time attack | Red | Wi-Fi Attacks | Flow-step | M132 More Attacks flow |
| M134 | Bluetooth Analyzer | Blue | Live | Flow-step | M135 BLE Observe flow |
| M135 | Bluetooth Sniffer | Blue | Live | Tile | — (anchor tile of the BLE Observe flow) |
| M136 | Bluetooth Wardrive | Blue | Guard | Flow-step | M86 Wardriving rig |
| M137 | AirTag Sniff | Blue | Threat Watch | Tile | — |
| M139 | iBeacon Sniff and Info | Blue | Live | Flow-step | M135 BLE Observe flow |
| M141 | Flock Wardrive | Blue | Threat Watch | Flow-step | M25 Camera & Mic Hunt flow |
| M142 | Meta Detect | Blue | Threat Watch | Flow-step | M25 Camera & Mic Hunt flow |
| M143 | Sour Apple (Apple BLE spam) | Red | Bluetooth Attacks | Tile | — (anchor tile of the BLE Spam flow) |
| M144 | Swift Pair Spam (Windows BLE spam) | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M145 | Samsung BLE Spam | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M146 | Flipper BLE Spam | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M148 | Ping scan | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M149 | ARP scan | Red | LAN & Network | Tile | — (anchor tile of the LAN Recon flow) |
| M150 | Port scan | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M158 | Add SSID | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow (SSID-list tooling; rule 3 — list management is never a home) |
| M159 | Generate SSIDs | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow (SSID-list tooling; rule 3 — list management is never a home) |
| M161 | Save/load SSID and AP lists | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow (SSID-list tooling; rule 3 — list management is never a home) |
| M163 | Select APs | Red | Wi-Fi Attacks | Flow-step | M104 Deauth flow (target picker invoked in-context by every attack flow; rule 3) |
| M164 | Select Stations | Red | Wi-Fi Attacks | Flow-step | M104 Deauth flow (target picker invoked in-context by every attack flow; rule 3) |
| M165 | Set MACs | Settings | Identity & Privacy | Settings entry | — |
| M167 | Join WiFi | Settings | Radios & Power | Settings entry | — |
| M168 | Saved Wi-Fi profiles (multiple) | Settings | Radios & Power | Settings entry | — |
| M169 | Recon — Start WiFi | Blue | Guard | Tile | — (anchor tile of the Recon missions flow) |
| M170 | Recon — Start BLE | Blue | Guard | Flow-step | M169 Recon missions |
| M171 | Recon Desktop Tool | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M172 | Direct Upload | Tools | Files & Data | Tile | — |
| M173 | GPS Data | Tools | GPS & Maps | Tile | — |
| M174 | NMEA Stream | Tools | GPS & Maps | Flow-step | M173 GPS Data |
| M175 | GPS POI | Tools | GPS & Maps | Flow-step | M173 GPS Data |
| M176 | Wardrive geofences | Tools | GPS & Maps | Flow-step | M173 GPS Data |
| M177 | Device Info | Settings | About & Board | Settings entry | — |
| M178 | Settings | Settings | Settings root (all six groups) | Platform | is the surface (the one Settings feature, CR-5) |
| M179 | Update Firmware | Settings | Updates | Settings entry | — |
| M180 | SPIFFS Backup and Restore | Settings | Storage & Backup | Settings entry | — |
| M181 | SD File Browser | Tools | Files & Data | Tile | — |
| M183 | Serial CLI | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M184 | Flipper Zero companion | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M186 | Headless Mode | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M189 | Draw | Tools | Scripts & Apps | Tile | — |
| M191 | WiFi AP | Red | Wi-Fi Attacks | Flow-step | M101 Evil Portal (device-as-AP mode the portal runs on) |
| M193 | AP Info | Blue | Live | Detail element | own-link view (the AP we joined via M167) |
| M196 | ARP Spoofing | Red | LAN & Network | Flow-step | M199 Hijack Chain flow |
| M197 | ARP Poisoning | Red | LAN & Network | Flow-step | M199 Hijack Chain flow |
| M198 | NetCut | Red | LAN & Network | Flow-step | M199 Hijack Chain flow |
| M199 | DHCP Starvation | Red | LAN & Network | Tile | — (anchor tile of the Hijack Chain flow) |
| M200 | MAC Flooding | Red | LAN & Network | Flow-step | M199 Hijack Chain flow |
| M201 | TelNet client | Red | LAN & Network | Flow-step | M202 Tunnels & Clients flow |
| M202 | SSH client | Red | LAN & Network | Tile | — (anchor tile of the Tunnels & Clients flow) |
| M203 | TCP Client | Red | LAN & Network | Flow-step | M202 Tunnels & Clients flow |
| M204 | TCP Listener | Red | LAN & Network | Flow-step | M202 Tunnels & Clients flow |
| M205 | SOCKS4 Proxy | Red | LAN & Network | Flow-step | M202 Tunnels & Clients flow |
| M206 | WireGuard Tunneling | Red | LAN & Network | Flow-step | M202 Tunnels & Clients flow |
| M207 | DPWO-ESP32 (default router credentials search) | Red | Wi-Fi Attacks | Flow-step | M84 WEP/WPA3 attack set |
| M208 | Channel Analyzer | Blue | Live | Flow-step | M118 Observe flow |
| M210 | Brucegotchi | Tools | Scripts & Apps | Flow-step | M365 Ghostchi (mascot family, CR-6) |
| M213 | BLE Keyboard | Red | Bluetooth Attacks | Tile | — |
| M217 | Android Spam | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M219 | Custom Spam | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M220 | BLE Media Control | Red | Bluetooth Attacks | Flow-step | M213 BLE Keyboard (BLE HID family) |
| M221 | BLE Suite | Red | Bluetooth Attacks | Tile | — |
| M222 | Jammer Full | Red | RF Toolkit | Tile | — |
| M224 | RF Module support — CC1101 / RF433 T/R | Settings | Radios & Power | Settings entry | — |
| M225 | Read tag (13.56 MHz) | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M226 | Read 125kHz | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M227 | Clone tag | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M228 | Write NDEF records | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M229 | AmiiboLink | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M230 | Chameleon (on-device emulation support) | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M231 | Write data | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M232 | Erase data | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M235 | Emulate tag | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M236 | TV-B-Gone | Red | IR & Remotes | Tile | — |
| M237 | IR Receiver | Red | IR & Remotes | Flow-step | M315 Universal Remote |
| M238 | Custom IR | Red | IR & Remotes | Flow-step | M315 Universal Remote |
| M239 | FM Broadcast standard | Red | RF Toolkit | Tile | — |
| M240 | FM Broadcast reserved | Red | RF Toolkit | Flow-step | M239 FM Broadcast |
| M242 | FM Spectrum | Red | RF Toolkit | Flow-step | M239 FM Broadcast |
| M243 | Hijack Traffic Announcements | Red | RF Toolkit | Flow-step | M239 FM Broadcast |
| M244 | NRF24 Jammer | Red | RF Toolkit | Flow-step | M222 Jammer family |
| M245 | Mousejack | Red | RF Toolkit | Flow-step | M500 ESB & MouseJack flow |
| M246 | JavaScript Interpreter | Tools | Scripts & Apps | Tile | — |
| M247 | JS App Store | Tools | Scripts & Apps | Tile | — |
| M248 | Mic Spectrum | Blue | Live | Flow-step | M24 Spectrum View (microphone spectrum) |
| M249 | QR Codes — Custom | Tools | Scripts & Apps | Flow-step | M613 Tools bundle (utilities) |
| M253 | WebUI | Tools | Files & Data | Tile | — |
| M254 | Megalodon | DISPOSITIONED — held | — | Held (undocumented upstream) | see Reconciliation — dispositioned rows (Dec 23, 2026, Lane 6) |
| M255 | USB Keyboard | Tools | Bus & Wired | Flow-step | M103 BadUSB / ducky execution |
| M256 | iButton | Tools | Bus & Wired | Flow-step | M102 Wired bus tools |
| M258 | Clock | Tools | Scripts & Apps | Tile | — |
| M259 | ESP-NOW Send File | Tools | Mesh & Comms | Tile | — (anchor tile of the ESP-NOW transfer flow) |
| M260 | ESP-NOW Receive File | Tools | Mesh & Comms | Flow-step | M259 ESP-NOW transfer |
| M261 | ESP-NOW Send Commands | Tools | Mesh & Comms | Flow-step | M259 ESP-NOW transfer |
| M262 | ESP-NOW Receive Commands | Tools | Mesh & Comms | Flow-step | M259 ESP-NOW transfer |
| M267 | Mass Storage mode | Tools | Files & Data | Flow-step | M181 SD File Browser |
| M268 | PN532 BLE mode | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M269 | PN532 UART mode | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M270 | Companion Apps | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M273 | GTK abuse / client isolation testing | Red | Wi-Fi Attacks | Flow-step | M84 WEP/WPA3 attack set |
| M274 | EAPOL logoff test | Red | Wi-Fi Attacks | Flow-step | M104 Deauth flow |
| M278 | Probe request listening (auto-spawned Evil Twin) | Red | Wi-Fi Attacks | Flow-step | M81 Evil Twin / Karma flow |
| M279 | Per-frame capture metadata (signal/channel/rate, VLAN, RTS/CTS/ACK) | Red | Capture | Detail element | inside M90 capture results (per-frame metadata) |
| M282 | mDNS discovery / NetBIOS scan / HTTP banner scan / SNMP probe | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M283 | Passive local-name sniffer (mdnssniff) | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M284 | PineAP detection | Blue | Threat Watch | Flow-step | M20 Attack-Against-You |
| M285 | WPS detection | Blue | Threat Watch | Flow-step | M20 Attack-Against-You |
| M287 | DNS Sinkhole | Red | LAN & Network | Flow-step | M82 Responder & Poison |
| M290 | Packet Visualizer | Blue | Live | Flow-step | M118 Observe flow |
| M294 | BLE packet capture | Red | Capture | Flow-step | M90 PCAP packet monitor |
| M295 | BLE stream to Wireshark | Red | Capture | Flow-step | M99 Wireshark-over-serial |
| M296 | Flipper finder + RSSI | Blue | Threat Watch | Flow-step | M26 Pentest-hardware detection |
| M298 | BLE device detect scan (bledetect) | Blue | Live | Flow-step | M135 BLE Observe flow |
| M299 | Aerial (drone) detector with threat classification | Blue | Threat Watch | Flow-step | M109 Drone Watch |
| M301 | USB keyboard host mode | Tools | Bus & Wired | Flow-step | M103 BadUSB / ducky execution |
| M304 | BadUSB identity options (VID/PID/manufacturer/product/layout/randomize) | Tools | Bus & Wired | Flow-step | M103 BadUSB / ducky execution |
| M305 | BadUSB trackpad | Tools | Bus & Wired | Flow-step | M103 BadUSB / ducky execution |
| M306 | BadUSB mouse jiggler | Tools | Bus & Wired | Flow-step | M103 BadUSB / ducky execution |
| M311 | IR learn mode | Red | IR & Remotes | Flow-step | M315 Universal Remote |
| M315 | Universal library IR transmit | Red | IR & Remotes | Tile | — |
| M317 | IR dazzler (38 kHz high duty) | Red | IR & Remotes | Flow-step | M236 TV-B-Gone (broadcast family) |
| M318 | PN532 NTAG / MIFARE Classic support | Red | NFC & RFID | Tile | — (anchor tile of the NFC/RFID toolkit) |
| M319 | ST25R3916 NFC backend (EMV, DESFire, PicoPass, iCLASS) | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M321 | MIFARE Classic dictionary attack | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M323 | MIFARE Classic hardnested recovery | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M324 | Flipper NFC parser set (25+ formats) | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M326 | Chameleon Ultra support (CLI + UI + BLE control) | Red | NFC & RFID | Tile | — |
| M327 | Chameleon Ultra HF/LF RFID scan + reader controls | Red | NFC & RFID | Flow-step | M326 Chameleon Ultra support |
| M328 | SubGHz signal scanning across 64 channels | Red | RF Toolkit | Flow-step | M105 Sub-GHz Capture & Replay |
| M329 | 20+ SubGHz protocol decoders | Red | RF Toolkit | Flow-step | M105 Sub-GHz Capture & Replay |
| M335 | I2S DAC audio player (MP3) | Tools | Scripts & Apps | Tile | — |
| M336 | Audio receiver (TLV320DAC I2S) | Platform | Cross-cutting | Platform | board support (audio path); surfaces via T5 media apps |
| M337 | T-Deck onboard MAX98357A speaker amp support | Platform | Cross-cutting | Platform | board support (T-Deck speaker amp); surfaces via T5 media apps |
| M342 | Toast notification system | Platform | Cross-cutting | Platform | toast notification system; surfaces on every screen (§8.6) |
| M344 | Touch drag scroll + tap-to-wake | Platform | Cross-cutting | Platform | touch input behavior; surfaces on every screen |
| M347 | Idle animations (9 named) | Settings | Display & Sound | Settings entry | — |
| M350 | Compass screen (magnetometer) | Tools | Scripts & Apps | Flow-step | M613 Tools bundle (utilities) |
| M351 | Accelerometer screen | Tools | Scripts & Apps | Flow-step | M613 Tools bundle (utilities) |
| M352 | ENV-III sensor screen | Tools | Scripts & Apps | Flow-step | M613 Tools bundle (utilities) |
| M353 | Trackpad / cursor control | Platform | Cross-cutting | Platform | trackpad/cursor input layer on fitted boards |
| M354 | Setup wizard with Home Wi-Fi configuration | Platform | Cross-cutting | Platform | first-run setup wizard surface (model §10) |
| M355 | Accessibility settings | Settings | Display & Sound | Settings entry | — |
| M357 | Rave mode | Settings | Display & Sound | Settings entry | — |
| M358 | DRV2605 haptic feedback | Platform | Cross-cutting | Platform | board support (haptics); surfaces as UI feedback |
| M359 | Native SD app system | Tools | Scripts & Apps | Tile | — |
| M360 | Ghost Build Tool (gbt) | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M361 | Plugin / app SDK and example apps | Tools | Scripts & Apps | Tile | — |
| M365 | Ghostchi virtual pet companion | Tools | Scripts & Apps | Tile | — |
| M366 | Game Boy / Game Boy Color emulator | Tools | Scripts & Apps | Tile | — |
| M369 | Wired + web screen mirroring | Tools | Files & Data | Flow-step | M253 WebUI |
| M370 | TLS SNI / HTTP / FTP credential capture over Ethernet | Red | LAN & Network | Flow-step | M82 Responder & Poison |
| M371 | DIAL / Chromecast V2 support (DIAL Connect) | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M374 | Camera motion detection with SD snapshot capture and Discord webhook alerts | Blue | Checkups | Flow-step | M54 Door Census hub (model §7 spot assignment) |
| M377 | GhostLink (dual-device command and display interface) | Tools | Mesh & Comms | Tile | — |
| M378 | Battery monitoring / fuel gauge support (BQ27220) | Platform | Cross-cutting | Platform | board support (fuel gauge); surfaces in S4 power status |
| M379 | Sensor / RTC hardware support (PCF8563) | Platform | Cross-cutting | Platform | board support (RTC/sensors); surfaces via M258 + sensor screens |
| M380 | M5 Cardputer / Cardputer ADV keyboard support | Platform | Cross-cutting | Platform | board support (Cardputer keyboards); surfaces as text input |
| M382 | Display driver support (CH422G / ST7262 / AXS15231B / APX2102) | Platform | Cross-cutting | Platform | board support (display drivers); surfaces as the display itself |
| M383 | CrowPanel 1.28" rotary display with USB audio volume/mute control | Platform | Cross-cutting | Platform | board support (CrowPanel rotary + USB audio); surfaces as input/volume control |
| M384 | Light-sleep idle + frequency scaling + Wi-Fi power saving | Settings | Radios & Power | Settings entry | — |
| M386 | MeshCore companion stack | Tools | Mesh & Comms | Tile | — |
| M387 | On-screen LoRa view (node list, map, chat, packet log) | Tools | Mesh & Comms | Flow-step | M386 MeshCore companion stack |
| M388 | Encrypted LoRa chat and Ed25519 PKI direct messages | Tools | Mesh & Comms | Flow-step | M386 MeshCore companion stack |
| M389 | MeshCore adverts, group and direct text, contacts and channels | Tools | Mesh & Comms | Flow-step | M386 MeshCore companion stack |
| M408 | Evil Twin | Red | Wi-Fi Attacks | Flow-step | M81 Evil Twin / Karma flow |
| M415 | Web Crawler | Red | LAN & Network | Flow-step | M35 Pocket Shodan |
| M416 | PwnGrid Spam | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M420 | Reverse TCP Tunnel | Red | LAN & Network | Flow-step | M202 Tunnels & Clients flow |
| M422 | Rogue DHCP STA | Red | LAN & Network | Flow-step | M199 Hijack Chain flow |
| M423 | Rogue DHCP AP | Red | LAN & Network | Flow-step | M199 Hijack Chain flow |
| M424 | Switch DNS | Red | LAN & Network | Flow-step | M199 Hijack Chain flow |
| M425 | Network Hijacking | Red | LAN & Network | Flow-step | M199 Hijack Chain flow |
| M426 | HoneyPot | Red | LAN & Network | Tile | — |
| M427 | LLM Chat Stream | Tools | Scripts & Apps | Tile | — |
| M433 | SIP Toolkit | Red | LAN & Network | Tile | — |
| M435 | SSDP Poisoner | Red | LAN & Network | Flow-step | M82 Responder & Poison |
| M436 | SkyJack | Red | Wi-Fi Attacks | Tile | — |
| M439 | List UPnP Mapping | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M440 | UPnP NAT | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M441 | LDAPDump | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M442 | IMSI Catcher | DISPOSITIONED — held | — | Held (taxonomy amendment + hardware basis required) | see Reconciliation — dispositioned rows (Dec 23, 2026, Lane 6) |
| M445 | CIW Zeroclick | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow |
| M446 | TagTinker ESL | Red | RF Toolkit | Flow-step | M500 ESB & MouseJack flow |
| M450 | WhisperPair | Red | Bluetooth Attacks | Flow-step | M454 GATT Attacks flow |
| M452 | WPS Auditor | Red | Wi-Fi Attacks | Flow-step | M84 WEP/WPA3 attack set |
| M454 | BLE GATT Explorer | Red | Bluetooth Attacks | Tile | — (anchor tile of the GATT Attacks flow) |
| M456 | PoisonCore | Red | RF Toolkit | Flow-step | M105 Sub-GHz Capture & Replay |
| M459 | MITM Proxy | Red | LAN & Network | Tile | — |
| M462 | BitchatPoison | Red | Bluetooth Attacks | Flow-step | M221 BLE Suite |
| M463 | Lockpicker | Red | Bluetooth Attacks | Flow-step | M454 GATT Attacks flow |
| M466 | SKIMMER detection | Blue | Threat Watch | Flow-step | M25 Camera & Mic Hunt flow |
| M467 | RAVEN detection | Blue | Threat Watch | Flow-step | M25 Camera & Mic Hunt flow |
| M469 | PIN lock | Settings | Identity & Privacy | Settings entry | — |
| M470 | Focus timer (Desk FOCUS 25) | Tools | Scripts & Apps | Flow-step | M613 Tools bundle (utilities) |
| M471 | Status light | Settings | Display & Sound | Settings entry | — |
| M473 | SquachWatch Theater | Tools | Scripts & Apps | Tile | — |
| M474 | Network Goblin Scout visitor interop | Tools | Scripts & Apps | Flow-step | M365 Ghostchi (mascot family, CR-6) |
| M477 | SEASONAL mode | Settings | Display & Sound | Settings entry | — |
| M488 | Web flasher + PLUG IN & FIND MY BOARD | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M489 | PC emulator / sim | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M493 | Hidden SSID Revealer | Blue | Live | Flow-step | M118 Observe flow |
| M495 | BLE Spoofer | Red | Bluetooth Attacks | Tile | — (anchor tile of the Spoof & Clone flow) |
| M497 | BLE Jammer | Red | Bluetooth Attacks | Tile | — |
| M499 | Protokill | Red | RF Toolkit | Flow-step | M222 Jammer family |
| M500 | ESB Sniffer | Red | RF Toolkit | Tile | — (anchor tile of the ESB & MouseJack flow) |
| M501 | ESB Replay | Red | RF Toolkit | Flow-step | M500 ESB & MouseJack flow |
| M502 | MouseJack Scan | Red | RF Toolkit | Flow-step | M500 ESB & MouseJack flow |
| M505 | De Bruijn / Brute Force | Red | RF Toolkit | Flow-step | M105 Sub-GHz Capture & Replay |
| M512 | RFID/NFC Decode Access | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M514 | RFID Jam Reader | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M515 | RFID Tag Disrupt | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M516 | RFID Disrupt Emulate | Red | NFC & RFID | Flow-step | M318 NFC/RFID toolkit |
| M517 | GPS Satellite Scanner | Tools | GPS & Maps | Flow-step | M173 GPS Data |
| M518 | Touch Calibrate | Settings | About & Board | Settings entry | — |
| M519 | DOS Attack (CatDoS) | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M521 | Modbus TCP | Red | LAN & Network | Flow-step | M202 Tunnels & Clients flow |
| M522 | Flock Simulator | Red | Bluetooth Attacks | Flow-step | M495 Spoof & Clone flow |
| M524 | BLE Saturate | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M525 | BLE Matter Spoof | Red | Bluetooth Attacks | Flow-step | M495 Spoof & Clone flow |
| M527 | Zigbee Mesh Topology | Blue | Live | Flow-step | M118 Observe flow |
| M530 | SDR RX I/Q Burst Capture ([IDL]/[RX]) | Blue | Live | Flow-step | M118 Observe flow |
| M531 | SDR 802.11 Raw Packet TX ([TX:PKT]) | Red | RF Toolkit | Flow-step | M105 Sub-GHz Capture & Replay |
| M532 | SDR PHY Continuous Wave Carrier ([TX:CW]) | Red | RF Toolkit | Flow-step | M222 Jammer family |
| M533 | ESPARGOS WebSDR Host ([HOST]) | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M534 | SDR On-Chip FFT Spectrum (SPEC/SPC1) | Blue | Live | Flow-step | M24 Spectrum View |
| M535 | Stealth Mode | Settings | Identity & Privacy | Settings entry | — |
| M547 | SourApple Crash | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M556 | Per-tier distinct audio + heartbeat by strongest tier | Red | RF Toolkit | Detail element | M37 FPV Watch (per-tier alert audio/heartbeat) |
| M557 | T-Dongle S3 display idle/detect screen | Blue | Live | Detail element | M5 Live Feed (T-Dongle S3 idle/detect screen variant) |
| M559 | USB CDC dump_session live\\|prev pull-after-the-fact | Tools | Files & Data | Flow-step | M183 Serial CLI |
| M560 | Python BLE companion bridging a second detector | Tools | Files & Data | Tile | host-side (Python BLE companion bridging a second detector; rule 9) |
| M561 | Classic BT SDP corroboration tagging | Blue | Live | Detail element | tap-a-device detail view (M6) |
| M562 | Six signature classes incl. composite (company ID + UUID in same advert) | Blue | Live | Detail element | tap-a-device detail view (M6) |
| M563 | OUI Database browsable vendor cards with "add all signatures" | Tools | Intel Library | Tile | — |
| M564 | Config lock / burn-in, BOOT-hold clears lock, NVS survives reflash | Settings | Identity & Privacy | Settings entry | — |
| M568 | AXEOFF buzzer-only UX (boot arpeggio, proximity lub-dub, lost tone) | Platform | Cross-cutting | Platform | headless buzzer-only UX variant of the B3 detector surface (enumeration: UX variant of M26/M18, not new sensing) |
| M570 | Offline map tile caching to MBTiles | Tools | GPS & Maps | Tile | — |
| M571 | Geofences / tracks drawn in mesh-mapper | Tools | GPS & Maps | Flow-step | M570 Offline map tile caching (mesh-mapper, host-side) |
| M572 | Operator/pilot location as a first-class tracked object | Tools | GPS & Maps | Flow-step | M570 Offline map tile caching (mesh-mapper tracked objects, host-side) |
| M573 | Location-separation recurrence label (recurring_across_locations) | Tools | GPS & Maps | Detail element | inside the M572 tracked-object view (recurrence label) |
| M575 | GPS fix-quality rejection in the join | Tools | GPS & Maps | Detail element | inside the M572 tracked-object join (fix-quality rejection) |
| M576 | Passive TPMS tire-sensor reception | Blue | Live | Flow-step | M118 Observe flow (passive decoder family, model §7) |
| M577 | Pwnagotchi-like advertisement / befriending frames | Red | Bluetooth Attacks | Flow-step | M495 Spoof & Clone flow |
| M581 | HCCAPX export for Hashcat | Red | Capture | Flow-step | M91 Handshake/PMKID capture |
| M583 | DoS attacks | Red | Wi-Fi Attacks | Flow-step | M104 Deauth flow |
| M588 | BLE Clone / iBeacon (clone + emit) | Red | Bluetooth Attacks | Flow-step | M495 Spoof & Clone flow |
| M591 | The Salty Deep | Tools | Scripts & Apps | Flow-step | M613 Tools bundle (utilities) |
| M594 | Signal Broadcast Library (3,190+ .sub files) | Red | RF Toolkit | Flow-step | M105 Sub-GHz Capture & Replay |
| M599 | BLE Spam via nRF24 | Red | Bluetooth Attacks | Flow-step | M143 BLE Spam flow |
| M600 | LoRa Scan / Beacon TX / LoRa Analyzer | Red | RF Toolkit | Flow-step | M105 Sub-GHz Capture & Replay |
| M602 | SSDP/UPnP Scanner | Red | LAN & Network | Flow-step | M149 LAN Recon flow |
| M610 | IR LED Test | Settings | About & Board | Settings entry | — |
| M613 | Tools bundle: Flashlight, Stopwatch, Dice/Coin/8-Ball, Morse, Calculator, Screen Test, SD Format | Tools | Scripts & Apps | Tile | — |
| M622 | GSM/SIM800L logging | Tools | Files & Data | Flow-step | M172 Direct Upload (remote logging/upload family) |
| M623 | Temperature sensor logging (DS18B20) | Blue | Live | Flow-step | M118 Observe flow |
| M624 | Channel-14 WiFi scanning (ESP32 B) | Blue | Live | Flow-step | M118 Observe flow |

---

## Reconciliation — model §12 self-check, run Dec 23, 2026

Run mechanically (scripted) over `PARITY-MATRIX.md` and the table
above, following §12 steps 1–4:

**Step 1 — denominator.** 624 matrix rows extracted (M1–M624). 243
carry a "deduped into" disposition; their winners are all live rows
(verified: every dedupe target resolves to a non-deduped row).
Denominator for assignment: **381 live features**.

**Step 2/3(a) — exactly one home each.** 381 assignment lines; the ID
set of this appendix and the live-row set of the matrix are identical
in both directions (no orphans, no double-homes, no extras).
Assignments by home type: **102 Tiles · 199 Flow-steps · 19 Detail
elements · 23 Settings entries · 27 Platform · 7 cut-with-reason
(no home by decision) · 4 DISPOSITIONED with reasons (below; were
UNPLACED until Dec 23, 2026, Lane 6)**.

**By side:** Blue 87 · Red 157 (+ M29, a Detail element on the Red
side home itself) · Tools 76 · Settings 24 (23 entries + the M178
Settings root surface) · Shell surfaces 4 (M1–M4) · Platform
(cross-cutting) 22 · cut 7 · dispositioned-no-home 4. Total 381.

**Step 3(b) — per-category counts** (assignments / direct Tiles).
Every §4–§6 category holds ≥1 assignment; no dangling homes:

| Category | Assignments | Direct Tiles |
|---|---|---|
| Blue → Live | 32 | 5 |
| Blue → Guard | 10 | 6 |
| Blue → Threat Watch | 18 | 5 |
| Blue → Locate | 2 | 1 |
| Blue → Checkups | 6 | 2 |
| Blue → Echo Guard | 7 | 1 |
| Blue → Grid-Down | 8 | 1 |
| Blue → Logs & Reports | 4 | 3 |
| Red → Wi-Fi Attacks | 26 | 7 |
| Red → Capture | 8 | 3 |
| Red → Bluetooth Attacks | 27 | 6 |
| Red → LAN & Network | 38 | 10 |
| Red → Cameras | 4 | 1 |
| Red → RF Toolkit | 25 | 5 |
| Red → NFC & RFID | 22 | 2 |
| Red → IR & Remotes | 6 | 2 |
| Tools → Bus & Wired | 11 | 4 |
| Tools → Files & Data | 17 | 13 |
| Tools → Intel Library | 7 | 6 |
| Tools → Mesh & Comms | 11 | 5 |
| Tools → Scripts & Apps | 20 | 12 |
| Tools → GPS & Maps | 10 | 2 |
| Settings → Updates | 3 | 0 |
| Settings → Identity & Privacy | 5 | 0 |
| Settings → Display & Sound | 6 | 0 |
| Settings → Radios & Power | 4 | 0 |
| Settings → Storage & Backup | 1 | 0 |
| Settings → About & Board | 4 | 0 |

**Step 3(c) — budget check (§9: ≤24 direct Tiles per category).**
**No category exceeds the cap — no sub-flow split is required.** The
largest Tile counts are Tools → Files & Data (13) and Tools →
Scripts & Apps (12), both well under 24; every other category is at
10 or fewer. The weight is carried by flow-steps (199) under named
parent flows, exactly as rule 4 intends. Also verified mechanically:
every Flow-step's named parent is a row holding a Tile home (no
dangling or chained parents).

**Step 4 — the 12 convergent classes (§7), spot-verified by name:**
each sits in the home §7 states — (1) BLE spam execution → M143,
Red → Bluetooth Attacks · (2) beacon/SSID spam → M125, Red → Wi-Fi
Attacks · (3) NFC/RFID modality → M318 toolkit, Red → NFC & RFID ·
(4) IR modality → M315/M236, Red → IR & Remotes · (5) BLE skimmer
detection → M466 inside the B3 Camera & Mic Hunt flow · (6) LAN recon
suite → M149 flow, Red → LAN & Network · (7) hijack chain → M199
flow, Red → LAN & Network · (8) firmware OTA → M179, Settings →
Updates · (9) file manager + WebUI → M181/M253, Tools → Files & Data ·
(10) scripting runtimes → M246, Tools → Scripts & Apps · (11) self-MAC
management → M165, Settings → Identity & Privacy · (12) MeshCore →
M386, Tools → Mesh & Comms. **12/12 as specified.**

**DISPOSITIONED rows — formally closed with reasons, not force-placed
(4)** — decided Dec 23, 2026 (Lane 6, per BUILD-ORDER item 4). These
rows are no longer UNPLACED: each carries an explicit disposition
below, mirrored in `PARITY-MATRIX.md`. None was given a UI home,
because under the model's rules none lawfully has one today:

- **M53 ESM Daughterboard (receive-only FPGA front end)** —
  **DISPOSITION: hardware-track.** It is a hardware artifact (an FPGA
  front-end board design, `ESM-DAUGHTERBOARD.md`), not a user-facing
  software feature, and the model defines homes only for software
  surfaces — no home type fits a board. It is tracked where hardware
  lives: the board-support matrix and `ADAPTERS.md`. If a board ever
  ships, the features it feeds get their own matrix rows and homes
  then, and the board itself appears only as a §8.4 requirement tag
  ("Needs: ESM board") on those features. Its three analytics (PRI
  analysis, emitter-library matching, RF-level replay analytics)
  are design notes inside `ESM-DAUGHTERBOARD.md`, not separate
  features, until a board exists.
- **M80 Parity union itself (every incumbent feature, by name)** —
  **DISPOSITION: meta — no home by design.** This row is the
  inventory concept itself (the union of all other rows), not a
  feature a user runs. Its substance is fully discharged by the
  matrix + this appendix: every member feature has its own row and
  home. Its only claimed UI home, the scaffold's "Parity tools" Red
  tile, is rejected: it is the exact anti-pattern the model bans in
  §11 (the 624-tile scroll / "All Tools" with a hat on). The tile is
  to be removed from the scaffold when the grids are next rebuilt;
  nothing replaces it, because the union is the product, not a menu.
- **M254 Megalodon** — **DISPOSITION: held — undocumented
  upstream.** Bruce's "Others" menu names it and no fetched upstream
  source documents what it does, so rule 1 (side by primary verb)
  cannot be applied and any placement would be a guess — the exact
  failure this appendix exists to prevent. The row stays open in
  the matrix as an enumeration gap (not a spec): if upstream
  documents the function, the row is scoped and assigned by the
  normal rules at that time; until then it ships nothing and
  promises nothing.
- **M442 IMSI Catcher** — **DISPOSITION: held — taxonomy amendment
  and hardware basis both required.** Two independent blockers, both
  recorded in the matrix: (1) no category covers cellular
  base-station impersonation (R6 RF Toolkit is sub-GHz/ESB/FPV; no
  cellular class exists), so placing it needs a rule-11 taxonomy
  amendment — a model decision for Joshua, not an appendix edit;
  (2) the upstream sources state no cellular hardware basis for it
  on this board class (the matrix's provenance flag: "cellular
  hardware basis undocumented upstream"), and no Blue pair exists
  anywhere in the union (flag CR-7), so the Paired-Feature Rule
  also cannot be satisfied. Held, not placed and not cut: if a
  cellular adapter with a documented basis ever enters the board
  list, the amendment (a cellular home + its Blue detection pair)
  is decided then, together.

**Cut-with-reason rows (7)** — M13, M77, M78, M79, M115, M116, M117 —
carry lines in the table with no home: the matrix itself decided
these features out, so a home would contradict their disposition.
They are accounted for, not lost, and are not counted as unplaceable:
no assignment rule is in conflict — there is simply nothing to place.

**Shell / root surfaces (5)** — M1–M4 and M178 are the navigation
structure itself (boot splash, mode-pick home, app grids, dashboard,
Settings root). They are recorded as Platform in the table: a surface
cannot hold a home inside itself. M29 (Overwatch) is a Detail element
on the Red side home per model §5 ("a mode, not a tile").

**Still owed from §12:** step 5 (random sample of 10 flow-steps
verified against their parent flows' design/spec text) is a manual
sampling step and has **not** been run in this pass; the mechanical
reconciliation (steps 1–4) is what this appendix proves. Re-run this
check on every matrix or model amendment (step 6).
