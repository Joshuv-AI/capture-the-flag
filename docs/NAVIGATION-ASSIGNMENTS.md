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
| M16 | Sentry Mode | Blue | Guard | Tile | — | — ANNOTATION (Dec 24, 2026, G10 repair): Sentry Mode is an ALWAYS-ON platform layer from boot (SPEC-LOCKED Sentry block; NAVIGATION-MODEL annotation), not a plain destination tile; the Sentry tiles are DECIDED in the Closeout addendum at the end of this document (DC-1: M16 tile removed → Platform; M14 surface → Logs & Reports "Sentry Status").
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
| M680 | Thermostat Census | Blue | Home | Tile | — (the **Thermostat** thing-tile of Blue → Home: thermostat detection/posture — HomeKit HAP presence, Venstar local-API fingerprint, Zigbee ZCL 0x0201 tell, BACnet Who-Is census; residential + commercial/building sections on the one screen, per Joshua's Dec 24, 2026, 5:42 AM ET Home decision + 5:42 AM ET correction. FIRST assignment Dec 24, 2026 (lane/thermostat-garage-prep): this is the row the Home addendum below flagged as missing — "(a) No thermostat row exists in the matrix" is now CLOSED by this line and M681; DETECTION ONLY) |
| M681 | Thermostat Control | Red | Home | Tile | — (the **Thermostat** thing-tile of Red → Home: control of the user's own thermostats, local channels first — Venstar local REST, HomeKit HAP incl. Ecobee, Zigbee ZCL 0x0201, BACnet WriteProperty commercial/building section; the detection summary from M680 sits above the controls on the same thing screen, per the Home model. FIRST assignment Dec 24, 2026 (lane/thermostat-garage-prep). Adapter-gated sub-channels (Zigbee, BACnet MS/TP) grayed per the Adapter Detection & Gray-Out Rule) |
| M682 | Garage Door Control | Red | Home | Tile | — (the **Garage** thing-tile of Red → Home: control of the user's own garage door opener, local channels first — ratgdo Security+ 2.0 / 1.0 + dry contact (wired opener adapter-gated/grayed), OpenGarage LAN controller. FIRST assignment Dec 24, 2026 (lane/thermostat-garage-prep). DETECTION IS NOT THIS ROW: garage opener census/posture already homes on M54 Door Census (Blue → Home, Locks & Doors line — its garage class per DOOR-CENSUS.md), and the Blue → Home Garage tile is the home-context view over M54 — a view, not a second home; no garage census row is duplicated) |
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

---

# Part 2 — Dec 24, 2026 category-hierarchy revamp assignments

**Built:** Dec 24, 2026, on Joshua's decision (3:00 AM ET call,
refined 3:02 AM ET). **This part supersedes Part 1's category
column.** The taxonomy, depth accounting, entry-point math, and
judgment calls live in `NAVIGATION-MODEL.md`, section "Dec 24,
2026 — Category-hierarchy revamp". Part 1 remains the record of
the Dec 23 model and the source of the live-row set used here.

**Inventory (the denominator):** all **634** rows of
`PARITY-MATRIX.md` (M1–M634, including Part L) + **37** non-game
Flipper proposals (F1–F36, F49 — F37–F48 games EXCLUDED by Joshua,
Dec 24, 2026, and not in this inventory) + **16** partial-upgrade
requirement lines from the Flipper study (REQ-Mxxx, each riding its
parent row's home) = **687 lines, every one named below.**

Conventions: a deduped row's home is its winner's home (the winner
is named on the line). A requirement line inherits its parent row's
home. Rows with no home carry an explicit disposition on the line —
they are accounted for, not lost. M630's home is **confirmed** —
Red → Wi-Fi Attacks, Tile (CR-1 verdict Dec 24, 2026: SURVIVES
under the Confidence Rule); M629 is **cut**
under that rule and carries a disposition line instead of a home.
M446's line records the stock SES-imagotag protocol cut on the row
itself.

| ID | Feature | Side | Category | Home type | Flow / parent / note |
|---|---|---|---|---|---|
| M1 | Branded boot splash / boot animation | Shell | Home surfaces | Platform | is the surface (boot splash / mode-pick / grids / dashboard) |
| M2 | Blue/Red mode pick home | Shell | Home surfaces | Platform | is the surface (boot splash / mode-pick / grids / dashboard) |
| M3 | Mayhem-style app grids (Blue/Red) | Shell | Home surfaces | Platform | is the surface (boot splash / mode-pick / grids / dashboard) |
| M4 | Dashboard (at-a-glance home) | Shell | Home surfaces | Platform | is the surface (boot splash / mode-pick / grids / dashboard) |
| M5 | Live Detection Feed | Blue | Airwaves | Tile | — |
| M6 | Tap-a-device detail view | Blue | Airwaves | Detail element | the detail surface itself; reached from Live / Threat Watch result rows (model §4) |
| M7 | Readable on-device logging | Blue | Logs & Reports | Tile | — |
| M8 | Export to SD / phone | Blue | Logs & Reports | Tile | — |
| M9 | Smart scan schedules (Wi-Fi/BLE time-sharing) | Platform | Cross-cutting (platform — no tile) | Platform | scan-scheduling engine; surfaces inside B1/B2 scan flows |
| M10 | Fingerprinting quality (signature packs) | Platform | Cross-cutting (platform — no tile) | Platform | signature-pack capability; surfaces in detail views + B3 detectors |
| M11 | False-positive filtering | Platform | Cross-cutting (platform — no tile) | Platform | filtering behavior across all detectors |
| M12 | Dual-core split (scan core 0 / UI core 1) | Platform | Cross-cutting (platform — no tile) | Platform | dual-core split (named Platform in model §2) |
| M13 | "Focused niche excellence" framing (improvement #11) | — | — | — (dispositioned) | No home — cut-with-reason (matrix disposition stands) |
| M14 | Baseline Learning — "Know Your Normal" | Blue | Logs & Reports | Tile | — | DECIDED (Closeout DC-1, Dec 24, 2026): the surface is the **"Sentry Status"** Tile under Logs & Reports — posture/coverage, baseline summary, per-class alert counts, Sentry alert log; the M14 engine stays platform machinery. |
| M15 | CSI Room Sense | Blue | Airwaves | Tile | — |
| M16 | Sentry Mode | Platform | Cross-cutting (platform — no tile) | Platform | — | DECIDED (Closeout DC-1, Dec 24, 2026): tile REMOVED — Sentry is an ALWAYS-ON platform layer from boot, no destination, no on/off entry point; its status/log surface is M14's "Sentry Status" Tile under Blue → Logs & Reports. |
| M17 | Watchlist + follower detection | Blue | Counter-Surveillance | Tile | — |
| M18 | Locate Mode (RSSI homing) | Blue | Counter-Surveillance | Tile | — |
| M19 | RING IT (command found tracker to play its sound) | Blue | Counter-Surveillance | Detail element | inside M18 Locate target view (model §2) |
| M20 | Attack-Against-You Detection (deauth flood / evil twin / BLE spam) | Blue | Under Attack | Tile | — |
| M21 | RF Jam Detect (sub-GHz carrier + broadband 2.4 GHz) | Blue | Under Attack | Flow-step | M20 Attack-Against-You |
| M22 | Guided Scenario Sweeps | Blue | Premises & Doors | Tile | — |
| M23 | Privacy Checkup / probe-request self-check | Blue | Premises & Doors | Flow-step | M22 Guided Scenario Sweeps |
| M24 | Spectrum View (2.4 GHz waterfall + BLE strip) | Blue | Airwaves | Tile | — |
| M25 | Recorder detection ("what in here is recording?") | Blue | Cameras & Recorders | Tile | — |
| M26 | Pentest-hardware detection (Flipper / Pwnagotchi / Pineapple alerts) | Blue | Counter-Surveillance | Tile | — |
| M27 | Passive exploitability verdicts (device detail element) | Blue | Airwaves | Detail element | tap-a-device detail view (M6) |
| M28 | Hold-to-confirm execution | Platform | Cross-cutting (platform — no tile) | Platform | hold-to-confirm pattern every Red action uses (model §2) |
| M29 | Overwatch Mode | Red | — (Red side home itself) | Detail element | Overwatch witness toggle on the Red side home (model §5: a mode, not a tile) |
| M30 | ATM Malware Wall | Red | Routers & Networks | Tile | JOSHUA-DIRECTED EXCEPTION (Dec 23, 2026): the Wall stays on Red, overruling the model §3 rule 6 relocation to Tools → Intel Library. No Red category is an intel home; LAN & Network is the closest fit (ATM terminals are LAN endpoints, and the Wall shipped as a working Red tile). Recorded as a named exception in NAVIGATION-MODEL.md §3 rule 6; the rule stands for the other intel libraries. |
| M31 | Camera Census (ONVIF census) | Red | Cameras | Tile | — (Camera Census hub) |
| M32 | Camera Posture Check | Red | Cameras | Flow-step | M31 Camera Census |
| M33 | Blind Spot Test | Red | Cameras | Flow-step | M31 Camera Census |
| M34 | NVR/DVR Audit | Red | Cameras | Flow-step | M31 Camera Census |
| M35 | Pocket Shodan (LAN census) | Red | Routers & Networks | Tile | — |
| M36 | Shodan Companion Lookup | Tools | Intel Library | Tile | host-side companion (phone-side; parked) |
| M37 | FPV Watch | Red | Sub-GHz & RF | Tile | — |
| M38 | Grid-Down suite hub | Blue | Grid-Down | Tile | — (Grid-Down hub) |
| M39 | Outage Sentinel | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M40 | Emergency Radio | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M41 | Radiation Monitor | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M42 | Air Watch | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M43 | Beacon & Check-In | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M44 | GPS Jam/Spoof Watch | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M45 | Offline Reference | Blue | Grid-Down | Flow-step | M38 Grid-Down hub (rows on the hub screen) |
| M46 | Echo Guard hub | Blue | Signal Integrity (Echo Guard) | Tile | — (Echo Guard hub) |
| M47 | Mesh Anti-Replay | Blue | Signal Integrity (Echo Guard) | Flow-step | M46 Echo Guard hub |
| M48 | Meaconing Guard (GPS replay detection) | Blue | Signal Integrity (Echo Guard) | Flow-step | M46 Echo Guard hub |
| M49 | Replay Watch | Blue | Signal Integrity (Echo Guard) | Flow-step | M46 Echo Guard hub |
| M50 | Signal Integrity score | Blue | Signal Integrity (Echo Guard) | Detail element | tap-a-device detail view (M6) — renders in every device view (model §4) |
| M51 | EW intel entries (definition packs) | Tools | Intel Library | Detail element | content inside the Intel Library (definition-pack entries; model §6) |
| M52 | Replay Lab (Red pair to Echo Guard) | Blue | Signal Integrity (Echo Guard) | Flow-step | M46 Echo Guard hub (button lives on M49 Replay Watch detail; model §3 rule 8) |
| M53 | ESM Daughterboard (receive-only FPGA front end) | — | — | — (dispositioned) | No software home — hardware-track (board design; tracked in the board-support matrix / ADAPTERS.md) |
| M54 | Door Census | Blue | Home | Tile | — (the **Locks & Doors** thing-tile of Blue → Home. RE-HOMED Dec 24, 2026, 5:40 AM ET (Joshua's Home-category decision): supersedes Blue → Premises & Doors, where this row sat as a census-family tile; the residential door/lock census is a home thing, and its detection surface is the top half of the Locks & Doors screen — see NAVIGATION-MODEL.md, "Dec 24, 2026 — HOME category") |
| M55 | Door Posture | Blue | Home | Flow-step | M54 Door Census (follows its parent, re-homed with it Dec 24, 2026, 5:40 AM ET: Blue → Premises & Doors → Blue → Home, Locks & Doors screen) |
| M56 | Threshold Lab (Red pair to Door Census) | Blue | Home | Flow-step | M54 Door Census (buttons live on M55 Door Posture screens; model §3 rule 8; follows its parent, re-homed with it Dec 24, 2026, 5:40 AM ET: Blue → Premises & Doors → Blue → Home) |
| M674 | Register / POS Census (cash register & POS terminal detection) | Blue | Home | Tile | — (the **Registers** thing-tile of Blue → Home. RE-HOMED Dec 24, 2026, 5:42 AM ET (Joshua's correction: commercial/industrial rows home by THING too — nothing is left out of Home): supersedes Blue → Premises & Doors, its placement on lane/pos-detection-spec @ f55c66f — the merges lane drops that branch's M674 line in favour of this one. DETECTION ONLY (Joshua, Dec 24, 2026, 5:22 AM ET): identify + log registers/POS terminals only; NO interaction, NO Red pair — see docs/POS-CENSUS.md) |
| M675 | Lighting Census | Blue | Home | Tile | — (the **Lights** thing-tile of Blue → Home. RE-HOMED Dec 24, 2026, 5:40 AM ET (Joshua's Home-category decision): supersedes Blue → Premises & Doors, its placement on lane/lighting-detection-spec @ ca1cb01; Wave 2 addition, Dec 24, 2026 — detection only; the detection half of the Lights screen, with M677's control below it on the Red → Home Lights screen; 802.15.4 sub-channel adapter-gated/grayed per the Adapter Detection & Gray-Out Rule) |
| M676 | Refrigerator Control | Red | Home | Tile | — (the **Fridge** thing-tile of Red → Home: control of the user's own smart fridges, local channels first. FIRST nav assignment Dec 24, 2026, 5:40 AM ET (Joshua's Home-category decision): supersedes the provisional "Tools → Appliance Control (Tile — final nav assignment at merge)" recorded on the M676 matrix row by lane/fridge-control-spec @ 162d111; the Blue → Home Fridge tile is the same thing's detection view, fed by the shared census engine — a view, not a second home for this row) |
| M677 | Lighting Control | Red | Home | Tile | — (the **Lights** thing-tile of Red → Home: credentialed control of the user's own lights, the control half below M675's detection on the Lights thing. RE-HOMED Dec 24, 2026, 5:40 AM ET (Joshua's Home-category decision): supersedes Blue → Premises & Doors, Flow-step of M675, its placement on lane/lighting-control-spec @ 590e35f — the merges lane drops that branch's M677 line in favour of this one; own lights / own networks only, per Joshua's Dec 24, 2026, 5:31 AM ET decision) |
| M678 | Commercial Refrigeration Control | Red | Home | Flow-step | M676 Refrigerator Control (the **commercial section** of the Red → Home Fridge screen: case / cold-room / rack controllers under the residential section, per Joshua's Dec 24, 2026, 5:42 AM ET correction — the thing decides the home, not the setting. FIRST nav assignment: supersedes the provisional "Tools → Appliance Control (Tile — alongside M676; final nav assignment at merge)" recorded on the M678 matrix row by lane/fridge-commercial-codeprep @ ac0d360. Modbus RTU over RS-485, adapter-gated/grayed per the Adapter Detection & Gray-Out Rule) |
| M679 | Commercial Refrigeration Supervisor Census | Blue | Home | Tile | — (the **Fridge** thing-tile of Blue → Home, commercial-supervisor section: AK-SM / XWEB-class supervisor fingerprinting on the detection half of the Fridge screen, above M678's control section on the Red side. FIRST nav assignment Dec 24, 2026, 5:42 AM ET (Joshua's correction: commercial rows home by thing too): supersedes the provisional "Tools → Appliance Control (Flow-step of M678; final nav assignment at merge)" recorded on the M679 matrix row by lane/fridge-commercial-codeprep @ ac0d360 — the row is no longer a flow-step of M678; detection and control of the same thing sit on the same thing's screen, one per team side. DETECTION ONLY — boundary on the row. The residential detection view on the same Fridge screen is fed by the shared census engine — a view, not a second home) |
| M57 | Definition Updates | Settings | Updates | Settings entry | — |
| M58 | Signed plain-language reporting (Ed25519 logs) | Blue | Logs & Reports | Tile | — |
| M59 | GPS-tagged logs | Blue | Logs & Reports | Detail element | element of the M58/M8 reports surface (design screen 16) |
| M60 | Mesh sensing (Phase 2) | Blue | Missions | Tile | — |
| M61 | Car Mode (listen-only CAN) | Tools | Bus & Bench | Tile | — |
| M62 | Duress PIN | Settings | Identity & Privacy | Settings entry | — |
| M63 | UPDATE SQUAD (fleet-propagated OTA) | Settings | Updates | Settings entry | — |
| M64 | LoRaWAN operator ID (NetID attribution) | Blue | Counter-Surveillance | Flow-step | M25 Camera & Mic Hunt flow |
| M65 | Meshtastic client / node mode | Tools | Comms & Mesh | Tile | — |
| M66 | SATCOM Tracker (Tools) | Tools | Intel Library | Tile | — |
| M67 | On-device NTLMv2 cracker (Tools) | Tools | Intel Library | Tile | — |
| M68 | WiFi Dead Drop | Tools | Intel Library | Tile | — |
| M69 | USB peripheral vetting (BadUSB Hunter) | Tools | Bus & Bench | Tile | — |
| M70 | BLE GATT honeypot clone (Red) | Red | Bluetooth | Flow-step | M454 GATT Attacks flow |
| M71 | SkeletonKey GATT fuzzing (Red) | Red | Bluetooth | Flow-step | M454 GATT Attacks flow |
| M72 | Remote-ID spoofing / transmission (Red) | Red | Sub-GHz & RF | Flow-step | M37 FPV Watch (flow-step beside it, model §5; pair M109) |
| M73 | BLE spam-flood Hunter | Blue | Under Attack | Flow-step | M20 Attack-Against-You |
| M74 | ESP32-C5 5 GHz + Thread/Zigbee detection | Blue | Airwaves | Flow-step | M118 Observe flow |
| M75 | ML spoof-scoring | Blue | Signal Integrity (Echo Guard) | Detail element | M50 Signal Integrity scoring — parked R&D |
| M76 | On-device ML device classification | Blue | Airwaves | Detail element | tap-a-device detail view (M6) — parked R&D |
| M77 | CSI vitals / pose claims | — | — | — (dispositioned) | No home — cut-with-reason (matrix disposition stands) |
| M78 | Standalone FTM ranging | — | — | — (dispositioned) | No home — cut-with-reason (matrix disposition stands) |
| M79 | SDR / radar / companion-hardware ideas (incl. SatDump, Busy Bar) | Platform | Cross-cutting (platform — no tile) | Platform | adopted umbrella (cut lifted Dec 24, 2026): the radar/SDR/companion scope row — discharged by its restored-scope rows (M628, the M15 LD2450 requirement, F29); a scope line, not a screen |
| M80 | Parity union itself (every incumbent feature, by name) | — | — | — (dispositioned) | No home by design — meta row (the parity union itself; discharged by every other row's home) |
| M81 | Karma attack | Red | Wi-Fi Attacks | Tile | — |
| M82 | Responder / NTLM sniffing | Red | Routers & Networks | Tile | — |
| M83 | SMB explorer | Red | Routers & Networks | Tile | — |
| M84 | WEP / WPA3 attack set | Red | Wi-Fi Attacks | Tile | — |
| M85 | CSI Radar + CSI-Beacon | Blue | Airwaves | Inherits winner | → M15 (deduped into M15; home is the winner's) |
| M86 | Wardriving master/slave rig + offline-map wardriving | Blue | Missions | Tile | — |
| M87 | FindMy advertiser | Red | Bluetooth | Flow-step | M495 Spoof & Clone flow |
| M88 | EvilChatMesh LoRa chat | Tools | Comms & Mesh | Tile | — |
| M89 | NRF24 128-channel spectrum | Red | Sub-GHz & RF | Flow-step | M500 ESB & MouseJack flow |
| M90 | PCAP-to-SD packet monitor | Red | Capture & Harvest | Tile | — |
| M91 | PMKID / handshake capture components | Red | Capture & Harvest | Tile | — |
| M92 | Node/Core clustering (multi-node wardriving aggregation) | Blue | Missions | Inherits winner | → M60 (deduped into M60; home is the winner's) |
| M93 | KARR passive car-alarm verdict (as a named feature) | Tools | Bus & Bench | Detail element | inside M61 Car Mode detail view (and the device detail view; model §6) |
| M94 | VALHALLA posture gate | Platform | Cross-cutting (platform — no tile) | Platform | VALHALLA posture-gate pattern behind hold-to-confirm (model §2) |
| M95 | SNEAK calibration game | Settings | About & Board | Settings entry | — |
| M96 | NEWSROOM mode + retro-OS alert skins | Settings | Display & Sound | Settings entry | — |
| M97 | SquachMesh | Blue | Missions | Inherits winner | → M60 (deduped into M60; home is the winner's) |
| M98 | Printer discovery + raw print jobs | Tools | Intel Library | Tile | — |
| M99 | Wireshark-over-serial live capture | Red | Capture & Harvest | Tile | — |
| M100 | Pwngrid peer detection | Blue | Counter-Surveillance | Flow-step | M26 Pentest-hardware detection |
| M101 | Evil Portal / captive portal + template library | Red | Wi-Fi Attacks | Tile | — |
| M102 | Wired bus tools — UART/I2C/SPI/JTAG (Bus Pirate-style) | Tools | Bus & Bench | Tile | — |
| M103 | BadUSB / ducky script execution | Tools | Bus & Bench | Tile | — |
| M104 | Wi-Fi deauthentication attack | Red | Wi-Fi Attacks | Tile | — (anchor tile of the Deauth flow) |
| M105 | Sub-GHz capture & replay (CC1101) with `.sub` interop | Red | Sub-GHz & RF | Tile | — |
| M106 | Auto-Mode handshake capture | Red | Capture & Harvest | Flow-step | M91 Handshake/PMKID capture |
| M107 | Flock / ALPR camera detection | Blue | Cameras & Recorders | Flow-step | M25 Camera & Mic Hunt flow |
| M108 | OUI-based device identification | Blue | Airwaves | Detail element | tap-a-device detail view (M6) |
| M109 | Drone Remote ID detection | Blue | Counter-Surveillance | Tile | — |
| M110 | RL-learned channel picker (gotchi mode) | Platform | Cross-cutting (platform — no tile) | Platform | parked R&D; channel-picking behavior inside scan/capture engines |
| M111 | Silent-Failure / Verified-Write Rule | Platform | Cross-cutting (platform — no tile) | Platform | Verified-Write Rule; surfaces on dashboard status + every capture result (model §2) |
| M112 | Format interop requirements (WigleWifi-1.6 CSV · pcap → hashcat 22000 · Flipper `.sub`) | Platform | Cross-cutting (platform — no tile) | Platform | format interop; surfaces at export (B8) and .sub import (R6) (model §2) |
| M113 | Dedicated dual-ESP32 wardriving rig | Blue | Missions | Flow-step | M86 Wardriving rig |
| M114 | Dual-band wardriving via C5 slave nodes (5 GHz) | Blue | Missions | Flow-step | M86 Wardriving rig |
| M115 | EMP "detection" | — | — | — (dispositioned) | No home — cut-with-reason (matrix disposition stands) |
| M116 | Internet-fed attack warnings | — | — | — (dispositioned) | No home — cut-with-reason (matrix disposition stands) |
| M117 | Prediction claims (any feature) | — | — | — (dispositioned) | No home — cut-with-reason (matrix disposition stands) |
| M118 | Scan APs | Blue | Airwaves | Tile | — (anchor tile of the Observe flow) |
| M119 | Scan Stations | Blue | Airwaves | Flow-step | M118 Observe flow |
| M120 | Scan All | Blue | Airwaves | Inherits winner | → M118 (deduped into M118; home is the winner's) |
| M121 | Probe Request Sniff | Blue | Airwaves | Flow-step | M118 Observe flow |
| M122 | Beacon Sniff | Blue | Airwaves | Flow-step | M118 Observe flow |
| M123 | Deauth Sniff | Blue | Airwaves | Flow-step | M118 Observe flow |
| M124 | Packet Count | Blue | Airwaves | Flow-step | M118 Observe flow |
| M125 | Beacon Spam List | Red | Wi-Fi Attacks | Tile | — (anchor tile of the Beacon Spam flow) |
| M126 | Beacon Spam Random | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M127 | Rick Roll Beacon | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M128 | Probe Request Flood | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow |
| M129 | AP Clone Spam | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow |
| M130 | Bad Message (malformed EAPOL) | Red | Wi-Fi Attacks | Flow-step | M132 More Attacks flow |
| M131 | Association Sleep Attack | Red | Wi-Fi Attacks | Flow-step | M132 More Attacks flow |
| M132 | Channel Switch attack | Red | Wi-Fi Attacks | Tile | — (anchor tile of the More Attacks flow, model §5) |
| M133 | Quiet Time attack | Red | Wi-Fi Attacks | Flow-step | M132 More Attacks flow |
| M134 | Bluetooth Analyzer | Blue | Airwaves | Flow-step | M135 BLE Observe flow |
| M135 | Bluetooth Sniffer | Blue | Airwaves | Tile | — (anchor tile of the BLE Observe flow) |
| M136 | Bluetooth Wardrive | Blue | Missions | Flow-step | M86 Wardriving rig |
| M137 | AirTag Sniff | Blue | Counter-Surveillance | Tile | — |
| M138 | AirTag Monitor | Blue | Counter-Surveillance | Inherits winner | → M137 (deduped into M137; home is the winner's) |
| M139 | iBeacon Sniff and Info | Blue | Airwaves | Flow-step | M135 BLE Observe flow |
| M140 | Detect Card Skimmers | Blue | Counter-Surveillance | Inherits winner | → M466 (deduped into M466; home is the winner's) |
| M141 | Flock Wardrive | Blue | Cameras & Recorders | Flow-step | M25 Camera & Mic Hunt flow |
| M142 | Meta Detect | Blue | Cameras & Recorders | Flow-step | M25 Camera & Mic Hunt flow |
| M143 | Sour Apple (Apple BLE spam) | Red | Bluetooth | Tile | — (anchor tile of the BLE Spam flow) |
| M144 | Swift Pair Spam (Windows BLE spam) | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M145 | Samsung BLE Spam | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M146 | Flipper BLE Spam | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M147 | BT Spam All | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M148 | Ping scan | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M149 | ARP scan | Red | Routers & Networks | Tile | — (anchor tile of the LAN Recon flow) |
| M150 | Port scan | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M151 | SSH scan | Red | Routers & Networks | Inherits winner | → M150 (deduped into M150; home is the winner's) |
| M152 | Telnet scan | Red | Routers & Networks | Inherits winner | → M150 (deduped into M150; home is the winner's) |
| M153 | SMTP scan (TCP 25) | Red | Routers & Networks | Inherits winner | → M150 (deduped into M150; home is the winner's) |
| M154 | DNS scan (TCP 53) | Red | Routers & Networks | Inherits winner | → M150 (deduped into M150; home is the winner's) |
| M155 | HTTP scan (TCP 80) | Red | Routers & Networks | Inherits winner | → M150 (deduped into M150; home is the winner's) |
| M156 | HTTPS scan (TCP 443) | Red | Routers & Networks | Inherits winner | → M150 (deduped into M150; home is the winner's) |
| M157 | RDP scan (TCP 3389) | Red | Routers & Networks | Inherits winner | → M150 (deduped into M150; home is the winner's) |
| M158 | Add SSID | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow (SSID-list tooling; rule 3 — list management is never a home) |
| M159 | Generate SSIDs | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow (SSID-list tooling; rule 3 — list management is never a home) |
| M160 | Clear SSIDs | Red | Wi-Fi Attacks | Inherits winner | → M158 (deduped into M158; home is the winner's) |
| M161 | Save/load SSID and AP lists | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow (SSID-list tooling; rule 3 — list management is never a home) |
| M162 | Clear APs | Red | Wi-Fi Attacks | Inherits winner | → M161 (deduped into M161; home is the winner's) |
| M163 | Select APs | Red | Wi-Fi Attacks | Flow-step | M104 Deauth flow (target picker invoked in-context by every attack flow; rule 3) |
| M164 | Select Stations | Red | Wi-Fi Attacks | Flow-step | M104 Deauth flow (target picker invoked in-context by every attack flow; rule 3) |
| M165 | Set MACs | Settings | Identity & Privacy | Settings entry | — |
| M166 | Select Evil Portal HTML | Red | Wi-Fi Attacks | Inherits winner | → M101 (deduped into M101; home is the winner's) |
| M167 | Join WiFi | Settings | Radios & Power | Settings entry | — |
| M168 | Saved Wi-Fi profiles (multiple) | Settings | Radios & Power | Settings entry | — |
| M169 | Recon — Start WiFi | Blue | Missions | Tile | — (anchor tile of the Recon missions flow) |
| M170 | Recon — Start BLE | Blue | Missions | Flow-step | M169 Recon missions |
| M171 | Recon Desktop Tool | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M172 | Direct Upload | Tools | Files & Data | Tile | — |
| M173 | GPS Data | Tools | GPS & Maps | Tile | — |
| M174 | NMEA Stream | Tools | GPS & Maps | Flow-step | M173 GPS Data |
| M175 | GPS POI | Tools | GPS & Maps | Flow-step | M173 GPS Data |
| M176 | Wardrive geofences | Tools | GPS & Maps | Flow-step | M173 GPS Data |
| M177 | Device Info | Settings | About & Board | Settings entry | — |
| M178 | Settings | Settings | — (Settings root surface) | Platform | is the surface (the one Settings feature, CR-5) |
| M179 | Update Firmware | Settings | Updates | Settings entry | — |
| M180 | SPIFFS Backup and Restore | Settings | Storage & Backup | Settings entry | — |
| M181 | SD File Browser | Tools | Files & Data | Tile | — |
| M182 | Display brightness | Settings | — (Settings root surface) | Inherits winner | → M178 (deduped into M178; home is the winner's) |
| M183 | Serial CLI | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M184 | Flipper Zero companion | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M185 | Display menu | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M186 | Headless Mode | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M187 | Shutdown WiFi | Shell | Home surfaces | Inherits winner | → M2 (deduped into M2; home is the winner's) |
| M188 | Shutdown BLE | Shell | Home surfaces | Inherits winner | → M2 (deduped into M2; home is the winner's) |
| M189 | Draw | Tools | Apps & Utilities | Tile | — |
| M190 | Connect to WiFi | Settings | Radios & Power | Inherits winner | → M167 (deduped into M167; home is the winner's) |
| M191 | WiFi AP | Red | Wi-Fi Attacks | Flow-step | M101 Evil Portal (device-as-AP mode the portal runs on) |
| M192 | Disconnect / Turn Off WiFi | Shell | Home surfaces | Inherits winner | → M2 (deduped into M2; home is the winner's) |
| M193 | AP Info | Blue | Airwaves | Detail element | own-link view (the AP we joined via M167) |
| M194 | Beacon Spam | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M195 | Scan Hosts | Red | Routers & Networks | Inherits winner | → M149 (deduped into M149; home is the winner's) |
| M196 | ARP Spoofing | Red | Routers & Networks | Flow-step | M199 Hijack Chain flow |
| M197 | ARP Poisoning | Red | Routers & Networks | Flow-step | M199 Hijack Chain flow |
| M198 | NetCut | Red | Routers & Networks | Flow-step | M199 Hijack Chain flow |
| M199 | DHCP Starvation | Red | Routers & Networks | Tile | — (anchor tile of the Hijack Chain flow) |
| M200 | MAC Flooding | Red | Routers & Networks | Flow-step | M199 Hijack Chain flow |
| M201 | TelNet client | Red | Routers & Networks | Flow-step | M202 Tunnels & Clients flow |
| M202 | SSH client | Red | Routers & Networks | Tile | — (anchor tile of the Tunnels & Clients flow) |
| M203 | TCP Client | Red | Routers & Networks | Flow-step | M202 Tunnels & Clients flow |
| M204 | TCP Listener | Red | Routers & Networks | Flow-step | M202 Tunnels & Clients flow |
| M205 | SOCKS4 Proxy | Red | Routers & Networks | Flow-step | M202 Tunnels & Clients flow |
| M206 | WireGuard Tunneling | Red | Routers & Networks | Flow-step | M202 Tunnels & Clients flow |
| M207 | DPWO-ESP32 (default router credentials search) | Red | Wi-Fi Attacks | Flow-step | M84 WEP/WPA3 attack set |
| M208 | Channel Analyzer | Blue | Airwaves | Flow-step | M118 Observe flow |
| M209 | Change MAC | Settings | Identity & Privacy | Inherits winner | → M165 (deduped into M165; home is the winner's) |
| M210 | Brucegotchi | Tools | Apps & Utilities | Flow-step | M365 Ghostchi (mascot family, CR-6) |
| M211 | Pwngrid spam faces & names | Tools | Apps & Utilities | Inherits winner | → M210 (deduped into M210; home is the winner's) |
| M212 | BLE Scan | Blue | Airwaves | Inherits winner | → M135 (deduped into M135; home is the winner's) |
| M213 | BLE Keyboard | Red | Bluetooth | Tile | — |
| M214 | iOS Spam | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M215 | Windows Spam | Red | Bluetooth | Inherits winner | → M144 (deduped into M144; home is the winner's) |
| M216 | Samsung Spam | Red | Bluetooth | Inherits winner | → M145 (deduped into M145; home is the winner's) |
| M217 | Android Spam | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M218 | Spam All | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M219 | Custom Spam | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M220 | BLE Media Control | Red | Bluetooth | Flow-step | M213 BLE Keyboard (BLE HID family) |
| M221 | BLE Suite | Red | Bluetooth | Tile | — |
| M222 | Jammer Full | Red | Sub-GHz & RF | Tile | — |
| M223 | Jammer Intermittent | Red | Sub-GHz & RF | Inherits winner | → M222 (deduped into M222; home is the winner's) |
| M224 | RF Module support — CC1101 / RF433 T/R | Settings | Radios & Power | Settings entry | — |
| M225 | Read tag (13.56 MHz) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M226 | Read 125kHz | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M227 | Clone tag | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M228 | Write NDEF records | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M229 | AmiiboLink | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M230 | Chameleon (on-device emulation support) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M231 | Write data | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M232 | Erase data | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M233 | Save file (RFID) | Blue | Logs & Reports | Inherits winner | → M8 (deduped into M8; home is the winner's) |
| M234 | Load file (RFID) | Blue | Logs & Reports | Inherits winner | → M8 (deduped into M8; home is the winner's) |
| M235 | Emulate tag | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M236 | TV-B-Gone | Red | IR & Remotes | Tile | — |
| M237 | IR Receiver | Red | IR & Remotes | Flow-step | M315 Universal Remote |
| M238 | Custom IR | Red | IR & Remotes | Flow-step | M315 Universal Remote |
| M239 | FM Broadcast standard | Red | Sub-GHz & RF | Tile | — |
| M240 | FM Broadcast reserved | Red | Sub-GHz & RF | Flow-step | M239 FM Broadcast |
| M241 | FM Broadcast stop | Red | Sub-GHz & RF | Inherits winner | → M239 (deduped into M239; home is the winner's) |
| M242 | FM Spectrum | Red | Sub-GHz & RF | Flow-step | M239 FM Broadcast |
| M243 | Hijack Traffic Announcements | Red | Sub-GHz & RF | Flow-step | M239 FM Broadcast |
| M244 | NRF24 Jammer | Red | Sub-GHz & RF | Flow-step | M222 Jammer family |
| M245 | Mousejack | Red | Sub-GHz & RF | Flow-step | M500 ESB & MouseJack flow |
| M246 | JavaScript Interpreter | Tools | Apps & Utilities | Tile | — |
| M247 | JS App Store | Tools | Apps & Utilities | Tile | — |
| M248 | Mic Spectrum | Blue | Airwaves | Flow-step | M24 Spectrum View (microphone spectrum) |
| M249 | QR Codes — Custom | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| M250 | QR Codes — PIX | Tools | Apps & Utilities | Inherits winner | → M249 (deduped into M249; home is the winner's) |
| M251 | SD Card Manager | Tools | Files & Data | Inherits winner | → M181 (deduped into M181; home is the winner's) |
| M252 | LittleFS Manager | Tools | Files & Data | Inherits winner | → M181 (deduped into M181; home is the winner's) |
| M253 | WebUI | Tools | Files & Data | Tile | — |
| M254 | Megalodon | — | — | — (dispositioned) | No home — held (upstream function undocumented; placement would be a guess) |
| M255 | USB Keyboard | Tools | Bus & Bench | Flow-step | M103 BadUSB / ducky execution |
| M256 | iButton | Red | Keys & Locks | Tile | — (anchor tile of the iButton flow; ex-Tools, re-homed by target: an iButton is a key) |
| M257 | LED Control | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M258 | Clock | Tools | Apps & Utilities | Tile | — |
| M259 | ESP-NOW Send File | Tools | Comms & Mesh | Tile | — (anchor tile of the ESP-NOW transfer flow) |
| M260 | ESP-NOW Receive File | Tools | Comms & Mesh | Flow-step | M259 ESP-NOW transfer |
| M261 | ESP-NOW Send Commands | Tools | Comms & Mesh | Flow-step | M259 ESP-NOW transfer |
| M262 | ESP-NOW Receive Commands | Tools | Comms & Mesh | Flow-step | M259 ESP-NOW transfer |
| M263 | Config menu | Settings | — (Settings root surface) | Inherits winner | → M178 (deduped into M178; home is the winner's) |
| M264 | UI Theme loading | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M265 | LED Effects | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M266 | Startup App / InstaBoot | Shell | Home surfaces | Inherits winner | → M1 (deduped into M1; home is the winner's) |
| M267 | Mass Storage mode | Tools | Files & Data | Flow-step | M181 SD File Browser |
| M268 | PN532 BLE mode | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M269 | PN532 UART mode | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M270 | Companion Apps | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M271 | WiGLE Upload | Tools | Files & Data | Inherits winner | → M172 (deduped into M172; home is the winner's) |
| M272 | Channel switch test | Red | Wi-Fi Attacks | Inherits winner | → M132 (deduped into M132; home is the winner's) |
| M273 | GTK abuse / client isolation testing | Red | Wi-Fi Attacks | Flow-step | M84 WEP/WPA3 attack set |
| M274 | EAPOL logoff test | Red | Wi-Fi Attacks | Flow-step | M104 Deauth flow |
| M275 | Beacon spam (single / list / random / Rickroll) | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M276 | AP scan / STA scan / scanall | Blue | Airwaves | Inherits winner | → M118 (deduped into M118; home is the winner's) |
| M277 | Multi-select APs and stations | Red | Wi-Fi Attacks | Inherits winner | → M163 (deduped into M163; home is the winner's) |
| M278 | Probe request listening (auto-spawned Evil Twin) | Red | Wi-Fi Attacks | Flow-step | M81 Evil Twin / Karma flow |
| M279 | Per-frame capture metadata (signal/channel/rate, VLAN, RTS/CTS/ACK) | Red | Capture & Harvest | Detail element | inside M90 capture results (per-frame metadata) |
| M280 | DHCP starvation | Red | Routers & Networks | Inherits winner | → M199 (deduped into M199; home is the winner's) |
| M281 | ARP / port / SSH / local IP scanners | Red | Routers & Networks | Inherits winner | → M149 (deduped into M149; home is the winner's) |
| M282 | mDNS discovery / NetBIOS scan / HTTP banner scan / SNMP probe | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M283 | Passive local-name sniffer (mdnssniff) | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M284 | PineAP detection | Blue | Under Attack | Flow-step | M20 Attack-Against-You |
| M285 | WPS detection | Blue | Under Attack | Flow-step | M20 Attack-Against-You |
| M286 | Custom channel-hopping plans | Platform | Cross-cutting (platform — no tile) | Inherits winner | → M9 (deduped into M9; home is the winner's) |
| M287 | DNS Sinkhole | Red | Routers & Networks | Flow-step | M82 Responder & Poison |
| M288 | Web UI + filesystem + remote command relay | Tools | Files & Data | Inherits winner | → M253 (deduped into M253; home is the winner's) |
| M289 | SMB / NetBIOS enumeration & SNMP MIB walk | Red | Routers & Networks | Inherits winner | → M83 (deduped into M83; home is the winner's) |
| M290 | Packet Visualizer | Blue | Airwaves | Flow-step | M118 Observe flow |
| M291 | BLE scan modes (general, AirTag, Flipper, raw) | Blue | Airwaves | Inherits winner | → M135 (deduped into M135; home is the winner's) |
| M292 | BLE advertisement scan with OUI/vendor filtering + RGB match pulses | Blue | Airwaves | Inherits winner | → M135 (deduped into M135; home is the winner's) |
| M293 | BLE spam modes (Apple, Microsoft, Samsung, Google, Random, custom name) | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M294 | BLE packet capture | Red | Capture & Harvest | Flow-step | M90 PCAP packet monitor |
| M295 | BLE stream to Wireshark | Red | Capture & Harvest | Flow-step | M99 Wireshark-over-serial |
| M296 | Flipper finder + RSSI | Blue | Counter-Surveillance | Flow-step | M26 Pentest-hardware detection |
| M297 | BLE skimmer detection | Blue | Counter-Surveillance | Inherits winner | → M466 (deduped into M466; home is the winner's) |
| M298 | BLE device detect scan (bledetect) | Blue | Airwaves | Flow-step | M135 BLE Observe flow |
| M299 | Aerial (drone) detector with threat classification | Blue | Counter-Surveillance | Flow-step | M109 Drone Watch |
| M300 | GhostLink BLE bridge to Android companion app | Tools | Comms & Mesh | Inherits winner | → M377 (deduped into M377; home is the winner's) |
| M301 | USB keyboard host mode | Tools | Bus & Bench | Flow-step | M103 BadUSB / ducky execution |
| M302 | USB SD card passthrough | Tools | Files & Data | Inherits winner | → M267 (deduped into M267; home is the winner's) |
| M303 | Remote keyboard control over GhostLink | Tools | Comms & Mesh | Inherits winner | → M377 (deduped into M377; home is the winner's) |
| M304 | BadUSB identity options (VID/PID/manufacturer/product/layout/randomize) | Tools | Bus & Bench | Flow-step | M103 BadUSB / ducky execution |
| M305 | BadUSB trackpad | Tools | Bus & Bench | Flow-step | M103 BadUSB / ducky execution |
| M306 | BadUSB mouse jiggler | Tools | Bus & Bench | Flow-step | M103 BadUSB / ducky execution |
| M307 | BadUSB type_char CLI | Tools | Bus & Bench | Inherits winner | → M103 (deduped into M103; home is the winner's) |
| M308 | USB HID keyboard output mode | Tools | Bus & Bench | Inherits winner | → M255 (deduped into M255; home is the winner's) |
| M309 | Dedicated WebUI BadUSB page | Tools | Bus & Bench | Inherits winner | → M103 (deduped into M103; home is the winner's) |
| M310 | IR TX/RX | Red | IR & Remotes | Inherits winner | → M237 (deduped into M237; home is the winner's) |
| M311 | IR learn mode | Red | IR & Remotes | Flow-step | M315 Universal Remote |
| M312 | Runtime IR TX/RX pin configuration | Red | IR & Remotes | Inherits winner | → M237 (deduped into M237; home is the winner's) |
| M313 | IR easy learn mode | Red | IR & Remotes | Inherits winner | → M311 (deduped into M311; home is the winner's) |
| M314 | Flipper .ir file support | Platform | Cross-cutting (platform — no tile) | Inherits winner | → M112 (deduped into M112; home is the winner's) |
| M315 | Universal library IR transmit | Red | IR & Remotes | Tile | — |
| M316 | IR CLI tools | Red | IR & Remotes | Inherits winner | → M237 (deduped into M237; home is the winner's) |
| M317 | IR dazzler (38 kHz high duty) | Red | IR & Remotes | Flow-step | M236 TV-B-Gone (broadcast family) |
| M318 | PN532 NTAG / MIFARE Classic support | Red | Keys & Locks | Tile | — (anchor tile of the NFC/RFID toolkit) |
| M319 | ST25R3916 NFC backend (EMV, DESFire, PicoPass, iCLASS) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M320 | Flipper .nfc import/export | Platform | Cross-cutting (platform — no tile) | Inherits winner | → M112 (deduped into M112; home is the winner's) |
| M321 | MIFARE Classic dictionary attack | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M322 | Full embedded MIFARE Classic dictionary | Red | Keys & Locks | Inherits winner | → M321 (deduped into M321; home is the winner's) |
| M323 | MIFARE Classic hardnested recovery | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M324 | Flipper NFC parser set (25+ formats) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M325 | MIFARE DESFire detection | Red | Keys & Locks | Inherits winner | → M319 (deduped into M319; home is the winner's) |
| M326 | Chameleon Ultra support (CLI + UI + BLE control) | Red | Keys & Locks | Tile | — |
| M327 | Chameleon Ultra HF/LF RFID scan + reader controls | Red | Keys & Locks | Flow-step | M326 Chameleon Ultra support |
| M328 | SubGHz signal scanning across 64 channels | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| M329 | 20+ SubGHz protocol decoders | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| M330 | Saved signals as .sub files | Platform | Cross-cutting (platform — no tile) | Inherits winner | → M112 (deduped into M112; home is the winner's) |
| M331 | Flipper SubGHz Key File format compatibility | Platform | Cross-cutting (platform — no tile) | Inherits winner | → M112 (deduped into M112; home is the winner's) |
| M332 | CC1101 hardware support | Settings | Radios & Power | Inherits winner | → M224 (deduped into M224; home is the winner's) |
| M333 | SubGHz full CLI support | Red | Sub-GHz & RF | Inherits winner | → M105 (deduped into M105; home is the winner's) |
| M334 | SubGHz remote radio support via GhostLink | Tools | Comms & Mesh | Inherits winner | → M377 (deduped into M377; home is the winner's) |
| M335 | I2S DAC audio player (MP3) | Tools | Apps & Utilities | Tile | — |
| M336 | Audio receiver (TLV320DAC I2S) | Platform | Cross-cutting (platform — no tile) | Platform | board support (audio path); surfaces via T5 media apps |
| M337 | T-Deck onboard MAX98357A speaker amp support | Platform | Cross-cutting (platform — no tile) | Platform | board support (T-Deck speaker amp); surfaces via T5 media apps |
| M338 | Music visualizer (RGB LED) | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M339 | Microphone spectrum / MIC visualizer | Blue | Airwaves | Inherits winner | → M248 (deduped into M248; home is the winner's) |
| M340 | Custom asset packs from SD | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M341 | 21 colour themes | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M342 | Toast notification system | Platform | Cross-cutting (platform — no tile) | Platform | toast notification system; surfaces on every screen (§8.6) |
| M343 | Persistent status bar with level badge | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M344 | Touch drag scroll + tap-to-wake | Platform | Cross-cutting (platform — no tile) | Platform | touch input behavior; surfaces on every screen |
| M345 | Configurable screen timeout, brightness, orientation | Settings | — (Settings root surface) | Inherits winner | → M178 (deduped into M178; home is the winner's) |
| M346 | Country selector, Row Height setting, T-Embed rotary detent mode | Settings | — (Settings root surface) | Inherits winner | → M178 (deduped into M178; home is the winner's) |
| M347 | Idle animations (9 named) | Settings | Display & Sound | Settings entry | — |
| M348 | On-screen Clock | Tools | Apps & Utilities | Inherits winner | → M258 (deduped into M258; home is the winner's) |
| M349 | Status-bar clock with analog and seven-segment faces | Tools | Apps & Utilities | Inherits winner | → M258 (deduped into M258; home is the winner's) |
| M350 | Compass screen (magnetometer) | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| M351 | Accelerometer screen | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| M352 | ENV-III sensor screen | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| M353 | Trackpad / cursor control | Platform | Cross-cutting (platform — no tile) | Platform | trackpad/cursor input layer on fitted boards |
| M354 | Setup wizard with Home Wi-Fi configuration | Platform | Cross-cutting (platform — no tile) | Platform | first-run setup wizard surface (model §10) |
| M355 | Accessibility settings | Settings | Display & Sound | Settings entry | — |
| M356 | Terminal font size control | Settings | Display & Sound | Inherits winner | → M355 (deduped into M355; home is the winner's) |
| M357 | Rave mode | Settings | Display & Sound | Settings entry | — |
| M358 | DRV2605 haptic feedback | Platform | Cross-cutting (platform — no tile) | Platform | board support (haptics); surfaces as UI feedback |
| M359 | Native SD app system | Tools | Apps & Utilities | Tile | — |
| M360 | Ghost Build Tool (gbt) | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M361 | Plugin / app SDK and example apps | Tools | Apps & Utilities | Tile | — |
| M362 | Plugin UI API additions | Tools | Apps & Utilities | Inherits winner | → M361 (deduped into M361; home is the winner's) |
| M363 | Cloud Store | Tools | Apps & Utilities | Inherits winner | → M247 (deduped into M247; home is the winner's) |
| M364 | GhostScript (sandboxed Lua 5.4 runtime) | Tools | Apps & Utilities | Inherits winner | → M246 (deduped into M246; home is the winner's) |
| M365 | Ghostchi virtual pet companion | Tools | Apps & Utilities | Tile | — |
| M366 | Game Boy / Game Boy Color emulator | Tools | Apps & Utilities | Tile | — |
| M367 | On-device Info screen | Settings | About & Board | Inherits winner | → M177 (deduped into M177; home is the winner's) |
| M368 | glbench GhostLink throughput benchmark and link statistics | Tools | Comms & Mesh | Inherits winner | → M377 (deduped into M377; home is the winner's) |
| M369 | Wired + web screen mirroring | Tools | Files & Data | Flow-step | M253 WebUI |
| M370 | TLS SNI / HTTP / FTP credential capture over Ethernet | Red | Routers & Networks | Flow-step | M82 Responder & Poison |
| M371 | DIAL / Chromecast V2 support (DIAL Connect) | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M372 | RGB LED modes + neopixel brightness | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M373 | Timezone configuration + NTP time set | Tools | Apps & Utilities | Inherits winner | → M258 (deduped into M258; home is the winner's) |
| M374 | Camera motion detection with SD snapshot capture and Discord webhook alerts | Blue | Cameras & Recorders | Flow-step | motion-watch surface — re-parented from the M54 Door Census hub by the Dec 24 revamp (camera work homes with cameras) |
| M375 | NRF24 passive 2.4 GHz jamming detection | Blue | Under Attack | Inherits winner | → M21 (deduped into M21; home is the winner's) |
| M376 | 802.15.4 / Zigbee channel capture | Blue | Airwaves | Inherits winner | → M74 (deduped into M74; home is the winner's) |
| M377 | GhostLink (dual-device command and display interface) | Tools | Comms & Mesh | Tile | — |
| M378 | Battery monitoring / fuel gauge support (BQ27220) | Platform | Cross-cutting (platform — no tile) | Platform | board support (fuel gauge); surfaces in S4 power status |
| M379 | Sensor / RTC hardware support (PCF8563) | Platform | Cross-cutting (platform — no tile) | Platform | board support (RTC/sensors); surfaces via M258 + sensor screens |
| M380 | M5 Cardputer / Cardputer ADV keyboard support | Platform | Cross-cutting (platform — no tile) | Platform | board support (Cardputer keyboards); surfaces as text input |
| M381 | Android companion app | Tools | Comms & Mesh | Inherits winner | → M377 (deduped into M377; home is the winner's) |
| M382 | Display driver support (CH422G / ST7262 / AXS15231B / APX2102) | Platform | Cross-cutting (platform — no tile) | Platform | board support (display drivers); surfaces as the display itself |
| M383 | CrowPanel 1.28" rotary display with USB audio volume/mute control | Platform | Cross-cutting (platform — no tile) | Platform | board support (CrowPanel rotary + USB audio); surfaces as input/volume control |
| M384 | Light-sleep idle + frequency scaling + Wi-Fi power saving | Settings | Radios & Power | Settings entry | — |
| M385 | SD config backup / restore | Settings | Storage & Backup | Inherits winner | → M180 (deduped into M180; home is the winner's) |
| M386 | MeshCore companion stack | Tools | Comms & Mesh | Tile | — |
| M387 | On-screen LoRa view (node list, map, chat, packet log) | Tools | Comms & Mesh | Flow-step | M386 MeshCore companion stack |
| M388 | Encrypted LoRa chat and Ed25519 PKI direct messages | Tools | Comms & Mesh | Flow-step | M386 MeshCore companion stack |
| M389 | MeshCore adverts, group and direct text, contacts and channels | Tools | Comms & Mesh | Flow-step | M386 MeshCore companion stack |
| M390 | Scan WiFi | Blue | Airwaves | Inherits winner | → M118 (deduped into M118; home is the winner's) |
| M391 | Select Network | Red | Wi-Fi Attacks | Inherits winner | → M163 (deduped into M163; home is the winner's) |
| M392 | Clone & Details | Red | Wi-Fi Attacks | Inherits winner | → M408 (deduped into M408; home is the winner's) |
| M393 | Set Wifi SSID | Red | Wi-Fi Attacks | Inherits winner | → M101 (deduped into M101; home is the winner's) |
| M394 | Set Wifi Password | Red | Wi-Fi Attacks | Inherits winner | → M101 (deduped into M101; home is the winner's) |
| M395 | Set Mac Address | Settings | Identity & Privacy | Inherits winner | → M165 (deduped into M165; home is the winner's) |
| M396 | Stop Captive Portal | Red | Wi-Fi Attacks | Inherits winner | → M101 (deduped into M101; home is the winner's) |
| M397 | Change Portal | Red | Wi-Fi Attacks | Inherits winner | → M101 (deduped into M101; home is the winner's) |
| M398 | Check Credentials | Red | Wi-Fi Attacks | Inherits winner | → M101 (deduped into M101; home is the winner's) |
| M399 | Delete All Creds | Red | Wi-Fi Attacks | Inherits winner | → M101 (deduped into M101; home is the winner's) |
| M400 | Monitor Status | Shell | Home surfaces | Inherits winner | → M4 (deduped into M4; home is the winner's) |
| M401 | Probe Attack | Red | Wi-Fi Attacks | Inherits winner | → M81 (deduped into M81; home is the winner's) |
| M402 | Probe Sniffing | Red | Wi-Fi Attacks | Inherits winner | → M81 (deduped into M81; home is the winner's) |
| M403 | Select Probe | Red | Wi-Fi Attacks | Inherits winner | → M81 (deduped into M81; home is the winner's) |
| M404 | Delete Probe | Red | Wi-Fi Attacks | Inherits winner | → M81 (deduped into M81; home is the winner's) |
| M405 | Delete All Probes | Red | Wi-Fi Attacks | Inherits winner | → M81 (deduped into M81; home is the winner's) |
| M406 | Beacon Spam | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M407 | Auto Deauther | Red | Wi-Fi Attacks | Inherits winner | → M104 (deduped into M104; home is the winner's) |
| M408 | Evil Twin | Red | Wi-Fi Attacks | Flow-step | M81 Evil Twin / Karma flow |
| M409 | Sniff Raw Clients | Red | Capture & Harvest | Inherits winner | → M90 (deduped into M90; home is the winner's) |
| M410 | Connect to network | Settings | Radios & Power | Inherits winner | → M167 (deduped into M167; home is the winner's) |
| M411 | SSH Shell | Red | Routers & Networks | Inherits winner | → M202 (deduped into M202; home is the winner's) |
| M412 | Scan IP Ports | Red | Routers & Networks | Inherits winner | → M150 (deduped into M150; home is the winner's) |
| M413 | Scan Network Hosts | Red | Routers & Networks | Inherits winner | → M149 (deduped into M149; home is the winner's) |
| M414 | Scan Network List | Red | Routers & Networks | Inherits winner | → M149 (deduped into M149; home is the winner's) |
| M415 | Web Crawler | Red | Routers & Networks | Flow-step | M35 Pocket Shodan |
| M416 | PwnGrid Spam | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M417 | Skimmer Detector | Blue | Counter-Surveillance | Inherits winner | → M466 (deduped into M466; home is the winner's) |
| M418 | Mouse Jiggler | Tools | Bus & Bench | Inherits winner | → M306 (deduped into M306; home is the winner's) |
| M419 | Bluetooth Keyboard | Red | Bluetooth | Inherits winner | → M213 (deduped into M213; home is the winner's) |
| M420 | Reverse TCP Tunnel | Red | Routers & Networks | Flow-step | M202 Tunnels & Clients flow |
| M421 | DHCP Starvation | Red | Routers & Networks | Inherits winner | → M199 (deduped into M199; home is the winner's) |
| M422 | Rogue DHCP STA | Red | Routers & Networks | Flow-step | M199 Hijack Chain flow |
| M423 | Rogue DHCP AP | Red | Routers & Networks | Flow-step | M199 Hijack Chain flow |
| M424 | Switch DNS | Red | Routers & Networks | Flow-step | M199 Hijack Chain flow |
| M425 | Network Hijacking | Red | Routers & Networks | Flow-step | M199 Hijack Chain flow |
| M426 | HoneyPot | Red | Routers & Networks | Tile | — |
| M427 | LLM Chat Stream | Tools | Apps & Utilities | Tile | — |
| M428 | SD on USB | Tools | Files & Data | Inherits winner | → M267 (deduped into M267; home is the winner's) |
| M429 | WPAD Abuse | Red | Routers & Networks | Inherits winner | → M82 (deduped into M82; home is the winner's) |
| M430 | Clean NTLMv2 duplicate | Tools | Intel Library | Inherits winner | → M67 (deduped into M67; home is the winner's) |
| M431 | FileManager | Tools | Files & Data | Inherits winner | → M181 (deduped into M181; home is the winner's) |
| M432 | UART Shell | Tools | Files & Data | Inherits winner | → M183 (deduped into M183; home is the winner's) |
| M433 | SIP Toolkit | Red | Routers & Networks | Tile | — |
| M434 | CCTV Toolkit | Red | Cameras | Inherits winner | → M34 (deduped into M34; home is the winner's) |
| M435 | SSDP Poisoner | Red | Routers & Networks | Flow-step | M82 Responder & Poison |
| M436 | SkyJack | Red | Wi-Fi Attacks | Tile | — |
| M437 | BLENameFlood | Red | Bluetooth | Inherits winner | → M495 (deduped into M495; home is the winner's) |
| M438 | Wall Of Airtag | Blue | Counter-Surveillance | Inherits winner | → M137 (deduped into M137; home is the winner's) |
| M439 | List UPnP Mapping | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M440 | UPnP NAT | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M441 | LDAPDump | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M442 | IMSI Catcher → **Cellular scan (receive-only)** | Blue | Airwaves | Tile | — (Cellular Scan, NoModem receive-only basis; adopted Dec 24, 2026 — the Dec 23 held disposition is superseded; Blue pair M625) |
| M443 | Open Wifi Checker | Blue | Premises & Doors | Inherits winner | → M23 (deduped into M23; home is the winner's) |
| M444 | Autodiscover Abuse | Red | Routers & Networks | Inherits winner | → M82 (deduped into M82; home is the winner's) |
| M445 | CIW Zeroclick | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow |
| M446 | TagTinker ESL | Red | Sub-GHz & RF | Flow-step | M500 ESB & MouseJack flow **Stock SES-imagotag 2.4 GHz protocol element CUT (Joshua, Dec 24, 2026)** — row survives on TagTinker IR, Hanshow/Telink BLE, OpenEPaperLink routes. |
| M447 | Totem Compass | Blue | Counter-Surveillance | Inherits winner | → M18 (deduped into M18; home is the winner's) |
| M448 | Cap NFC | Red | Keys & Locks | Inherits winner | → M225 (deduped into M225; home is the winner's) |
| M449 | Chameleon | Red | Keys & Locks | Inherits winner | → M326 (deduped into M326; home is the winner's) |
| M450 | WhisperPair | Red | Bluetooth | Flow-step | M454 GATT Attacks flow |
| M451 | Apple BLE Sniff | Blue | Under Attack | Inherits winner | → M73 (deduped into M73; home is the winner's) |
| M452 | WPS Auditor | Red | Wi-Fi Attacks | Flow-step | M84 WEP/WPA3 attack set |
| M453 | Beacon Scan | Blue | Airwaves | Inherits winner | → M139 (deduped into M139; home is the winner's) |
| M454 | BLE GATT Explorer | Red | Bluetooth | Tile | — (anchor tile of the GATT Attacks flow) |
| M455 | WiFi Radar | Blue | Airwaves | Inherits winner | → M15 (deduped into M15; home is the winner's) |
| M456 | PoisonCore | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| M457 | IR Remote | Red | IR & Remotes | Inherits winner | → M315 (deduped into M315; home is the winner's) |
| M458 | CSA Attack | Red | Wi-Fi Attacks | Inherits winner | → M132 (deduped into M132; home is the winner's) |
| M459 | MITM Proxy | Red | Routers & Networks | Tile | — |
| M460 | Casting Chrome | Red | Routers & Networks | Inherits winner | → M371 (deduped into M371; home is the winner's) |
| M461 | Geofences | Tools | GPS & Maps | Inherits winner | → M176 (deduped into M176; home is the winner's) |
| M462 | BitchatPoison | Red | Bluetooth | Flow-step | M221 BLE Suite |
| M463 | Lockpicker | Red | Keys & Locks | Tile | — (BLE smart-lock tool; ex-GATT flow, re-homed by target) |
| M464 | LED-B-Gone | Red | IR & Remotes | Inherits winner | → M236 (deduped into M236; home is the winner's) |
| M465 | Settings | Settings | — (Settings root surface) | Inherits winner | → M178 (deduped into M178; home is the winner's) |
| M466 | SKIMMER detection | Blue | Counter-Surveillance | Flow-step | M25 Camera & Mic Hunt flow |
| M467 | RAVEN detection | Blue | Counter-Surveillance | Flow-step | M25 Camera & Mic Hunt flow |
| M468 | IBEACON detection | Blue | Airwaves | Inherits winner | → M139 (deduped into M139; home is the winner's) |
| M469 | PIN lock | Settings | Identity & Privacy | Settings entry | — |
| M470 | Focus timer (Desk FOCUS 25) | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| M471 | Status light | Settings | Display & Sound | Settings entry | — |
| M472 | Power Saver / Pocket Mode / Charge Mode | Settings | Radios & Power | Inherits winner | → M384 (deduped into M384; home is the winner's) |
| M473 | SquachWatch Theater | Tools | Apps & Utilities | Tile | — |
| M474 | Network Goblin Scout visitor interop | Tools | Apps & Utilities | Flow-step | M365 Ghostchi (mascot family, CR-6) |
| M475 | THEME palettes | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M476 | BACKGROUND scenes | Settings | Display & Sound | Inherits winner | → M347 (deduped into M347; home is the winner's) |
| M477 | SEASONAL mode | Settings | Display & Sound | Settings entry | — |
| M478 | OUTFIT system | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M479 | PET companions | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M480 | FONTS settings | Settings | — (Settings root surface) | Inherits winner | → M178 (deduped into M178; home is the winner's) |
| M481 | CRYPTID FIELD GUIDE | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M482 | SQUACHY-DEX | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M483 | RANDOM ENCOUNTERS + FREE ROLL | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M484 | BINGO | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M485 | SQUACHY'S DIARY | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M486 | SHOW OFF / throw-the-mascot | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M487 | WIFI NETWORKS manager | Settings | Radios & Power | Inherits winner | → M168 (deduped into M168; home is the winner's) |
| M488 | Web flasher + PLUG IN & FIND MY BOARD | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M489 | PC emulator / sim | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M490 | Clock sync plumbing | Tools | Apps & Utilities | Inherits winner | → M258 (deduped into M258; home is the winner's) |
| M491 | Beacon Spammer | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M492 | Probe Flood | Red | Wi-Fi Attacks | Inherits winner | → M128 (deduped into M128; home is the winner's) |
| M493 | Hidden SSID Revealer | Blue | Airwaves | Flow-step | M118 Observe flow |
| M494 | WPS Scanner | Blue | Under Attack | Inherits winner | → M285 (deduped into M285; home is the winner's) |
| M495 | BLE Spoofer | Red | Bluetooth | Tile | — (anchor tile of the Spoof & Clone flow) |
| M496 | Sour Apple | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M497 | BLE Jammer | Red | Bluetooth | Tile | — |
| M498 | Skimmer Detect | Blue | Counter-Surveillance | Inherits winner | → M466 (deduped into M466; home is the winner's) |
| M499 | Protokill | Red | Sub-GHz & RF | Flow-step | M222 Jammer family |
| M500 | ESB Sniffer | Red | Sub-GHz & RF | Tile | — (anchor tile of the ESB & MouseJack flow) |
| M501 | ESB Replay | Red | Sub-GHz & RF | Flow-step | M500 ESB & MouseJack flow |
| M502 | MouseJack Scan | Red | Sub-GHz & RF | Flow-step | M500 ESB & MouseJack flow |
| M503 | MouseJack Inject | Red | Sub-GHz & RF | Inherits winner | → M245 (deduped into M245; home is the winner's) |
| M504 | Sub-GHz Jammer | Red | Sub-GHz & RF | Inherits winner | → M222 (deduped into M222; home is the winner's) |
| M505 | De Bruijn / Brute Force | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| M506 | IR Replay Attack | Red | IR & Remotes | Inherits winner | → M237 (deduped into M237; home is the winner's) |
| M507 | IR Saved Profiles | Red | IR & Remotes | Inherits winner | → M238 (deduped into M238; home is the winner's) |
| M508 | Universal IR Controller | Red | IR & Remotes | Inherits winner | → M315 (deduped into M315; home is the winner's) |
| M509 | RFID/NFC Card Reader | Red | Keys & Locks | Inherits winner | → M225 (deduped into M225; home is the winner's) |
| M510 | RFID/NFC Card Clone | Red | Keys & Locks | Inherits winner | → M227 (deduped into M227; home is the winner's) |
| M511 | RFID/NFC Dump | Red | Keys & Locks | Inherits winner | → M318 (deduped into M318; home is the winner's) |
| M512 | RFID/NFC Decode Access | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M513 | RFID/NFC Erase | Red | Keys & Locks | Inherits winner | → M232 (deduped into M232; home is the winner's) |
| M514 | RFID Jam Reader | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M515 | RFID Tag Disrupt | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M516 | RFID Disrupt Emulate | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| M517 | GPS Satellite Scanner | Tools | GPS & Maps | Flow-step | M173 GPS Data |
| M518 | Touch Calibrate | Settings | About & Board | Settings entry | — |
| M519 | DOS Attack (CatDoS) | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow |
| M520 | SSID Spammer | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M521 | Modbus TCP | Red | Routers & Networks | Flow-step | M202 Tunnels & Clients flow |
| M522 | Flock Simulator | Red | Bluetooth | Flow-step | M495 Spoof & Clone flow |
| M523 | BLE Spammer | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M524 | BLE Saturate | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M525 | BLE Matter Spoof | Red | Bluetooth | Flow-step | M495 Spoof & Clone flow |
| M526 | BLE HID Spoofing | Red | Bluetooth | Inherits winner | → M213 (deduped into M213; home is the winner's) |
| M527 | Zigbee Mesh Topology | Blue | Airwaves | Flow-step | M118 Observe flow |
| M528 | File Manager Web | Tools | Files & Data | Inherits winner | → M253 (deduped into M253; home is the winner's) |
| M529 | GPS Sleep | Settings | Radios & Power | Inherits winner | → M384 (deduped into M384; home is the winner's) |
| M530 | SDR RX I/Q Burst Capture ([IDL]/[RX]) | Blue | Airwaves | Flow-step | M118 Observe flow |
| M531 | SDR 802.11 Raw Packet TX ([TX:PKT]) | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| M532 | SDR PHY Continuous Wave Carrier ([TX:CW]) | Red | Sub-GHz & RF | Flow-step | M222 Jammer family |
| M533 | ESPARGOS WebSDR Host ([HOST]) | Tools | Files & Data | Tile | host-side (model §3 rule 9) |
| M534 | SDR On-Chip FFT Spectrum (SPEC/SPC1) | Blue | Airwaves | Flow-step | M24 Spectrum View |
| M535 | Stealth Mode | Settings | Identity & Privacy | Settings entry | — |
| M536 | Light Sleep Mode | Settings | Radios & Power | Inherits winner | → M384 (deduped into M384; home is the winner's) |
| M537 | Deep Sleep Mode | Settings | Radios & Power | Inherits winner | → M384 (deduped into M384; home is the winner's) |
| M538 | Display (screensaver style/timeout) | Settings | — (Settings root surface) | Inherits winner | → M178 (deduped into M178; home is the winner's) |
| M539 | WiFi Settings | Settings | Radios & Power | Inherits winner | → M168 (deduped into M168; home is the winner's) |
| M540 | OTA Firmware Update | Settings | Updates | Inherits winner | → M179 (deduped into M179; home is the winner's) |
| M541 | radio_lease resource arbitration | Platform | Cross-cutting (platform — no tile) | Inherits winner | → M9 (deduped into M9; home is the winner's) |
| M542 | PineAP Hunter | Blue | Under Attack | Inherits winner | → M284 (deduped into M284; home is the winner's) |
| M543 | TV B-Gone | Red | IR & Remotes | Inherits winner | → M236 (deduped into M236; home is the winner's) |
| M544 | AppleJuice | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M545 | SwiftPair Spam | Red | Bluetooth | Inherits winner | → M144 (deduped into M144; home is the winner's) |
| M546 | Android Spam | Red | Bluetooth | Inherits winner | → M217 (deduped into M217; home is the winner's) |
| M547 | SourApple Crash | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M548 | Bluetooth Maelstrom | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M549 | WiFi Spam — Funny SSIDs | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M550 | WiFi Spam — Rickrolling | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M551 | WiFi Spam — Random | Red | Wi-Fi Attacks | Inherits winner | → M125 (deduped into M125; home is the winner's) |
| M552 | 24-Hour Digital Clock | Tools | Apps & Utilities | Inherits winner | → M258 (deduped into M258; home is the winner's) |
| M553 | QR Codes menu (funny/prank URLs) | Tools | Apps & Utilities | Inherits winner | → M249 (deduped into M249; home is the winner's) |
| M554 | EEPROM-backed Settings | Settings | — (Settings root surface) | Inherits winner | → M178 (deduped into M178; home is the winner's) |
| M555 | Color Themes / custom UI colours | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M556 | Per-tier distinct audio + heartbeat by strongest tier | Red | Sub-GHz & RF | Detail element | M37 FPV Watch (per-tier alert audio/heartbeat) |
| M557 | T-Dongle S3 display idle/detect screen | Blue | Airwaves | Detail element | M5 Live Feed (T-Dongle S3 idle/detect screen variant) |
| M558 | Boot sound (SMB World 1-2, XIAO only) | Shell | Home surfaces | Inherits winner | → M1 (deduped into M1; home is the winner's) |
| M559 | USB CDC dump_session live\/prev pull-after-the-fact | Blue | Logs & Reports | Flow-step | M8 Export to SD / phone (session pull is log retrieval) |
| M560 | Python BLE companion bridging a second detector | Tools | Files & Data | Tile | host-side (Python BLE companion bridging a second detector; rule 9) |
| M561 | Classic BT SDP corroboration tagging | Blue | Airwaves | Detail element | tap-a-device detail view (M6) |
| M562 | Six signature classes incl. composite (company ID + UUID in same advert) | Blue | Airwaves | Detail element | tap-a-device detail view (M6) |
| M563 | OUI Database browsable vendor cards with "add all signatures" | Tools | Intel Library | Tile | — |
| M564 | Config lock / burn-in, BOOT-hold clears lock, NVS survives reflash | Settings | Identity & Privacy | Settings entry | — |
| M565 | MAC randomisation on every boot | Settings | Identity & Privacy | Inherits winner | → M165 (deduped into M165; home is the winner's) |
| M566 | Remote node fleet key, fingerprint-only display, lock-to-mesh on power-up | Blue | Missions | Inherits winner | → M60 (deduped into M60; home is the winner's) |
| M567 | Over-mesh firmware update of remote nodes | Settings | Updates | Inherits winner | → M63 (deduped into M63; home is the winner's) |
| M568 | AXEOFF buzzer-only UX (boot arpeggio, proximity lub-dub, lost tone) | Platform | Cross-cutting (platform — no tile) | Platform | headless buzzer-only UX variant of the B3 detector surface (enumeration: UX variant of M26/M18, not new sensing) |
| M569 | PCAP/BLE-Sniff per-frame CSV snapshot from dashboard | Blue | Logs & Reports | Inherits winner | → M8 (deduped into M8; home is the winner's) |
| M570 | Offline map tile caching to MBTiles | Tools | GPS & Maps | Tile | — |
| M571 | Geofences / tracks drawn in mesh-mapper | Tools | GPS & Maps | Flow-step | M570 Offline map tile caching (mesh-mapper, host-side) |
| M572 | Operator/pilot location as a first-class tracked object | Blue | Counter-Surveillance | Flow-step | inside the M109 / M299 drone-watch views (pilot location is part of the drone picture) |
| M573 | Location-separation recurrence label (recurring_across_locations) | Blue | Counter-Surveillance | Detail element | inside M17 Watchlist (recurrence label is follower evidence) |
| M574 | Ingestion checkpointing / dedupe-on-restart | Blue | Logs & Reports | Inherits winner | → M7 (deduped into M7; home is the winner's) |
| M575 | GPS fix-quality rejection in the join | Blue | Logs & Reports | Detail element | inside the M58 / M59 report surface (fix-quality honesty in logged positions) |
| M576 | Passive TPMS tire-sensor reception | Blue | Airwaves | Flow-step | M118 Observe flow (passive decoder family, model §7) |
| M577 | Pwnagotchi-like advertisement / befriending frames | Red | Bluetooth | Flow-step | M495 Spoof & Clone flow |
| M578 | Raw arbitrary frame send/receive (80211Raw) | Red | Wi-Fi Attacks | Inherits winner | → M104 (deduped into M104; home is the winner's) |
| M579 | BLE Spam (iOS) | Red | Bluetooth | Inherits winner | → M143 (deduped into M143; home is the winner's) |
| M580 | WebUI whitelist configuration | Tools | Files & Data | Inherits winner | → M253 (deduped into M253; home is the winner's) |
| M581 | HCCAPX export for Hashcat | Red | Capture & Harvest | Flow-step | M91 Handshake/PMKID capture |
| M582 | Rogue duplicated AP handshake method | Red | Capture & Harvest | Inherits winner | → M91 (deduped into M91; home is the winner's) |
| M583 | DoS attacks | Red | Wi-Fi Attacks | Flow-step | M104 Deauth flow |
| M584 | CIW Zeroclick | Red | Wi-Fi Attacks | Inherits winner | → M445 (deduped into M445; home is the winner's) |
| M585 | WhisperPair | Red | Bluetooth | Inherits winner | → M450 (deduped into M450; home is the winner's) |
| M586 | Sour Apple | Red | Bluetooth | Inherits winner | → M547 (deduped into M547; home is the winner's) |
| M587 | BLE GATT Explorer | Red | Bluetooth | Inherits winner | → M454 (deduped into M454; home is the winner's) |
| M588 | BLE Clone / iBeacon (clone + emit) | Red | Bluetooth | Flow-step | M495 Spoof & Clone flow |
| M589 | BLE Flood / BLE Karma | Red | Bluetooth | Inherits winner | → M524 (deduped into M524; home is the winner's) |
| M590 | Bad-KB HID | Red | Bluetooth | Inherits winner | → M213 (deduped into M213; home is the winner's) |
| M591 | The Salty Deep | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| M592 | Sub-GHz protocol decoder (Princeton/CAME/NICE/Linear) | Red | Sub-GHz & RF | Inherits winner | → M329 (deduped into M329; home is the winner's) |
| M593 | Sub-GHz Brute Force (Came/Nice/Linear/Chamberlain/Holtek/Ansonic) | Red | Sub-GHz & RF | Inherits winner | → M505 (deduped into M505; home is the winner's) |
| M594 | Signal Broadcast Library (3,190+ .sub files) | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| M595 | Sub-GHz Jammer / nRF24 CW + Data Flood Jammer | Red | Sub-GHz & RF | Inherits winner | → M222 (deduped into M222; home is the winner's) |
| M596 | Hot/Cold Signal Finder (Sub-GHz + nRF24) | Blue | Counter-Surveillance | Inherits winner | → M18 (deduped into M18; home is the winner's) |
| M597 | Promiscuous ESB Sniffer (nRF24) | Red | Sub-GHz & RF | Inherits winner | → M500 (deduped into M500; home is the winner's) |
| M598 | MouseJack | Red | Sub-GHz & RF | Inherits winner | → M245 (deduped into M245; home is the winner's) |
| M599 | BLE Spam via nRF24 | Red | Bluetooth | Flow-step | M143 BLE Spam flow |
| M600 | LoRa Scan / Beacon TX / LoRa Analyzer | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| M601 | Port Scan / Ping / DNS / LAN Recon (ARP+port+banner+vendor) | Red | Routers & Networks | Inherits winner | → M149 (deduped into M149; home is the winner's) |
| M602 | SSDP/UPnP Scanner | Red | Routers & Networks | Flow-step | M149 LAN Recon flow |
| M603 | SSDP Poisoner | Red | Routers & Networks | Inherits winner | → M435 (deduped into M435; home is the winner's) |
| M604 | DHCP Starvation / Rogue DHCP / Network Hijacking (chained MitM) | Red | Routers & Networks | Inherits winner | → M199 (deduped into M199; home is the winner's) |
| M605 | WPAD Abuse / Autodiscover Abuse | Red | Routers & Networks | Inherits winner | → M82 (deduped into M82; home is the winner's) |
| M606 | Reverse TCP Tunnel | Red | Routers & Networks | Inherits winner | → M420 (deduped into M420; home is the winner's) |
| M607 | Telnet Honeypot | Red | Routers & Networks | Inherits winner | → M426 (deduped into M426; home is the winner's) |
| M608 | UART Shell | Tools | Files & Data | Inherits winner | → M183 (deduped into M183; home is the winner's) |
| M609 | TV-B-Gone / Samsung Smart Remote / IR Clone | Red | IR & Remotes | Inherits winner | → M236 (deduped into M236; home is the winner's) |
| M610 | IR LED Test | Settings | About & Board | Settings entry | — |
| M611 | Argus mood sprite / gotchi hunt modes | Tools | Apps & Utilities | Inherits winner | → M365 (deduped into M365; home is the winner's) |
| M612 | PigSync ESP-NOW presence beacon | Blue | Missions | Inherits winner | → M60 (deduped into M60; home is the winner's) |
| M613 | Tools bundle: Flashlight, Stopwatch, Dice/Coin/8-Ball, Morse, Calculator, Screen Test, SD Format | Tools | Apps & Utilities | Tile | — |
| M614 | MAC Randomizer (tool) | Settings | Identity & Privacy | Inherits winner | → M165 (deduped into M165; home is the winner's) |
| M615 | Keyboard-first letter-mnemonic menus + typed parameters | Shell | Home surfaces | Inherits winner | → M3 (deduped into M3; home is the winner's) |
| M616 | TRIDENT remote 5 GHz deauth / dual-band scan via satellite | Blue | Missions | Inherits winner | → M114 (deduped into M114; home is the winner's) |
| M617 | Bus Pirate-style bytecode scripting | Tools | Bus & Bench | Inherits winner | → M102 (deduped into M102; home is the winner's) |
| M618 | Python scripting over serial | Tools | Bus & Bench | Inherits winner | → M102 (deduped into M102; home is the winner's) |
| M619 | Web flasher install | Tools | Files & Data | Inherits winner | → M488 (deduped into M488; home is the winner's) |
| M620 | SD-card-at-boot firmware update | Settings | Updates | Inherits winner | → M179 (deduped into M179; home is the winner's) |
| M621 | Persistent-vs-temporary mode selection | Shell | Home surfaces | Inherits winner | → M2 (deduped into M2; home is the winner's) |
| M622 | GSM/SIM800L logging | Tools | Files & Data | Flow-step | M172 Direct Upload (remote logging/upload family) |
| M623 | Temperature sensor logging (DS18B20) | Blue | Airwaves | Flow-step | M118 Observe flow |
| M624 | Channel-14 WiFi scanning (ESP32 B) | Blue | Airwaves | Flow-step | M118 Observe flow |
| M625 | Cellular anomaly detection (IMSI-catcher detector) | Blue | Airwaves | Detail element | inside the M442 Cellular Scan view (IMSI-catcher verdict); alerts surface via M20 |
| M626 | OpenStick companion node (Debian on MSM8916 4G stick) | Tools | Comms & Mesh | Tile | — (OpenStick companion-node surface: the node is a comms peer the device manages) |
| M627 | Network-wide DNS filtering (AdGuard Home on the node) | Tools | Comms & Mesh | Flow-step | M626 OpenStick node (DNS filtering service on the node) |
| M628 | LiDAR point-cloud mapper (handheld) | Red | Cameras | Tile | — (LiDAR space mapper — a camera-class sensor; its floorplan presentation is shared with M15's requirement) |
| M629 | Payload scripting system (user / recon / alert payload classes) | — | — | — (dispositioned) | No home — CUT (Joshua, Dec 24, 2026): payload scripting was docs-only — no source-code-level material exists to clean-room from, and docs-only reproduction is not enough (standing rule, Dec 24, 2026) |
| M630 | Tri-band recon (2.4 / 5 / 6 GHz) via companion radio | Red | Wi-Fi Attacks | Tile | — (Tri-Band Recon via companion radio; clean-room brief CR-4) — CONFIRMED: CR-1 verdict Dec 24, 2026: SURVIVES under the Confidence Rule |
| M631 | Dual-radio simultaneous operation (monitor + rogue AP at once) | Platform | Cross-cutting (platform — no tile) | Platform | dual-radio operation pattern; surfaces inside the M101 / M408 attack flows (clean-room brief CR-5) |
| M632 | Targeted unicast Beacon Response | Red | Wi-Fi Attacks | Flow-step | M125 Beacon Spam flow (unicast Beacon Response; clean-room brief CR-6) |
| M633 | Evil Enterprise — WPA-Enterprise rogue AP credential capture | Red | Wi-Fi Attacks | Flow-step | M408 Evil Twin flow (WPA2/WPA3-Enterprise rogue AP; clean-room brief CR-7) |
| M634 | Wired Ethernet assessment (Glytch Ethernet Mod pattern) | Red | Routers & Networks | Tile | — (wired Ethernet assessment, W5500 / native EMAC) |
| F1 | U2F security key (USB/NFC/BLE, CTAP1) | Tools | Apps & Utilities | Tile | — |
| F2 | FIDO2 / CTAP2 authenticator (PIN, resident keys, hmac-secret) | Tools | Apps & Utilities | Tile | — |
| F3 | TOTP Authenticator / 2FA vault | Tools | Apps & Utilities | Tile | — |
| F4 | NFC Detect Reader nonce harvest (NTAG password recovery) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| F5 | MFKey on-device key recovery (standalone) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit (pairs F4) |
| F6 | Magic-card write suite (Gen1a / Gen2 / Gen4 incl. block-0 tools) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| F7 | PicoPass / iCLASS full app (incl. loclass key diversification) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit (via the M319 ST25R3916 backend) |
| F8 | Seader (security-element reader emulation) | Red | Keys & Locks | Flow-step | M318 NFC/RFID toolkit |
| F9 | LF RFID RAW waveform capture (.raw record / replay / convert) | Red | Keys & Locks | Flow-step | F49 LF RFID flow |
| F10 | T5577 deep tool (passwords, test mode, config wizard) | Red | Keys & Locks | Flow-step | F49 LF RFID flow |
| F11 | LF RFID Fuzzer (sequential / random / UID-search modes) | Red | Keys & Locks | Flow-step | F49 LF RFID flow |
| F12 | Sub-GHz Frequency Analyzer (peak-frequency finder) | Blue | Airwaves | Tile | — |
| F13 | Sub-GHz Add Manually (protocol-key creation) | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| F14 | Weather Station protocol decoder | Blue | Airwaves | Flow-step | M118 Observe flow (passive decoder family) |
| F15 | Sub-GHz Remote (5-slot saved-signal remote) | Red | Sub-GHz & RF | Tile | — |
| F16 | Sub-GHz Playlist (timed .sub sequences) | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| F17 | Sub-GHz Chat (CC1101 text chat) | Tools | Comms & Mesh | Tile | — |
| F18 | Subdriving (GPS-tagged sub-GHz wardriving) | Blue | Missions | Flow-step | M86 Wardriving rig |
| F19 | Rolling-code counter control (FAAC / BFT / AN-Motors / Alutech) | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| F20 | Rolling-code lab trio (Nice O-Code recovery, Security+ PIN finder, Seed Capturer) | Red | Sub-GHz & RF | Flow-step | M105 Sub-GHz Capture & Replay |
| F21 | iButton Fuzzer | Red | Keys & Locks | Flow-step | M256 iButton flow |
| F22 | 1-Wire sensor reader (Unitemp-class, 11 sensor types) | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| F23 | HID remote missing modes (Keynote clicker, TikTok controller, Mouse Clicker) | Tools | Bus & Bench | Flow-step | M103 BadUSB / ducky execution (HID family) |
| F24 | Disk-image mount over mass storage | Tools | Files & Data | Flow-step | M181 SD File Browser (mass-storage surface) |
| F25 | Compiled .fap app packages + on-device catalog model | Platform | Cross-cutting (platform — no tile) | Platform | app-package model; surfaces via M359 Native SD app system + M247 JS App Store |
| F26 | SD file search | Tools | Files & Data | Flow-step | M181 SD File Browser |
| F27 | SIM800 GSM companion (calls / SMS / USSD / AT terminal) | Tools | Comms & Mesh | Tile | — |
| F28 | Sentry Safe GPIO driver | Red | Keys & Locks | Tile | — |
| F29 | Expansion-module ecosystem (Video Game Module class) | Platform | Cross-cutting (platform — no tile) | Platform | module support; features a module enables get their own rows when scoped |
| F30 | Signal Generator (PWM / clock out) | Tools | Bus & Bench | Tile | — |
| F31 | Linear barcode generator (Code 39/128, EAN-13, UPC-A) | Tools | Apps & Utilities | Flow-step | M249 QR Codes (generator family) |
| F32 | Multi Converter (unit converter) | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| F33 | RTTTL chiptune player + WAV player | Tools | Apps & Utilities | Tile | — |
| F34 | Text viewer + hex editor | Tools | Files & Data | Flow-step | M181 SD File Browser |
| F35 | Vibro (vibration-motor) notification channel | Platform | Cross-cutting (platform — no tile) | Platform | notification modality; surfaces on every alert surface (coin-motor adapter) |
| F36 | Tally counter | Tools | Apps & Utilities | Flow-step | M613 Tools bundle (utilities) |
| F49 | LF RFID add-manually + full 25-protocol checklist | Red | Keys & Locks | Tile | — (anchor tile of the LF RFID flow) |
| REQ-M329 | Requirement on M329: Flipper's ~53-protocol Sub-GHz decoder list adopted as the parity checklist | Red | Sub-GHz & RF | Requirement (rides parent row) | inherits the home of M329 |
| REQ-M105 | Requirement on M105: Duplicate detection, ignore lists, autosave, receive history, protocol+timestamp file naming | Red | Sub-GHz & RF | Requirement (rides parent row) | inherits the home of M105 |
| REQ-M576 | Requirement on M576: TPMS un-held — Flipper ecosystem ships it (Unleashed plugin set is the source) | Blue | Airwaves | Requirement (rides parent row) | inherits the home of M576 |
| REQ-M227 | Requirement on M227: EM4305 blank support + per-blank write behaviour | Red | Keys & Locks | Requirement (rides parent row) | inherits the home of M227 |
| REQ-M235 | Requirement on M235: Custom UID / ATQA / SAK emulation parameters | Red | Keys & Locks | Requirement (rides parent row) | inherits the home of M235 |
| REQ-M228 | Requirement on M228: On-device NDEF composition ("NFC Maker") | Red | Keys & Locks | Requirement (rides parent row) | inherits the home of M228 |
| REQ-M318 | Requirement on M318: MIFARE Ultralight-C dictionary attack + unlock flows | Red | Keys & Locks | Requirement (rides parent row) | inherits the home of M318 |
| REQ-M319 | Requirement on M319: DESFire application / file browsing UX | Red | Keys & Locks | Requirement (rides parent row) | inherits the home of M319 |
| REQ-M238 | Requirement on M238: IR Blaster high-power module support | Red | IR & Remotes | Requirement (rides parent row) | inherits the home of M238 |
| REQ-M256 | Requirement on M256: Memory-key content read/write (DS1992/93/95/96, DS1971), Cyfral + Metakom, RW1990/TM2004 blank classes, add-manually | Red | Keys & Locks | Requirement (rides parent row) | inherits the home of M256 |
| REQ-M103 | Requirement on M103: Flipper DuckyScript dialect commands + keyboard layout packs | Tools | Bus & Bench | Requirement (rides parent row) | inherits the home of M103 |
| REQ-M102 | Requirement on M102: DAP Link SWD/JTAG probe flow | Tools | Bus & Bench | Requirement (rides parent row) | inherits the home of M102 |
| REQ-M374 | Requirement on M374: Companion-camera control (Camera Suite class) | Blue | Cameras & Recorders | Requirement (rides parent row) | inherits the home of M374 |
| REQ-M181 | Requirement on M181: File-manager edit ops (cut/copy/paste/rename/new folder) + per-app data-directory model | Tools | Files & Data | Requirement (rides parent row) | inherits the home of M181 |
| REQ-M258 | Requirement on M258: Alarm + countdown timer | Tools | Apps & Utilities | Requirement (rides parent row) | inherits the home of M258 |
| REQ-M347 | Requirement on M347: Playable Game of Life (not only the idle animation) | Settings | Display & Sound | Requirement (rides parent row) | inherits the home of M347 |

---

## Reconciliation — Part 2 self-check, run Dec 24, 2026

**Step 1 — denominator.** 634 matrix rows extracted (M1–M634);
243 carry a "deduped into" disposition and every dedupe target
resolves to a live row. Plus 37 F-rows and 16 requirement lines:
**687 lines.**

**Step 2 — exactly one line each.** The table above holds 687
lines; the ID sets match the inventory in both directions (no
orphans, no double-homes, no extras). Of the 634 matrix rows:
**381 live rows homed · 243 deduped rows inheriting their
winner's home · 10 dispositioned with reasons, no home** —
cut-with-reason M13, M77, M78, M115, M116, M117 (matrix
dispositions, unchanged) · **M629 CUT** (Dec 24, 2026 confidence
rule: docs-only, no source-code-level material to reproduce from)
· M53 hardware-track · M80 meta (no home by design) · M254 held
(undocumented upstream). F-rows 37/37 homed. Requirement lines
16/16 ride their parents. **Unassigned: none.**

**Step 3 — per-category counts** (table lines homed / direct
Tiles; full per-category table in NAVIGATION-MODEL.md's revamp
section): Blue 132 lines across 9 categories · Red 299 lines
across 8 categories (+ M29 on the Red home itself) · Tools 137
across 6 · Settings 53 (6 groups + the M178 root surface) · Shell
surfaces 23 · Platform 33 · dispositioned 10. Total 687.

**Step 4 — budget check.** No category exceeds the ≤24 direct-
Tile cap (largest: Tools → Apps & Utilities, 16; Tools → Files &
Data, 13; Red → Routers & Networks, 11). Every Flow-step's named
parent is a row holding a Tile home in the same category, except
three recorded cross-links that cost no taps (M64, whose parent
flow M25 homes in a sibling Blue category; M572/M573/M575, detail
elements re-homed by substance with their surfacing points named
on their lines; M374, re-parented on its line). Depth: direct
Tiles land at tap 3 from the mode-pick home; flow-steps at tap 4
under the standing flow-step allowance; detail elements add no
level. Categories per team: Blue 9, Red 8 — inside Joshua's Dec 24
bound (~10, one screen or one short swipe).

**Step 5 — open items carried.** (a) M630's home is confirmed
(CR-1 verdict Dec 24, 2026: SURVIVES under the Confidence Rule).
(b) The Dec 23 §12 step-5 random flow-step
sampling remains unrun (carried from Part 1). (c) The F-rows hold
F-numbers until the matrix merge pass assigns real M-numbers;
their homes carry over unchanged at that merge, skipping F37–F48.

---

## Addendum — HOME category (Dec 24, 2026, 5:40 AM ET; corrected 5:42 AM ET)

Joshua's Home-category decision (5:40 AM ET) adds a **Home**
category to BOTH teams — Blue → Home is the home's
detection/posture side, Red → Home is control of the user's own
home devices — with **one tile per thing**: Fridge · Thermostat ·
Lights · Garage · Locks & Doors · Cameras · Remotes · Registers.
His **correction at 5:42 AM ET supersedes the 5:40 design's
commercial exclusion**: commercial/industrial rows home by THING
too — nothing is left out of Home; inside a thing's screen, home
vs commercial/building variants are sections of that screen
(detection up top, control below where control exists). Only a
row with genuinely no thing (pure network / platform / tooling)
keeps a professional-category home. Full design:
NAVIGATION-MODEL.md, "Dec 24, 2026 — HOME category".

**Re-homes (each row exactly once; old home → new home):**

| Row | Old home | New home |
|---|---|---|
| M54 Door Census | Blue → Premises & Doors, Tile | Blue → Home, Tile (Locks & Doors) |
| M55 Door Posture | Blue → Premises & Doors, Flow-step of M54 | Blue → Home, Flow-step of M54 |
| M56 Threshold Lab | Blue → Premises & Doors, Flow-step of M54 | Blue → Home, Flow-step of M54 |
| M674 Register / POS Census | Blue → Premises & Doors, Tile (lane/pos-detection-spec @ f55c66f) | Blue → Home, Tile (Registers) |
| M675 Lighting Census | Blue → Premises & Doors, Tile (lane/lighting-detection-spec @ ca1cb01) | Blue → Home, Tile (Lights) |
| M676 Refrigerator Control | provisional Tools → Appliance Control, Tile (matrix row text, lane/fridge-control-spec @ 162d111) | Red → Home, Tile (Fridge) |
| M677 Lighting Control | Blue → Premises & Doors, Flow-step of M675 (lane/lighting-control-spec @ 590e35f) | Red → Home, Tile (Lights) |
| M678 Commercial Refrigeration Control | provisional Tools → Appliance Control, Tile (matrix row text, lane/fridge-commercial-codeprep @ ac0d360) | Red → Home, Flow-step of M676 (Fridge, commercial section) |
| M679 Commercial Refrigeration Supervisor Census | provisional Tools → Appliance Control, Flow-step of M678 (matrix row text, same lane) | Blue → Home, Tile (Fridge, commercial section) |

M674/M677 lines exist on their sibling branches with the old
homes; the merges lane drops those lines in favour of the ones
above. M676/M678/M679 had no Part 2 lines before this addendum —
the lines above are their first assignments, and the matrix row
texts are updated to match in the same pass.

**Re-verified counts (this table, counted Dec 24, 2026, after
this addendum):** 693 lines total (688 before + M674, M676, M677,
M678, M679 first/replacement lines net +5). Blue 135 · Red 302 ·
Tools 137 · Settings 53 · Shell 23 · Platform 33 · dispositioned
10. **Blue → Home: 5 lines** (M54, M55, M56, M675, M679) ·
**Red → Home: 3 lines** (M676, M677, M678). **Blue → Premises &
Doors: 7 → 3 lines** (M22, M23, M443), direct Tiles 3 → 1 (M22).
Home grid size: **8 thing-tiles per team** — inside the ≤12
visible-without-scrolling budget and the ≤24 direct-Tile cap
(§9). Direct row-Tiles homed in Home: Blue 3 (M54, M675, M679) ·
Red 2 (M676, M677). The remaining thing-tiles (Thermostat,
Garage, Cameras, Remotes on both sides; Registers control side;
Locks & Doors control side) are thing destinations whose views
are fed by the shared census/control engines — views, not second
homes; their rows keep the single homes this table already gives
them. **Entry points: 29 → 31** (Blue 9 → 10, Red 8 → 9, Tools 6,
Settings 6) — inside Joshua's Dec 24 per-team bound (~10). Depth
unchanged: home → team (1) → Home (2) → thing (3) = **≤3 taps**;
flow-steps under a thing-tile (M55, M56, M678) at tap 4 under the
standing flow-step allowance. No row appears twice, none is left
homeless, no category exceeds its caps.

**Flagged, not re-homed (no-thing / ambiguous, with reasoning):**
(a) **No thermostat row exists** in the matrix — BACnet appears
only as docs-only material inside the M678/M679 commercial
refrigeration brief (Heatcraft intelliGen, KE2 Therm); the
Thermostat tile is a destination awaiting its row, and any
thermostat row specced later homes here by this rule. (b) **M31
Camera Census** stays Red → Cameras and **M25 Recorder
Detection** stays Blue → Cameras & Recorders: both are locked
suites whose job is any premises, not a home thing; the Home →
Cameras tile is the home-context view over the same shared
census engine, not a second home for either row. (c) **M315 /
M236 IR family** stays Red → IR & Remotes and **F15/F19/F20
sub-GHz remote family** stays Red → Sub-GHz & RF: general
transmit toolkits, not own-home control rows; Home → Remotes /
Garage are the own-home destinations over those engines.
(d) **M463 Lockpicker** stays Red → Keys & Locks: it works on
locks generally (offense), not the user's own home locks.
(e) **M22/M23 Guided Scenario Sweeps / Privacy Checkup** stay in
Premises & Doors: place-checkups (hotel, car, new home alike),
not a single thing.

---

## Addendum — THERMOSTAT + GARAGE rows (Dec 24, 2026, lane/thermostat-garage-prep)

Joshua's Home model applied to the two thing-tiles that had no
dedicated row. **Thermostat** gets its awaited row pair — closing
flagged item (a) of the Home addendum above ("No thermostat row
exists in the matrix … the Thermostat tile is a destination
awaiting its row"): **M680 Thermostat Census → Blue → Home, Tile
(Thermostat)** and **M681 Thermostat Control → Red → Home, Tile
(Thermostat)**, with home vs commercial/building as sections of
the one Thermostat screen per the 5:42 AM ET correction.
**Garage** gets control only: **M682 Garage Door Control →
Red → Home, Tile (Garage)**. Garage detection is NOT re-homed
and NOT duplicated — it already lives on M54 Door Census
(garage-opener class, DOOR-CENSUS.md / DOOR-SIGNATURES.md), whose
canonical home stays Blue → Home (Locks & Doors line); the
Blue → Home Garage tile is the home-context view over M54, the
§3-rule-11 pattern already used for Cameras/Remotes in the Home
addendum. This addendum records that reasoning so the merges
lane does not create a second garage census line.

**Re-verified counts (this table, counted Dec 24, 2026, after
this addendum):** 696 lines total (693 before + M680, M681, M682
first-assignment lines, +3). Blue 136 · Red 304 · Tools 137 ·
Settings 53 · Shell 23 · Platform 33 · dispositioned 10.
**Blue → Home: 6 lines** (M54, M55, M56, M675, M679, M680) ·
**Red → Home: 5 lines** (M676, M677, M678, M681, M682). Home
grid unchanged: **8 thing-tiles per team** — no new tile, both
new rows land on thing-tiles that already existed as
destinations (Thermostat, Garage). Direct row-Tiles homed in
Home: Blue 4 (M54, M675, M679, M680) · Red 4 (M676, M677, M681,
M682). **Entry points unchanged: 31** (Blue 10, Red 9, Tools 6,
Settings 6). Depth unchanged: home → team (1) → Home (2) →
thing (3) = **≤3 taps**; no new flow-steps. No row appears
twice, none is left homeless, no category exceeds its caps.
Thing-tiles still without a dedicated row: Cameras, Remotes
(both sides — views over their shared engines, per the Home
addendum), Registers control side, Locks & Doors control side,
Garage detection side (view over M54, per this addendum).

---

## Addendum — PART M rows M635–M673 (Dec 24, 2026, lane/polish finalization)

These 39 rows (the Flipper-parity merge, F1–F36/F49 → M635–M671, plus
the Sentry pair M672–M673) carried their homes in their
`PARITY-MATRIX.md` row text and in the shipped code
(`src/features/partm/partm_module.cpp` tiles/screens,
`src/features/blue/sentry_layer.*` for M672–M673) but had **no lines in
this appendix** — found in the Dec 24, 2026 polish/finalization pass
(grep: zero mentions of M635–M673 in this file before this addendum).
The lines below are transcribed from the matrix rows and verified
against the shipped tiles/screens (tile names/orders in
`partm_module.cpp`: M646 "Freq Analyzer" Blue Tile, M649 "Sub-GHz
Remote" Red Tile, M651 "Sub-GHz Chat" Tools Tile, M661 "SIM800 GSM"
Tools Tile, M662 "Sentry Safe" Red Tile, M664 "Signal Generator" Tools
Tile, M667 "Music Player" Tools Tile, M671 "LF RFID" Red Tile,
M635/M636/M637 Tools Tiles on the apps screen, M638–M645/M655 rows on
the NFC/LF hub screens, M658–M660/M663/M668/M669 rows on the files
screen, M672/M673 Platform in the Sentry layer). No row is re-homed by
this addendum; it records the homes already shipped. Entry points and
tap depth unchanged.

| ID | Feature | Side | Category | Home type | Parent / surfacing point |
|---|---|---|---|---|---|
| M635 | U2F security key (FIDO U2F over USB) | Tools | Apps & Utilities | Tile | — |
| M636 | FIDO2 / CTAP2 authenticator | Tools | Apps & Utilities | Tile | — |
| M637 | TOTP Authenticator (2FA vault) | Tools | Apps & Utilities | Tile | — |
| M638 | NFC Detect Reader (reader nonce harvest) | Red | Keys & Locks | Flow-step | M318 |
| M639 | MFKey on-device key recovery | Red | Keys & Locks | Flow-step | M318 |
| M640 | Magic-card write suite (Gen1a / Gen2-CUID / Gen4) | Red | Keys & Locks | Flow-step | M318 |
| M641 | PicoPass / iCLASS full app (loclass, block write, emulate) | Red | Keys & Locks | Flow-step | M318, via the M319 ST25R3916 backend |
| M642 | Seader (iCLASS SE reader emulation) | Red | Keys & Locks | Flow-step | M318 |
| M643 | LF RFID RAW waveform capture (`.raw` record / replay / convert) | Red | Keys & Locks | Flow-step | M671 LF RFID flow |
| M644 | T5577 deep tool (block editor, password set/sniff/wipe) | Red | Keys & Locks | Flow-step | M671 LF RFID flow |
| M645 | LF RFID Fuzzer | Red | Keys & Locks | Flow-step | M671 LF RFID flow |
| M646 | Sub-GHz Frequency Analyzer (CC1101 bands) | Blue | Airwaves | Tile | — |
| M647 | Sub-GHz Add Manually (protocol key creation) | Red | Sub-GHz & RF | Flow-step | M105 |
| M648 | Sub-GHz Weather Station decoder | Blue | Airwaves | Flow-step | M118 Observe flow |
| M649 | Sub-GHz Remote (5-slot `.sub` button remote) | Red | Sub-GHz & RF | Tile | — |
| M650 | Sub-GHz Playlist (chained `.sub` playback) | Red | Sub-GHz & RF | Flow-step | M105 |
| M651 | Sub-GHz Chat (CC1101 text chat) | Tools | Comms & Mesh | Tile | — |
| M652 | Subdriving (GPS-tagged Sub-GHz wardriving) | Blue | Sentry & Missions | Flow-step | M86 Wardriving rig |
| M653 | Rolling-code counter control (send with edited counter) | Red | Sub-GHz & RF | Flow-step | M105 |
| M654 | Rolling-code lab trio (Nice O-Code recovery · Security+ PIN finder · Seed Capturer) | Red | Sub-GHz & RF | Flow-step | M105 |
| M655 | iButton Fuzzer | Red | Keys & Locks | Flow-step | M256 |
| M656 | 1-Wire sensor reader (Unitemp-class) | Tools | Apps & Utilities | Flow-step | M613 Tools bundle |
| M657 | HID remote missing modes (Keynote clicker · TikTok controller · Mouse Clicker) | Tools | Bus & Bench | Flow-step | M103 HID family |
| M658 | Disk-image mount (`.img` over mass storage) | Tools | Files & Data | Flow-step | M181 mass-storage surface |
| M659 | Compiled app packages + on-device catalog (the `.fap` model) | Platform | Cross-cutting | Platform | cross-cutting (no tile; surfaces via M359 Native SD app system + M247 JS App Store) |
| M660 | SD file search | Tools | Files & Data | Flow-step | M181 |
| M661 | SIM800 GSM companion (calls / SMS / USSD / AT terminal) | Tools | Comms & Mesh | Tile | — |
| M662 | Sentry Safe GPIO driver | Red | Keys & Locks | Tile | — |
| M663 | Expansion-module ecosystem (Video Game Module class: HDMI out, IMU input, module apps) | Platform | Cross-cutting | Platform | cross-cutting (no tile) |
| M664 | Signal Generator (GPIO PWM / clock out) | Tools | Bus & Bench | Tile | — |
| M665 | Barcode generator — linear formats (Code 39/128, EAN-13, UPC-A) | Tools | Apps & Utilities | Flow-step | M249 QR Codes |
| M666 | Multi Converter (units / currency / resistor codes) | Tools | Apps & Utilities | Flow-step | M613 Tools bundle |
| M667 | RTTTL chiptune player + WAV player | Tools | Apps & Utilities | Tile | — |
| M668 | Text viewer + hex editor | Tools | Files & Data | Flow-step | M181 |
| M669 | Vibro notification channel | Platform | Cross-cutting | Platform | cross-cutting (no tile; surfaces on every alert surface) |
| M670 | Tally counter | Tools | Apps & Utilities | Flow-step | M613 Tools bundle |
| M671 | LF RFID add-manually + full 25-protocol checklist | Red | Keys & Locks | Tile | — (anchor tile of the LF RFID flow) |
| M672 | BLE pairing-attempt detector | Platform | Cross-cutting | Platform | Sentry layer (no tile; alerts via the notification pop-up surface) |
| M673 | Live door-sensor trigger alerts | Platform | Cross-cutting | Platform | Sentry layer (no tile; the trigger sub-feature shows grayed in Sentry status surfaces when no sensor is attached) |

With this addendum every matrix row M1–M682 has at least one
assignment line in this appendix (mechanically re-verified in the
polish pass: matrix rows 682/682 present, M625–M682 all present here).

## Addendum - Konan lane, Dec 24, 2026 (~2:45 PM ET)
Capture family homing (waves reconciled; see BUILD-LOG-2026-12-24,
Konan lane entry):
- M90 Packet Monitor -> RED tile `Packet Monitor`, order 260,
  module `wificapture` (screen `wifi_pcap`).
- M91 PMKID/handshake capture -> RED tile `Handshake Capture`,
  order 270, module `wificapture` (screen `wifi_hs`); M581
  HCCAPX export is its export flow-step behind the paired state.
- Entry points 31 -> 33 (two Red tiles added).

## Addendum 2 - Konan lane, Dec 24, 2026 (~3:00 PM ET): wave integration
Wi-Fi Attacks restored + orphan engines homed (see BUILD-LOG):
- M104 Wi-Fi Deauth -> RED tile, order 210 (redwifi module, screen
  `wifi_deauth`); M125 Beacon Spam order 220; M81 Karma order 230
  (Karma policy via M632 beacon_response); M132 More Attacks order 240.
- M633 Enterprise Capture -> RED tile, order 280 (redextras module;
  session logic only, EAP/RADIUS stack on the M626 node, stated).
- M634 Ethernet Sweep -> RED tile, order 290 (adapter-gated).
- LiDAR Map (LD19, part of the Part L sensor row family) -> RED tile,
  order 300 (sensor-gated, honest empty bins).
- M90/M91/M581 Capture homes unchanged (orders 260/270).
- Entry points 33 -> 39 (six Red tiles added net: 4 attacks + 3 extras,
  1 replaced by restoration).
- Karma/Ethernet/LiDAR/Enterprise behaviors consumed from wave
  engines; each screen states its Blue pair and gating honesty.

## Addendum 3 - Konan lane, Dec 24, 2026 (~4:00 PM ET): POS/forecourt homes
Part Q homes (module `posforecourt`):
- M683 Printer Control -> RED tile, order 310 (screen `printctl`).
- M684 Register Peripherals -> RED tile, order 320 (`regperiph`).
- M686 Forecourt ATG -> RED tile, order 330 (`forecourt`); IFSF
  dispenser/price-sign legs land after the grounding pass (ledger).
- M35 upgrade leg -> RED tile `Banner Recon`, order 340
  (`bannergrab`); M35's census core stays the feed.
- Entry points 39 -> 43 (four Red tiles).


## Correction (Konan lane, Dec 24, ~5:10 PM ET): redpos orders 310-340 collided with LAN's 310-390 (both waves picked the band). POS/Forecourt tiles re-slotted to orders 410/420/430/440 (Printer Control/Register Peripherals/Forecourt ATG/Banner Recon). Renderer sorts by order asc - with the collision, four tiles would have tied and LAN entries won by link order; now disjoint.
