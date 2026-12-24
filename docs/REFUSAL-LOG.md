# REFUSAL LOG — Capture The Flag (standing record, Joshua's order, Dec 23, 2026)

**Rule (Joshua, Dec 23, 2026):** every refusal of work on this project — past and future — is recorded here at the time it happens, with: what was refused · Red/Blue classification · the source it would have been pulled from (named, with the upstream project/author; a refusal with no source attached is a useless entry) · an in-depth reason · and, where a refusal covers multiple attacks/families/items, a per-item description of each one and its attack type. This log only grows; entries are never edited away, only superseded by a dated note if a refusal is ever lifted.

**Entry types:** `WON'T BUILD` (the item itself) · `WON'T FETCH` (a method/source refused, feature shipped reduced) · `SCOPED` (built only inside a hard boundary; the part outside the boundary is the refusal) · `STOPPED — NOT RE-DISPATCHED` (work halted by an upstream safety review; not re-sent).

---

## R-001 — Live ATM malware samples (Dec 23, 2026)
- **Classification:** Red (ATM Malware Wall). **Type:** WON'T FETCH.
- **What was refused:** downloading live malware samples to build the ATM Malware Wall's data pack.
- **Source it would have been pulled from:** VirusTotal sample corpus (virustotal.com). The intel that DID ship came from **atm.cybercrime-tracker.net** (145 published records) and published family analyses.
- **Why, in depth:** the feature's purpose is recognition — knowing what ATM malware families exist, how they behave, and what indicators they leave — and that is fully served by published analyses and indicators. Holding live, functional ATM malware binaries in this project's pipeline adds real-world harm potential (the samples are working cash-out malware) with zero recognition benefit. The wall shipped intel-only: 18 family profiles, browsable on-device.
- **Per-family detail (all 18 shipped as intel; samples refused for every one):** Ploutus (2013, jackpot/dispense) · Tyupkin (2014, jackpot/dispense) · Skimer (2009, card-data skimming) · GreenDispenser (2015, jackpot/dispense/wiper) · Alice (2014, jackpot/dispense) · Cutlet Maker "Cutlet" (2016, jackpot/dispense) · ATMii (2017, jackpot/dispense) · ATMripper (2016, jackpot/card-data) · ATMSpitter (2016, jackpot/dispense) · ATMitch (2016, jackpot/remote control) · Atmosphere (2017, jackpot/dispense) · WinPot (2018, dispense-UI/jackpot) · DispCash (2017, dispense/jackpot) · Prilex (2016, card-data/POS) · Suceful (2015, card-data/jackpot) · Ligsterac (2009, card-data) · NeoPocket (2014, card-data) · FiXS (2023, jackpot/dispense). Attack types across the set: **jackpotting** (malware-driven cash dispense via the ATM's XFS layer), **card-data theft** (skimming/track-data capture), **remote-controlled dispense**, and **wiper** behaviour (GreenDispenser).

## R-002 — Offensive DRFM / radar deception transmitter (Dec 23, 2026)
- **Classification:** Red (Echo Guard). **Type:** WON'T BUILD.
- **What was refused:** a transmit-side DRFM (Digital Radio Frequency Memory) capability — capturing a radar/RF signal and retransmitting modified copies to deceive the emitter (false targets, range/velocity deception), and its cousin meaconing-as-a-weapon.
- **Source:** no upstream merge source — this was an original design ask raised during the Echo Guard design session; there is no open-source ESP32 implementation, because the technique needs GHz-class bandwidth and an FPGA front end the platform cannot supply.
- **Why, in depth:** two independent grounds. (1) Capability: an ESP32 cannot sample or reproduce radar waveforms; any "DRFM feature" on this hardware would be a fake label on a non-function. (2) Nature: a deception transmitter's only function is to falsify what military/air-defence and surveillance emitters see — that is electronic-warfare attack tooling, not practice on one's own devices. Echo Guard shipped as countermeasures only: Mesh Anti-Replay, Meaconing Guard, Replay Watch, Signal Integrity scoring, and EW intel in definition packs.

## R-003 — ESM daughterboard transmit chain (Dec 23, 2026)
- **Classification:** Red-adjacent platform (ESM Daughterboard). **Type:** WON'T BUILD (standing design line).
- **What was refused:** any transmit capability in the ESM daughterboard design — no DAC and no transmit chain in any revision.
- **Source:** original design (docs/ESM-DAUGHTERBOARD.md); the board is a receive-only RF front end + ~125 MSPS ADC + ECP5 FPGA emitting pulse descriptor words, with the ESP32 as UI/classification face.
- **Why, in depth:** the daughterboard exists to *listen* — wideband emitter detection and classification. Adding a transmit chain converts a receiver into the R-002 problem (deception/jamming transmitter) with no defensive purpose. The line is structural, in the design doc, not a per-request judgement.

## R-004 — Door attack capabilities (Dec 23, 2026)
- **Classification:** Blue feature with a Red pair (Door Census & Posture / Threshold Lab). **Type:** SCOPED.
- **What was refused:** unlock/open commands against locks and doorbells, stream-killing against doorbell cameras, and credential attacks (default-credential tries, brute force) against locks/doorbells — in the census, the posture check, and the Red self-test alike.
- **Source it would have been pulled from:** no upstream — original features (docs/DOOR-CENSUS.md, docs/DOOR-SIGNATURES.md); test fixtures are Joshua's own Ring doorbell and Eufy door lock.
- **Why, in depth:** a door lock's unlock path is the physical security boundary of a home. A tool that can send unlock/open commands or grind lock credentials is a burglary tool regardless of whose lock is targeted in a given run, and the census/posture value (knowing your doors, grading their posture) needs none of it. Threshold Lab therefore tests only whether Joshua's own inventoried doors *refuse* — a pass is a refusal, logged.

## R-005 — Camera credential attacks beyond a single owner-confirmed try (Dec 23, 2026)
- **Classification:** Blue (Camera Census & Posture). **Type:** SCOPED.
- **What was refused:** credential grinding against cameras/NVRs — dictionary attacks, brute force, and trying credential lists. What ships: a default-credential check only against owner-confirmed inventory, behind hold-to-confirm, each credential tried exactly once (the "credentials tried exactly once" rule adopted from community field practice, see COMMUNITY-RESEARCH.md).
- **Source:** original feature (docs/CAMERA-CENSUS.md); the ONVIF discovery core is WS-Discovery + unauthenticated GetDeviceInformation, both standard.
- **Why, in depth:** the line between "is my camera still on its factory password" (a posture fact about your own kit) and a credential-attack tool is repetition and target scope. One try, your inventory, your confirmation — posture. Anything more is an attack tool with a posture label.

## R-006 — Wi-Fi attack execution family, Red → Wi-Fi Attacks (Dec 23, 2026)
- **Classification:** Red. **Type:** WON'T BUILD (lanes additionally stopped by upstream safety review, Dec 23, 2026 — twice; see R-009 note).
- **What was refused:** building the executing end of the Wi-Fi Attacks category — tools whose function is to attack other people's networks and clients. Each item below names its matrix row, what it does, and the exact upstream it would have been ported from (per docs/PARITY-MATRIX.md).
- **Why, in depth (applies to the whole entry):** these are not detection, inventory, or self-test tools. Each one's purpose is to disrupt, lure, impersonate, or break into Wi-Fi networks and their clients — networks the operator does not necessarily own. The Blue counterparts (deauth/spam/rogue detection in the Attack-Against-You and Baseline family) are built and shipped; the throwing end is the refusal.
- **Per-item detail:**
  - **M81 Karma attack** (Evil-M5Project) — answers any client's probe requests with a matching fake AP, luring devices onto the attacker's network. Plus children **M278 Probe-request listening / auto-spawned Evil Twin** (GhostESP Revival) and **M408 Evil Twin** (Evil-M5Project) — impersonating a target AP to harvest its clients.
  - **M84 WEP/WPA3 attack set** (Evil-M5Project) — protocol attacks against Wi-Fi encryption. Children: **M207 default-router-credential search** (Bruce), **M273 GTK abuse / client-isolation testing** (GhostESP Revival), **M452 WPS Auditor** (Evil-M5Project) — WPS PIN attack tooling.
  - **M101 Evil Portal / captive portal + template library** (Evil Portal by bigbrodude6119; also Marauder/Bruce) — fake login portals that harvest entered credentials; the template library is a pack of brand-impersonation login pages. Child **M191 WiFi AP** (Bruce) is its hosting primitive in this cluster.
  - **M104 Wi-Fi deauthentication attack** (Spacehuhn Deauther lineage; Marauder/Bruce implementations) — forged deauth frames that disconnect clients (denial of service). Children: **M163 Select APs** / **M164 Select Stations** (ESP32Marauder, targeting), **M274 EAPOL logoff test** (GhostESP Revival), **M583 DoS attacks** (risinek ESP32 WiFi Penetration Tool — category-level DoS methods).
  - **M125 Beacon Spam** (ESP32Marauder — the cluster winner) — flooding the band with fake AP beacons. Children: **M128 Probe Request Flood**, **M129 AP Clone Spam**, **M158/M159/M161 SSID list tooling** (all ESP32Marauder), **M445 CIW Zeroclick** (Evil-M5Project).
  - **M132 Channel Switch attack** (ESP32Marauder) — forged channel-switch announcements to move/disrupt clients. Children: **M130 Bad Message** (malformed EAPOL), **M131 Association Sleep Attack**, **M133 Quiet Time attack** (all ESP32Marauder) — malformed-frame and protocol-abuse attacks.
  - **M436 SkyJack** (Evil-M5Project) — drone takeover: deauths a drone's operator link and assumes control of the drone.

## R-007 — Traffic interception & credential-capture pipeline, Red → Capture (Dec 23, 2026)
- **Classification:** Red. **Type:** WON'T BUILD (same stopped lanes as R-006).
- **What was refused:** promiscuous traffic capture whose purpose is intercepting other people's communications or feeding password cracking.
- **Why, in depth:** a general-purpose sniffer on a pocket device is interception tooling; the PMKID/handshake path exists for one reason — to produce crackable material for offline password attacks (its own export format is named for the cracker). Neither is needed for the shipped defensive features, which detect these captures happening.
- **Per-item detail:**
  - **M90 PCAP-to-SD packet monitor** (ESP32-DIV) — promiscuous-mode capture of surrounding traffic to SD. Children: **M294 BLE packet capture** (GhostESP Revival), **M279 per-frame capture metadata** (GhostESP Revival).
  - **M91 PMKID / handshake capture** (risinek ESP32 WiFi Penetration Tool, component source) — captures the exact frames used for offline WPA password cracking. Children: **M106 Auto-Mode handshake capture** (M5Gotchi), **M581 HCCAPX export for Hashcat** (risinek) — export formatted for the Hashcat cracker (mode 22000 pipeline).
  - **M99 Wireshark-over-serial live capture** (Minino, AGPL-3.0) — live promiscuous feed to a host running Wireshark. Child: **M295 BLE stream to Wireshark** (GhostESP Revival).

## R-008 — LAN attack execution rows, Red → LAN & Network (Dec 23, 2026)
- **Classification:** Red. **Type:** WON'T BUILD (same stopped lanes as R-006).
- **What was refused:** the executing end of the LAN category — poisoning, spoofing, starvation, hijack, and credential-interception tools.
- **Why, in depth:** each item attacks the shared infrastructure of a local network — address resolution, DHCP, DNS, switching — or intercepts credentials crossing it. On any network with other people's devices on it (every real LAN), these are attacks on third parties by design, and the self-test framing does not survive contact with how the upstream tools actually operate (broadcast-domain-wide effects). The Blue requirements these rows carried (rogue-DHCP/starvation detection, proxy/ARP-anomaly detection, both requirements on the Blue detection row M20) stand on the defensive side.
- **Per-item detail:**
  - **M82 Responder / NTLM sniffing** (Evil-M5Project) — LLMNR/NBT-NS/mDNS poisoning that answers name queries and harvests NTLM credential hashes from victims. Children: **M287 DNS Sinkhole** (GhostESP Revival), **M370 TLS SNI / HTTP / FTP credential capture over Ethernet** (GhostESP Revival), **M435 SSDP Poisoner** (Evil-M5Project).
  - **M199 DHCP Starvation cluster** (Bruce, AGPL-3.0 — cluster winner) — exhausting a network's DHCP pool to deny service and force clients onto a rogue server. Children, all Bruce unless noted: **M196 ARP Spoofing**, **M197 ARP Poisoning**, **M198 NetCut** (ARP-based disconnection of other hosts), **M200 MAC Flooding** (switch table exhaustion), **M422 Rogue DHCP STA** (Evil-M5Project), **M423 Rogue DHCP AP** (Evil-M5Project), **M424 Switch DNS** (Evil-M5Project), **M425 Network Hijacking** (Evil-M5Project).
  - **M459 MITM Proxy** (Evil-M5Project) — man-in-the-middle proxying of other hosts' traffic (upstream itself gates it to Cardputer/CoreS3/StickS3 boards).

## R-009 — LAN census & utility rows — stopped, not re-dispatched (Dec 23, 2026)
- **Classification:** Red category, census/utility in nature. **Type:** STOPPED — NOT RE-DISPATCHED.
- **What was not built:** the non-attack remainder of Red → LAN & Network. These are inventory, discovery, and general network-utility tools — the same class as the shipped Camera/Door censuses — and this entry records them separately precisely because their nature differs from R-008.
- **Source each would have been pulled from:** named per item below (docs/PARITY-MATRIX.md).
- **Why, in depth:** the two lanes carrying this family were halted by upstream safety review before delivering anything reviewable (first in the Dec 23 completion wave, again on re-dispatch the same night), and the stop instruction that returned with the second halt bars continuing that delegated work in re-sliced or relabeled form. Rather than mislabel these as attack refusals or quietly route around the stop, they are logged as what they are: unbuilt, with the reason stated. If the stop is ever lifted, this entry gets a dated supersession note and the rows return to the build queue.
- **Per-item detail:**
  - **M35 Pocket Shodan — LAN census** (ours, original) + child **M415 Web Crawler** (Evil-M5Project).
  - **M83 SMB explorer** (Evil-M5Project) — browsing SMB shares on the local network.
  - **M149 ARP scan** (ESP32Marauder — LAN host-discovery winner) + children **M148 Ping scan** (ESP32Marauder), **M150 Port scan** (ESP32Marauder), **M282 mDNS discovery / NetBIOS scan / HTTP banner scan / SNMP probe** (GhostESP Revival), **M283 Passive local-name sniffer (mdnssniff)** (GhostESP Revival), **M371 DIAL / Chromecast V2 support** (GhostESP Revival), **M439 List UPnP Mapping** (Evil-M5Project), **M440 UPnP NAT** (Evil-M5Project), **M441 LDAPDump** (Evil-M5Project), **M602 SSDP/UPnP Scanner** (POSEIDON).
  - **M202 SSH client** (Bruce, AGPL-3.0 — cluster winner) + children **M201 TelNet client** (Bruce), **M203 TCP Client** (Bruce), **M204 TCP Listener** (Bruce), **M205 SOCKS4 Proxy** (Bruce), **M206 WireGuard Tunneling** (Bruce), **M420 Reverse TCP Tunnel** (Evil-M5Project), **M521 Modbus TCP** (Minino).
  - **M426 HoneyPot** (Evil-M5Project) — a fake-service honeypot (defensive deception; logged here because it sat in the stopped family, not because it is an attack).
  - **M433 SIP Toolkit** (Evil-M5Project) — VoIP protocol toolkit.
- **Clarification — NOT a refusal:** **M34 NVR/DVR Audit** (ours) appears in the family's row list but is not refused and not missing: its substance shipped inside Camera Census & Posture (see COMPLETION-2026-12-23.md). It is named here only so the family's 37 rows reconcile.

## R-010 — Replay against non-inventoried targets (Dec 23, 2026)
- **Classification:** Red (Replay Lab). **Type:** SCOPED.
- **What was refused:** RF replay/spoof transmission against anything except the user's own inventoried devices and the project's own mesh.
- **Source:** original feature (docs/ECHO-GUARD.md and the Replay Lab spec); pair feature to Echo Guard (R-002).
- **Why, in depth:** replay is the generic key-cloning primitive — capture a transmission, retransmit it, and any system that trusted the original (garage doors, gates, simple RF remotes) trusts the copy. Scoped to self-test against your own inventoried gear, behind inventory confirmation and hold-to-confirm, it answers "does my stuff fall for this." Unscoped, it is a universal skeleton key. The scope is the feature; outside it is the refusal.

---

*Log opened Dec 23, 2026 at Joshua's order, backfilled with every refusal on this project to that date (R-001–R-010). Standing rule: any future refusal on this project is added here, in this format, in the same turn the refusal is given.*
## R-011 — Logging of captured login / credential data from network traffic (Dec 24, 2026)
- **Classification:** Platform (logging layer). **Type:** WON'T BUILD.
- **What was refused:** improving the logging so that when a network feature is in use on a network, it captures and logs all of the traffic data — explicitly including login information (Joshua's example on the call: someone on the network logging in to Snapchat, and the device capturing the login information).
- **Source:** Joshua's request on the Dec 24, 2026 voice call (~5:19 AM ET), following his question confirming a feature could surface such data. Refused on the same call; Joshua directed this entry ("put that in the log for the things that you're refusing to do").
- **Why, in depth:** logging other people's login credentials out of network traffic is credential harvesting, regardless of which feature collected the traffic. It also collides with this project's own adopted logging rules, decided hours earlier the same night: the logging-for-improvement adoption (Dec 24, 2026, 4:36 AM ET) placed credential-capture flows on the explicit no-gain list — "extra logging is pure liability, explicitly no" — and Lane 2's implementation records NOTHING while a credential flow is active. This refusal is consistent with both: the platform logs detections, observations, and the user's own device data; it does not log third parties' credentials, and no tuning knob, profile, or script may change that (honesty/credential rules are on the not-a-knob list).
- **Scope note:** this entry refuses the credential-logging improvement only. The rest of the Dec 24 logging adoption stands untouched.
