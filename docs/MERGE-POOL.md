## Joshua's rule for proprietary / unverifiable-license members (Dec 22, 2026)
For firmwares whose code we can't legally take (proprietary, closed, or license unverifiable — HaleHound-CYD, SquatchWatch until verified, NEMO's code, BlueJammer): **do NOT pull from or recreate their implementations.** The only question asked of them: does their public feature list contain anything found NOWHERE else in the pool? If yes → it becomes *inspiration* for an original feature we design ourselves. If no → they're ignored entirely; the open field's version of every shared feature is what we use. A uniqueness-diff lane was dispatched Dec 22 to answer exactly that for HaleHound-CYD, SquatchWatch, NEMO, and POSEIDON (public docs/feature lists only).

# Merge Pool — every firmware we mine for the feature matrix
Started Dec 22, 2026. Rule: every pool member's EVERY feature enters the comparison matrix by name; when ≥2 implement the same feature, implementations are compared and the best is kept/merged. License column decides what we may do with the code: MERGE (open license, code reusable with attribution) vs REFERENCE (look at features/behavior, reimplement clean — code NOT copied).

## Original pool (from the Survival Summit reel + Konan's knowledge)
| Firmware | Repo | License | Status |
|---|---|---|---|
| Bruce | BruceDevices/firmware | AGPL-3.0 | MERGE |
| ESP32 Marauder | justcallmekoko/ESP32Marauder | MIT | MERGE |
| SquachWatch-CYD | skizzophrenic/SquachWatch-CYD | **GPL-3.0 — SETTLED Dec 22** (LICENSE in repo root; note spelling: SquachWatch, one "t") | **MERGE — promoted to full pool member** (same license class as GhostESP) |
| GhostESP (Revival) | GhostESP-Revival/GhostESP | GPL-3.0 | MERGE |
| HaleHound-CYD | JesseCHale/HaleHound-CYD | **listed as PROPRIETARY in the Cyber Controller credits file** | ⚠ REFERENCE ONLY until license verified in-repo — features enter the matrix, code does not get copied. (Correction to our earlier assumption that it was an open merge source.) |
| PortaPack Mayhem | (HackRF, not ESP32) | GPL | REFERENCE (patterns/UI only) |

## Added Dec 22 — second sweep (Konan's quick pass; deep verification lane running in parallel)
Found largely via the Cyber Controller / LxveFlasher firmware catalogs (a community flasher tracking 50+ ESP32 security firmwares — itself a useful map of the ecosystem) plus known community projects:
| Firmware | Author | Known for / why it's in | Status |
|---|---|---|---|
| ESP32-DIV | cifertech | MIT. CYD/S3 wireless Swiss-army; origin of the deauth-detector gadget line; NRF24 2.4 GHz spectrum work | ADD |
| M5Stick NEMO | n0xa | The M5Stick/Cardputer multitool (WiFi/BLE/IR/RF/BadUSB) — deep community favorite | ADD for feature-compare; ⚠ license is custom/non-standard (GitHub NOASSERTION) — code merge gated on reading its LICENSE (verification lane, Dec 22) |
| Evil-M5Project | 7h30th3r0n3 | MIT, M5 family WiFi/LoRa/sub-GHz lab firmware | ADD (verification lane confirming) |
| Flock-You | colonelpanichacks | MIT. Dedicated Flock/ALPR detector firmware — a deep cut, directly in our flagship category | ADD |
| OUI-Spy Unified Blue | colonelpanichacks | MIT. OUI-based device identification spy — fingerprinting implementation to compare against Marauder's Flock Sniff and our own | ADD |
| Sky-Spy | colonelpanichacks | Drone Remote ID detection firmware — compare its Remote ID implementation vs Bruce/GhostESP | ADD |
| Chasing Your Tail NG | ArgeliusLabs | The anti-surveillance classic ("is a device following you") rebuilt — direct prior art for our follower detection; study its method hard | ADD |
| ESP32 AirTag Scanner | MatthewKuKanich | Dedicated AirTag scanner (same author as CAN Commander) | ADD |
| Minigotchi V3 | dj1ch | The ESP32 "pwnagotchi friend" — deauth + Pwnagotchi communication/mood system; beloved community project | REFERENCE (verification lane: unique bit is the Pwngrid peer-detection protocol; Marauder already scans for Pwnagotchis) |
| ESP32 WiFi Penetration Tool | risinek | The classic ESP32 WiFi attack research firmware (PMKID etc.) — older but foundational implementations | ADD |
| POSEIDON | (Cardputer-Adv, S3) | Keyboard-first pentest multitool claiming 163 features — feature list alone is matrix fuel | ADD pending license/activity verification |
| ESP32 Bit Pirate | (S3) | Bus Pirate-style hardware hacking (UART/I2C/SPI/JTAG) — the comparison point for Bruce's Wire Tools | ADD |
| Hydra32 | (ESP32-Deauther line) | Deauther-family implementation | REFERENCE unless verification lane promotes it |

## Verification lane — RESULTS (returned Dec 22, 2026)
**ADD (verified):**
- **Evil-M5Project** (7h30th3r0n3/Evil-M5Project, MIT, ~3k stars, v2.0.0 Dec 21, 2026) — **the biggest find.** 110+ modules, 19 targets incl. CYD itself: Responder/NTLM sniffing, SMB explorer, Karma, WEP/WPA3, **CSI Radar + CSI-Beacon**, wardriving master/slave rigs (spare ESP32s as channel-hopping slaves), dual-band 5 GHz via C5 slaves, FindMy advertiser, EvilChatMesh LoRa chat, offline-map wardriving. ⚠ Nuance for our originals: CSI exists here as a module — our CSI differentiator is the *product integration* (baseline + sentry + guided flows), not CSI's mere existence.
- **ESP32-DIV** (cifertech, MIT, ~3–4k stars, v1.7.2) — confirmed ADD; has an official CYD build in its web flasher; best NRF24 128-channel spectrum + PCAP-to-SD packet monitor in the field.
- **Minino** (ElectronicCats, AGPL-3.0, ESP32-C6 board) — ADD: **the only 802.15.4 Zigbee/Thread source anywhere** + live Wireshark-over-serial pattern. Directly feeds the parked Thread/Zigbee item.
- **ESP32 Dual Band Wardriver** (justcallmekoko — Marauder's own author; ESP32-C5) — ADD: true dual-band wardriving + **Node/Core clustering** (multiple C5 nodes, one Core aggregates) — prior art overlapping our mesh original; license to confirm in-repo.
- **Wardriver rev3** (Joseph Hewitt) — ADD: the dedicated dual-ESP32 wardriving specialist; license to confirm in-repo.
- **Marauder CYD port** (Fr4nkFletcher, MIT) — ADD as CYD implementation reference (panel variants/touch); note upstream Marauder now ships official CYD + C5 builds itself (v1.12.1).
- **risinek WiFi Penetration Tool** — confirmed ADD as component source (cleanest PMKID/handshake components; stale IDF 4.1 toolchain, mine components only).

**REFERENCE only (verified):** Spacehuhn Deauther (ESP8266 — genre ancestor, lineage already in Marauder) · Spacehuhn WiFiDuck (pattern only) · Evil Crow RF (dual-CC1101 notes; hardware-specific) · Evil Portal (bigbrodude6119 — the **portal template library** is the asset) · Flipper devboard firmwares (BlackMagic debug pattern) · Minigotchi (Pwngrid peer detection) · M5Gotchi (Auto-Mode handshake capture worth comparing).

**SKIP (verified):** CapibaraZero (maintainer archived it Aug 2025: "SWITCH TO BRUCE FW") · ESP32-BlueJammer (closed source, bins only — nothing to merge) · WiFi Nugget (derivative repackaging).

**Still open:** HaleHound-CYD and SquatchWatch licenses were NOT settled by this lane — both stay flagged until read in-repo. POSEIDON + M5PORKCHOP spotted in the Cyber Controller catalog, repos/licenses unverified — POSEIDON stays provisional.

## Uniqueness diff — RESULTS (Dec 22, 2026; public docs only, per Joshua's proprietary rule)
- **HaleHound-CYD — license SETTLED: PROPRIETARY** (custom LICENSE © 2026 Jesse C. Hale; source unpublished; flashing/running your own unit allowed, everything else prohibited). Features-only forever. **Uniques found nowhere else in the pool (inspiration only):** KARR (passive BLE car-alarm fingerprint + exploitability verdict, transmits nothing), BLE GATT honeypot clone (clone a target device, capture what victims write to it), SkeletonKey GATT fuzzing, Drone Remote-ID *spoofing/transmission* (pool is detection-only), Jam Detect (sub-GHz carrier + broadband 2.4 GHz jam monitors), VALHALLA posture gate (firmware-level gate on offensive modules). Everything else it has, the open pool has.
- **SquachWatch-CYD — license SETTLED: GPL-3.0, fully open** → promoted to MERGE above. Its uniques are therefore mergeable, not just inspirational: **Duress PIN** (second PIN silently wipes sensitive data, reboots dark), **RING IT** (commands a found tracker to play its own sound), **recorder/speaker detection** (Plaud AI recorders, Sonos/HomePod — "what in here is recording?"), **LoRaWAN operator identification** (NetID registry attribution), **HACKER detection** (detects Flipper Zero / Pwnagotchi / Pineapple / other pentest gear as an alert category), RSSI-ping breathing-rate vitals (experimental), SNEAK calibration game, NEWSROOM mode + retro-OS alert skins, UPDATE SQUAD (fleet-propagated OTA), SquachMesh.
- **NEMO — exactly ONE strong unique:** BadUSB Hunter (USB-C OTG host vetting of unknown peripherals/cables before they touch a computer; S3-class boards only) + one borderline (BLE spam-flood Hunter). Everything else duplicated by the pool. Per Joshua's rule: noted for inspiration, otherwise ignored.
- **POSEIDON — license UNPERFECTED** (README claims MIT, no LICENSE file confirmed in-repo → stays restricted-tier until that changes). Uniques: SATCOM Tracker (offline TLE satellite pass computation), on-device NTLMv2 hash cracker, WiFi Dead Drop (hosted anonymous message board), printer discovery + raw print jobs, full Meshtastic client suite, RL-learned channel picker for its gotchi mode. Its LAN-attack suite is mostly ported from Evil-M5Project — already ours via the open pool.

## Format interop expectations (planned requirements, Dec 23, 2026)
The feature comparison matrix must record, per relevant feature, the interchange format users' existing tools expect — a merged feature whose files cannot leave the device is not parity (full requirement: parity directive in `SPEC-LOCKED.md`; evidence in `COMMUNITY-RESEARCH.md`):
- **Wardriving** (Marauder / Evil-M5Project / wardriver rigs above): exact **WigleWifi-1.6 CSV** (14 columns + metadata line), or WiGLE rejects the upload (LORA-Tunnel EXPORTS.md; PINGEQUA wardriving guide).
- **Handshake/PMKID capture** (Marauder, risinek components above): standard **pcap (LINKTYPE_IEEE802_11)** accepted by hcxtools, feeding **hashcat mode 22000** via hcxpcapngtool (hashcat wiki, "Cracking WPA/WPA2").
- **Sub-GHz** (CC1101 features across the pool): Flipper **`.sub`** RAW import/export, the de-facto interchange format third-party analysis tools accept (Flipper docs, "Reading RAW signals"; Kaiju `.sub` uploads).

## Added Dec 24, 2026 — adoption pulls (Joshua's Dec 24 adoption order; briefs: ADOPTION-BRIEFS-2026-12-24.md)
All 15 Dec-24 Instagram AI-collection items adopted. Sources cloned (read-only, text inspection only) into `~/workspace/esp32-firmware-project/sources/`:

| Source | Repo | Local path | HEAD | License | Status |
|---|---|---|---|---|---|
| NoModem | github.com/jonathanmuller/NoModem | sources/NoModem | 9d2c0de44b8a285ef93622aacff0a7deec94aa25 | AGPL-3.0 (bundled srsRAN AGPL-3.0, esp-sdr GPL-3.0-or-later) | MERGE — basis of M442 (receive-only cell_scan scope) |
| Rayhunter | github.com/EFForg/rayhunter | sources/rayhunter | e9332b3c7af56e3787980f30c90308c213a3657e | GPL-3.0 | REFERENCE — detection model only for M625 (Qualcomm diag hardware, Rust; not mergeable ESP32 code) |
| Tactical Radar System (ESP32-P4) | github.com/Stevee87/Tactical-Radar-System-ESP32-P4-elcrow-Display | sources/Tactical-Radar-System-ESP32-P4-elcrow-Display | 146cba3b95eb7d3ee5c6f592be8affe4841f194a | MIT | MERGE — @sudo_solder's LiDAR handheld (the unnamed Dec 3 reel repo, found); M628 |
| LiDAR+Radar combination (Raspberry/uConsole receiver) | github.com/Stevee87/Lidar-Radar-combination-Raspberry | sources/Lidar-Radar-combination-Raspberry | 8efa9bc45da4e4c8034b108fb5e3016132bb3048 | MIT | MERGE — receiver side of the same LiDAR node design |
| Northworks multi-room surveillance (P4 display) | github.com/Stevee87/Northworks-sudo_solder-multi-room-surveillance-system-with-P4-Display | sources/Northworks-sudo_solder-multi-room-surveillance-system-with-P4-Display | ff84a251f35c0d6d8aac0fb488c5dfc344cd38d7 | MIT | MERGE — multi-room floorplan source for the M15 presentation upgrade |
| HLK-LD245X driver | github.com/Fiooodooor/HLK-LD245X | sources/HLK-LD245X | 3f721918b1564527aacf39fabe151423bf2a1353 | BSD-3-Clause | MERGE — LD2450 Arduino driver, full V1.03 protocol (M15 adapter) |
| OpenStick | github.com/OpenStick/OpenStick | sources/OpenStick | 4be50dbf89834b9bff49b4f364aa25ec9f1a36c1 | **No LICENSE file; README bars commercial use of images/derivatives** | REFERENCE / install-source — M626 node runs upstream images as-is; no code merged |
| openstick-installer | github.com/Basistiy/openstick-installer | sources/openstick-installer | a35576232b585ac7f3e0500d81359c105714d603 | MIT | MERGE (tooling) — current supported-stick list + backup/flash procedure for M626 |
| AdGuard Home | github.com/AdguardTeam/AdGuardHome | sources/AdGuardHome | ad5429a3aae024a4003c6717d28abf239b4c23bb | GPL-3.0 | Runs as an unmodified separate service on the M626 node (M627); not linked into firmware |
| OpenHaystack | github.com/seemoo-lab/openhaystack | sources/openhaystack | ea05dadb9e6e71075ef08afb5c2087302fbb7210 | AGPL-3.0 | MERGE — M87 origin implementation; M17 rotation-fingerprint source intel |
| TagTinker | github.com/i12bp8/TagTinker | sources/tagtinker | a906ed32ce025d9b350ec6e7f533d093be9be2b1 | GPL-3.0 | MERGE — M446 IR transport (upstream is IR-only; furrtek/PrecIR lineage) |

**Not pulled, with reasons:**
- **Flocku (709lab)** — NOT FOUND as a cloneable repo (7 searches, Dec 24, 2026; the reels gate the link behind comments and no repo under that name/handle is indexed yet). The M107/M141 upgrade is briefed from the commercial "FlockU Alert" product documentation + DeFlock's data model instead. **DeFlock data** = OpenStreetMap (ODbL), tags `man_made=surveillance` + `surveillance:type=ALPR`; acquisition via Overpass API per-state export or DeFlock's CDN region packs (deflock.org; FoggedLens renderer is MIT).
- **Nordic nRF Sniffer** — vendor firmware/docs, reference only (official URLs + versions in the brief); no repo, no binaries downloaded. nRF52840 Dongle (PCA10059, ~$10) is the M5/M99 adapter.
- **Hak5 WiFi Pineapple Pager** — PROPRIETARY: features-only per Joshua's rule, never code/design. Capability table (44 capabilities, 36 adoptable from the open pool, 8 with no open implementation → rows M629–M634) in the brief.
- **LD2450 protocol docs** — Hi-Link Serial Communication Protocol V1.03 + Instruction Manual V1.00 (URLs in the brief); the driver above implements the full command set.
