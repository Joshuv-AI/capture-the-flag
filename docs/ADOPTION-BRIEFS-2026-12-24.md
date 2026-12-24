# Adoption Briefs — Dec 24, 2026 (Instagram AI-collection refresh, all 15 items)

Joshua's decision (voice call, Dec 24, 2026, ~2:43 AM ET): **ALL 15 items
ADOPTED, nothing skipped.** Decisions recorded in `SPEC-LOCKED.md` (Dec 24,
2026 adoption record) and `repo/docs/PARITY-MATRIX.md` (Part L + row
amendments). Source code pooled under `sources/`; per-source records
(URL / path / HEAD / license) in `MERGE-POOL.md`.

**Adapter Assumed Rule (Joshua, Dec 24, 2026 — standing, in SPEC-LOCKED.md):**
adapters and add-on components are assumed acceptable; a needed component
under ~$20 is part of the build, named with its approximate price — never a
blocker, cut reason, or limitation. Every brief below follows it.

---

## Already-have items — merge-pool coverage verified (Dec 24, 2026)

- **TagTinker ESL (reel #7) → M446.** Pool coverage: M446's winner is
  Evil-M5Project (MIT — MERGE). TagTinker itself pulled into `sources/`
  (record in MERGE-POOL.md). Dec 24 change: the reel's **IR transport**
  added to M446's requirement list beside the 2.4 GHz transport; IR TX/RX
  adapter (~$2) already in `repo/docs/ADAPTERS.md`.
- **NRF24 jammer build (reel #12) → M244 NRF24 Jammer (winner), M222,
  M497; Blue pair M21 Jam Detect.** Pool coverage confirmed: ESP32-DIV
  (cifertech, MIT, verified ADD Dec 22, 2026 — best NRF24 spectrum work in
  the field) and Marauder cover this class. The reel's build is the
  incumbent pattern; nothing new to adopt.
- **Hotel Wi-Fi deauther (reel #15) → M104 Wi-Fi deauthentication attack;
  Blue pair M123 Deauth Sniff / M20.** Pool coverage confirmed (Marauder /
  Bruce / risinek components). Nothing new.
- **USB IR blaster (reel #8) → IR TX/RX parity + the ~$2 IR adapter row.**
  Staged sales reel, claims unverified, no source named — nothing to pull,
  nothing new to adopt. Recorded so it isn't re-chased.
- **Blind Spot detection core (reel #2) → M107.** Its firmware basis,
  **ESP32-DIV, verified in the merge pool** (MERGE-POOL.md, verification
  lane results Dec 22, 2026: cifertech, MIT, v1.7.2, official CYD build in
  its web flasher). The adopted upgrade is the car-mode alert screen —
  requirement recorded on M107; brief in the M107 section below.

---
## NoModem — cellular receive-only scan (M442)

**Matrix row:** M442
**Source:**
- Repo URL: https://github.com/jonathanmuller/NoModem
- Local path: `~/workspace/esp32-firmware-project/sources/NoModem`
- HEAD commit: `9d2c0de44b8a285ef93622aacff0a7deec94aa25` (read as plain text from `.git/refs/heads/main`; no git/build/execute was run inside the clone after the execution-risk flag on the clone output)
- License: GNU AGPL-3.0 — full text in `LICENSE` (GNU Affero General Public License, Version 3, 19 November 2007); README badge/licence section says AGPL-3.0, with bundled parts from srsRAN 4G (AGPL-3.0) and ESPARGOS esp-sdr (GPL-3.0-or-later, `components/common/esp_sdr`). Per-file SPDX headers apply. AGPL implication for CTF: use/change/share is allowed, credits must be kept, and source of anything built on it must be published, including network-only use.
- Framework / target: ESP-IDF 6.1.1 (README badge and lab setup), target ESP32-S3 (`idf.py set-target esp32s3`). Any ESP32-S3 with >=4 MB flash should work per README; tested on ESP32-S3-WROOM-1U board and a plain ESP32-S3-DevKitC-1.

**What the code actually does**

NoModem turns an ESP32-S3's 2.4 GHz Wi-Fi radio into a software-defined LTE radio — no modem chip, no SIM for the scanner path. It drives the radio directly for raw I/Q samples (based on ESPARGOS esp-sdr), and does LTE PHY (FFT, channel estimation, decoding, parts derived from srsRAN) plus MAC/RLC/PDCP/RRC/NAS in software on the S3's two 240 MHz cores / 512 KB internal RAM, with the radio task pinned to core 1 and 1 ms LTE subframe timing.

For CTF, only the receive-only scanner app is in scope:

- `apps/cell_scan/` — the default, receive-only firmware. No SIM in this firmware (`no_sim`/`sim_none` stubs in `main/app_main.c`: "no SIM in this firmware"). No transmit: `apps/cell_scan/no_tx.cmake` is a post-link check that fails the build if any transmit entry points (`esp_sdr_dac_*`, `esp_sdr_tx_*`) are linked into the image.
- Scan flow (`main/app_main.c`, `main/scan.c`, `main/scan.h`, `main/pss.c`/`sss.c`/`sib1.c`, `main/nr.c`/`nr_scan.c`):
  - `scan [band | from-MHz to-MHz]` — sweeps the FDD ranges the S3 radio can reach, about 1840–2780 MHz: 1840–1880, 1930–2020, 2110–2200, 2350–2360, 2620–2690 MHz in `all_ranges`. `scan` alone covers all reachable bands (~7 min, ~14 min before crystal calibration); `scan 1` is one band (~1.5 min, ~3 min uncalibrated). Any key stops a scan early and prints cells found so far.
  - Per raster point (100 kHz steps) it searches for PSS/SSS sync signals, identifies the cell, decodes MIB then SIB1 where signal/memory allow. Result table per cell: frequency (MHz), band, PCI, FDD/TDD type, channel width, antenna ports, relative signal (dB), SNR (dB), and — from SIB1, mainly on 10 MHz / 2-port cells — PLMN list, TAC, cell ID, barred flag. Machine-readable JSON line per cell is also emitted (fields: `mhz, band, pci, duplex, cp, signal_db, snr_db, prb, ports, offset_hz, xtal_ppb, plmn, tac, cell_id, barred`).
  - Bands: scanner proven on LTE bands 1, 3 (downlink above 1840 MHz only) and 7; bands 2, 23, 25, 30, 65 in reach but untried; TDD bands 33–41 are named but not read further; bands below ~1000 MHz and at/above 3400 MHz are out of the radio's reach. Operator/area details only from 10 MHz cells with 2 ports; weak cells may appear without SIB1 details; 15/20 MHz SIB details and TDD are listed upstream as not-yet/help-wanted — do not claim them.
  - 5G NR in the scanner only (`nr [band | MHz]`): finds NR cells and reads MIB on n1 (tested); also searches n3 (part), n7, n25, n30, n34, n38–n41, n66, n70. n78 and n28 are out of reach. Upstream marks this "new, little tested."
  - `lock <MHz> [PCI]` — lock mode: a live signal meter, about one line per second for the strongest (or specified-PCI) cell at that frequency: PCI, relative signal dB with bar graph, SNR dB, frequency offset Hz. Any key stops it. This is the antenna-placement / watch-a-cell mode.
  - `selftest` — built-in synthetic-cell check (README example: "30 cells, 0 wrong; noise only: 0 phantoms of 10"), usable anywhere with no network; `diag <MHz>` — verbose single-raster-point scan; `xtal [set <ppb> | clear]` — view/set/clear the stored crystal correction.
  - Crystal calibration is part of the scan: the board's crystal is a few ppm off, too much for LTE, so after a scan it re-measures the offset on the strongest cell (via CRS, precise path in `scan_xtal_measure`) and stores the ppb value in NVS (`components/common/board_xtal`). Later scans use the stored value and search a narrower offset (+-15 kHz example), roughly halving scan time.
- The rest of NoModem (NOT adopted for M442's receive-only scope): `apps/lte_sockets` (full LTE UE attach with SoftSIM, IP/DNS/UDP/TCP), `apps/mhz20` (experimental 20 MHz attach console), and `apps/cell_tower` (an S3 acting as a small LTE test cell) all transmit on licensed frequencies and are lab-only upstream. CTF's M442 basis is the scanner; the transmit apps stay out of the CTF build.

**What's reusable as-is (ADOPT DON'T REWRITE)**

- The whole `apps/cell_scan` app as the M442 scanner firmware, unmodified in behaviour: `scan.c`/`pss.c`/`sss.c`/`sib1.c`/`nr_scan.c` search-and-decode pipeline, `struct cell` / `sib1_info` result model in `scan.h`, and the console command set (`scan`, `nr`, `lock`, `xtal`, `selftest`, `diag`, `gain`, `ppb`, `heap`).
- `components/common/esp_sdr` radio driver (raw I/Q receive path), `components/common/lte_phy` + the 10 MHz PHY pieces the scanner links, `components/common/board_xtal` (crystal correction persisted in NVS), `components/common/sdr_os` + `apps/lab_shell.c/.h` console glue.
- The `no_tx.cmake` receive-only guarantee — adopt it verbatim as CTF's proof that the M442 build cannot transmit.
- The JSON cell output format as the inter-board data contract (see adapter work below) — it already carries every field a CTF tile needs.
- Upstream self-test (`selftest`, `tests/candidates_test.c`) as the bench check: "0 wrong" means the board is fine and an empty scan is a coverage fact, not a fault.

**Adapter work CTF needs**

- Companion-board link: run NoModem `cell_scan` on the ESP32-S3 companion board and bridge it to board #1 (CYD) over UART (the scanner already speaks a text console on native USB or, with `CONSOLE_UART=1`, UART0 at 115200 baud — reuse that console, do not add a new protocol). CTF side: a small parser for the scan table / JSON lines into CTF's cell record, plus pass-through commands for `scan [band]`, `lock <MHz>`, `nr`, `selftest`, `xtal`.
- CTF UI mapping (weight rule, <=3 taps): one Cellular tile/entry point that shows the scan result list (band, PCI, PLMN, TAC, cell ID, signal/SNR bars), a Lock screen rendering the once-per-second `lock` lines as a live meter, and a status line for crystal calibration (not measured / stored ppb). Redact-before-share reminder in the UI, mirroring upstream's privacy note: a scan reveals location via cell ID + TAC + operator, so CTF export/share of scan results should hide those fields by default.
- Feed the Blue side: hand each scanned cell record (frequency, band, PCI, PLMN, TAC, cell ID, SIB1 completeness, signal/SNR, first-seen time) to the Rayhunter-derived detection model below — NoModem supplies the broadcast observables (notably MIB/SIB1 and whether SIB1 details were present/weak/missing) that the Incomplete-SIB-style check and tower-baseline/diagnostic views consume.
- Keep the AGPL boundary clean: keep NoModem source attribution and publish CTF source for the combined work as AGPL requires; keep `private/`-style secrets discipline (NoModem's `private/` holds lab SIM keys — CTF's scanner build needs none of it, so ship the scanner with no `private/` content).
- Explicitly exclude, by build configuration, the transmitting apps (`lte_sockets`, `mhz20`, `cell_tower`) from the M442 firmware image, and keep the `no_tx` link check in the CTF build so the exclusion is proven, not asserted.

**Hardware fit (Adapter Assumed Rule)**

- Runs on an ESP32-S3 companion/add-on board (~$5–$15 for an ESP32-S3-DevKitC-1 / WROOM-1U dev board) wired to board #1 (CYD ESP32-2432S028, classic ESP32) as a paired companion — that S3 board is part of the M442 build, per the Dec 24 adoption ("NoModem ESP32-S3 basis").
- Needs a wide-band flat antenna on a WROOM-1U (antenna-connector) variant (~$5–$10) for best scan yield; a built-in-antenna S3 board works with reduced reception.
- Needs a USB cable for flashing/console during bench setup (~$5, normally already on hand). No SIM, no modem module, no other RF hardware for the scanner.

## Rayhunter — cellular Blue detection model (M442 pair)

**Matrix row:** M442 (Blue pair to the NoModem scanner above)
**Source:**
- Repo URL: https://github.com/EFForg/rayhunter (the URL given in the task resolved and cloned directly; no fallback search was needed)
- Local path: `~/workspace/esp32-firmware-project/sources/rayhunter`
- HEAD commit: `e9332b3c7af56e3787980f30c90308c213a3657e` (read as plain text from `.git/refs/heads/main`; no git/build/execute was run inside the clone after the execution-risk flag on the clone output)
- License: GNU GPL-3.0 — full text in `LICENSE` (GNU General Public License, Version 3, 29 June 2007).

**What the code actually does**

Rayhunter (EFF) detects IMSI catchers / cell-site simulators / stingrays. It is a Rust workspace (`lib/`, `daemon/`, `check/`, `installer/`, `rootshell/`, `telcom-parser/`) that sits on a cellular modem's Qualcomm diagnostic (diag) interface: in practice a cheap mobile hotspot — originally and primarily the Orbic RC400L — where the modem exposes `/dev/diag`. Per `doc/supported-devices.md`, theoretically any device with a Qualcomm modem exposing `/dev/diag` may work; recommended devices are the Orbic RC400L (Americas) and TP-Link M7350, with Wingtech CT2MHS01, T-Mobile TMOHS1, TP-Link M7310/M7200, PinePhone/PinePhone Pro, FY UZ801 and Moxee hotspot listed as functional.

Mechanics: `lib/src/diag/` + `diag_device.rs` read the modem's diag log stream, `lib/src/gsmtap/` parses the captured signalling into GSMTAP, recordings are stored/analysed as PCAP/QMDL (`pcap.rs`, `qmdl.rs`), and `lib/src/analysis/` runs a set of independent analyzers over the signalling events (NAS, RRC, SIB broadcasts, connection release/redirect), raising graded warnings designed to minimise false positives. A daemon provides the recording/web UI.

Detection model — the analyzers in `doc/heuristics.md`, mirrored one-to-one in `lib/src/analysis/`:

1. **IMSI Requested (v3)** (`imsi_requested.rs`) — flags the suspicious chain: device connects to a new tower -> tower sends an IMSI/IMEI Identity Request -> authentication does NOT happen -> tower disconnects the device. Also flags identity requested after authentication, identity requested without the device connecting, and identity requested with no authentication shortly after. Deliberately chain-based, not "any IMSI seen," to cut false positives (known residual false positive: aircraft landing after long disconnection).
2. **Connection Release / Redirected Carrier 2G Downgrade** (`connection_redirect_downgrade.rs`) — a base station releases the connection and redirects the device to a 2G base station, a classic catcher downgrade-to-intercept move.
3. **LTE SIB6/7 Downgrade (v2)** (`priority_2g_downgrade.rs`) — the LTE cell broadcasts SIB6/SIB7 advertising 2G/3G frequencies at higher reselection priority than its 4G neighbours, exploiting unauthenticated SIB broadcasts to force a downgrade. (A well-behaved tower prioritises 4G neighbours above 2G/3G.)
4. **Null Cipher** (`null_cipher.rs`) — the cell proposes EEA0 (null cipher) at the RRC layer, i.e. no encryption on the device<->base-station link; legitimate use is essentially lab/emergency-only, catchers use it to avoid needing valid keys.
5. **NAS Null Cipher** (`nas_null_cipher.rs`) — same EEA0 test at the NAS layer in the security mode command after authentication.
6. **Incomplete SIB** (`incomplete_sib.rs`) — SIB1 does not schedule a complete SIB chain (a legitimate SIB1 normally schedules at least ~2 further SIBs such as SIB3/4/5; fake base stations often send only SIB1 + one more). Weak alone, strong combined with e.g. IMSI Requested.
7. **No NAS Messages** (`no_nas_messages.rs`, disabled by default, experimental) — >=5 minutes of diag traffic with zero NAS messages suggests a missing/deactivated/mis-seated SIM rather than an attack; most other heuristics depend on SIM/core signalling.
8. **Diagnostic Information** (`diagnostic.rs`) — informational connect/disconnect-per-tower events for analysing suspicious captures; plus a **Test Analyzer** (`test_analyzer.rs`, disabled by default) that alerts on every new tower's SIB1 to prove the install works.

**This is a REFERENCE / model only, not mergeable ESP32 code.** Rayhunter's input is a Qualcomm modem's diag stream from a device that has actually attached with a SIM — it observes the network talking *to that modem* (identity requests, security mode, releases). NoModem's scanner is the opposite vantage point: receive-only broadcast observation with no SIM and no attach. The Rust codebase, its diag/GSMTAP/QMDL plumbing, and its hotspot daemon do not port to the ESP32; what transfers is the detection logic, the event definitions, the severity/false-positive discipline, and the analyzer-per-file structure.

**What's reusable as-is (ADOPT DON'T REWRITE)**

- The heuristic definitions and thresholds in `doc/heuristics.md` — adopt them as the specification for CTF's Blue cellular checks, verbatim in meaning: the IMSI-requested event chain (not single events), the SIB6/7 priority comparison, EEA0-at-RRC and EEA0-at-NAS as separate checks, and the Incomplete-SIB ">=2 additional SIBs scheduled" completeness test.
- The analyzer taxonomy and naming (`lib/src/analysis/` file-per-analyzer) as CTF's Blue check list, including which checks are on by default, which are experimental/off (No NAS Messages, Test Analyzer), and the diagnostic/test modes for bench validation.
- The false-positive discipline as requirements: chain-based alerting, graded/informational vs warning severities, and the documented known-false-positive cases (aircraft landing, lab/emergency null cipher, misconfigured towers) written into CTF's alert copy so a single odd event never presents as a confirmed catcher.
- The event vocabulary for tower records: SIB1-seen = new tower (Test Analyzer definition), PLMN/tower identity tracking (`lib/src/plmn.rs`), connect/disconnect diagnostic timeline.

**Adapter work CTF needs**

- Re-express each analyzer over the observables CTF actually has. From the NoModem scanner (broadcast-only, no SIM, no attach): Incomplete-SIB applies directly (SIB1 is decoded; whether further SIB scheduling/details were present is observable, including the weak/no-SIB1 case); SIB6/7-downgrade applies if/when the S3 companion decodes SIB6/7 reselection priorities — until then it is a specified-but-unfed check, shown as such in the UI, not silently dropped; tower-baseline checks apply (new/unknown PCI+PLMN+TAC+cell-ID appearing, known tower changing band/width/signal character). IMSI-Requested, Connection-Release/Redirect, and both Null-Cipher checks require an attached device's signalling, so in CTF they are fed by the optional Rayhunter-hardware lane below, not by the scanner.
- Optional Rayhunter lane as a paired device: keep an unmodified Rayhunter install on its own hotspot hardware as the attached-vantage sensor, and have CTF ingest its results (recording/report level — tower events and analyzer warnings) for display alongside scanner results. CTF does not reimplement the diag capture; it consumes the pair device's output.
- A shared tower/event record in CTF that both lanes write into (source tag: `scanner` vs `rayhunter-pair`), one Blue Cellular screen listing towers with per-check status (flagged / clear / no data from this lane), and alerts that name the heuristic and its evidence chain, Rayhunter-style.
- License handling: Rayhunter is GPL-3.0 — CTF adopting its heuristic specifications/design is fine; any copied Rust code or text must keep GPL attribution. The default CTF path copies no Rayhunter code (spec-level adoption + output ingestion only).

**Hardware fit (Adapter Assumed Rule)**

- The scanner lane needs no Rayhunter hardware at all — it runs on the ESP32-S3 companion/add-on board (~$5–$15) in the NoModem section above.
- The attached-vantage lane runs on a Rayhunter-supported hotspot add-on, e.g. an Orbic RC400L (~$20–$40 used) or another `/dev/diag` Qualcomm device from the supported list, carried as a paired device next to CTF — that hotspot is part of the M442 pair build, per the Dec 24 adoption ("Rayhunter Blue pair").
- Needs a USB cable / hotspot charger (~$5) for the pair device. No other RF hardware.

---

# Radar / LiDAR implementation brief — Capture The Flag (Dec 24, 2026 adoption order)

Sources cloned (text-read only, nothing built/run) into `~/workspace/esp32-firmware-project/sources/`.
All clones are `--depth 1`; HEAD commits and licenses verified from the local clones on Dec 24, 2026.

---

## LiDAR handheld mapper (@sudo_solder) — M79 restored scope

### Found: yes — GitHub account is `Stevee87` ("Stevee87 (Sudo_solder)")

Search trail:
- Web search "sudo_solder GitHub LiDAR handheld mapper" and "github sudo_solder ESP32 LiDAR portable" surfaced the Dec 3, 2026 Instagram reel (5 Reasons My Surveillance System is different — real-time motion tracking, works in darkness, small-target/dog tracking, LiDAR, multitouch pan/zoom, independent Wi-Fi, "open source on my GitHub") and the creator's GitHub profile: https://github.com/Stevee87
- Handles `sudo_solder` / `sudo-solder` / `sudosolder` do not exist as GitHub usernames; the account is **Stevee87**, self-credited "Built by @sudo_solder" in the repo READMEs.
- The Dec 10, 2026 follow-up reel names his top-3 repos: #3 "Uconsole Radar" (~170★), #2 "LiDAR + Radar P4" (~276★), #1 "Arduino Radar" (~762★). Current star counts at pull time: 187 / 335 / 865 respectively.
- The Dec 3 reel device (handheld, on-device multitouch screen, LiDAR + radar fusion) matches repo #2, the ESP32-P4 build. That is the primary pull; the uConsole variant is the same sensor node with a Linux receiver and was pulled as the second LiDAR reference.

### Clone records

| Repo | URL | Local path | HEAD | License |
|---|---|---|---|---|
| Tactical-Radar-System-ESP32-P4-elcrow-Display (PRIMARY — the Dec 3 reel build) | https://github.com/Stevee87/Tactical-Radar-System-ESP32-P4-elcrow-Display | `sources/Tactical-Radar-System-ESP32-P4-elcrow-Display` | `146cba3b95eb7d3ee5c6f592be8affe4841f194a` (2026-11-10) | MIT (Copyright (c) 2026 Stevi (sudo_solder)) |
| Lidar-Radar-combination-Raspberry (same node → ClockworkPi uConsole / any Linux receiver) | https://github.com/Stevee87/Lidar-Radar-combination-Raspberry | `sources/Lidar-Radar-combination-Raspberry` | `8efa9bc45da4e4c8034b108fb5e3016132bb3048` (2026-07-27) | MIT (Copyright (c) 2026 Stevi (@sudo_solder)) |
| Northworks-sudo_solder-multi-room-surveillance-system-with-P4-Display (multi-room floorplan build, §2 below) | https://github.com/Stevee87/Northworks-sudo_solder-multi-room-surveillance-system-with-P4-Display | `sources/Northworks-sudo_solder-multi-room-surveillance-system-with-P4-Display` | `ff84a251f35c0d6d8aac0fb488c5dfc344cd38d7` (2026-10-28) | MIT (Copyright (c) 2026 northworks and sudo_solder) |

### What sensor it uses

- **LiDAR: FHL-LD19** (LDROBOT LD19 / D300 kit, sold by youyeetoo as FHL-LD19) — 360° 2D DTOF spinning LiDAR, up to 12 m, ~10 Hz scan (5–13 Hz configurable), 8,000 samples/s, UART **230400 baud**, TX-only in practice (frame header `0x54`, verlen `0x2C`, 12 points per packet in the sender sketch). 5 V powered, 54×46×35 mm, <50 g.
- **Radar (fusion partner, not the LiDAR): Ai-Thinker RD-03D** 24 GHz mmWave, UART 256000 baud, **requires stable 5 V** (unreliable at 3.3 V), up to 3 moving targets, ~8 m / ±60° datasheet (real-world less). Doppler/FMCW: stationary targets are invisible.
- Sensor node MCU: ESP32-S3 (Heemol N16R8 DevKitC-1 in the P4 build; 16 MB flash / 8 MB PSRAM recommended in the uConsole build). Extras in the P4 build: LSM6DSOX IMU (yaw/pitch/roll over I2C), SSD1306 OLED local status, LiPo 3.7 V → TP4056 USB-C charger → MT3608 boost to the 5 V rail.
- Display node (P4 build): Elecrow CrowPanel Advance 5" ESP32-P4, 800×480 IPS (ST7262), GT911 capacitive multitouch.
- Price as found: FHL-LD19 needs the LD19 add-on (~$46 bare module / ~$70–72 kit with USB adapter on Amazon, checked Dec 23, 2026; some retail kits $141–158). Note LD19 is being superseded by the STL-19P / D500 kit (same form factor) — pin/protocol compatibility to confirm at bench if substituting. Price recorded as part of the build. Per the Dec 24, 2026 (2:52 AM ET) amendment to the Adapter Assumed Rule there is **no price limit on add-ons** — the ~$20 figure was an assumption of cheapness, never a cap — so this price needs no flag and is not a blocker in any sense.

### What the firmware does

Two-node split, identical in both repos:

1. **Sender (ESP32-S3, `lidar_radar_oled.ino` / `lidar_radar.ino`)**
   - Hosts its own Wi-Fi AP (SSID `RadarSystem`, no internet/router needed — the "independent Wi-Fi" from the reel) and streams to a fixed client IP (192.168.4.2).
   - Parses LD19 frames on UART2 (GPIO15 RX / GPIO16 TX-unused, 230400) and RD-03D frames on UART1 (GPIO4 RX / GPIO5 TX, 256000; in the OLED variant radar TX moved to GPIO2 to free GPIO5 for I2C).
   - Non-blocking RD-03D configuration: sends enable-config (`FF`) + multi-target tracking (`0x90`) command frames on boot and re-sends every 60 s.
   - Repackages both streams as compact **binary UDP** (no JSON): LiDAR on port **5005** — 12 LD19 sub-packets batched per send, per point `int16 angle (0.01°) LE + uint16 distance_mm LE + uint8 intensity`; Radar on port **5006** — `uint8 count (0–3)` + per target `int16 x_mm, y_mm, speed_mm_s LE`; IMU on port **5007** (P4 build only) — 3× `float` yaw/pitch/roll LE.
   - Radar frame validation: header `AA FF 03 00`, tail `55 CC`, 30-byte frame, targets dropped if all-zero or distance outside 100 mm–8 m.
2. **Display / receiver**
   - P4 build (`software v.2/radar_display/radar_display.ino`, LVGL 8.x + ESP32_Display_Panel): full-screen radar scope, persistent accumulated LiDAR point cloud (green), 120° radar cone with sweep, red pulsing targets, proximity sonar ping (600 Hz far → 1600 Hz near, interval 1200 ms → 60 ms), FM-synth boot sound, view toggle ALL / RADAR / LIDAR, Hector-SLAM-style scan-matching "SLAM mode" toggle, IMU gyro widget.
   - **Multitouch (the reel's pan/zoom):** pinch zoom (2/4/8/16 m steps) via `view_gestures.h`, on-screen ↑/↓ zoom buttons, CW/CCW map rotation, H re-center pan, M mute, volume slider.
   - uConsole build (`receiver/uconsole_receiver.py`, Python/Pygame): same UDP protocol, accumulated point cloud, distance rings, arrow-key zoom, NumPy-synthesized sonar, diagnostic HUD (packet rates, error counts). `ANGLE_OFFSET_DEG` (currently 90) calibrates LiDAR zero-angle vs screen-up.
3. Known limitations stated upstream: RD-03D loses stationary/tangential targets (its own internal tracking, not firmware), no persistent target IDs across drops, occasional reboots under SLAM load on the P4 build.

### What's reusable for CTF

- **LD19 UART parser** (header/verlen framing, angle/distance/intensity decode) — drop-in for an ESP32 UART adapter; MIT.
- **The binary UDP sensor-stream protocol** (ports 5005/5006/5007 layouts above) — a ready-made, low-overhead wire format for a CTF companion/sensor node streaming to the main CYD device; keep the batching (12 sub-packets) to avoid SoftAP congestion.
- **Accumulated point-cloud rendering model** — keep last full rotation so the room outline persists between packets; distance rings + zoom-step model (2/4/8/16 m) maps directly onto CTF's radar screen.
- **Gesture/view layer concepts** — pinch zoom, rotate, re-center, view-mode cycling (ALL/RADAR/LIDAR) from `view_gestures.h` / display sketch; adapt the interaction model, not the LVGL-8/Elecrow BSP code (CTF board #1 is the CYD ESP32-2432S028, ST7789 default).
- **Proximity sonar audio mapping** (frequency + interval + volume vs nearest-target distance) — small, self-contained, reusable as CTF's radar alert feedback.
- **RD-03D config sequence** (enable + multi-target frames, periodic re-apply, never blocking the loop) — reusable for any RD-03D use and structurally identical to the LD2450 command-session pattern in §2.
- **Power recipe** — LiPo + TP4056 + MT3608 5 V rail is the proven way to feed the 5 V sensors from a battery handheld.

### CTF adapter work needed

- Needs the FHL-LD19 LiDAR add-on (~$46 module / ~$70–72 kit, see price note above) on a **free UART at 230400 baud** on the sensor side; LD19 is TX-only, so only one RX pin is consumed (TX pin can stay unconnected).
- Needs a **5 V rail** for the LD19 (and RD-03D if fused) — CYD USB 5 V or a boost add-on (~$2–3 MT3608 board); do not power from 3.3 V.
- Board #1 (CYD) has no PSRAM and a smaller screen than the P4 build: port the parser + point-cloud model, not the P4 display firmware. The natural CTF shape is upstream's own split — an ESP32-S3 companion/sensor node (LD19 + radar + IMU) streaming the binary UDP protocol to the CYD as display — which fits CTF's adapter-first / CN1-companion pattern.
- Keep the upstream angle-offset calibration step (`ANGLE_OFFSET_DEG` equivalent) as a bench task: it depends on physical mounting orientation.
- SLAM mode is upstream-experimental (reboot issue noted by the author) — treat as a later-phase port, not part of the first adapter milestone. First milestone = live 360° point cloud + pan/zoom map on the CYD screen, darkness operation is inherent to LiDAR (no light needed).

---

## LD2450 radar adapter + multi-room floorplan (M15 upgrade)

### Module summary (Hi-Link HLK-LD2450)

- 24 GHz FMCW mmWave motion-target tracking module (1T2R microstrip antenna), tracks **up to 3 targets simultaneously** with per-target **x (mm), y (mm), speed (cm/s), and distance/resolution** — this is a positioning tracker, not just a presence sensor.
- Range **6 m**, azimuth ±60°, pitch ±35°. DC **5 V** supply, >200 mA capacity (avg ~120 mA); IO level 3.3 V. UART **256000 baud, 8N1** (fixed) + BLE. Reports at **10 frames/s**.
- Report frame: header `AA FF 03 00`, then three 8-byte target slots (x, y, speed, resolution), tail `55 CC` (30 bytes total). Coordinates/speed are int16 with **bit 15 as the sign flag** (1 = positive, magnitude in low 15 bits) — same decode the @sudo_solder sender code uses for the RD-03D.
- Config commands use a separate framed protocol (enable-config session, then command + ACK): firmware version query, baud/restart/factory reset, single- vs multi-target tracking mode, Bluetooth on/off, MAC query, and **zone filtering** (up to 3 rectangular zones, area-only or area-excluded modes) — zone filtering is the hook for per-room/per-area behaviour without host-side filtering.
- Needs the LD2450 module add-on (~$5–8) plus a 5 V supply tap; UART wiring is 4 wires (5V, GND, TX↔RX cross).

### Official documentation (found)

- **Serial Communication Protocol V1.03 (2023-10-17), Shenzhen Hi-Link** — the authoritative protocol doc (command frames, ACKs, zone filtering, report format): http://gbppr.ddns.net/hlk/LD2450-Serial-Port-Communication-Protocol-V1.03.pdf (mirror of Hi-Link's official PDF; the same V1.03 PDF is linked from hlktech.com in the driver repo below)
- **Instruction Manual V1.00 (2023-05-10), Hi-Link** — full manual incl. §6 Communication protocols and performance/electrical parameters: https://laskakit.cz/user/related_files/hlk-ld2450_1t2r_motion_target_detection_and_tracking_module_manual__v1-0.pdf ; HTML mirror: https://www.manualslib.com/manual/3439736/Hi-Link-Hlk-Ld2450.html?page=12
- Wiring/pinout + ESP32/ESP-IDF/ESPHome code examples (community reference): https://www.espboards.dev/sensors/ld2450/ — notes PA9 presence-output pin (active after module firmware V2.05) and the standard UART2 wiring (radar TX → GPIO16, radar RX → GPIO17) — see CTF pin note below.

### Open-source driver: cloned (one best repo)

| Repo | URL | Local path | HEAD | License |
|---|---|---|---|---|
| Fiooodooor/HLK-LD245X — Arduino library for LD2450 + LD2451 + LD2420 | https://github.com/Fiooodooor/HLK-LD245X | `sources/HLK-LD245X` | `3f721918b1564527aacf39fabe151423bf2a1353` (2026-12-22, v1.0.1) | BSD-3-Clause (Copyright (c) 2025, Milosz Linkiewicz) |

Why this one: it's a maintained, dependency-free Arduino C++ library (in the Arduino Library Manager and PlatformIO registry), ESP32 listed as a first-class target (`Serial1`, GPIO16/17 example for LD2450), and it implements the **full** V1.03 command set — not just report parsing: config sessions (`beginConfigurationSession`/`endConfigurationSession`), tracking-mode set/query, zone-filter set/query (`ZoneCoordinates` × 3, `ZoneFiltering` modes), Bluetooth, MAC, firmware version, baud, reboot, factory reset. Its `PROTOCOLS.md` (cloned with the repo) documents the whole command matrix against the official V1.03 PDFs and is the fastest implementation reference. API shape: `LD2450 radar; radar.begin(Serial1); radar.update();` with `RadarTarget` records and an `onTarget(handler, context)` callback. Source layout: `src/LD2450.cpp/.hpp`, `src/LD245X.cpp/.hpp` (shared base), `src/RadarTarget.*`.

Alternatives found but not cloned: ESPHome components — zomco/mmwave-component (LD2450 component, actively documented), TillFleisch/ESPHome-HLK-LD2450 (zones support), uncle-yura/esphome-ld2450 (GPL-3.0 — license is why it wasn't the pick for CTF's permissive pool). ESPHome is the wrong frame for CTF's native firmware anyway; the BSD-3 Arduino library ports directly.

### CTF adapter work needed (LD2450)

- Needs the LD2450 add-on (~$5–8) on a **free UART at 256000 baud** + 5 V rail (same rail as the LiDAR node can serve both).
- **Pin note for board #1 (CYD ESP32-2432S028):** most examples put the LD2450 on GPIO16/GPIO17 — **GPIO17 is reserved in CTF for the semantic LED**, so wire the adapter to another free RX/TX pair (e.g. the CN1/companion UART) and set the pins in the driver instantiation; the library takes any `Serial` instance, so this is a wiring/config choice, not a code change.
- Driver port is small: the HLK-LD245X library is plain Arduino C++ with no dependencies — vendor `LD2450.*` + `LD245X.*` + `RadarTarget.*` or take it as a PlatformIO lib dep (`fiooodooor/HLK-LD245X@1.0.0`).
- Use multi-target tracking mode (up to 3 targets) as the default; expose the module's own zone filtering in the adapter config so a room node can ignore out-of-area motion in firmware.
- Screen work: plot the 3 targets as x/y blips on a ±60° wedge / room rectangle with speed readout — the @sudo_solder radar packet (count + x/y/speed per target) is the same data shape, so the M79 display layer and the LD2450 adapter share one target-rendering path.

### Multi-room floorplan presentation (from the @sudo_solder × @northworkslab reel)

The collab build is the third clone above: **Northworks-sudo_solder-multi-room-surveillance-system-with-P4-Display** ("NW Radar", MIT, HEAD `ff84a251…`). How it works, as the template for CTF's M15 floorplan screen:

- **One radar node per room:** up to 3 transmitter nodes, each = ESP32-S3 + one RD-03D (UART 256000), each with a compile-time `NODE_ID` (1–3). Nodes join the display's own Wi-Fi AP (`NW-Radar`, no router/internet) and send target packets over **UDP port 5006 at 10 Hz**, plus ~1 Hz RSSI telemetry.
- **Floorplan screen:** the display (Elecrow CrowPanel Advance 5" ESP32-P4, LVGL 8.4) draws all rooms on **one plan at a consistent physical scale** (defaults: rooms 1–2 at 5 m × 3 m, room 3 at 1.8 m × 6 m). An on-device editor lets you **move rooms and resize them with handles**, and set each radar's position and orientation on the plan.
- **Per-room tracks:** targets render inside their room's outline at true scale; when a room has a detection its **border and an exclamation mark flash red**, the target marker is a red glow with bright centre, and audio alerts from all nodes merge into one shared tone. The header shows per-node link state (`N1 -52 dBm  N2 -67 dBm …`, `-- dBm` = stale, `OFFLINE` = no packets) — link health is part of the floorplan, not a separate screen.
- Package includes `docs/USAGE.md`, `docs/PROTOCOL.md`, `docs/VALIDATION.md` in the clone — read those before building the CTF version.

**CTF adaptation (M15 upgrade):**
- Swap the per-room sensor from RD-03D to **LD2450**: same UART baud (256000) and same x/y/speed target shape, but the LD2450 gives true x/y positioning (RD-03D is Doppler-centric) and in-module zone filtering — a strictly better room node for the same ~$5–8 add-on per room (node = LD2450 add-on ~$5–8 + any spare ESP32-S3 dev board as the Wi-Fi transmitter).
- Keep NW Radar's three design decisions verbatim: (1) one floorplan, one physical scale for every room; (2) room border flash + marker as the alert language (maps onto CTF's semantic-LED colour/urgency language on-device); (3) per-node RSSI/OFFLINE state in the header.
- Keep the node protocol shape (node ID + target list + heartbeat/RSSI over UDP) so a CTF main device can also ingest the M79 LiDAR node's stream (ports 5005/5006 already separate LiDAR vs radar there — align the floorplan nodes on 5006-style radar packets).
- Editor scope for CTF's weight rule: room move/resize + radar position/orientation must stay ≤3 taps from the floorplan screen; ship the 3-room default layout from NW Radar as the starting template.
- Display target is the CYD (smaller, no PSRAM) instead of the P4 panel — the floorplan is vector rectangles + blips, which fits; the LVGL 8.4 Elecrow code itself is reference-only, same as §1.

---

# Capture The Flag — Implementation Brief: Network-Side Node + Nordic BLE Adapter
Date gathered: 2026-12-24 · Method: sources cloned/read as TEXT ONLY — nothing built, run, installed, or executed from the clones. No binaries downloaded.
Adapter rule applied throughout (Joshua, Dec 24, 2026): a needed add-on under ~$20 is assumed purchasable — phrased as "needs X add-on (~$Y)", never as a blocker or limitation.

## OpenStick + AdGuard Home — network-side node (new matrix rows)

### Sources pulled

| Source | URL | Local path | HEAD | License |
|---|---|---|---|---|
| OpenStick (canonical upstream) | https://github.com/OpenStick/OpenStick.git | `~/workspace/esp32-firmware-project/sources/OpenStick/` | `4be50dbf89834b9bff49b4f364aa25ec9f1a36c1` (2022-05-27, "update") | No LICENSE file in repo. README (Chinese) states "completely open source, but commercial use is forbidden" — forbids selling the free system images/derivatives, charging for HandsomeMod-built outputs, and mass-selling devices loaded with OpenStick Linux. Qualcomm firmware binaries in the project are for study only and remain under Qualcomm's firmware license (linked: HandsomeMod/qcom-firmware LICENSE). Treat as: study/integration reference, NON-COMMERCIAL images — do not ship its images in a commercial CTF product. |
| OpenStick Installer (modern community flashing tool, supplementary) | https://github.com/Basistiy/openstick-installer.git | `~/workspace/esp32-firmware-project/sources/openstick-installer/` | `a35576232b585ac7f3e0500d81359c105714d603` (2026-12-17, "added jz08v51 support") | MIT — Copyright (c) 2026 Evgeny Basistiy (LICENSE file present) |
| AdGuard Home | https://github.com/AdguardTeam/AdGuardHome.git | `~/workspace/esp32-firmware-project/sources/AdGuardHome/` | `ad5429a3aae024a4003c6717d28abf239b4c23bb` (2026-12-22, "AGDNS-3863 Gopacket-dhcp-vol.41") | GPL-3.0 (LICENSE.txt, GNU GPL Version 3, 29 June 2007) |
| Bosscher homelab article (reference only, fetched as text) | https://blog.bosscher.ch/posts/openstick (index: https://blog.bosscher.ch) | not cloned | n/a | n/a — blog post by Laurens Bosscher, "What I run on my $10 USD OpenStick homelab" |

Note on "canonical": the task's guessed org (OpenStickCommunity) does not own the upstream repo. The upstream organisation is `OpenStick` on GitHub (project by HandsomeYingyan / Handsome Hacker), corroborated by Hackaday/Liliputing coverage pointing to github.com/OpenStick and by openstick.org's repo table, which lists `Basistiy/openstick-installer` (current 1-click installer), `Basistiy/OpenStick.org` (community docs site), the original `OpenStick` upstream, `msm8916-mainline/lk2nd` (secondary bootloader), and `bkerler/edl` (Qualcomm 9008 EDL tool). Both the upstream and the modern installer were pulled so building is backed by current tooling, not just the 2022 upstream snapshot.

### What OpenStick is / installs
- Replaces the stock Android on cheap 4G USB sticks with mainline Linux / Debian (upstream README: HandsomeMod/OpenWrt port, postmarketOS, and Debian with "all peripherals of the MSM8916 stick driven"; modem driven in HandsomeMod). The modern installer flashes a 1:1 raw eMMC Debian image via Qualcomm Emergency Download (9008 EDL) mode, transitioning automatically via `fastboot oem reboot-edl`, `adb reboot edl`, or SSH — no case-opening / EDL-pin shorting in the normal path.
- Hardware it unlocks: Qualcomm Snapdragon 410 (MSM8916) — 4× ARM Cortex-A53 @ ~1.0–1.2 GHz, 512 MB LPDDR3 RAM, 4 GB eMMC, Wi-Fi, 4G LTE modem + GPS, USB gadget presentation to a host (Ethernet RNDIS/CDC-ECM + serial + storage, per openstick.org origin write-up). After flashing (installer flow): stick boots Debian, reachable at `ssh user@192.168.5.1` over USB (password `1` in the installer flow diagram).
- The flashing package overwrites the original partition table and bootloader and is no longer Android-compatible (upstream README, translated) — a one-way trip unless the backup below was taken.

### Supported sticks (installer README, verbatim models)
- UZ801 (`UZ801` / `UZ801-V3`) — MSM8916 4G LTE USB modem dongle. Community docs add PCB revisions UZ801_V3.0 / V3.31 / V2.2 / V2.1.
- HMUF02 (`HMUF02` / `HMUF02-V05` / `zbx002` / `UF05`) — MSM8916 4G LTE Wi-Fi USB modem dongle. Identification trap: it reports `ro.product.model = UFI`, not HMUF02; the reliable differentiator is `ro.product.manufacturer = HiMI`.
- HM-MIFIB (`HM-MIFIB` / `MF800`) — battery Wi-Fi router variant, 128×128 LCD.
- JZ08V51 (`JZ08V51` / `JZ08`) — battery Wi-Fi router variant, 128×128 ST7735S LCD.
- Wider community matrix (openstick.org, not in the 1-click installer): UFI001B/C, UFI003, UF896, SP970. Only MSM8916 sticks work — sellers mix in ASR / ZX / SPI-NAND clones that do not; check the listing and the PCB silkscreen before buying.

### ⚠️ modemst1 / modemst2 backup caveat (load-bearing)
- `modemst1`, `modemst2` (plus `fsg`, `fsc`, `persist`, `sec`) hold the stick's UNIQUE cellular IMEI and radio calibration. Losing them = lost cellular identity/connectivity, not recoverable from a generic image.
- Installer behaviour (README): full 1:1 eMMC dump to `backups/<board>_<timestamp>_<imei>/full_emmc.bin`, and the calibration partitions are sliced into a dedicated `calibration/` folder; on flash, calibration is re-injected in-place into the universal image (<0.1 s, via GPT offsets) before `edl wf` flashing. It also accepts user-supplied `modemst1.bin/.img`, `modemst2.bin/.img` etc.
- Before sharing/sanitising any dump: the installer's `--sanitize-image` zeroes `modemst1`, `modemst2`, `fsg`, `fsc`, `persist`, `sec`, `misc`, `ssd` so an image can be shared without leaking IMEI/security keys. Never publish an unsanitised dump.
- CTF build rule derived from this: backup-first is a hard gate in any CTF flashing flow for this node; verify `calibration/` contains modemst1+modemst2 before the flash step is offered.

### Power draw
- No watt/mA figure is stated in the upstream README or the installer README — do not quote one. What the sources do establish: USB bus-powered (no separate supply), passively cooled / silent (Bosscher), "minimal power usage" as a home server (Bosscher).
- Installer operational quirk tied to bus power: use `halt`, not `poweroff` — `systemctl poweroff` tells the PMIC to cut power, but continuous USB 5 V VBUS makes the SoC reboot ~15 s later; unplugging after `poweroff` risks pulling the stick mid-boot with a read-write filesystem.

### What AdGuard Home does (README, text)
- "Free and open source, powerful network-wide ads & trackers blocking DNS server." Network-wide: after setup it covers ALL devices on the network with no client-side software. It is a DNS server that re-routes tracking domains to a "black hole" (DNS sinkholing); code-shared with the public AdGuard DNS servers.
- Out-of-the-box extras vs Pi-hole (README comparison table): built-in DHCP server, HTTPS admin interface, encrypted upstreams (DNS-over-HTTPS / DNS-over-TLS / DNSCrypt), can itself serve DoH/DoT, phishing/malware domain blocking, parental control, forced SafeSearch, per-client configuration, access settings, runs without root.
- Known limitation (README, honest): DNS-level blocking cannot block ads served from the same domain as content — YouTube/Twitch ads, Facebook/Twitter/Instagram sponsored posts.
- Platforms / resources: cross-platform; install via official install script (Linux/Unix/macOS/FreeBSD/OpenBSD), manual install, official Docker image, or Snap Store. Build-from-source needs Go ≥1.25 + Node ≥24.10.0 (NOT needed for CTF — use released binaries/images; cross-compile example in README is `GOOS=linux GOARCH=arm64`, which matches the MSM8916 stick). On the stick itself, Bosscher measures ~40 MB RAM for AdGuard Home with a small (~200k-entry) blocklist; his fork holds ~40 MB independent of blocklist size (see below).

### Bosscher practical setup — https://blog.bosscher.ch/posts/openstick
"What I run on my $10 USD OpenStick homelab" (Laurens Bosscher, blog.bosscher.ch; article URL above, recorded as tasked):
- Bought the stick for $10 including shipping. His spec recap: 512 MB RAM (~450 MB usable), 4× Cortex-A53 @ 1 GHz, 4 GB eMMC, 150 Mbit/s Wi-Fi, 4G modem + GPS, passively cooled/silent, 1 programmable LED.
- After a "a bit involved" install it runs Debian with systemd and Podman (lightweight containers) — "for 10 USD you basically get a home server with minimal power usage and zero noise."
- What runs on the stick, with his RAM figures: AdGuard Home — his own fork (40 MB; fork write-up: dual-path hash index lets it run million-entry blocklists on a ~465 MiB OpenStick without OOM; stock AdGuard Home is "totally fine if you limit yourself to smaller blocklists", also ~40 MB at ~200k entries; his dashboard screenshot: 12,536 queries, 8,091 blocked, ~60% of his queries blocked after adding blocklists) · CastSponsorSkip (negligible) · Zeroclaw AI-agent harness (64 MB) · Cloudflare Tunnel / cloudflared (~8–20 MB, exposes services with no open ports) · Beszel monitoring + alerts (~20 MB) · Dozzle (Podman log UI) · Gatus service uptime (10 MB) · Fusion RSS reader (22 MB) · Shiori bookmark archiver (~10–20 MB) · Diun container-update notifier (9 MB).
- DNS pointing pattern (corroborated by the companion community guide "OpenStick Part 2: build the $10 ad-blocking stick in 4 steps", ctx.pidata.tech): install AdGuard Home on the stick via its official install script, open its setup page, then set the Wi-Fi router's DNS server to the stick's address — every LAN client then resolves through the stick. That guide's stick access: `ssh user@192.168.5.1` over USB, or join the stick's `Openstick` Wi-Fi (password `openstick`) and use `ssh user@192.168.4.1`.
- Takeaway for CTF: a ~512 MB stick comfortably runs AdGuard Home + a monitoring/agent stack concurrently in containers — headroom exists for a CTF agent + local log store alongside DNS, provided blocklists stay modest on stock AdGuard Home (or the fork's hash-index approach is adopted).

### CTF design — new matrix rows proposed (network-side node)
This is a NETWORK-SIDE companion node, not an ESP32 feature: the CYD board #1 orchestrates/reports; the stick is the always-on LAN service host. Proposed rows (numbering left to the matrix owner):
- N-OS-1 (Blue) — OpenStick node provisioning: backup-first flash flow (full eMMC + modemst1/modemst2/fsg/fsc/persist/sec verified in `calibration/` before flash), Debian via EDL, halt-not-poweroff shutdown semantics.
- N-OS-2 (Blue) — AdGuard Home DNS sinkhole service on the node: router DNS pointed at the stick; per-client rules; query log as a Blue detection feed (tracker/malware/C2-domain hits surfaced to the CTF feed). GPL-3.0 — run AdGuard Home as an unmodified separate service/process; do not link its code into CTF firmware.
- N-OS-3 (Blue) — Node health/telemetry: Beszel/Gatus-style lightweight monitoring pattern (RAM/CPU/service-up) reported to the CTF UI; stick LED as node-status indicator (installer note: images don't drive LEDs by default — a systemd service keyed to NetworkManager state is the documented pattern: red=power, blue=Wi-Fi AP, green=4G).
- N-OS-4 (Blue/paired) — 4G failover / out-of-band path: the stick's LTE modem is a second WAN for alerts when the LAN is down (pairs with Grid-Down rows). Caveat: some Wi-Fi chip variants have unclear factory card-switch logic and modem support is incomplete upstream (upstream README "not yet perfect" list); video encoder also non-functional upstream — neither is on CTF's critical path.
- Hardware fit (Adapter Rule): needs an MSM8916 stick add-on (~$10, e.g. UZ801). That is the whole node cost — no further add-on required for the DNS role. Non-commercial-image caveat above applies to OpenStick images, not to the CTF design.

## Nordic nRF Sniffer dongle — BLE adapter (M5/M99 upgrade)

### Status: reference-only (vendor downloads — NOT cloned, NO binaries downloaded)
Official references recorded 2026-12-24:
- Product / tool page: https://www.nordicsemi.com/Products/Development-tools/nRF-Sniffer-for-Bluetooth-LE — "nRF Sniffer for Bluetooth LE is a useful tool for debugging and learning about Bluetooth Low Energy applications… allows near real-time display of Bluetooth LE packets." Required hardware list: nRF52840 Dongle, nRF52840 DK, nRF52833 DK, nRF52 DK; required software: nRF Util. Platforms: Windows 32/64, Linux, macOS.
- Current official docs (nrfutil ble-sniffer bundle): https://docs.nordicsemi.com/r/bundle/nrfutil/page/nrfutil-ble-sniffer/wireshark_sniffer_running.html — "Running nRF Sniffer": Wireshark capture screen, nRF Sniffer toolbar (interface / device / key dropdowns), RSSI capture filter (`rssi >= -70` example), interface options (advertising-only, legacy-advertising-only, scan-response following, auxiliary-pointer following, LE Coded PHY following; multiple sniffers needed to cover 1M + Coded PHY simultaneously).
- Official training walkthrough: https://academy.nordicsemi.com/courses/bluetooth-low-energy-fundamentals/lessons/lesson-6-bluetooth-le-sniffer/topic/nrf-sniffer-for-bluetooth-le/
- nRF Util product page (linked from the Academy lesson / tooling guides): https://www.nordicsemi.com/Products/Development-tools/nRF-Util ; nRF Connect for Desktop (Programmer app used to flash the dongle): https://www.nordicsemi.com/Products/Development-tools/nRF-Connect-for-Desktop

### Version / distribution facts (from official + corroborating guides read as text)
- Current distribution model: Nordic no longer centres a standalone Infocenter zip; the sniffer ships through nRF Util — `nrfutil install ble-sniffer` installs the `ble-sniffer` command, firmware is bundled under `$NRFUTIL_HOME/share/nrfutil-ble-sniffer/firmware`, and `nrfutil ble-sniffer bootstrap` (run as admin on Windows) installs the Wireshark extcap plugin / makes the sniffer interface appear in Wireshark. `nrfutil ble-sniffer help` opens the command's local HTML docs. From nRF Connect SDK v3.0.0, nrfutil also ships inside the toolchain environment (Academy).
- Last standalone-zip version widely referenced: v4.1.x / 4.1.0 — firmware file for this dongle: `sniffer_nrf52840dongle_nrf52840_4.1.0.hex` (in the zip's `hex/` folder); Adafruit's mirror of the dongle package is `sniffer_nrf52840dongle_4.1.0.uf2`. Legacy flashing of the .hex used `nrfutil pkg generate --hw-version 52 --sd-req=0x00 …` + `nrfutil dfu usb-serial -pkg …` with the dongle put in DFU by its side RESET button (red LED fading = bootloader waiting); the current path is nRF Connect Programmer / `nrfutil device`.
- Hardware: nRF52840 Dongle = PCA10059 — USB stick on the nRF52840 SoC (ARM Cortex-M4F, 1 MiB flash / 256 KiB RAM, Bluetooth 5 / BLE incl. extended advertising + LE Coded PHY, 802.15.4, USB, user + RESET buttons, green + RGB LEDs). A sibling firmware, nRF Sniffer for 802.15.4, applies the same Wireshark-extcap idea to Zigbee/Thread (noted for completeness; BLE is the tasked scope).
- Capture model: passive only — it cannot connect as central/peripheral itself. It listens on the advertising channels, the operator picks a device from the Wireshark toolbar's device list, and on connection it FOLLOWS that connection's channel-hopping sequence — one connection at a time. It can display packets even for encrypted connections when the key is supplied via the toolbar (Academy: "even when the connection is encrypted"). Passive capture can miss packets (inherent to passive sniffing).

### CTF angle — Adapter-First BLE sniffer node (upgrade to M5 / M99)
- Why this upgrades the ESP32-only BLE rows: an ESP32 doing its own scanning cannot follow a live BLE connection's hop sequence while also being the scanner/actor. A dedicated Nordic radio running Nordic's own sniffer firmware gives TRUE connection-following capture — advertising + scan responses, connection establishment, and the encrypted-session packet stream (with key) decoded live by Wireshark's BLE dissectors via the extcap plugin (`nrf_sniffer_ble.py` / SnifferAPI in the legacy package).
- Proposed upgrade text for M5/M99: "BLE sniffing via Nordic nRF Sniffer adapter node: passive advertising census PLUS single-connection following with PHY-aware capture (1M / Coded), RSSI filtering, and PCAP export through Wireshark extcap; ESP32 remains the actor/scanner, the Nordic dongle is the witness." Keep the one-connection-at-a-time and passive-miss caveats ON the row — they are properties of the vendor tool, not CTF defects.
- Integration shape for the brief: dongle plugs into the host/OpenStick-class node (USB serial), CTF ingests the extcap/serial stream or the resulting PCAP; no Nordic binary is vendored into the repo — firmware/tooling are obtained by the user from Nordic via nrfutil at setup time (matches this task's no-binary-download handling).
- Hardware fit (Adapter Rule): needs an nRF52840 Dongle (PCA10059) add-on (~$10). Assumed purchasable; not a blocker for M5/M99 design or matrix completeness.

---

# Capture The Flag — research brief (Dec 24, 2026 adoption order)

## Hak5 WiFi Pineapple Pager — capability adoption (M26 + capability rows)

**Method / hard rule honoured:** Research only. Sources are Hak5's public shop page and public documentation (docs.hak5.org / documentation.hak5.org) read as text, plus the public payload-repository README / alert-system summaries for category names. **No Hak5 firmware or payload code was downloaded, and no Hak5 code or UI design is reproduced here.** The Pager firmware / PineAP engine is proprietary — inspiration only. Every row below re-implements the *capability* from a named open implementation. Payload examples in Hak5 docs were not copied. **Rule revision (Joshua, Dec 24, 2026, 2:52 AM ET): the inspiration-only rule this section was written under is superseded by the Clean-Room Build Rule (SPEC-LOCKED.md). The 8 no-open-implementation capabilities in the table below now have clean-room build briefs in the "Clean-room build briefs" section at the end of this document.**

**Adapter Assumed Rule (Joshua, Dec 24, 2026):** hardware add-ons (GPS module, W5500 Ethernet, extra radio/BT dongle, LoRa module, buzzer/vibration/LED parts) are assumed purchasable. They are noted as "adapter assumed" — never framed as blockers or limitations. (Amended Dec 24, 2026, 2:52 AM ET: **no price limit** on add-ons — they cost what they cost.)

### What the device actually is (public spec, shop.hak5.org product page)

- Form factor: 87 × 62 × 24 mm, 131 g, integrated belt clip, colours incl. black / yellow / red / clear. 2.4″ LED-backlit TFT, 480×222 px (221 PPI), 16-bit colour. Buttons: Power, A (green), B (red), 4-way D-pad with 4× programmable RGB LEDs; charge-status LED.
- Compute: 580 MHz MIPS 24K SoC (router-class, Linux / OpenWrt-family base, root shell), 256 MB DDR2 RAM, 4 GB eMMC + 128 MB SPI, USB 2.0 host expansion, RTC (+NTP).
- Power / feedback: serviceable 2000 mAh LiPo with BMS, USB-C charging 5 V/2 A, PWM buzzer (programmable ringtones), GPIO vibration motor.
- **Radios — the real limits:**
  - Primary WiFi: dual PHY, 2T2R, 802.11a/b/g/n/ac/ax — 2.4 + 5 + 6 GHz (WiFi 6E).
  - Secondary WiFi: single PHY, 2T2R, 802.11b/g/n — 2.4 GHz only. Public forum/docs material indicates client mode runs on this SoC radio and is 2.4 GHz only.
  - Bluetooth 5.2 + Bluetooth Low Energy 4.2.
  - Integrated USB-C Ethernet adapter (host access / DHCP / SSH).
  - **Nothing else native:** no sub-GHz, no LoRa, no Zigbee/Thread/Z-Wave, no cellular, no SDR, no built-in GPS. Hak5 FAQ states integrated radios operate on ISM bands only; a separately licensed LTE Mod is IP-connectivity only. GPS, wired Ethernet and 868/900 MHz mesh are separate Glytch USB Mods (GPS Mod Mk2 multi-constellation GNSS, Ethernet Mod 10/100, Mesh Mod = Meshtastic).
  - **Explicitly absent: Cloud C² — "Currently Cloud C² integration is not planned" (Hak5 FAQ).** Also no module-based Mark VII web UI; instead a "Virtual Pager" screen-mirror web UI (see row 36). No keyboard/HID injection — Pager DuckyScript has no Rubber Ducky inject commands (Hak5 payload docs say so explicitly).
- Software generation: 8th-generation PineAP engine (Hak5 claims "over 100× faster", rebuilt from kernel up), PineAP v8 / UI 3.0. Payload library marketed at 300+ payloads / 70+ themes / 5 hardware mods (Hak5 holiday page, late 2026); payloadhub listed 155 payloads / 68 themes at crawl time — counts are marketing snapshots, not capabilities.

### Capability table

Status key: **adoptable** = an open implementation in (or named alongside) the CTF merge pool provides the capability to re-implement from. **no-open-implementation** = no implementation in the named pool (ESP32 Marauder [MIT], Bruce [AGPL-3.0], Evil-M5Project [MIT], GhostESP [GPL-3.0], ESP32-DIV [MIT], risinek WiFi Penetration Tool, bigbrodude6119 Evil Portal templates); any outside-pool open project is named where one is known.

| # | Pager capability (public docs) | Open source we'd adopt from | Status |
|---|---|---|---|
| 1 | Tri-band WiFi recon/monitor 2.4 + 5 + 6 GHz | None in pool — all pool projects are ESP32-class 2.4 GHz only. Outside pool: Kismet (GPL, Linux, MT7921-class adapters) / aircrack-ng suite on Linux | no-open-implementation |
| 2 | Dual-radio simultaneous operation (one radio monitors/recon while the other hosts the rogue AP / client uplink) | None in pool — pool firmware is single-radio ESP32. Outside pool: Linux hostapd + aircrack-ng multi-adapter setups, OpenWrt dual-radio builds | no-open-implementation |
| 3 | 802.11a/n/ac/ax PHY support incl. 5/6 GHz data-rate, OFDMA/MU-MIMO-era capture | None in pool — ESP32 radio is 802.11b/g/n 2.4 GHz only. Outside pool: Kismet / Linux mac80211 monitor mode with WiFi 6E adapters | no-open-implementation |
| 4 | Bluetooth Classic discovery / recon (added in later firmware per Hak5 update notes; shop spec BT 5.2) | Bruce; GhostESP (BLE/BT scanning) | adoptable |
| 5 | BLE discovery / recon (BTLE 4.2) | ESP32 Marauder (BLE scan/spam); Bruce; GhostESP | adoptable |
| 6 | Continuous background recon — always-on collection, persistent recon database (`recon.db`), AP/client categorisation | GhostESP (persistent sniff/logging); ESP32 Marauder (sniff + SD logging) — DB/reporting layer is CTF's own code on top | adoptable |
| 7 | Recon UI: live packet-rate graph, AP/client lists, drill-down (encryption, channel, signal, packet counts, connected clients, advertised SSIDs) | GhostESP (recon UI); ESP32 Marauder (sniffer views) | adoptable |
| 8 | Probe-request logging and preferred-network-list (PNL) harvesting from clients | ESP32 Marauder (probe sniffing); Evil-M5Project | adoptable |
| 9 | EXAMINE mode — stop channel hopping, lock to a channel (`PINEAPPLE_EXAMINE_CHANNEL`) or to a known AP's channel (`…_BSSID`, `…_RESET`) | risinek WiFi Penetration Tool (target-locked capture); ESP32 Marauder (targeted sniff) | adoptable |
| 10 | Raw PCAP capture (`WIFI_PCAP`), downloadable loot | ESP32 Marauder (pcap to SD); risinek WiFi Penetration Tool; GhostESP | adoptable |
| 11 | WPA/WPA2-PSK 4-way handshake (EAPOL) capture, stored as pcap + Hashcat format (`/root/loot/handshakes/`) | ESP32 Marauder; GhostESP; risinek WiFi Penetration Tool | adoptable |
| 12 | PMKID / partial-handshake capture (EvilWPA PMKID mode; alert type `eapol` vs `pmkid`) | risinek WiFi Penetration Tool (PMKID attack is its headline feature); ESP32 Marauder (PMKID) | adoptable |
| 13 | Deauthentication — per-client (`DEAUTH_CLIENT`), per-AP detail view, "Deauth All Clients" | ESP32 Marauder; Bruce; Evil-M5Project; ESP32-DIV | adoptable |
| 14 | Rogue AP — PineAP Open AP (trap for clients of unencrypted networks, configurable/default or hidden SSID, custom BSSID) | Evil-M5Project; Bruce (rogue/evil AP); GhostESP | adoptable |
| 15 | Karma / Mimic Open Networks — answer *any* probed SSID with a probe response for that name and accept the association | Evil-M5Project (Karma-style rogue AP); GhostESP | adoptable |
| 16 | SSID Pool — collect probed SSIDs into a pool automatically (Collect Probes), manual pool editing, pool from file | ESP32 Marauder (SSID list handling); Evil-M5Project | adoptable |
| 17 | Advertise Networks / Broadcast SSID Pool — beacon the whole pool so passive clients see their networks | ESP32 Marauder (beacon spam, custom SSID lists); Bruce (beacon spam); ESP32-DIV | adoptable |
| 18 | Targeted Beacon Response — unicast beacons sent *only* to the probing client (legacy PineAP feature name; Pager v8 docs fold this into Mimic, no separate Pager control documented) | None in pool implements unicast-only targeted beacon response as such. Closest outside pool: hostapd-mana / Berate_ap (Linux, MANA/Karma lineage) | no-open-implementation |
| 19 | Randomize MAC address used when advertising pool networks | ESP32 Marauder; Bruce (MAC randomisation in AP/beacon modes) | adoptable |
| 20 | Engagement scoping filters — Network (SSID) filter + Client (MAC) filter, each Allow or Deny mode, applied to Open + EvilWPA APs; defaults ship Allow/empty = block all | ESP32 Marauder (target selection); Bruce (target lists) — filter engine itself is simple CTF-original logic driven by those projects' targeting patterns | adoptable |
| 21 | Connected-client list for PineAP APs, with per-client detail and kick (kick auto-adds a prevent-reconnect filter) | Evil-M5Project (AP client handling); Bruce (AP mode) | adoptable |
| 22 | Evil WPA — clone an encrypted AP using its *known* SSID + passphrase/encryption type | Bruce (custom AP with SSID + password); Evil-M5Project | adoptable |
| 23 | Evil Enterprise — WPA-Enterprise rogue AP to identify misconfigured enterprise clients and capture credentials (documented for the Pineapple line / Mark VII comparison material; **not** a named Pager PineAP panel in current Pager docs — treat as line-level, unverified on Pager) | None in pool. Outside pool: hostapd-wpe (open-source patch set to hostapd) and eaphammer (GPL, Linux) | no-open-implementation |
| 24 | Man-in-the-middle position via rogue AP — client traffic transits the device; Pager client-mode uplink keeps the victim online | Evil-M5Project; Bruce (AP + forwarding modes) | adoptable |
| 25 | Evil Portal / cloned captive portal — assess employee response, harvest entered credentials (shop page: "cloned captive portals"; Pager payload library carries captive-portal payloads, e.g. goodportal) | Evil Portal template library (bigbrodude6119) + Evil-M5Project (portal engine) | adoptable |
| 26 | WIDS use — monitor association events, detect authentication attacks, misconfigured/suspicious devices, wireless honeypot (Network Operators / Blue Teams use cases, shop page) | GhostESP (deauth/rogue detection features); ESP32 Marauder (sniff-based detection) — full WIDS rule set is CTF-original detection code. Outside-pool reference implementations exist (e.g. community Pineapple WIDS modules), none in the named pool | adoptable |
| 27 | Alert: deauth/disassoc flood detected (`deauth_flood_detected`) | GhostESP (deauth detector); ESP32 Marauder | adoptable |
| 28 | Alert: handshake captured (`handshake_captured`, with EAPOL/PMKID type, AP + client MAC, crackable/complete flags passed to the handler) | ESP32 Marauder / GhostESP capture events — alert dispatch is CTF's own event bus patterned on their capture hooks | adoptable |
| 29 | Alert: client connected / disconnected to a Pineapple AP (`pineapple_client_connected` / `…_disconnected`) | Evil-M5Project (AP association events) | adoptable |
| 30 | Alert: authentication details captured by a Pineapple AP (auth-capture alert category in payload docs) | Evil-M5Project + Evil Portal template library (bigbrodude6119) (credential-capture logging) | adoptable |
| 31 | Alert payloads — event-driven scripts firing ringtone + vibration + on-screen notice; per-alert enable/disable in dashboard | Bruce (on-device app/event model, buzzer/LED feedback patterns); Evil-M5Project — trigger/dispatch layer is CTF-original, patterned on those projects' event handling. Feedback hardware adapter assumed | adoptable |
| 32 | User payloads — operator-launched scripted actions from the dashboard, with on-device pickers/prompts (text, number, IP, MAC, list, confirmation, dialogs, spinner, log) | Bruce (on-device apps + UI widgets); ESP32-DIV (menu/prompt UI) | adoptable |
| 33 | Recon payloads — scripted actions launched against a specific discovered AP or client from its detail view | ESP32 Marauder (per-target attack menu); GhostESP (targeted actions) | adoptable |
| 34 | DuckyScript™ payload language (Pager dialect: `PINEAPPLE_*`, UI, GPS, Wigle commands) + Bash + Python, authored in Payload Studio v1.5+ | None in pool implements the Pager DuckyScript dialect — and the dialect itself is Hak5's, inspiration only. Outside pool, only the *HID* DuckyScript dialect has open parsers (e.g. Bruce / Flipper-family BadUSB) — different command set. CTF adopts the *model* (plain-text, human-readable script files) with its own command names — **superseded Dec 24, 2026 (3:08 AM ET): this adoption is CUT under Joshua's Confidence Rule — docs-only basis, no source exists to read; see brief CR-5 (marked superseded-by-cut) and matrix row M629 (cut-with-reason)** | no-open-implementation |
| 35 | Full Linux root base — shell, user-installed apps, OpenWrt external packages, SSH root access | None in pool — ESP32 firmware is bare-metal/RTOS, no Linux. Functional equivalents only: CTF's own serial/USB shell and module system. Outside pool: OpenWrt itself (GPL) on router hardware | no-open-implementation |
| 36 | Virtual Pager — browser UI mirroring the device screen with remote button presses, web terminal, handshake/loot download and loot archiving. (Docs: `http://172.16.52.1:1471`; a payload README cites `172.16.42.1` — Hak5 sources disagree, both are Hak5 private-range defaults) | Bruce (built-in web UI / file manager); ESP32-DIV (web UI) | adoptable |
| 37 | Loot management — timestamped loot archive (`PINEAPPLE_LOOT_ARCHIVE`), loot under `/root/loot/` (handshakes, pcap, wigle, reports), engagement report generation from recon DB (community payload category: reconnaissance reporting, CSV + text) | ESP32 Marauder (SD loot logging); GhostESP (logging) — report generator is CTF-original code over its recon DB | adoptable |
| 38 | Wardriving / WiGLE mode — Wigle-compatible logs in `/root/loot/wigle/`, `WIGLE_START/STOP/LOGIN/UPLOAD` | ESP32 Marauder (wardriving firmware mode with GPS); GhostESP (wardrive) | adoptable |
| 39 | GPS positioning — USB serial GNSS (gpsd; u-blox M8030-KT / Quectel class receivers named in docs), GPS status in status bar, geotagging recon/handshakes | ESP32 Marauder wardriving (GPS module support). GPS receiver adapter assumed | adoptable |
| 40 | USB hardware Mods ecosystem — peripherals over standard USB, controllable by payloads/Linux utilities (Hak5 + community/Glytch conforming mods) | Bruce (expansion/board ecosystem); ESP32-DIV (modular hardware) — CTF's adapter-first rule covers the pattern; specific mod drivers are CTF-original | adoptable |
| 41 | Glytch Ethernet Mod — wired-network assessment over add-on Ethernet (payload library: network mapping / nmap-style scanning via the mod) | ESP32-DIV / Bruce wired tooling patterns; W5500 Ethernet adapter assumed (already CTF's companion standard) — wired scan tooling is CTF-original/LAN tooling, no pool project is a wired scanner | adoptable |
| 42 | Glytch Mesh Mod — 868/900 MHz Meshtastic mesh networking (chat, position sharing) | None in pool. Outside pool: Meshtastic firmware itself (GPL-3.0, meshtastic/firmware) — adoptable from there, just not from the named pool | no-open-implementation |
| 43 | Customisation — themes (70+ community themes, Theme Studio), custom ringtones (RTTTL-style ringtone system, docs "Ringtones" page), real-audio improvements in later firmware | Bruce (themes/wallpapers, sound); ESP32 Marauder (audio/feedback in some builds) | adoptable |
| 44 | Standalone on-device operation — full menu UI (Dashboard / Recon / PineAP / Payloads / Alerts / Settings) on built-in display + D-pad/A/B, no computer required | Bruce; GhostESP; ESP32 Marauder; ESP32-DIV (all are standalone display+button firmwares — this is the pool's core strength) | adoptable |

**Totals: 44 capabilities enumerated — 36 adoptable, 8 no-open-implementation.**

The 8 with no open implementation in the named pool:
1. **#1 Tri-band 2.4/5/6 GHz** — pool is 2.4 GHz ESP32 only; outside pool: Kismet / Linux + WiFi 6E adapter.
2. **#2 Dual-radio simultaneous monitor + AP** — pool is single-radio; outside pool: Linux/OpenWrt multi-radio.
3. **#3 802.11a/n/ac/ax 5/6 GHz PHY** — same radio gap as #1; outside pool: Linux mac80211 monitor mode.
4. **#18 Targeted (unicast) Beacon Response** — outside pool: hostapd-mana / Berate_ap lineage.
5. **#23 Evil Enterprise (WPA-Enterprise credential capture)** — outside pool: hostapd-wpe, eaphammer. Also flagged: line-level feature, not confirmed as a Pager panel in current Pager docs.
6. **#34 Pager DuckyScript dialect + Payload Studio** — proprietary language; only the unrelated HID dialect has open parsers. Adopt the model, not the language.
7. **#35 Linux root / OpenWrt packages / SSH base** — ESP32 has no Linux; CTF substitutes its own shell/module system.
8. **#42 Meshtastic mesh mod (868/900 MHz)** — outside pool: Meshtastic firmware (GPL-3.0) itself. LoRa adapter assumed if adopted from there.

Note on #1–#3: these are one hardware fact stated three ways (the Pager's MT7921-class tri-band radio vs ESP32's 2.4 GHz radio). Per the Adapter Assumed Rule they are recorded as capability gaps to close with a companion radio, not as reasons to drop the rows.

Explicit non-capabilities (do not invent rows for these): Cloud C² (Hak5: not planned for Pager), Mark VII-style module web UI (replaced by Virtual Pager), USB HID/keystroke injection (Pager is not a keyboard-injection device), native GPS / cellular / sub-GHz / SDR (mods only, LTE mod is IP-only).

### M26 fingerprint notes — detecting a WiFi Pineapple Pager nearby

For the M26 pentest-hardware detection row: what would let CTF *detect* a Pager (or PineAP-family device) operating nearby. Confidence is labelled per item — Hak5 does not publish a Pager OUI list, so treat MAC items as heuristics, not proof.

**RF / protocol behaviour (strongest signals, all passive or canary-based):**
- **Karma/Mimic signature (canary probe test):** broadcast a directed probe request for a unique, never-advertised canary SSID. A PineAP device in Mimic mode answers with a probe response *for that exact name* and will accept association to it — no legitimate AP does this for an SSID it does not operate. This is the single most reliable PineAP tell.
- **SSID-pool broadcast density:** many unrelated SSIDs (dozens of consumer/hotel/airport names) beaconing from one BSSID, or from a churn of BSSIDs, at a regular broadcast interval — the Broadcast SSID Pool / Advertise Networks pattern. Legitimate multi-SSID APs rarely exceed ~8 SSIDs and share a vendor BSSID block.
- **Randomised pool BSSIDs:** pool advertising can randomise the source MAC (PineAP "Randomize MAC Address" toggle) — expect locally-administered BSSIDs (second hex digit 2/6/A/E) cycling while SSID set and timing stay constant. Randomisation defeats OUI matching when on; its *pattern* is itself a signal.
- **Simultaneous impersonation across bands:** the same improbable SSID set appearing on 2.4 + 5 GHz (tri-band primary radio) from one physical location/RSSI profile — dual-radio PineAP advertises while recon hops the other radio.
- **Deauth correlation:** bursts of deauth/disassoc frames against a target AP's clients followed within seconds by those clients probing for / joining a same-SSID AP — the PineAP handshake-collection + rogue-AP workflow (docs pair `PINEAPPLE_DEAUTH_CLIENT` with EXAMINE channel-lock).
- **Channel-lock dwell:** during EXAMINE/handshake collection the device stops channel-hopping and dwells on the target channel — a monitor-mode neighbour that suddenly goes single-channel, then resumes hopping, matches the documented workflow.
- **Handshake/PMKID solicitation:** an unknown same-SSID AP (Evil WPA / EvilWPA PMKID mode) eliciting partial handshakes — same SSID, mismatched BSSID/RSN capabilities vs the genuine AP, clients sending EAPOL message 1/2 to it.
- **WIDS-side observables (from the Pager's own alert taxonomy, inverted):** the events PineAP itself alerts on — deauth floods, unexpected client associations, auth captures — are the events a *detector* should alert on when a Pineapple is the actor. Community WIDS work on PineAP-family detection (e.g. Ragnar's WiFi Defense, which explicitly lists Mark VII/Enterprise/Pager detection) confirms these behaviours are detectable receive-only, with an optional active PineAP probe test — that active test is the canary probe above.

**MAC / OUI heuristics (weak-to-moderate, never sufficient alone):**
- Default PineAP BSSID = the Pager's WiFi interface hardware address (docs, PineAP page), so an un-randomised rogue AP carries a *real* radio-vendor OUI: MediaTek-family OUIs for the MT7628 SoC radio (2.4 GHz management/client) and MT7921 radio (primary) are the expected pool — check any suspect BSSID's OUI against MediaTek / Lite-On / AzureWave module OUIs in the IEEE registry at detection time; do not hard-code a list from memory.
- `00:13:37` appears in Hak5-community material as a Hak5-device MAC prefix (forum example reassigning a KeyCroc to a `00:13:37:…` address) and is historically associated with Pineapple hardware — **unverified for the Pager specifically**; use only as a low-weight scoring hint, never a verdict.
- Management-plane tells if the detector can see them: a management WiFi network and/or USB-Ethernet segment in Hak5's private ranges — Virtual Pager at `172.16.52.1:1471` per current docs (older/legacy Pineapple default `172.16.42.1`, also cited in a Pager payload README). A host answering on :1471 with a "Virtual Pager" login is effectively confirmatory, but requires joining/being on that segment — not an over-the-air signal.

**Form-factor / physical facts (for visual / close-range confirmation, not RF detection):**
- 87 × 62 × 24 mm, 131 g handheld, pager silhouette with belt clip; black, yellow, red or clear shell; bright 2.4″ colour screen (recon graphs / pineapple UI visible at a glance); 4-way D-pad whose buttons are RGB LEDs, red/green A/B buttons; USB-C cable to a laptop is its normal tether (integrated Ethernet). Optional Glytch mods clipped on (GPS / Ethernet / mesh — mesh mod adds an 868/900 MHz antenna) change the silhouette. Audible RTTTL-style ringtones + vibration on alert events (handshake captured etc.) are a genuine close-range tell: a device that chirps a retro ringtone when a handshake lands is behaving like a Pager with alert payloads enabled.

**Suggested M26 scoring:** canary-probe response = near-conclusive PineAP-family hit. Pool-broadcast density, cross-band SSID-set duplication, or deauth→rogue-join correlation = strong. OUI hint, single same-SSID BSSID mismatch, or form-factor sighting = corroborating only. Record which signals fired; a Pager with Mimic off, pool advertising off and MAC randomisation on is deliberately quiet — absence of signals is not absence of device.

### Sources (public documentation / feature lists only)

- Hak5 shop — WiFi Pineapple Pager product page: https://shop.hak5.org/products/pager?srsltid=AfmBOooycIx30cUpMTC1dNmVgLSYFzKDRqMnXa5xMw19g4qeo4toAmou
- Hak5 shop — Hacked November page (firmware-update feature notes: Bluetooth recon, native GPS, wardriving web interface, on-device payload installs): https://shop.hak5.org/pages/hacked-november
- Hak5 shop — Ultimate Pager Gift Pack (Glytch GPS Mod Mk2 / Ethernet Mod / Mesh Mod contents, Theme Studio Pro, Payload Studio Pro): https://shop.hak5.org/products/ultimate-pager-gift-pack-limited-edition-clear?utm_content=Facebook_UA&utm_source=facebook&variant=68424366882929
- Hak5 docs — Pager documentation index (llms.txt): https://documentation.hak5.org/wifi-pineapple-pager/llms.txt
- Hak5 docs — PineAP: https://documentation.hak5.org/wifi-pineapple-pager/pineap.md
- Hak5 docs — Pineapple Open AP (Karma/mimic explanation): https://documentation.hak5.org/wifi-pineapple-pager/pineapple-open-ap.md
- Hak5 docs — Pineapple Evil WPA (incl. PMKID partial handshake): https://documentation.hak5.org/wifi-pineapple-pager/pineapple-evil-wpa.md
- Hak5 docs — Recon: https://documentation.hak5.org/wifi-pineapple-pager/recon.md
- Hak5 docs — Handshake Collection: https://documentation.hak5.org/wifi-pineapple-pager/handshake-collection.md
- Hak5 docs — Alert Payloads: https://documentation.hak5.org/wifi-pineapple-pager/alert-payloads.md
- Hak5 docs — Dashboard: https://documentation.hak5.org/wifi-pineapple-pager/dashboard.md
- Hak5 docs — GPS / WiGLE wardriving: https://documentation.hak5.org/wifi-pineapple-pager/gps.md
- Hak5 docs — DuckyScript for the WiFi Pineapple Pager: https://documentation.hak5.org/wifi-pineapple-pager/payloads-1/duckyscript-for-the-wifi-pineapple-pager.md
- Hak5 docs — Introduction to Payloads (alert/user/recon payload types, auth-capture alerts): https://documentation.hak5.org/wifi-pineapple-pager/payloads-1/introduction-to-payloads.md
- Hak5 docs — Virtual Pager: https://documentation.hak5.org/wifi-pineapple-pager/connecting-to-the-wifi-pineapple-pager/virtual-pager.md
- Hak5 docs landing: https://docs.hak5.org/wifi-pineapple-pager
- Public payload-repo README / alert-system summaries (category and alert-type names only, no code read or copied): https://github.com/hak5/wifipineapplepager-payloads/

*Research completed Dec 24, 2026. Hak5 documentation states PineAP/payload documentation is still evolving ("expect frequent updates") — re-check the docs index before implementation briefs are finalised.*

---

# Briefs — Flocku / OpenHaystack / TagTinker (Dec 24, 2026 adoption wave)

Pulled 2026-12-24. All clones read as TEXT ONLY — nothing built, run, installed, or executed.
Pool: `~/workspace/esp32-firmware-project/sources/`
Hardware-fit rule applied throughout: Joshua's Adapter Assumed Rule (Dec 24, 2026) — add-ons under ~$20 are assumed purchasable and are phrased "needs X add-on (~$Y)", never as a blocker or limitation.

---

## Flocku offline-database proximity alerter (M107/M141 upgrade)

### Source status: NOT FOUND as a cloneable repo (search trail below) — design fully documented from primary/near-primary sources

- **709lab's "Flocku" (the reel item, Dec 23, 2026):** two @709lab Instagram reels (posted 2026-12-23) state the firmware is named "Flocku", is open source "on GitHub", includes map files for all 50 states + DC, runs on a Heltec Wireless Tracker + an added strip of 8 LEDs, is flashed (firmware + map data) via PlatformIO, shows "No ALPR nearby" when clear / "ALPR AHEAD" on approach, lights up ~800 ft before a camera (>10 s warning at 40 mph), and never sends location data anywhere. The reels give **no URL** — links are gated behind commenting "map"/"MAP".
- **Search trail (2026-12-24, all negative for a 709lab Flocku repo):**
  1. `Flocku 709lab ESP32 Flock ALPR Heltec Wireless Tracker GitHub`
  2. `"709lab" GitHub Flocku`
  3. `site github.com Flocku DeFlock Heltec`
  4. `"Flocku" github deflock`
  5. `"FlockU Alert" Heltec Wireless Tracker LittleFS state packs`
  6. `"709 Labs" OR "709lab" github ESP32`
  7. `709lab.com Flocku build guide`
  No GitHub repository for 709lab's GPS/DeFlock Flocku was indexed or returned by any query. Likely explanations: repo posted under a name/handle that does not contain "Flocku"/"709lab", or too new (reel is 1 day old) to be indexed. **Re-check later / get the link from the reel's comment flow.**
- **Near match 1 — "FlockU Alert" (commercial product, same design, NOT confirmed as 709lab's source):** Tindie "FlockU Alert by The Garden" ($115.00, also on Lectronz as "FlockU Alert by Red Fox", listed June 6, 2026). Heltec Wireless Tracker-based, 3D-printed vehicle enclosure, 400 mAh internal battery (GPS-lock preservation on ignition-switched USB, ~1 hr), 1-inch RAM ball mount. Product page confirms the architecture in detail:
  - GPS/GNSS position continuously compared against an **onboard nationwide database, all 50 states + DC**, no phone/account/subscription/internet in normal use, all checks local.
  - Device determines current state from GPS, then loads that state's camera pack from **LittleFS**; database refreshable via filesystem updates.
  - **LED proximity: LEDs begin illuminating progressively at approximately 1,000 ft and closing** (note: product says ~1,000 ft; the 709lab reel says first warning ~800 ft — record both, do not merge).
  - Explicitly positioned *against* RF detection: "By the time a short-range wireless identifier is detected, your vehicle may already be within the camera's field of view."
  - No source-code link on the product page; treated here as a design reference only, not a pulled source.
- **Near match 2 — DIFFERENT project, do not confuse:** `colonelpanichacks/Flock-You` (aka FlockU/FlockYou, Colonel Panic / GainSec) is the **RF-detection** firmware already in the project as an M107 merge source: ESP32-S3 promiscuous-mode Wi-Fi probe / wildcard-probe + BLE/OUI fingerprinting, beeper alerts, Oui-Spy hardware. It detects cameras *by their radios*, has no offline map database and no GPS proximity warning. The DEF CON 34 "FlockU mapping" talk and most web "FlockU" hits are this project. 709lab's reel explicitly motivates Flocku as its replacement: Flock changed its software in summer 2026, RF detectors started missing cameras (his test passed four cameras with no alert), so Flocku does not listen for signals at all.
- **Other near matches seen and rejected:** `jpurz/flock-you-esp32`, `elchanguito75/flock-you`, `factionthirtyfive/flock-you` (all Flock-You RF forks); STS Collective FlockYou hardware (preloaded Flock-You RF firmware).

### The upgrade for M107/M141 (from the documented design, buildable without the repo)

- **New mode, not a replacement:** M107 (RF fingerprint detection) and M141 (Flock wardrive/collection) gain a second, complementary mode — **offline map-database proximity**: "warn before you're in range, from the map." RF mode answers "can I hear a camera now?"; map mode answers "am I approaching a mapped camera?" Map mode keeps working when camera hardware is silent/reconfigured; RF mode catches unmapped cameras. Neither alone is complete — the database is crowdsourced and will have missing/outdated/duplicate points (FlockU Alert's own limitation list says exactly this).
- **Pipeline to implement:**
  1. Acquire camera points (see DeFlock data source below).
  2. Pack per-state (709lab: ~1.5 MB/state compressed; FlockU Alert: per-state packs in LittleFS, selected by GPS-derived state). For CTF: pack per-state or per-region on SD, load only the active region, swap on boundary crossing.
  3. Loop: GPS fix → nearest-neighbour / radius search over the loaded pack → distance to nearest mapped camera → progressive warning.
  4. Warning language maps 1:1 onto CTF's locked RGB-LED proximity language (dim/far → bright/close) and the reserved GPIO17 semantic LED: first warning ~800 ft (reel figure; ~1,000 ft in the commercial product), LEDs filling progressively as distance closes, screen shows distance + "ALPR AHEAD", clear state shows "No ALPR nearby".
  5. Fully offline at runtime; location never leaves the device. Database refresh is a filesystem/USB update only (consistent with CTF's USB-only firmware-update rule).
- **Hardware fit (board #1, CYD ESP32-2432S028):** the CYD has no GNSS — **needs a GPS/GNSS add-on (~$10–15, e.g. a u-blox NEO-class UART module)** for the proximity mode; that is the only hardware delta. SD slot already on board covers the database packs; the on-board RGB/semantic LED covers the progressive warning (an 8-LED strip add-on, ~$5, is an optional car-mode extra, not required). Reference platform if a dedicated build is wanted: Heltec Wireless Tracker (ESP32-S3FN8 + SX1262 + UC6580 GNSS, 0.96" 160×80 TFT) — the exact board both Flocku versions use.
- **Data quality gates for our implementation:** dedupe points, keep OSM node id + direction tag where present, stamp pack build date on screen/settings, and never present map mode as "no camera" — only as "no *mapped* camera nearby."

### DeFlock data source (how the camera data is obtained)

- **Canonical source is OpenStreetMap, not a private database.** DeFlock (deflock.org; deflock.me redirects there; created by Will Freeman, developed in the open under GitHub org **FoggedLens** — `FoggedLens/deflock`, MIT for the code; the map now lives in `FoggedLens/deflockhopper_maps`, live at maps.deflock.org) is a renderer/submission front end: volunteers add cameras **into OSM** tagged `man_made=surveillance` + `surveillance:type=ALPR` (plus `surveillance=*`, `surveillance:zone=*`, `camera:type=fixed`, `camera:direction`, manufacturer tags). OSM data itself is **ODbL**-licensed.
- **Scale:** reel figure ~80,000+ mapped cameras (Dec 2026); OSM-wide ALPR-tag counts from secondary trackers run higher (they count all vendors/worldwide) — use the per-state pack, not a headline count, as the operative number.
- **Two practical acquisition routes for our pack builder:**
  1. **Overpass API query on OSM** for `surveillance:type=ALPR` nodes/ways per state bounding box, export GeoJSON/GPX — the route the OSM community documents for exactly this ("DeFlock.me pulls from OSM… run this Overpass query"). No API key.
  2. **DeFlock's static CDN tiles** (per third-party architecture research, not re-verified by fetching here): camera data is pre-built and published as static JSON tiles on Cloudflare R2 at `cdn.deflock.me/regions/index.json` → `cdn.deflock.me/regions/{lat}/{lon}.json` (20°×20° tiles); DeFlock's Fastify API serves no camera data. This is the lower-effort mirror of the same OSM data.
- Either route feeds the same pack step: filter to the state/region, compress to the ~1.5 MB/state class format, ship as a filesystem image.

---

## OpenHaystack (M87; M17 rotation-rate fingerprint)

### Source status: PULLED

- **URL:** https://github.com/seemoo-lab/openhaystack (canonical seemoo-lab repo — verified: SEEMOO lab, TU Darmstadt; matches the URL in the task)
- **Local path:** `~/workspace/esp32-firmware-project/sources/openhaystack/`
- **HEAD:** `ea05dadb9e6e71075ef08afb5c2087302fbb7210` (2026-08-17, "Update README.md")
- **License:** GNU Affero General Public License v3.0 (AGPL-3.0) — `LICENSE`. Copyleft/network-use clause applies to any M87 derivative we ship or serve.
- **Clone:** `git clone --depth 1` (shallow, history not included).

### What it is

Framework (PETS/PoPETs 2021 paper, Heinrich/Stute et al.) for building your own Find My accessories: a macOS app (+ Apple Mail plugin that borrows Mail's entitlements to fetch reports, + a Flutter mobile reimplementation) generates a **P-224 elliptic-curve keypair**; the private key stays in the Mac keychain; the 28-byte public key is deployed to a BLE device, which broadcasts it; passing iPhones encrypt their own location with that public key and upload reports to Apple; only the private-key holder can decrypt. Firmwares included for ESP32, BBC micro:bit (nRF51), and generic Linux HCI.

### ESP32 advertiser firmware — what the code actually does (read as text: `Firmware/ESP32/main/openhaystack_main.c`, `partitions.csv`, `Firmware/ESP32/README.md`)

- **Single static key — there is NO key rotation in this firmware.** Both READMEs state it plainly: the PoC "only implements advertising a single static key… devices running this firmware are trackable by other devices in proximity." Any M87 port inherits this unless we add rotation ourselves.
- Key storage: a dedicated flash partition (type `0x40`, name `key`, 4 KB at `0xe000` in `partitions.csv`); `load_key()` reads 28 bytes from it at boot. Deployment writes the base64 advertisement key via the flashing script (script not executed, per text-only rule).
- Address derivation (`set_addr_from_key`): BLE random address = first 6 bytes of the public key, with the top two bits of byte 0 forced to `11` (`public_key[0] | 0b11000000`) — i.e. a static random address that *is* the top of the key.
- Payload construction (`set_payload_from_key`): 31-byte legacy advertisement — length `0x1e`, type `0xff` (manufacturer data), company ID `0x004c` (Apple), Offline Finding header `0x12 0x19`, state byte `0x00`, then public-key bytes 6–27 (22 bytes), then a byte carrying the top 2 bits of key byte 0, then hint `0x00`. So the full 28-byte key is recoverable from address + payload — by design, that's how finder iPhones get the key to encrypt to.
- Radio params: non-connectable undirected advertising (`ADV_TYPE_NONCONN_IND`), all 3 channels, interval 1–2 s (`0x0640`–`0x0C80` × 0.625 ms). Classic BT memory released; BLE only. Targets ESP32-WROOM/WROVER (ESP-IDF 4.2 era), **not ESP32-S2** (no BLE).
- **Hardware fit:** CTF boards are ESP32/ESP32-S3 with BLE — M87 advertiser is a pure firmware port, no add-on needed. (If a non-BLE variant board is ever used, it needs a BLE-capable ESP32 add-on, ~$5–8.)

### Key rotation — the real mechanics, and the correction this pull establishes

- **Genuine Find My accessories** do not advertise one key forever: the accessory's key material rolls — a new advertisement key/address pair is derived and rotated in on a period (Apple's accessory spec design; popularly ~15 minutes) so that no single identity persists, while the owner, holding the master/private key material, can derive every past and future advertisement key and fetch/decrypt all reports. Rotation is precisely what makes a *legitimate* lost tag hard for a third party to follow, and it's what Apple's unknown-tracker alert logic keys off (an identity seen travelling with you over time).
- **OpenHaystack's ESP32 PoC does none of this** — one key, one address, forever (see above). The macOS side generates one keypair per accessory.
- **The high-rate rotation in the 709lab reel** (load thousands of keys, rotate every ~30 s — some retellings say a new key every 15 minutes across a large key pool — so a phone "never sees the same tracker twice" and the unknown-tracker alert never fires) is therefore **not an OpenHaystack feature we pulled**; it is a customisation layered on top of this static-key advertiser (pre-provision many keypairs, step the key partition / in-RAM key + address on a timer). Record it as an implementation task for M87, not as upstream behaviour. (Offensive use of that customisation is outside this brief; what follows is the Blue-side consequence the adoption order asked for.)

### M17 Blue fingerprint: rotation rate itself is the signal

For the M17 BLE tracker scanner, this pull gives a concrete, implementable detection rule:

- A Find My advertiser is recognisable on the wire regardless of key: Apple company ID `0x004c`, Offline Finding type `0x12`, fixed 31-byte structure above. Key rotation changes the *identity bytes*, not the *format*.
- **Fingerprint = identity churn within one RF origin:** many distinct Offline-Finding identities (distinct random addresses + distinct embedded key bytes) appearing in a short window, from consistent RSSI / a consistent moving locus, with a regular inter-identity period (~30 s in the reel's aggressive variant; ~15 min is the benign accessory cadence). One identity persisting = static-key beacon (stock OpenHaystack — itself a fingerprint: real AirTags don't sit still on one key). Identities churning far faster than the accessory cadence, none persisting long enough to trigger a phone's unknown-tracker alert, = a deliberate rotation pool.
- Scanner implementation notes: log (timestamp, address, key-bytes hash, RSSI) for every `0x004c/0x12` advertisement; cluster by time-proximity + RSSI continuity; report cluster size, rotation period histogram, and estimated pool size. That cluster — not any single advertisement — is the M17 detection object. This detects the *class* even though no single identity can be followed, which is exactly the gap the reel demonstrates against phone-side alerts.

---

## TagTinker ESL (M446)

### Source status: PULLED

- **URL:** https://github.com/i12bp8/TagTinker (canonical — matches the repo the search surfaced and the 709lab TagTinker reel's credit line; a mirror exists at `playrzr/TagTinker.fap`, not used)
- **Local path:** `~/workspace/esp32-firmware-project/sources/tagtinker/`
- **HEAD:** `a906ed32ce025d9b350ec6e7f533d093be9be2b1` (2026-09-17, "Merge pull request #63 from i12bp8/copilot/fix-lint-actions-job")
- **License:** GNU General Public License v3.0 (GPL-3.0) — `LICENSE`; source files carry `SPDX-License-Identifier: GPL-3.0-only`.
- **Clone:** `git clone --depth 1` (shallow). Current version in tree: **TagTinker V2.1**.
- **Built on:** furrtek's public ESL reverse engineering — research at furrtek.org/?a=esl and the **PrecIR** reference implementation (github.com/furrtek/PrecIR). TagTinker's README credits furrtek as the underlying protocol/signal work; NFC tag decoding contributed by 7h30th3r0n3.

### What it is

Flipper Zero app (C, built with `ufbt`, source-first — no `.fap` releases) + a single-file browser image preparer (`web-image-prep/`, hosted at i12bp8.github.io/TagTinker) for writing custom images/text to **infrared** electronic shelf labels. Flow: identify tag (type barcode, or NFC-scan the tag's NTAG/Ultralight chip) → prepare a BMP in the web tool (dither, Oklab 3-colour quantisation, per-profile sizing) → drop it in `apps_data/tagtinker/dropped/` on the Flipper SD → `Targeted Payloads → <tag> → Set Image` → e-ink redraws in ~10–60 s. No authentication anywhere in the protocol — in the Flipper team's words quoted by the README, "the whole security was relying on obscurity of protocol."

### IR protocol material (read as text: `protocol/tagtinker_proto.h`, `ir/tagtinker_ir.h`, README)

- **Addressing:** the 17-character barcode encodes the target — `tagtinker_barcode_to_plid()` derives the 4-byte PLID used by all addressed frames; the **type code is digits 13–16** and selects the profile (width/height, dot-matrix `0x85` vs segment `0x84` kind, mono/red/yellow colour) from the built-in profile table. Broadcast frames also exist (page/debug) that address every listening tag.
- **Frame layer:** max frame 96 bytes; CRC16 over the wire format (`tagtinker_crc16`); image upload = one parameter frame (byte count, compression type, page, width/height, x/y) followed by data frames of **20 image bytes per frame** (`TAGTINKER_IMAGE_DATA_BYTES_PER_FRAME`), wrapped in wake/ping → params → data → refresh sequences (`tagtinker_build_image_sequence`). Tags need a wake ping before most addressed commands.
- **Image encoding:** 1 bit/pixel raw or the tag's RLE compression (auto-selected); two-plane encoding for accent-colour (red/yellow) tags. Notable profile quirk in-tree: type 1626 (SmartTAG Color 2.6, 296×152 glass) uses a width/height-swapped wire format and a page remap (store barcode lives on page 1; image goes to page 2).
- **IR transport:** zero-allocation RLE streaming engine out the Flipper's IR LED; repeats sent with **PP4 timing** (`tagtinker_ir_transmit`, high bit ignored for legacy saved data). The protocol layer is platform-thin — the repo's own FAQ states the IR protocol "is simple enough to drive from other cheap microcontroller hardware, such as an ESP32 and an IR LED."
- **Hardware warning worth carrying into M446:** many IR ESLs keep firmware/address/display data in **volatile RAM** — remove or fully discharge the battery and the tag loses its programming and is usually unrecoverable without the original base station. Bench rule: never pull a fixture tag's battery.
- **Also in tree (secondary):** `esp32-wifi-fw/` — an ESP32-S2 Flipper WiFi-devboard firmware, and `cloud-plugins/` — a worker serving live-rendered tag designs (crypto cards, weather tiles) over that link. Optional upstream extras; not core to M446.

### Scope correction for M446 — IR vs 2.4 GHz

- **Upstream TagTinker is IR-only, full stop.** README is explicit: "TagTinker has no way to drive ESLs that are updated over radio" — SES-imagotag VUSION labels use a proprietary **2.4 GHz** radio (BLE support announced 2023), Hanshow Stellar Pro-266 / Nebular Pro-346 are RF at **2402–2480 MHz**. Its NFC scan cannot distinguish an IR tag from a radio tag; it only decodes the NFC-carried ID.
- So M446's requirement list keeps **both** transports, from different sources:
  - **IR transport — covered by this pull:** protocol, profiles, frame/CRC/RLE material above. **Hardware fit for CTF:** the CYD build needs an IR LED add-on (~$2–5) — CTF's existing IR TX/RX adapter row already covers this; the Flipper is not required.
  - **2.4 GHz transport — NOT in this repo:** must come from a separate source (proprietary VUSION/Hanshow-class protocols). Needs a 2.4 GHz radio add-on (~$5–10, e.g. an nRF24-class module) for the non-BLE variants; BLE-based labels are reachable from the ESP32's own radio. Flagged as an open sourcing item for M446, not as covered by TagTinker.

---

## Pull summary

| Source | Status | Path | HEAD | License |
|---|---|---|---|---|
| Flocku (709lab) | NOT FOUND — no cloneable repo located; search trail + near matches above | — | — | — (DeFlock data: OSM ODbL; FoggedLens code MIT) |
| OpenHaystack | Pulled | `sources/openhaystack/` | `ea05dadb9e6e71075ef08afb5c2087302fbb7210` | AGPL-3.0 |
| TagTinker | Pulled | `sources/tagtinker/` | `a906ed32ce025d9b350ec6e7f533d093be9be2b1` | GPL-3.0 |

All sources read as text only. Nothing was built, run, installed, or executed.

---

# Clean-room build briefs — Dec 24, 2026 (Clean-Room Build Rule)

Written Dec 24, 2026 under the Clean-Room Build Rule in `SPEC-LOCKED.md`
(Joshua, Dec 24, 2026, 2:52 AM ET), which supersedes the old
"proprietary = inspiration only" rule for the items below. These briefs
close out the eight Pager capabilities that had no open implementation in
the merge pool, the Pager's Linux base, and the OpenStick node.

**Method.** Each capability was analysed at implementation level wherever
a source exists to read: what it does end-to-end, its inputs and outputs,
the protocols and data formats it speaks, its observable behaviour, and
its public documentation and interfaces. The deliverable of that analysis
is an original functional specification in our own words, and CTF's build
is written from the specification — our own code, our own design, our own
command and file-format names wherever a name is ours to choose.

**Hard boundary.** No proprietary or licence-restricted source code,
assets, UI text, or design files are copied into this project or into
these briefs. Where a brief describes a behaviour in detail, the detail is
a functional requirement (what the finished CTF feature must do), not a
reproduction of anyone else's implementation.

**Evidence basis** is stated per brief, per Joshua's Dec 24, 2026,
2:55 AM ET clarification:

- **code-read** — the relevant source was read at implementation level
  (functions, algorithms, protocol handling), and the brief rests on that
  reading.
- **docs** — no source exists to read, or the source is closed; the brief
  rests on public documentation and the documented behavioural envelope
  only, and says so plainly.
- **observed behaviour** — the brief rests on documented, externally
  observable behaviour of the reference device or service.

**Confidence Rule amendment (Joshua, Dec 24, 2026, 3:08 AM ET).** After
these briefs were written, Joshua added the Confidence Rule (amendment
to the Clean-Room Build Rule in `SPEC-LOCKED.md`): clean-room
reproduction requires code-level source material; a docs-only basis is
not enough confidence to reproduce a feature, and such items are cut.
Applied to this section: **CR-5 (M629) is CUT** — its brief is marked
superseded-by-cut and retained for the record only. **CR-1 (M630)
survives** on a recorded judgment (hardware integration on vendor SDK
code, not a docs-only reproduction — reasoning in its evidence basis).
**CR-6 is retained as a substitution note, not a build brief** (it
reproduces nothing — reasoning at its head). CR-2, CR-3, CR-4, CR-7
(code-read) and CR-8 (open source) stand unchanged.

**Adapter Rule, as amended (Dec 24, 2026, 2:52 AM ET).** Add-on hardware
is named with its price in every brief. There is **no price limit** on
add-ons — they cost what they cost, and price is never a blocker, a cut
reason, or a limitation in any brief below. Prices are approximate street
prices at writing time and will drift; the component class is the
requirement, not the exact SKU.

**How to read each brief.** Functional spec (behaviour, inputs, outputs,
edge cases) · original implementation plan for CTF (modules, data flow,
matrix row) · add-on hardware with price · evidence basis · what only
bench testing can settle.

---

## CR-1 — Tri-band recon, 2.4 / 5 / 6 GHz (M630)

### Functional spec

- **Behaviour.** One recon surface that sweeps all three Wi-Fi bands —
  2.4 GHz, 5 GHz, and 6 GHz — and presents a single unified picture:
  access points, clients, probe activity, and capture files, regardless
  of which band or which radio produced them. Per band the feature
  performs channel hopping on a configurable plan, passive monitor-mode
  collection, targeted channel lock for examination, and PCAP capture.
  5 and 6 GHz records carry the fields those bands add: channel width,
  operating class, 802.11ax capability information, and — on 6 GHz —
  discovery via the band's own mechanisms (preferred scanning channels,
  unsolicited probe responses, and reduced-neighbour information carried
  from the other bands), because 6 GHz access points are not reliably
  found by naive active probing.
- **Inputs.** Band selection (any subset of 2.4 / 5 / 6), a channel plan
  per band (channel list, dwell time, channel widths to attempt),
  engagement filters (SSID filter, client MAC filter, each allow or
  deny), a capture toggle per band, and a target lock (channel, or a
  known AP whose channel is followed).
- **Outputs.** A unified recon database whose records are
  band-tagged but schema-identical across bands (BSSID, SSID, band,
  channel, width, RSSI, security suite, client associations, probe
  history, first/last seen); per-band packet-rate statistics for the
  recon UI; PCAP files per band or per session, plus handshake-format
  exports where a capture contains a complete exchange; a coverage
  report stating which channels were actually visited, so a quiet band
  is never presented as an empty band when it was merely unscanned.
- **Edge cases.** DFS channels in 5 GHz are passive-only and may be
  silent for long periods — the channel plan must mark them listen-only
  and must not count short dwells as coverage. 6 GHz availability and
  permitted channels depend on the regulatory domain; the domain is an
  explicit setting, never guessed from a single observation. Wide
  channels (80/160 MHz) mean a monitor radio parked on one primary
  channel sees only part of the traffic; the spec records the capture
  width alongside every capture file. Radios differ: if the fitted
  companion covers only 2.4 + 5 GHz, the UI shows 6 GHz as
  hardware-gated with its requirement note, per the project's
  show-don't-hide rule — never as a silent absence.

### Original implementation plan for CTF

- **Modules.** A `companion_radio` abstraction in the firmware: one
  interface (set band/channel/width, stream decoded frame summaries,
  stream raw capture, report radio capabilities) with two backends.
  Backend A is an ESP32-C5 companion board speaking a framed serial/USB
  link protocol of our own design — the C5's radio is confirmed
  dual-band 2.4 + 5 GHz Wi-Fi 6, which closes the 5 GHz half of this row
  inside the ESP family. Backend B is a USB Wi-Fi adapter hosted by the
  M626 Linux node (CR-7), which is where 6 GHz lives. Above the
  abstraction: `band_scheduler` (merges the per-band channel plans into
  one visit order), `recon_merge` (writes both backends' output into
  the one recon database), and `capture_store` (PCAP writing and
  rotation on SD / node storage).
- **Data flow.** Companion radio → frame summaries and raw capture over
  the link → `recon_merge` normalises to the shared record schema →
  recon database + live UI feed; raw capture → `capture_store` with a
  sidecar index (band, channel, width, timestamps) so captures stay
  interpretable off-device.
- **Matrix row.** M630. This brief also supplies the radio substrate
  that CR-2 (dual-radio) and the 5/6 GHz parts of CR-3 and CR-4 stand
  on.

### Add-on hardware (no price limit)

- ESP32-C5 DevKitC-1 companion board — ~$15. Covers 2.4 + 5 GHz.
- Tri-band USB Wi-Fi adapter of the MT7921 class, hosted on the M626
  node — ~$50–70. Covers 6 GHz (and duplicates 2.4/5 as a second
  receiver). One adapter class is required for 6 GHz; there is no
  ESP-family part that provides it.
- Powered USB hub for the node when the adapter and the stick share a
  host port — ~$15.

### Evidence basis

**Docs.** The ESP32-C5's dual-band 2.4 + 5 GHz Wi-Fi 6 capability is
taken from Espressif's own datasheet for the part, which closes the
5 GHz half of the row on a primary source. The 6 GHz requirement and the
MT7921-class adapter route rest on public documentation of that adapter
class and of Linux monitor-mode support for it. The target behaviour
(three-band recon presented as one surface) is the Pager capability as
documented in Hak5's public material. No restricted source was needed —
or read — to specify the radio requirements.

**Confidence Rule judgment (Dec 24, 2026, 3:08 AM ET): SURVIVES.**
Joshua's Confidence Rule cuts docs-only reproductions; this brief is
not one. The implementation rests on code-level material throughout:
Espressif's own ESP-IDF SDK (open source) is the code base for the C5
backend; the open Linux mac80211 / mt76 driver stack is the code base
for the node backend; the recon behaviour above the radios is CTF's
merged pool code (the Marauder-class monitor-mode rows); and Kismet
(GPL) is a further open implementation of the same unified multi-band
recon behaviour. The datasheet's role is narrow and proper: it
establishes a hardware fact (the C5 is a dual-band 2.4 + 5 GHz Wi-Fi 6
part) — the same role datasheets play in every integration brief in
this project. The only Pager-derived element is the presentation idea
(three bands as one recon surface), and presentation is CTF's own
design layer everywhere. No proprietary behaviour is reproduced from
documentation, so the rule does not cut this row.

### What only bench testing can settle

Whether the C5's monitor/promiscuous support in the current SDK is
complete enough on 5 GHz (channel-width handling, ax frame decoding) to
serve as Backend A without falling back to the node for 5 GHz as well;
real 6 GHz discovery rates under each discovery mechanism; MT7921-class
adapter stability on the node's ARM64 build under sustained capture;
and actual throughput when two backends stream into one recon database.

---

## CR-2 — Dual-radio simultaneous operation (M631)

### Functional spec

- **Behaviour.** Two radios work at the same time with divided labour:
  one radio continues recon — channel hopping, probe logging, capture —
  while the second radio hosts an access point (rogue AP, enterprise
  rogue AP, or a client uplink keeping associated clients online).
  Neither role pauses the other. Both roles write into the same recon
  database on a shared clock, so an event seen by the recon radio (a
  client probing, a deauthentication burst) can be correlated with an
  event on the AP radio (the same client associating) in one timeline.
  Engagement filters apply to both radios from one configuration.
- **Inputs.** A role assignment per radio (recon / AP / uplink /
  idle), the AP configuration for the AP radio, the channel plan for
  the recon radio, and a coordination policy: whether the recon radio
  may dwell on the AP radio's channel (for correlation) and how often.
- **Outputs.** One merged, timestamp-ordered event timeline; per-radio
  status in the UI (role, channel, client count, packet rate); a
  single loot store for captures and credentials from both radios; and
  an explicit degraded-mode indicator whenever the device falls back to
  one radio.
- **Edge cases.** If the companion radio disconnects or fails, the
  device must degrade to single-radio time-slicing and say so on
  screen — it must never silently stop recon while an AP is up, or
  silently drop the AP to resume recon. Two radios on nearby channels
  interfere with each other; the channel plan must treat the AP radio's
  channel and its neighbours as costly for the recon radio, not free.
  If both radios are asked to lock the same target channel, the
  coordinator merges the requests instead of fighting over dwell time.

### Original implementation plan for CTF

- **Modules.** A `radio_role_manager` that owns role assignment and
  re-assignment; a `session_coordinator` that arbitrates channel and
  dwell requests between the two radio backends (built on the CR-1
  `companion_radio` abstraction — the main board's radio is backend
  zero, the companion is backend one); a `clock_sync` discipline (one
  monotonic session clock, both backends timestamp against it at the
  link layer); and a `correlation_view` in the recon UI that renders
  the merged timeline. The modular split — probe handling, per-station
  state, access control, and credential handling as separate subsystems
  rather than one monolith — follows the architecture that the open
  MANA lineage demonstrates; see CR-3/CR-4 for the subsystem list.
- **Data flow.** Each backend streams frame summaries and role events
  → `session_coordinator` stamps and orders them → recon database and
  loot store → UI timeline. AP-side association events travel the same
  path as recon-side observations; there is one event bus, not two.
- **Matrix row.** M631. CR-3 and CR-4 each assume CR-2 when they run
  concurrently with recon; either can also run alone in a
  single-radio, recon-paused mode that the UI labels as such.

### Add-on hardware (no price limit)

- Second radio, one of: an ESP32-C5 DevKitC-1 companion board (~$15,
  also the CR-1 5 GHz backend), a second ESP32-S3 development board
  (~$12–15, 2.4 GHz only), or a second USB Wi-Fi adapter on the M626
  node (~$20–40, required instead if the AP role is the enterprise
  stack in CR-4, which runs on the node).

### Evidence basis

**Docs** for the target behaviour — simultaneous monitor-plus-AP
operation is a documented Pager capability, described in Hak5's public
material; no Pager source exists to read. **Code-read** for the
implementation shape: the open hostapd-mana lineage was read at
implementation level, and its separation into dedicated subsystems
(probe handling, per-station state, ACLs, EAP, WPA) is the evidence
that the role/subsystem split above is buildable as specified. The
coordination and degraded-mode rules are CTF-original requirements,
written because the reference documentation does not specify failure
behaviour.

### What only bench testing can settle

Self-interference between the two radios at real distances and antenna
placements (including both radios inside one enclosure); sustained
throughput of the AP role while the recon radio hops; clock drift
between backends over a long session and whether link-layer stamping
keeps correlation accurate; and phone-client behaviour when the uplink
role is active.

---

## CR-3 — Targeted unicast Beacon Response (M632)

### Functional spec

- **Behaviour.** The device listens for probe requests. For each probing
  station it builds and keeps a per-station preferred-network list
  (PNL): the set of SSIDs that station has probed for. When a station
  probes, the device answers **that station only** — probe responses
  and beacons addressed to the station's own MAC address, naming the
  SSIDs from that station's PNL — instead of broadcasting an SSID pool
  for everyone to see. Two operating modes: **loud**, where directed
  responses are sent for any probed SSID that passes the filters, and
  **stealth**, where the device answers only stations and SSIDs that
  match an explicit allow configuration and otherwise stays silent.
  Directed responses are rate-limited per station so one probing client
  cannot make the device flood the channel.
- **Inputs.** Mode (loud / stealth), an SSID filter (allow list, deny
  list), a station MAC access-control list (allow / deny), a per-station
  response rate limit, and the set of open-network security parameters
  to present in responses.
- **Outputs.** Per-station PNL records (station identifier, SSID list,
  first/last seen, response count); a response log (which station was
  answered, for which SSID, when); association events when a station
  acts on a directed response and joins the companion rogue AP (CR-2
  supplies the AP role); and an export of captured credential material
  in the standard offline-analysis formats the wider tooling ecosystem
  uses — WPA handshake captures and half-handshake records — so results
  are usable outside the device.
- **Edge cases.** Modern clients randomise their MAC addresses, so a
  per-station PNL keyed only on MAC fragments quickly. The spec
  therefore includes a **re-linking** function: stations are scored for
  sameness using stable observable signatures — the information-element
  fingerprint of their probes, supported-rate sets, sequence-number
  behaviour, and SSID-set overlap — and PNL records merge only above a
  confidence threshold, with the merge shown as an estimate, never as
  certain identity. A station probing with an empty (wildcard) probe
  gets no directed SSID response (there is nothing to answer with) but
  is still logged. Deny-listed SSIDs and stations are never answered,
  in either mode, and a deny match outranks an allow match.

### Original implementation plan for CTF

- **Modules.** `probe_ingest` (parses probe requests into station
  observations); `pnl_store` (per-station PNL persistence with the
  re-linking scorer, `taxonomy_linker`, as a separate component so its
  confidence logic can be tested in isolation); `directed_responder`
  (constructs and transmits unicast probe responses and beacons through
  the active radio backend); `acl_engine` (SSID filter + MAC ACL +
  mode, evaluated in that order, deny-first); and `mana_logger`
  (response log, association events, credential-export writer). This
  subsystem decomposition — dedicated probe handling, per-station
  state, ACL, and credential-output modules — mirrors, as a functional
  architecture, the dedicated MANA subsystem modules identified in the
  code-read analysis; every module here is specified from behaviour and
  written by us.
- **Data flow.** Probe frame → `probe_ingest` → `pnl_store` update →
  `acl_engine` decision → `directed_responder` transmits (or silence)
  → `mana_logger` records the decision either way, so a decision *not*
  to answer is as auditable as a response. Association follow-through
  arrives via the CR-2 AP role's event stream.
- **Matrix row.** M632. Distinct from the pool's broadcast SSID-pool
  beacon features (Marauder/Bruce lineage): those advertise to
  everyone; this row answers one station at a time, and the matrix
  keeps them as separate rows for exactly that reason.

### Add-on hardware (no price limit)

- None for 2.4 GHz operation on the main board's radio, subject to the
  bench question below. For directed response on 5/6 GHz, the CR-1
  companion hardware applies (ESP32-C5 DevKitC-1 ~$15; MT7921-class USB
  adapter on the node ~$50–70).

### Evidence basis

**Code-read.** The open MANA lineage (hostapd-mana) was read at
implementation level: its dedicated subsystem modules for probe
handling, per-station state, access-control lists, EAP, and WPA; its
configuration surface (stealth versus loud mode, SSID filter, MAC ACL,
credential output, half-handshake export); its per-station PNL model
and directed probe-response algorithm; and its taxonomy signatures for
re-linking randomised MACs. The functional spec above is written from
that reading, restated as behaviour CTF must implement. Berate_ap is
named in the matrix as a second, smaller reference in the same lineage.
No Hak5 source exists or was used — the Pager-side fact is only that
the capability exists in the Pineapple line and is folded into its
current mimic behaviour, which is **docs**.

### What only bench testing can settle

Whether the ESP32 radio path can transmit correctly-formed unicast
beacon frames (as opposed to unicast probe responses, which are the
easier frame) at the required timing, or whether directed beacons must
route through the Linux-node radio; response latency from probe to
directed answer on each backend; and how current phone operating
systems actually react — association rates for loud versus stealth
mode, and how often the re-linking scorer is right against a panel of
real, MAC-randomising handsets.

---

## CR-4 — Evil Enterprise: WPA-Enterprise rogue AP credential capture (M633)

### Functional spec

- **Behaviour.** The device operates a WPA-Enterprise (802.1X) rogue
  access point presenting a chosen SSID, terminating the EAP exchange
  itself. When a misconfigured client — one that does not properly
  validate the authentication server's certificate, or that accepts
  weak inner methods — associates, the feature captures what the client
  offers: its identity (outer, and inner where disclosed) and its
  credential material in whatever form the negotiated method yields:
  a challenge/response pair suitable for offline password testing, or
  — where a client can be steered to a cleartext inner method — the
  password itself. The feature includes the steering behaviour: the
  AP advertises and negotiates EAP method selection in an order that
  tests whether the client will accept a downgrade from a tunneled,
  protected method to a weaker inner authentication, and records
  exactly which methods each client accepted and rejected. A
  certificate presented by the rogue is generated or imported through
  a certificate-wizard flow (subject fields, validity, CA or self-signed)
  so an operator can match the appearance of the network being assessed.
  A hostile-portal adjunct is in scope as a separate, optional stage:
  clients that associate but yield no credential can be presented a
  captive-portal page; portal content is CTF-original, written by the
  operator for the engagement.
- **Inputs.** Target SSID and (optionally) the genuine network's known
  parameters; certificate material or wizard parameters; the EAP method
  policy (which methods to offer, in which order, whether downgrade
  steering is attempted); engagement filters (client allow/deny);
  logging verbosity.
- **Outputs.** A credential loot record per attempt: timestamp, client
  MAC, outer/inner identity, EAP method negotiated, credential material
  in the standard export formats used by offline analysis tools
  (challenge/response in hashcat-ready form; cleartext where obtained),
  and a per-client negotiation transcript summary (methods offered,
  accepted, rejected, where the exchange stopped). A session report
  distinguishing three outcomes per client — credential captured,
  client resisted (validated certificate / refused weak methods), and
  client never attempted — so a resistant client is reported as a
  positive finding, not a failure of the tool.
- **Edge cases.** Correctly configured clients validate the server
  certificate and will not yield anything; that is the expected,
  reportable result, and the feature must not treat it as an error.
  EAP-TLS clients present certificates, not passwords — the transcript
  records the attempt and the absence of password material. Clients
  that pin a specific CA or server name are identified by their
  rejection point in the transcript. The rogue must handle partial and
  abandoned EAP exchanges without wedging the AP for other clients.
  Credential material is sensitive loot: it is stored encrypted at
  rest on the device/node, is excluded from plain-text logs, and is
  exportable only through the deliberate loot-export flow.

### Original implementation plan for CTF

- **Modules.** This feature runs on the **M626 Linux node** (CR-7), not
  on the ESP32 bare-metal firmware — an EAP/RADIUS termination stack is
  a Linux-class workload. Modules, all CTF-original except where a
  standard open component is used unmodified as a component:
  `enterprise_ap` (the AP service on the node's radio, configured for
  802.1X with a local authentication backend); `eap_terminator` (the
  RADIUS/EAP endpoint that runs the method negotiation and applies the
  downgrade policy); `credential_store` (encrypted loot records and the
  offline-format exporters); `cert_wizard` (generates or imports the
  presented certificate and its CA, with the wizard fields the docs
  describe); `portal_stage` (optional captive-portal stage, operator
  content only); and `ent_reporter` (the three-outcome session report).
  The device-side CTF firmware contributes the UI: configuration,
  live attempt feed, and report display, talking to the node over the
  existing device↔node link.
- **Data flow.** Client association on the node radio → `eap_terminator`
  negotiation (policy-driven) → credential material or rejection point
  → `credential_store` + transcript → live event to the device UI →
  `ent_reporter` at session end. Portal stage, if enabled, is entered
  only from an associated-but-unproductive client state.
- **Matrix row.** M633. The row's standing verification flag stays in
  the brief's record: Evil Enterprise is documented for the Pineapple
  line and its comparison material; it is **not confirmed as a named
  Pager panel** in current Pager documentation. It is adopted as a line
  capability on Joshua's order, with that flag attached — the clean-room
  brief does not remove the flag, the build's own verification will.

### Add-on hardware (no price limit)

- The M626 node itself (MSM8916 stick, ~$10 — see CR-7).
- An AP-mode-capable USB Wi-Fi adapter for the node — ~$20–40
  (the CR-1 MT7921-class adapter, ~$50–70, also fills this role and
  adds bands).
- No other hardware. Certificate material is generated in software.

### Evidence basis

**Code-read.** Two open implementations in the MANA/WPE lineage were
read at implementation level as text: hostapd-mana (its EAP and WPA
subsystems, credential output, and half-handshake export, per CR-3) and
eaphammer (its GTC-downgrade behaviour, its hostapd-wpe credential
capture path, its hostile-portal stage, and its certificate-wizard
behaviour). The functional spec's method-negotiation, downgrade,
capture-format, and wizard requirements are written from those readings,
restated as behaviour. The Pager-side provenance is **docs** only, with
the not-confirmed-as-a-Panel flag stated above.

### What only bench testing can settle

The real negotiation matrix: which client operating systems and
supplicant configurations accept which method orders, where each stops,
and which yield challenge/response versus cleartext versus nothing.
Certificate-validation behaviour per client OS version (this changes
between releases and cannot be specified from documentation).
Stability of the node-hosted AP under many simultaneous partial EAP
exchanges. And confirmation, one way or the other, of the Pager-panel
question — which is a documentation question the bench cannot answer
either; it stays flagged until Hak5's docs settle it.

---

## CR-5 — Payload scripting system (M629)

> **⛔ SUPERSEDED — CUT (Joshua's Confidence Rule, Dec 24, 2026, 3:08 AM
> ET).** This brief's evidence basis is **docs only** (see its Evidence
> basis below): the reference payload system is proprietary and no
> source for it exists to read. Under the Confidence Rule (amendment to
> the Clean-Room Build Rule, `SPEC-LOCKED.md`), docs-only is not enough
> confidence to reproduce a feature — "we're not here to make too much
> original shit." **M629 is cut-with-reason on its matrix row.** This
> brief is retained for the record only: it is not a build spec and
> authorizes no build. Two boundaries on the cut: (1) **M246** — the
> on-device scripting interpreter, merged pool code — is unaffected;
> the engine stays, only the Pager payload-system reproduction is cut.
> (2) The pool's own per-target action menus and event/feedback
> patterns (Pager capability-table rows 31–33, mapped to
> Bruce / Marauder / GhostESP code) are merged pool features and are
> unaffected. If source-level material for a payload system ever
> surfaces, this brief can be re-evaluated under the rule.

### Functional spec

- **Behaviour.** A scripting system with three payload classes, matching
  the three ways scripts are launched on the reference device:
  **user payloads** — launched by the operator from a dashboard/list,
  with on-device prompts for their parameters before they run;
  **recon payloads** — launched against one specific discovered target
  (an AP or a client) from that target's detail view, receiving the
  target as context; and **alert payloads** — launched automatically
  by system events (for example: a handshake was captured, a watched
  client connected, a deauthentication flood was detected), able to
  fire feedback (sound, vibration, on-screen notice) and to run a
  scripted response. Scripts are plain-text files stored on the device,
  listed, validated, and run by the on-device runtime; a running
  payload can prompt the operator, log its progress, be stopped, and
  leaves a result record when it exits.
- **Inputs.** Script files placed in the payload library (by USB/SD
  transfer); per-run parameters collected through the prompt primitives;
  for recon payloads, the target record; for alert payloads, the event
  and its attached data (for example the AP and client a handshake
  capture belongs to, with completeness flags).
- **Outputs.** A live run view (streaming log, current prompt, elapsed
  time, stop control); a result record per run (payload, class,
  parameters used — with secrets redacted — exit status, duration,
  loot produced); loot files written to the standard loot area; and,
  for alert payloads, the configured feedback: ringtone, vibration,
  and notice, each independently enable/disable per alert type.
- **UI primitives the runtime must offer scripts.** Prompts and display
  elements of the classes the reference system documents: single-line
  text entry, number entry, IP-address and MAC-address entry (with
  format validation), pick-from-list, confirmation dialog, information
  dialog, spinner/progress indication, and a scrolling log view. A
  script declares the prompts it needs; the runtime renders them with
  the device's own UI, in the device's own wording.
- **Edge cases.** A script that errors, overruns its time budget, or
  requests a prompt nobody answers must terminate cleanly and record
  why — a payload can never wedge the firmware or block the alert
  system. Alert payloads are rate-limited per event type so a busy
  environment cannot queue an unbounded backlog of runs. Scripts that
  invoke red-team actions pass through the project's existing
  hold-to-confirm gate; a script cannot bypass a confirmation the same
  action would require from the UI. Two payloads contending for the
  radio follow the CR-2 coordinator's arbitration, not their own.

### Original implementation plan for CTF

- **Modules.** `payload_library` (storage layout, listing, metadata:
  name, class, declared prompts, declared permissions); `payload_validator`
  (parse and permission check before a payload is runnable);
  `payload_runtime` (the execution host, built on the project's one
  on-device scripting runtime — the JavaScript interpreter on matrix
  row M246 — with a CTF-original API surface: recon-database query,
  target context, prompt calls, logging, loot writing, alert raising,
  radio actions through the coordinator); `prompt_ui` (the primitive
  renderers); `alert_dispatcher` (event bus subscription, per-type
  enable/disable, rate limiting, feedback driver for buzzer/vibration/
  LED); and `run_ledger` (result records). The scripting language,
  command names, and API are CTF's own design, adopting the reference
  system's *model* — plain-text scripts, three launch classes, rich
  on-device prompts — and none of its language or text.
- **Data flow.** Library file → validation → launch (operator, target,
  or event) → prompts via `prompt_ui` → runtime executes against the
  API surface → log stream to run view, loot to storage, result to
  `run_ledger`; events from capture/detection features → `alert_dispatcher`
  → matching alert payloads + feedback.
- **Matrix row.** M629. M246 remains the engine row; M629 is the
  payload system (classes, lifecycle, prompts, alert dispatch) built
  on it. The two rows cross-reference each other.

### Add-on hardware (no price limit)

- None required. Optional feedback hardware for alert payloads where a
  board lacks it: PWM buzzer ~$2, vibration motor ~$3 — both already
  covered by the project's existing feedback-adapter notes.

### Evidence basis

**Docs only — stated plainly.** No source exists to read: the reference
payload system is proprietary and its scripts were not read for this
brief. The brief is a behavioural-envelope specification written from
Hak5's public documentation — the three payload classes, their launch
contexts, the prompt/dialog primitive classes, and the alert-event
categories are all documented behaviour. Everything below that level
(the runtime API, file layout, ledger) is CTF-original design, and is
labelled as design, not as recovered behaviour.

### What only bench testing can settle

Interpreter memory and speed headroom on the target boards under
realistic payload sizes; prompt latency and screen redraw behaviour on
the CYD-class display; alert-dispatch timing from capture event to
feedback; and SD-card wear/lifetime under run-ledger and loot write
patterns.

---

## CR-6 — Linux-base substitution (Pager capability #35)

> **Status under the Confidence Rule (Joshua, Dec 24, 2026, 3:08 AM
> ET): RETAINED AS A SUBSTITUTION NOTE — not a reproduction brief, and
> it authorizes no build by itself.** The rule cuts features whose
> reproduction would rest on documentation alone. This brief
> reproduces nothing: it explicitly declines to recreate the reference
> device's Linux base on the handheld and instead records where each
> base capability lives in CTF — the device's own shell/module system,
> and the M626 companion node, whose build brief (CR-7) is
> code-grounded. The docs-only envelope below (shell, packages, SSH,
> services) is generic Linux fact used to draw the substitution map,
> not proprietary behaviour being reverse-engineered. Flagged as a
> judgment call in the Confidence Rule pass report, per the rule's
> flag-don't-hide instruction.

### Functional spec

- **Behaviour.** The reference device offers a full Linux root base:
  an interactive shell, user-installed applications and packages, SSH
  access, and long-running services, all on the device itself. CTF's
  hardware is bare-metal/RTOS and has no on-device Linux, so this
  capability is delivered as a **substitution**, in two parts, and the
  brief records it as a substitution rather than pretending parity:
  (1) on-device, CTF's own shell and module system covers the
  interactive-command and extensibility roles at firmware level; and
  (2) every capability that genuinely requires a Linux kernel or
  userland — monitor-mode drivers for companion radios, the EAP/RADIUS
  stack, DNS services, containers, SSH, package-managed tooling —
  runs on the M626 companion node (CR-7), which is a full Linux
  machine paired with the device. The device UI must show, for any
  node-backed feature, that the node is its home, and whether the node
  is present.
- **Inputs.** Operator commands (device shell, or SSH to the node);
  feature invocations from the device UI that route to node services;
  node presence/absence.
- **Outputs.** Shell sessions on both tiers; node service status
  surfaced on the device; a capability map (below) that is also the
  user-facing answer to "where does this run?".
- **Substitution map (the spec).**

  | Reference-base capability | CTF substitute | Residual gap |
  |---|---|---|
  | Interactive root shell on the device | CTF serial/USB shell + module system on-device; full root shell by SSH on the node | No Linux shell on the handheld itself |
  | User-installed packages / apps | CTF modules on-device; real package management on the node | On-device extensibility is module-shaped, not package-shaped |
  | SSH root access | SSH to the node; device reached over its USB/serial console and node link | None material |
  | Long-running background services | Node services (CR-7) with device-side status | Services stop if the node is absent — must be shown, not hidden |
  | Linux radio drivers (mac80211 monitor/AP) | Node-hosted adapters (CR-1/CR-2/CR-4) | None, when the node is present |
  | Filesystem-level loot and logs at Linux scale | Node storage + device SD, one loot model across both | Sync behaviour is CTF design, bench-verified |

- **Edge cases.** Node absent: every node-backed feature shows its
  requirement note and the device continues with its full on-device
  feature set — absence degrades, it never faults. Node present but a
  service down: the device reports the service state, not a generic
  "node error". Commands that would be destructive on either tier pass
  the project's existing confirmation rules.

### Original implementation plan for CTF

- **Modules.** `device_shell` (on-device command shell over USB/serial,
  command set is CTF's own); `module_registry` (on-device module
  install/enable/list, the firmware-level analogue of packages);
  `node_link` (device↔node session: discovery, health, service
  inventory, request routing); `node_agent` (the node's half: service
  supervision, status reporting, loot sync — specified fully in CR-7);
  and `capability_router` (the feature-level routing table implementing
  the substitution map, so a feature declares "device", "node", or
  "either" once, in one place).
- **Data flow.** UI invocation → `capability_router` → local module, or
  `node_link` request → `node_agent` → service → result and status back
  over the link → UI. Health flows continuously the other way: node
  agent → link → device status surface.
- **Matrix row.** No new row — as the matrix already records, this is a
  substitution, not a feature. This brief is the specification the
  matrix's Part L note points to; M626/CR-7 is where the node half
  lives as a row.

### Add-on hardware (no price limit)

- The M626 node (MSM8916 stick, ~$10 — see CR-7). Nothing else.

### Evidence basis

**Docs only — stated plainly.** No source exists to read for the
reference device's base (it is a proprietary firmware image on a
Linux/OpenWrt-family base, described in public documentation). The
behavioural envelope above — shell, packages, SSH, services — is
documented behaviour. The substitution itself is CTF-original design:
the project chose its own shell/module system plus a paired Linux node
rather than a Linux handheld, and this brief specifies that choice.
Under the Confidence Rule (Dec 24, 2026) this brief survives precisely
because it reproduces nothing: the substitute's parts are CTF's own
shell/module system and the M626 node, whose build brief (CR-7) is
code-grounded — see the status note at this brief's head.

### What only bench testing can settle

Device↔node link latency and reliability over USB in the field;
service-start ordering and recovery after node power loss; loot sync
behaviour when a session spans a node disconnect; and whether the
status surface keeps up with real service churn without UI lag.

---

## CR-7 — OpenStick companion node, clean-room build (M626 + M627)

### Functional spec

- **Behaviour.** A cheap MSM8916 (Snapdragon 410) 4G USB stick is
  provisioned as CTF's companion Linux node: a small, always-on,
  bus-powered Debian machine that hosts the network-side features the
  ESP32 cannot — principally the DNS-filtering service (M627), the
  enterprise-AP stack (CR-4), companion-radio hosting (CR-1/CR-2), and
  node telemetry and 4G failover for the device. The node presents
  itself to a host over USB gadget interfaces (network + serial),
  joins or offers Wi-Fi, brings up its cellular modem for data, and
  runs its services under a supervisor with status reported to the CTF
  device.
- **Provisioning behaviour (a hard gate, in order).** Identify the stick
  model and board revision → take a full eMMC backup **and** slice out
  the calibration partitions (`modemst1`, `modemst2`, plus `fsg`,
  `fsc`, `persist`, `sec`) into a dedicated calibration store →
  **verify the calibration store is complete before any flash step is
  offered** (these partitions hold the stick's unique IMEI and radio
  calibration; losing them loses the stick's cellular identity
  permanently) → flash the CTF node image → re-inject the stick's own
  calibration → first-boot configuration (hostname, credentials, gadget
  profile, modem APN) → service bring-up and health check. Shutdown
  semantics are halt-not-poweroff: on continuous USB power a full
  poweroff request can bounce the SoC back into a boot with a live
  filesystem; the provisioning and operations flows must use the halt
  path and say why.
- **Inputs.** Stick hardware (model/revision identification data);
  operator configuration (credentials, APN, DNS policy for M627,
  service selection); device-side requests over the node link (CR-6).
- **Outputs.** A running node with: USB gadget network + serial access;
  SSH access; the M627 DNS service (below); a telemetry feed (CPU,
  memory, temperature where available, modem state, service states) to
  the device UI; a node-status LED pattern (power / Wi-Fi / cellular
  states) where the stick's LED is driven; and 4G failover — when the
  LAN path is down, the node's cellular data path carries alert
  traffic.
- **M627 behaviour (the DNS service on the node).** A network-wide
  DNS-filtering resolver runs on the node as an **unmodified, separate
  GPL-3.0 service** (AdGuard Home — open source, pulled into the pool,
  run as-is; it is not clean-room material and none was needed). The
  LAN's router/DHCP points clients at the node's resolver; the node
  applies its filter policy, logs queries, and surfaces
  tracker/malware-domain hits to the CTF feed as a Blue detection
  input. Per-client policy and encrypted-upstream configuration are
  operator settings on the service itself.
- **Edge cases.** Sellers ship look-alike sticks on other chipsets that
  cannot run this stack at all — provisioning must identify the SoC
  before backup, and refuse cleanly. Some stick variants have
  incomplete modem support upstream; a node whose modem never registers
  still delivers every non-cellular function, and reports the modem
  state honestly. Blocklist size is a memory budget on a ~512 MB node:
  the M627 policy must state its list-size ceiling rather than discover
  it by running out of memory. Unsanitised backup images contain the
  stick's IMEI and security material — backups are local-only
  artifacts, never shared; any image shared for support has the
  calibration partitions zeroed first.

### Original implementation plan for CTF

- **Licence position, kept on the record.** The OpenStick repository
  carries **no LICENSE file**, and its README bars commercial use of
  its images and derivatives; firmware binaries in that project remain
  under Qualcomm's own licence. CTF therefore ships **none** of
  OpenStick's images or code. The clean-room node is built entirely
  from public mainline components, each with its own open licence:
  the **lk2nd** secondary bootloader; the **mainline kernel's in-tree
  MSM8916 device trees** for the supported stick boards; a **stock
  Debian arm64** userland; **ModemManager with libqmi** for the modem;
  and the kernel's **configfs USB gadget** framework for the
  network/serial presentation. OpenStick's role in this brief is the
  analysed reference that proved the hardware could do the job and
  documented the provisioning hazards (the calibration gate above is
  written from that analysis); the build itself is an original
  composition of mainline parts.
- **Modules.** `node_image` (the reproducible image recipe: bootloader,
  kernel + device tree, Debian base, service set — a build script and
  a manifest, not a downloaded image); `provision_tool` (identify →
  backup → verify calibration → flash → re-inject → configure, with
  the gate enforced in code, not in documentation); `gadget_profile`
  (configfs gadget composition and host-OS compatibility settings);
  `modem_profile` (ModemManager/libqmi configuration, APN, failover
  routing); `node_agent` (supervision, telemetry, device link — the
  CR-6 counterpart); and `dns_service` (M627: the unmodified resolver
  service, its policy files, and the feed bridge that turns query-log
  hits into CTF Blue events).
- **Data flow.** Provisioning runs host-side against the stick.
  At runtime: LAN clients → node resolver (M627) → upstream DNS, with
  query-log events → `dns_service` bridge → device feed. Device →
  `node_link` → `node_agent` → hosted features (CR-1/CR-2 radios,
  CR-4 enterprise AP) → results and telemetry back to the device.
  Cellular path: modem → ModemManager → failover route for alert
  traffic when LAN egress is down.
- **Matrix rows.** M626 (the node) and M627 (the DNS service on it).
  M626's disposition changes from "run the upstream images as-is" to
  this clean-room node path; the licence facts above stay recorded on
  the row, because they are the reason the clean-room path exists.

### Add-on hardware (no price limit)

- MSM8916 4G USB stick (UZ801-class or another identified-supported
  model) — ~$10. This is the node itself.
- Optional, per hosted feature: MT7921-class USB Wi-Fi adapter
  (~$50–70, CR-1), powered USB hub (~$15). The DNS role needs nothing
  beyond the stick.

### Evidence basis

**Code-read (repository) + docs.** The OpenStick clone in the pool was
read at README level in full — the local clone is effectively a
README-and-assets repository, and the brief states that limit rather
than dressing it up: the stack composition (msm8916-mainline kernel,
HandsomeMod/OpenWrt port, postmarketOS, Debian peripheral support) and
the licence facts are taken from that reading. The clean-room build
path itself is grounded in the public mainline components named above
— lk2nd, the in-tree MSM8916 device trees, stock Debian arm64,
ModemManager/libqmi, configfs gadget — each publicly documented
(**docs**). Installer behaviour and the calibration-partition hazard
are corroborated by the MIT-licensed community installer's
documentation in the pool.

### What only bench testing can settle

Per-board-revision device-tree fit (the supported-stick list has
several PCB revisions that do not behave identically); modem
registration and sustained data on real carriers, per stick variant;
thermal behaviour of a passively-cooled stick under combined
DNS + radio-hosting load; USB gadget compatibility against the actual
host operating systems users plug into; and real memory headroom for
M627 blocklists alongside the other node services.

---

## CR-8 — Meshtastic mesh note (Pager capability #42; M60 / M65)

### Position

Meshtastic is **open source (GPL-3.0)** and never needed clean-room
treatment. It appears in this section only to close the record: the
Pager's mesh capability reaches the same network through a paid add-on
mod; CTF reaches it by adopting the open Meshtastic ecosystem directly,
under its licence, in the ordinary merge-pool way. There is no
behavioural-envelope guesswork here and no restricted source involved.

### Functional spec (the adoption, briefly)

- **Behaviour.** CTF participates in the standard Meshtastic mesh:
  text messaging, position sharing, and node discovery on the
  868/900 MHz LoRa bands, interoperating with stock Meshtastic nodes —
  not a private dialect. Two integration shapes are both in scope and
  the build chooses per board: the ESP32 runs the Meshtastic firmware
  stack as a node in its own right, or CTF acts as a client/controller
  to a companion LoRa node running stock Meshtastic firmware.
- **Inputs / outputs.** Mesh messages and position reports in; mesh
  messages, node list, and position map out; configuration (region,
  channel, node identity) through the standard Meshtastic mechanisms.
- **Edge cases.** Regional band rules are configuration, never
  hard-coded. Mesh traffic is a separate trust domain from CTF's own
  M60 mesh sensing — the two are related rows, not one feature, and
  the UI must not conflate them.

### Implementation plan and matrix rows

Lands on **M60** (mesh sensing, Phase 2 — Meshtastic compatibility is
already an Adapter-First Rule commitment there) and **M65**
(Meshtastic client / node mode). Integration follows the upstream
project's own client protocols and firmware, credited and licensed
GPL-3.0 in the ordinary way; the CTF-original work is the UI surface
(node list, map, chat, packet log — see also M387) and the bridge into
CTF's recon/logging model.

### Add-on hardware (no price limit)

- LoRa module of the SX1262 class for boards without one — ~$15–25.
- Or a complete companion LoRa node of the Heltec / T-Deck class
  running stock firmware — ~$30–50.

### Evidence basis

**Docs** (public Meshtastic documentation) over an **open-source**
codebase available in full — the opposite of a clean-room situation.
No restricted source exists in this item.

### What only bench testing can settle

Interoperability against a panel of stock Meshtastic nodes and firmware
versions; range and duty-cycle behaviour on the fitted LoRa hardware;
and coexistence of mesh traffic with CTF's own M60 sensing on shared
hardware.

---

## M446 sweep note — the 2.4 GHz ESL transport, source by source

M446 (TagTinker ESL) keeps **both** transports, and the earlier brief in
this document established that the pulled TagTinker source covers the
**IR transport only**. This sweep closes the 2.4 GHz side, source by
source, and records one item plainly as not analysable from available
sources.

- **OpenEPaperLink — a reflash route, not stock interop.** OpenEPaperLink
  is an open project that replaces a tag's firmware with its own, after
  which the tag speaks the project's own 802.15.4-based protocol to an
  OpenEPaperLink access point. That is a legitimate CTF capability —
  "reflash a supported tag to an open firmware and drive it fully" —
  but it must be specced and labelled as exactly that: it does not
  interoperate with a tag's stock vendor system, and a reflashed tag
  leaves the vendor ecosystem. Implementation shape: build or buy the
  access-point hardware, support the reflash flow for the tag models
  the project supports, and drive reflashed tags over its protocol.
  **Evidence basis: docs + open source** (the project is open; no
  clean-room question arises).
- **Hanshow / Telink-based tags — an open BLE route exists.** Tags built
  on Telink TLSR-class chips have an open BLE route in the ATC
  TLSR_Paper family of community firmware and tooling: BLE-accessible
  tag behaviour is documented and implemented in the open for that chip
  family. For CTF this is the second 2.4 GHz sub-route: identify the
  tag's chip family first (the tag's NFC-carried identity helps, per
  the TagTinker brief), then use the BLE route where the tag is a
  Telink part. **Evidence basis: docs + open source.**
- **SES-imagotag stock 2.4 GHz protocol — NOT analysable from available
  sources, recorded plainly.** The stock SES-imagotag VUSION-class
  labels speak a proprietary 2.4 GHz protocol from a CC2510-class tag
  radio. There is **no public implementation-level documentation** of
  that stock protocol — no open implementation, no published frame
  format, nothing equivalent to the furrtek material that made the IR
  transport specifiable. Under the Clean-Room Build Rule this item
  therefore has **no functional spec yet, and none is invented here**:
  a spec can only be written after a **bench RF capture of a live
  base-station ↔ tag exchange** (a working vendor base station, at
  least one paired stock tag, and a 2.4 GHz capture rig), analysed from
  the captured frames. Until that capture exists, M446's 2.4 GHz side
  is: IR (specced, TagTinker lineage) + Telink BLE (open route) +
  OpenEPaperLink reflash (open route) — and the SES stock protocol is
  an open bench item, not a brief. **Evidence basis: none available —
  that absence is the finding.**
- **Hardware for the sweep items (no price limit).** IR LED add-on for
  the covered IR transport ~$2–5 (already on the project's IR adapter
  row). Telink BLE route: the ESP32's own BLE radio, no add-on. For
  the bench capture the SES item needs: a vendor base station and
  paired stock tag (second-hand, price varies — recorded as a fixture
  cost, not an adapter), and a 2.4 GHz capture path (an nRF24/CC1101-
  class sniffer build ~$10–20, or an SDR covering 2.4 GHz, ~$30 and
  up). Fixture first, spec second — in that order.

---

*Clean-room briefs written Dec 24, 2026. Sources were read as text only;
nothing in this section was built, run, installed, or executed. Matrix
rows M626, M629, M630, M631, M632, M633 and the Part L introduction were
updated to point here; M446's sweep outcome is recorded on its row.*

---

# KARR research program — coverage plan & starter database report (M93)

*Added Dec 24, 2026 by the KARR research lane (scope + start, not finish).
Passive/defensive research only: published material only, no interaction
with any vehicle or alarm system, no HaleHound code or data (proprietary,
unpublished — inspiration only, per Joshua's rule). Every database fact
below carries a public source; anything not substantiated is a target in
this plan, NOT an entry in the database.*

## The headline finding (read this first)

**A BLE-only KARR cannot reach Joshua's ~80%-of-the-road bar, and the
research proves why.** The overwhelming majority of factory keyless
systems on US roads do not use BLE at all: classic remote keyless entry
(RKE) is one-way sub-GHz RF (315 MHz in North America, 433/868 MHz
elsewhere) from fob to car, and passive keyless entry/start (PKES) adds a
125 kHz LF wake-up from the car — neither is visible to a BLE scanner.
BLE enters vehicle access mainly in two places: (1) Tesla's phone-key /
fob system, and (2) phone-as-a-key / digital-key systems on selected
2021+ models (Car Connectivity Consortium Digital Key, Ford Phone As A
Key, Hyundai/Kia/Genesis Digital Key, BMW Digital Key, GM digital key),
where BLE is the discovery/authentication layer and UWB (CCC Release 3)
does the secure ranging. Aftermarket alarms (Viper/Directed, Compustar)
are likewise overwhelmingly sub-GHz RF fobs; their phone control is
mostly LTE telematics (Viper SmartStart cellular, Compustar
DroneMobile), with BLE only as a short-range add-on (e.g. Viper DS4
direct BLE control, the older Viper VSM50BT Bluetooth module).

Consequence, stated plainly: the BLE-visible slice of the US fleet is a
small single-digit percentage today. Reaching ~80% therefore requires
KARR's database to be **system-family-keyed, not BLE-advertisement-only**:

1. **BLE lane (bare board, as specced):** fingerprints that genuinely
   exist on BLE — Tesla VCSEC vehicles, Tesla BLE fobs, CCC Digital Key
   vehicles, aftermarket BLE modules. Small coverage, highest
   fingerprint precision.
2. **Sub-GHz lane (CC1101 adapter, already in the adapter matrix for
   M49/M54/M105):** frame-level fingerprints of the dominant RKE
   families (KeeLoq-based systems and their successors, Honda's
   resync-prone rolling-code family, fixed-code legacy systems). This
   is where most of the road actually is. **This lane is a scope
   decision for Joshua** — M93 as adopted says "passive BLE"; the
   research lane flags that the 80% bar and the BLE-only scope are in
   tension, and does not silently expand the feature.
3. **Verdict-only context:** some of the highest-prevalence verdicts
   (e.g. Hyundai/Kia missing-immobilizer theft wave) are not RF
   fingerprints at all — the verdict attaches by make/model/year, which
   KARR can only supply when another fingerprint (BLE or sub-GHz) or a
   user-confirmed vehicle in Car Mode identifies the car. The schema
   below supports that; KARR must never guess a model it has not
   fingerprinted.

## Prevalence basis (US vehicles in operation, VIO)

Make-level VIO shares, Experian Automotive Market Trends Q3–Q4 2025 as
reported by Ford Authority (Mar 2026 reports of Experian data) and an
Experian-data summary: **Ford 14.5–14.6% · Chevrolet 13.2–13.3% ·
Toyota 13.1% · Honda 8.5% · Nissan 5.8%** — the top five makes alone are
**≈55% of everything on the road**. Tesla is **≈1%** of VIO (Experian,
via the same summary) despite its outsized share of new EV sales.
Cumulative coverage arithmetic for the bar: top 5 makes ≈55%; adding
GMC, Ram, Jeep (Stellantis/FCA makes), Hyundai, Kia and Subaru takes the
cumulative total to roughly the 80% line; the exact per-make table for
ranks 6–12 was not fully retrievable from public Experian reporting in
this pass and is a Phase-0 verification item (below) — the ~80% mapping
here is a reasoned estimate, not a measured table. Aftermarket: no
dependable installed-base-by-brand public figure exists; the remote-
start/security market literature names **Directed (Viper, Avital,
Clifford, Python, AstroStart, Automate — ≈21% global remote-start share
claimed by one market report, treated as low-confidence)** and
**Firstech (Compustar, ≈19% claimed, same caveat)** as the two dominant
suppliers, with VOXX (Code Alarm, Prestige, FlashLogic), Fortin and
Omega behind them. Aftermarket systems are a small overlay on top of
factory systems, not a separate fleet.

Sources: fordauthority.com, "Ford Most Common Vehicle Brand On American
Roads In Q4 2025" (Experian Q4 2025); shinymetalboxes.substack.com,
"What Do People Drive?" (Experian Q3 2025); marketintelo.com, Vehicle
Remote Start System Market report (Directed/Firstech shares — commercial
market report, low confidence, used for ranking only).

## Ranked target list (road prevalence order)

Status key: **FP** = BLE fingerprint publicly documented ·
**V** = published exploitability verdict research exists ·
**—** = not publicly documented / not yet found.

| # | System family | Road weight | FP | V | Notes |
|---|---|---|---|---|---|
| 1 | GM (Chevrolet/GMC/Cadillac/Buick) factory RKE/PKES | ≈13.2% Chevy alone + GMC/Cadillac/Buick | — (sub-GHz/LF, not BLE) | partial (generic PKES relay, ETH 2011 / ADAC) | Sub-GHz lane target #1 |
| 2 | Ford factory RKE/PKES + Phone As A Key (select 2021+ models) | 14.5% | PAAK: — (no public adv. fingerprint found) | partial (generic relay) | BLE target for PAAK; sub-GHz for the fleet bulk |
| 3 | Toyota/Lexus factory RKE/PKES (incl. KeeLoq-lineage history) | 13.1% | — | partial (KeeLoq cryptanalysis class; CAN-injection theft reporting is out of KARR's RF scope) | Sub-GHz lane |
| 4 | Honda/Acura factory RKE | 8.5% | — (sub-GHz) | **YES — strong**: Rolling-PWN, CVE-2021-46145 (resync) + CVE-2022-27254 (replay, 2016–2020 Civic) | Highest-value verdict research in the field; fingerprint needs the sub-GHz lane |
| 5 | Nissan/Infiniti factory RKE/PKES | 5.8% | — | partial (RollJam tested on Nissan per Kamkar) | Sub-GHz lane |
| 6 | Hyundai/Kia factory — two sub-families: (a) 2011–2022 turn-key models **without immobilizer**, (b) push-button + Digital Key 2 (BLE/UWB, select models) | combined ≈5–6% (est.) | (b): — public adv. fingerprint not found; owner manuals confirm BLE+UWB+ NFC operation | (a) **YES — strong**: HLDI/NHTSA-documented theft wave, ~9M vehicles, immobilizer standard on only 26% of their 2015 models vs 96% industry | (a) is a model/year verdict, not an RF fingerprint; (b) is a BLE target |
| 7 | Stellantis (Jeep/Ram/Dodge/Chrysler) factory RKE/PKES | ≈5–6% (est.) | — | partial (generic relay; KeeLoq used historically by Chrysler per KeeLoq literature) | Sub-GHz lane |
| 8 | Subaru factory RKE/PKES | ≈3% (est.) | — | — (ADAC 2026: no adequately protected Subaru model found — secondary reporting, verify against ADAC list in Phase 1) | Target |
| 9 | VW Group / BMW / Mercedes-Benz PKES + Digital Key | ≈5% combined (est.) | CCC Digital Key: — (spec is CCC-member-only; no public adv. fingerprint) | **inverse verdict**: ADAC found UWB-equipped models (JLR 2018+, VW Group 2019+, BMW, Mercedes, Hyundai/Kia/Genesis UWB models) could NOT be opened by its relay rig — the "protected" verdict class | The database needs explicit NOT-vulnerable verdicts, or KARR will imply risk by silence |
| 10 | Tesla — VCSEC phone key / BLE fob (Model 3/Y/S/X, Cybertruck) | ≈1% | **YES** (canonical dataset records `tesla-vcsec-phonekey` + `tesla-modelx-keyfob`; drafted as starter entries KARR-001/002) | **YES**: NCC Group BLE link-layer relay (2022, Model 3/Y); Wouters et al. Model X fob break (TCHES 2021, patched) | The only family that is BLE-native fleet-wide — done first for that reason, not for prevalence |
| 11 | Aftermarket: Directed family (Viper/Avital/Clifford/Python) incl. DS4 BLE + SmartStart | small overlay | DS4 BLE exists (app listing confirms direct BLE control); adv. fingerprint — | partial (RollJam tested on Viper + Cobra alarms per Kamkar 2015) | BLE fingerprint hunt = bench/source research target |
| 12 | Aftermarket: Firstech Compustar + DroneMobile; VOXX Code Alarm/Prestige; Fortin | small overlay | — (DroneMobile is LTE-first) | — | Targets; expect sub-GHz fob fingerprints to matter more than BLE |

## How the top-N maps to the 80% bar

- **BLE lane alone (targets 10 + the BLE slices of 2, 6b, 9, 11):**
  realistically **≈2–5% of the road** today (Tesla ≈1% + digital-key
  trims of 2021+ vehicles + DS4 installs). It will grow with fleet
  turnover but cannot reach 80% on any near-term horizon.
- **+ Sub-GHz lane (targets 1–8 factory RKE families):** the top-8
  factory families are the ≈80% — coverage is then bounded by how many
  of those families get a substantiated frame fingerprint + verdict,
  which is a research-throughput problem, not a physics problem.
- **Starter set shipped with this plan (see below): ≈1% of the road**
  (Tesla VCSEC fleet). Honest distance to the bar: ~79 points, almost
  all of it behind the sub-GHz lane (scope decided IN Dec 24, 2026,
  3:27 AM ET — an M93 sub-feature) and the Honda/GM/Ford/Toyota
  fingerprint research phases.

**Canonical coverage statement:** both coverage denominators
(BLE-keyless universe vs all vehicles on the road), explicitly labeled,
are stated in one paragraph in §4 of the Phase 1 section below
("Coverage — two denominators"). The ≈1% figure above is denominator
(b), all vehicles on the road.

## Database schema (`repo/data/karr_verdicts.json`)

> **Reconciliation note (Dec 24, 2026):** the starter database was first
> written under a hyphenated filename (2 entries, KARR-001/KARR-002,
> schema below). It has been folded into the canonical dataset
> `repo/data/karr_verdicts.json` and the starter file deleted:
> KARR-001's scan-response fingerprint detail is merged into the
> `tesla-vcsec-phonekey` record, and KARR-002 ships as the
> `tesla-modelx-keyfob` record (11 records total). The shipped dataset
> follows the schema documented in §2 of the Phase 1 section below
> (slug ids; fingerprint/verdict blocks); the schema below is the
> planning sketch the starter set was drafted against, retained for
> the record.

One JSON object per entry, mirroring the `data/atm_malware_wall.json`
layout precedent. Fields:

- `id` — `KARR-NNN`, stable, never reused.
- `system` — human name of the alarm/keyless system family.
- `makes_models_years` — applicability, exactly as bounded by sources
  (never widened by inference).
- `prevalence_note` — road-weight context with its source.
- `fingerprint` — the passive matchers: `radio` (BLE / sub-GHz /
  LF+sub-GHz), `ble_local_name` (exact string or regex, with where it
  appears: advertisement vs scan response), `ble_service_uuids_advertised`,
  `ble_service_uuids_post_connect` (labelled as such — KARR is passive,
  so a post-connect UUID is corroboration, never the primary matcher),
  `ble_manufacturer_id`, `ble_appearance`, `adv_structure_notes`,
  `subghz` (frequency, modulation, frame/chip family — sub-GHz lane).
  Any field not substantiated is `null`, never filled by analogy.
- `verdict` — `class` (relay-vulnerable / replay-or-resync-vulnerable /
  cryptographic-break / missing-immobilizer / protected-uwb /
  no-known-issue-found), `summary` (plain language, the device-detail
  text), `user_action` (the fix/mitigation the source names),
  `patch_status` (unpatched / patched-with-version / redesigned).
- `sources` — array of citable public sources (title + publisher +
  year + URL where public).
- `confidence` — `fingerprint` and `verdict` graded separately
  (high/medium/low) with a one-line basis. An entry ships only if at
  least one fingerprint matcher AND the verdict are each backed by a
  named source.

## Starter database — what is actually in it

The starter set — **2 entries**, first written to the hyphenated
starter file and folded into the canonical
`repo/data/karr_verdicts.json` on Dec 24, 2026 (starter file deleted):

- **KARR-001 — Tesla VCSEC vehicle (phone-key era).** Fingerprint:
  scan-response local name matching `^S[a-f0-9]{16}[CDRP]$` (VIN-derived;
  the vehicle advertises no 128-bit service UUID pre-connect — the
  VCSEC service `00000211-b2d1-43f0-9b88-960cebf8b91e` exists only
  post-connect, recorded as corroboration). Sources: Teslemetry
  python-tesla-fleet-api commit note documenting the name pattern
  (secondary, hence fingerprint confidence medium); yoziru tesla-ble /
  esphome-tesla-ble + Tesla's official vehicle-command library for the
  VCSEC service identity. Verdict: BLE link-layer relay unlocks/operates
  Model 3 (2020, tested) and Model Y (2021, replicated) with the phone
  out of range — NCC Group, Sultan Qasim Khan, May 2022; mitigation per
  NCC: PIN to Drive, disable passive entry. Verdict confidence high for
  tested years, medium extrapolated to the VCSEC fleet.
- **KARR-002 — Tesla Model X key fob (BLE, "Tesla Keyfob").**
  Fingerprint: BLE advertisement device name `Tesla Keyfob` (the fob
  normally advertises non-connectable; the name is part of its BLE
  advertisements per the paper). Source/verdict: Wouters, Gierlichs &
  Preneel, "My other car is your car: compromising the Tesla Model X
  keyless entry system", IACR TCHES 2021 — unauthenticated BLE firmware
  update (TI OAD on the CC2541) + pairing-protocol flaw allowed full
  fob compromise and pairing a rogue fob; Tesla shipped an OTA
  mitigation Nov 2020, so the verdict is recorded as
  patched/historical. Fingerprint confidence high (primary paper),
  current-road applicability low-medium (patch).

Everything else researched in this pass (Honda Rolling-PWN,
Hyundai/Kia immobilizer, KeeLoq class, RollJam/RollBack classes, CCC
Digital Key, Viper DS4, Compustar) is in the target list above, **not**
in the database, because no BLE fingerprint for those systems was
substantiated from public sources in this pass.

## Phased plan to the bar

- **Phase 0 — prevalence lock (short).** Pull the full Experian/S&P
  VIO make/model table (paid or library source) and replace every
  estimate above with measured shares; fix the top-N cut that sums to
  ≥80% and freeze it as the program's denominator.
- **Phase 1 — verdict library for the top-8 factory families**
  (research-only, no fingerprints yet): Honda Rolling-PWN/CVEs,
  Hyundai/Kia immobilizer model/year matrix, KeeLoq lineage per make,
  ADAC per-model relay results (850+ models tested over 10 years;
  obtain the model list), RollBack applicability. Output: verdict
  records keyed by system family, awaiting matchers.
- **Phase 2 — BLE fingerprint completion:** CCC Digital Key
  advertisement behaviour from open implementations and phone-side
  documentation; Ford PAAK, Hyundai Digital Key 2, BMW/GM digital key
  advertisement names/UUIDs from open-source integrations and FCC
  filings (FCC ID records are public and name the radios — Tesla's
  manuals already yielded fob FCC IDs this way); Viper DS4 BLE
  advertisement from public teardowns/filings.
- **Phase 3 — sub-GHz lane — SCOPE DECIDED Dec 24, 2026 (3:27 AM ET): the sub-GHz channel is IN, as a sub-feature within M93 (KARR), via the CC1101 adapter; the research program's scope extends to sub-GHz fingerprints and verdicts under the same provenance discipline as the BLE work:**
  CC1101 frame fingerprints for the Phase-1 families (KeeLoq frame
  structure is documented in Microchip datasheets and the academic
  literature; Honda RKE frame work exists in the Rolling-PWN
  disclosures). Without this phase the 80% bar is unreachable — see
  headline finding.
- **Phase 4 — bench verification (own vehicles/fixtures only):**
  every candidate fingerprint is confirmed against a known vehicle
  before its confidence is raised to high; unconfirmed entries stay
  medium/low and the device UI must show confidence with the verdict
  (M27/M50 plain-language pattern).
- **Phase 5 — Definition Updates packaging:** the JSON ships as a
  signed definition pack (M57), versioned, so the database grows
  without reflashing.

## What could not be verified in this pass

- Full Experian VIO shares for makes ranked 6–12 (only top-5 + Tesla
  were in public reporting); cumulative ~80% mapping is estimated.
- Aftermarket installed-base shares (only low-confidence commercial
  market-report figures for Directed/Firstech).
- Any BLE advertisement fingerprint for CCC Digital Key, Ford PAAK,
  Hyundai Digital Key 2, BMW Digital Key, Viper DS4 or DroneMobile —
  none found in public sources; all are Phase-2 targets, none invented.
- ADAC's per-model protected/vulnerable list (registration-gated);
  brand-level summaries here rest on secondary reporting of ADAC's
  Aug 2026 ten-year review.
- Whether current Tesla firmware has closed the NCC relay class
  (Tesla called it a known limitation in 2022; later UWB/stationarity
  mitigations are reported second-hand and are NOT recorded as a
  verdict change in the starter database).



---

# KARR verdict-database research — Phase 1 (Dec 24, 2026)

**Feature:** M93 KARR (passive BLE car-alarm fingerprint + exploitability
verdict; transmits nothing), generalized by M27 (passive exploitability
verdicts in the device detail view / Car Mode).

**Joshua's decision (Dec 24, 2026, 3:20 AM ET):** KARR is KEPT, but its
database must be built from research — the information is scattered, and
the acceptance bar is coverage good enough to catch ~80% of what's on
the road, weighted by real-world brand/model prevalence. The mechanism
(passive scan → fingerprint match → verdict) was never the problem. The
data is the product. This section is phase 1: source map, data model,
prevalence ranking, the initial dataset, measured coverage, and the gap
report with a phase-2 plan.

**Dataset:** `repo/data/karr_verdicts.json` (schema v1, 11 records —
the starter set's Tesla Model X key-fob record was folded in during
the Dec 24, 2026 reconciliation; see §4).
Every verdict in it cites a public source. No fingerprint field is
filled with anything that was not found in a source — unknown
signatures are recorded as `unknown` with null match fields, never
guessed.

## 1. Source map — where this information actually lives

| # | Source | Yields | Access | Reliability |
|---|---|---|---|---|
| S1 | **Pen Test Partners, "Gone in six seconds? Exploiting car alarms" (Mar 2019)** — hands-on research: bought and fitted Pandora and Viper/Clifford smart alarms (~$5k of kit), found cloud-API IDORs enabling account takeover of ~3M vehicles | **Verdicts** (top-tier: Pandora, Viper SmartStart) + system architecture (CalAmp backend for Viper; Pandora cloud endpoints) | Public blog + conference/BBC coverage | **Highest** — primary research, vendor-confirmed, patched on disclosure |
| S2 | **NCC Group technical advisory — BLE relay vs Tesla phone-as-key (Sultan Qasim Khan, May 2022)** — link-layer BLE relay, ~8 ms added latency, unlock + drive of Model 3/Y | **Verdict** (Tesla; class implications for all BLE-proximity keys) | Public advisory | **Highest** — primary research by the author of the Sniffle BLE sniffer |
| S3 | **Project TEMPA (Martin Herfurt / trifinite, 2019–2022)** + open implementations (**yoziru/tesla-ble**, **esphome-tesla-ble**) + **TesMla** research (fmsh-seclab) | **Fingerprints** — the complete Tesla advertisement signature: iBeacon UUID `74278BDA-B644-4520-8F0C-720EAF059935` in Apple-company-ID manufacturer data, name pattern `S<16 hex>[C/D/P/R]`, VCSEC GATT service `00000211-B2D1-43F0-9B88-960CEBF8B91E` (+0212/0213/0214 chars) | Public slides, GitHub | **Highest** — independently reproduced by multiple open projects |
| S4 | **Sam Curry et al., "Web Hackers vs. the Auto Industry" (Jan 2023)** — 16 brands + suppliers: SiriusXM CVS VIN-only remote control (Honda/Acura/Nissan/Infiniti), Hyundai/Genesis app takeover, Kia camera access, Spireon fleet admin (~15M vehicles) | **Verdicts** (telematics/cloud class — the broadest single verdict source in existence) | Public report | **High** — primary research, all findings patched pre-publication |
| S5 | **RollBack — Csikor et al., Black Hat USA 2022 / arXiv:2210.11923 / ACM TCPS 2024** — replay-and-resync attack on rolling-code RKE; ~70% of tested Asian-market systems vulnerable; chipset split (Microchip KeeLoq vulnerable, TI-based Toyota resistant); CVE-2022-37305 (Honda) | **Verdicts** (UHF RKE chipset class) | Public paper + slides | **High** — peer-reviewed follow-up; note the tested fleet skews Asian-market |
| S6 | **Canis Labs (Ken Tindell) CAN-injection writeup (Apr 2023) + CVE-2023-29389** — headlight-wiring CAN injection, RAV4 stolen in the wild Jul 2022 | **Verdict** (Toyota/Lexus bus class; renders via Car Mode, not BLE) | Public blog + NVD | **High** — primary forensic research on a recovered theft device |
| S7 | **FCC equipment-authorization filings** (FCC OET EAS search; fccid.io mirror) — every US-sold radio module: internal/external photos, user manuals, RF test reports (frequencies, modulations, output power) | **Fingerprints (partial)** — proves a module exists, its radios and bands; label photos confirm model/FCC ID (e.g. Viper VSM550). Does **not** publish BLE advertisement content | Public, free, searchable by grantee/company | **High for RF facts; silent on advertisement payloads** — a phase-2 mining source, not a phase-1 answer |
| S8 | **WiGLE (wigle.net)** — crowdsourced wardriving database; the Android client's SQLite export carries BLE **service UUIDs and manufacturer IDs** per observed device (CSV export drops the UUIDs) | **Fingerprints (minable)** — real-world advertisement signatures at scale, including vehicles, if queried by known lots/dealerships/installers or mined by UUID census | Free account + API; SQLite via the app's backup function | **Medium** — real captures, but sparse per-device metadata and no ground-truth labels; mining is phase-2 work |
| S9 | **Vendor / installer documentation** — Directed dealer manuals (directeddealers.com), Firstech/Compustar product + Crutchfield documentation, Pandora dealer pages (Xatrix UK, Pandora Europe) | **System facts** — which modules have BLE at all (Pandora BT-770/BT-790 tags, Bluetooth 5.0 base; DroneMobile = LTE-first), model taxonomies for the ranking | Public | **Medium-high for existence/radio facts; vendors publish nothing about their own vulnerabilities** |
| S10 | **Bluetooth SIG assigned numbers** (company IDs, member service UUIDs) + **CCC Digital Key public material** | **Fingerprint keys** — company-ID registry is the match key for manufacturer-data advertisements; CCC R3 architecture (BLE discovery + UWB ranging + NFC fallback) defines the OEM class. Full CCC spec is members-only | Public (SIG lists); CCC spec paywalled to members | **High as registries; the per-OEM advertisement behavior is not published** |
| S11 | **CVE/NVD vehicle-security entries** (e.g. CVE-2022-37305 Honda RollBack variant; CVE-2023-29389 Toyota CAN injection) | **Verdicts** (sparse, high-precision anchors) | Public | **High per entry; coverage is a small fraction of published research — most alarm research never gets a CVE** |
| S12 | **ADAC / Thatcham relay-attack test archives** (hundreds of OEM models tested for keyless relay susceptibility, published as consumer results) | **Verdicts (class-level, LF/UHF keyless)** — not BLE fingerprints, but the largest per-model verdict corpus for OEM keyless | Public summaries | **Medium-high** — binary pass/fail per model, methodology varies by year; phase-2 desk source |

**Strongest three sources overall:** S1 (Pen Test Partners — the only
hands-on verdict research on the aftermarket's two biggest smart-alarm
brands), S3 (TEMPA + the open Tesla-BLE ecosystem — the only complete,
reproduced advertisement fingerprint), S2 (NCC Group — the verdict that
defines the BLE phone-key class).

## 2. Data model — `karr_verdicts.json` schema v1

One record per *system* (a brand's alarm/keyless platform, or a named
class where research is class-level). Fields:

- `id`, `system`, `vendor`, `system_type` (`oem_phone_key` /
  `oem_key_fob` / `aftermarket_alarm` / `aftermarket_alarm_telematics` /
  `oem_telematics` / `rke_class` / `vehicle_bus_class`),
  `prevalence_rank` (into §3's table), `detection_channel`
  (`ble` / `subghz-context` / `car-mode-can` / `none`) — a record whose
  channel is not `ble` can never be surfaced by KARR's BLE scan alone,
  and the schema says so on the record itself.
- `fingerprint`: `status` (`documented` / `partial` / `spec-defined` /
  `unknown` / `none-expected`), `band`, `match` {`manufacturer_data`,
  `local_name_pattern`, `service_uuids[]`, `notes`}, `confidence`,
  `sources[]`. **Null match fields are a result, not an omission** —
  they record that phase 1 looked and the signature is not public.
- `verdict`: `category` (`relay-exposed` /
  `remote-compromise-published` / `bus-injection-published` /
  `replay-resync-published` / `cryptographic-break-published` /
  `no-public-research` / `unknown`),
  `status` (`active` / `partially-mitigated` / `historical-patched` /
  `class-level` / `not-assessed`), `as_of`, `summary`, `sources[]`.
  Every summary is traceable to its cited source; `historical-patched`
  verdicts describe a system's published track record, not its live
  posture, and the UI copy must keep that distinction. A
  `no-public-research` verdict is explicitly *not* a clean bill of
  health and must never render as one.

## 3. Prevalence ranking — the denominator for the 80% bar

Weights are phase-1 **estimates** of each target's share of the
KARR-relevant US road population (vehicles whose alarm/keyless system
KARR could plausibly render a verdict on), built from: US fleet brand
composition, digital-key/phone-key attach (Tesla = 100% of its fleet;
CCC digital keys = recent, higher-trim only), aftermarket installed-base
leadership (Directed family is North America's aftermarket volume
leader at ~21% global remote-start share with Firstech ~19% — the two
families dominate the aftermarket slice), and advertisement behavior
(Tesla beacons continuously; most other systems are quiet until
approached, which inflates Tesla's share of *encounters* well above its
share of the fleet). Weights will be revised as WiGLE/capture data
arrives; the ranking, not the decimals, is the load-bearing part.

| Rank | Target system | Est. weight | Basis (short) |
|---|---|---|---|
| 1 | Tesla Phone Key / VCSEC | 30% | ~100% BLE attach on a multi-million US fleet; advertises continuously |
| 2 | CCC Digital Key OEM class (BMW, Hyundai/Kia/Genesis, Mercedes, Volvo, GM, Rivian…) | 22% | Large combined fleet, but attach is recent-model/trim-limited |
| 3 | Ford Phone As A Key | 8% | #2 US brand; PAAK on EVs + expanding truck line |
| 4 | Viper SmartStart (Directed/Gentex family) | 7% | Aftermarket leader's smart line |
| 5 | Compustar / DroneMobile (Firstech) | 5% | Aftermarket #2's smart line |
| 6 | SiriusXM CVS telematics class (verdict-only) | 6% | Platform behind 12M+ vehicles across many brands |
| 7 | Pandora smart alarms | 3% | Premium niche in the US (large in EU/RU) |
| 8 | Hyundai/Kia/Genesis cloud apps (non-DK layer) | 4% | ~10% US fleet share brand group, app layer only |
| 9 | VOXX Prestige / Code Alarm smart modules | 3% | Aftermarket #3 (now also Gentex-held) |
| 10 | Omega / other aftermarket smart | 2% | Long tail |
| 11 | StarLine (US grey-market installs) | 1% | RU leader, minimal US presence |
| 12 | UHF RKE chipset class (RollBack reference) | 5% | Verdict reference class, not BLE-visible |
| 13 | Toyota/Lexus CAN-injection class (Car Mode) | 2% | Verdict renders via Car Mode channel |
| 14 | Unidentified / other BLE | 2% | Residual |

## 4. Initial dataset — 11 records, measured coverage

Compiled in `repo/data/karr_verdicts.json`:

- **Fingerprint-documented (2):** Tesla VCSEC — complete advertisement
  signature from S3; Tesla Model X key fob — exact advertisement
  device name (`Tesla Keyfob`) from the primary paper (Wouters et al.,
  TCHES 2021), folded in from the starter set during the Dec 24, 2026
  reconciliation.
- **Fingerprint-partial (1):** Pandora — BLE presence and tag models
  documented (S9); advertisement signature not public.
- **Fingerprint spec-defined (1):** CCC OEM class — architecture public
  (S10); per-OEM signatures not public.
- **Fingerprint unknown (3):** Viper SmartStart, Compustar/DroneMobile,
  Ford PAAK — systems confirmed to exist; no public signature located.
- **Verdict-bearing records (9 of 11):** Tesla (relay, partially
  mitigated), Tesla Model X key fob (cryptographic break,
  historical-patched), Pandora + Viper (PTP account-takeover class,
  historical-patched), CCC class (trim-split relay verdict), SiriusXM
  class + Hyundai/Kia/Genesis apps (Curry et al., historical-patched),
  RollBack chipset class, Toyota CAN-injection class (active).
- **No-public-research records (2):** Compustar/DroneMobile, Ford PAAK —
  recorded as such, not as passes.

**Measured coverage against §3's weights:**

- **Fingerprint-grade coverage** (a parked-car BLE scan can *name* the
  system): **~30%** — Tesla alone. ~33% counting Pandora's partial.
- **Verdict-grade coverage** (a sourced verdict exists for the system
  once identified by any channel): **~79%** of the weighted table —
  ranks 1, 2, 4, 6, 7, 8, 12, 13 carry sourced verdicts.
- The asymmetry is the phase-1 finding: **the verdict book is nearly
  built; the ears are not.** KARR today would know what to say about
  most systems it could identify — it just can't identify most of them
  yet.

**Coverage — two denominators (canonical statement, Dec 24, 2026
reconciliation).** Two coverage numbers circulate for KARR because two
different denominators are in play; they measure different things and
must not be conflated. **(a) Share of the BLE-keyless universe** — the
§3 prevalence model (the population of alarm/keyless systems KARR
could plausibly render a verdict on, weighted by encounter share):
fingerprint-grade coverage is **~30%** (Tesla VCSEC alone; ~33%
counting Pandora's partial — the Model X fob record sits inside
Tesla's existing weight and does not move this number), and
verdict-grade coverage is **~79%**. **(b) Share of all vehicles on the
road** — US vehicles in operation under a make-share model: the
dataset's fingerprint coverage is **≈1%**, essentially the Tesla
fleet, because the top-5 makes (≈55% of vehicles in operation) and
most other factory keyless systems use sub-GHz RKE + LF, not BLE, and
are invisible to a BLE-only scan. Joshua's ~80% bar is stated against
denominator (b) — what's on the road — which is why the
research-program section above treats the sub-GHz lane (its Phase 3)
as the scope decision on which the bar stands or falls. **Scope
decided Dec 24, 2026 (3:27 AM ET): the sub-GHz channel is IN as an
M93 sub-feature — the bar is now measured on combined BLE + sub-GHz
coverage, and it stands or falls on the combined research/capture
program.**

## 5. Gap report — what stands between here and 80%

The bar, read as Joshua stated it (catch ~80% of what's on the road),
is an *identification* bar: a verdict can't render for a system the
scan can't name. Against that reading:

| Gap | Targets | What closes it | Desk or field? |
|---|---|---|---|
| G1 | CCC OEM class fingerprints (22 pts) — the whole ballgame | Per-OEM advertisement signatures. Not published anywhere. WiGLE SQLite mining (service UUIDs + company IDs are in the export) can surface candidate signatures; confirmation needs captures against known vehicles | **Field/capture + data mining** — desk research cannot close this |
| G2 | Ford PAAK fingerprint (8 pts) | Same route as G1; smaller surface (fewer models) | Field/capture |
| G3 | Directed SmartStart BT + Firstech fingerprints (12 pts combined) | FCC filings (S7) narrow the module/radio list; advertisement content needs a bench unit each (SmartStart BT module, DroneMobile unit) — both are cheap, purchasable fixtures | Bench capture |
| G4 | Pandora advertisement signature (3 pts) | One BT-770/BT-790 tag + base unit on the bench; an afternoon of passive capture | Bench capture |
| G5 | Verdict depth on current production | PTP's alarm findings are from 2019 and patched; no public re-audit of today's Pandora/Viper clouds exists. ADAC/Thatcham archives (S12) + newer CVE mining deepen OEM verdicts at desk | Desk (phase 2), partial by nature |
| G6 | Prevalence weights are estimates | WiGLE encounter mining + capture logs replace estimates with measured encounter shares | Data work, rides on G1 |

**Phase-2 plan (in order):**
1. WiGLE SQLite mining pass: census BLE service UUIDs/company IDs
   against dealership and installer lots; extract candidate signatures
   for CCC OEMs and Ford PAAK; promote candidates to `partial` only
   with a second independent sighting pattern.
2. Bench fixtures: Pandora tag + base, Directed Bluetooth SmartStart
   module, DroneMobile module — passive captures on Joshua's own units
   (the Ring/Eufy fixture pattern, applied to alarms). Promotes G3/G4
   to `documented`.
3. Field confirmation drives: captures against known vehicles
   (friends'/family cars with consent, dealership lots from public
   frontage) to confirm CCC signatures before any record is promoted to
   `documented` — the DOOR-SIGNATURES rule applies: nothing ships on a
   guess, a signature is pack-ready only after a passive capture matched
   against ground truth.
4. Desk continuation: ADAC/Thatcham verdict mining, CVE watch on the
   ranked list, annual re-check of `historical-patched` verdicts.

**Honest verdict on the 80% bar:** reachable for the *verdict* side
from public material alone — phase 1 already stands at ~79% weighted,
and S12/CVE desk work pushes past it. **Not reachable for the
*fingerprint* side from public material alone.** Advertisement
signatures for the CCC OEM block, Ford, Directed and Firstech are
simply not published; no amount of additional reading produces them.
With the phase-2 capture program above, 80% identification coverage is
a realistic target — Tesla (30) + CCC class (22) + Ford (8) + Directed
(7) + Firstech (5) + Pandora (3) = 75 points from six capture targets,
with the residual 5 points in the aftermarket tail. Without capture
work, KARR plateaus at ~30% identification and the feature should be
described that way wherever its coverage is stated.

*Phase 1 written Dec 24, 2026. Research was read as text only; nothing
was captured, transmitted, or executed against any vehicle. Dataset:
`repo/data/karr_verdicts.json`.*

---

# Tuning catalog — per-family knob lists (approved in full, Joshua, Dec 24, 2026, 4:46 AM ET)

**Canonical home for the per-family knob lists.** The binding requirement set (fourth headline surface, declaration system, profiles + real-apply acceptance gate, revert-to-recommended, NOT-a-knob rules, config export/import, API) lives in `SPEC-LOCKED.md`, "Tuning — the dashboard's fourth headline surface". This catalog is what builders implement panel by panel. Source: the tuning catalog analysis in `BUILD-LOG-2026-12-24.md` (Dec 24, 4:37 AM ET), approved in full at 4:46 AM ET — "Literally everything you said is fantastic. Continue with everything." Bounds/defaults stated in the analysis are the concrete starting values; the firmware declaration is the final source of bounds (SPEC-LOCKED tuning §, declaration system).

Legend: **HV** = high-value (this community will look for it and judge its absence) · **NTH** = nice-to-have · **NOT** = deliberately not a knob, with reason. Cross-cutting principles (from the approved catalog): (1) the on-device/dashboard split — set-once-and-forget = knob, do-it-in-a-parking-lot = on-device feature; (2) every knob bounded, defaulted, resettable (per-knob reset, per-feature reset, global reset-all; no out-of-range values expressible); (3) honesty is not tunable; (4) apply semantics stated per knob (live default; restart-needed labelled on the knob, pending changes listed in one place, revertible before restart); (5) config is a shareable file (see SPEC-LOCKED); (6) profiles ≥3 user-named, on-device, active name always visible, factory "Default" profile; (7) tuning writes verified by device read-back; (8) panels generated from the one firmware-side declaration; (9) tuning profiles and Sentry saved places are independent systems with no linkage — no profile-follows-place / auto-switch-by-place behaviour (Joshua, Dec 24, 2026, 5:00 AM ET; binding text in SPEC-LOCKED, Tuning separation note).

## Sentry layer & detectors (M16 layer; M14, M15, M17, M20, M21, M44, M54/M55, M672, M673)
- **HV** Baseline window min/max duration (defaults 120 s / 600 s per spec) + stability-quiet period (30 s).
- **HV** Per-detection-class alert thresholds, one slider per class (the 9 required classes + M672 pairing + M673 door + probing): score floor per class, bounded so a class can be made quieter but never *disabled* — disabling a required detection class is NOT (quieter ≠ off, and the panel says so).
- **HV** Corroboration minimum (default ≥2 channels).
- **HV** Near-miss sampling: band width (default 70–99% of trigger) + daily cap (default ~200/day, per the adopted logging).
- **HV** Label-on-dismiss prompt on/off + which classes ask (the outcome-label tap from the logging adoption).
- **HV** Follower/persistence window for M17 + wrong-hour sensitivity for M14 (per-place quiet hours are Sentry place data only — they are not stored in, selected by, or switched with a tuning profile; the *sensitivity* is the knob, set in whichever profile the user has deliberately made active, regardless of place).
- **HV** Posture hysteresis (sustained-change cycles before a posture flip, default 3) + GPS anchor distance when a GPS adapter is fitted.
- **NTH** Jam-detect sensitivity per band (M21 2.4 GHz / sub-GHz; M44 GPS C/N0 collapse delta, default 10 dB-Hz).
- **NOT** Per-place baseline management as a tuning/profile item: listing saved places, deleting a place's baseline, and forcing re-baseline on next boot are Sentry **data** actions on the Sentry panel only — never part of a tuning profile, never stored in one, and never a trigger for a profile/tune change (profiles ≠ Sentry places, Joshua, Dec 24, 2026, 5:00 AM ET).
- **NOT** Sentry on/off or per-class off; the active-attack override (a delay knob on that is a safety cut); the reduced-coverage notice.

## Radio & scan behavior (platform; improvement-list #7 time-sharing)
- **HV** Wi-Fi/BLE time-share ratio for background scanning, bounded so neither side reaches 0 while Sentry is expected to hear it (coverage honesty shows the result).
- **HV** Scan dwell per channel (ms) + channel set for sweeps (1/6/11 quick-set, full 1–13/14 per country plan, custom subset).
- **HV** BLE scan window/interval + active-vs-passive scan default per context (as a *tuning default*; the per-run choice stays in the flow on-device).
- **NTH** Promiscuous/monitor-mode capture buffer size (frames kept in RAM before SD flush) — bounded tightly by the firmware.
- **NOT** Country/channel plan *bypass* (the plan itself is settable in S4 on-device; no knob may let a scan transmit outside the selected plan's legal set). TX power above the board/region legal cap (at-or-below-cap power steps are NTH).

## Wi-Fi attacks (Red; M104, M121, M123, M125, M632, M633 families)
- **HV** Deauth/beacon flood rates (frames/sec, bounded) + burst/rest cadence. Hold-to-confirm stays on-device and is NOT tunable away.
- **HV** Beacon spam list behavior: clone count per AP, SSID-list source (built-in / SD file / generated), channel rotation order.
- **HV** Probe/PNL capture (M632): session corpus retention is FIXED by the logging adoption (session-scoped, hashed, auto-expiring) — the knob is only the in-session display/record detail level; making the corpus persistent is NOT.
- **NTH** Evil-twin (M633) lure defaults: which known-network names to watch for cloning, credential-page variant selection where the build offers more than one.
- **NOT** Any knob that logs MORE of M632/M633 credential material than the features already keep; a "stealth mode" that suppresses the device's own logging of Red actions.

## BLE (M5 feed, M17, M73, M87 + Part M BLE rows)
- **HV** Tracker-fingerprint sensitivity per tracker family (Find My, Samsung, Tile, generic).
- **HV** BLE spam (M73-class) payload rotation set + rate where the Red pair offers it.
- **NTH** Advertisement-watch list size / watchlist storage budget (entries kept on-device).
- **NOT** Identity-resolution claims: no knob may present an inferred rotation linkage as a confirmed identity.

## Sub-GHz & RF (CC1101 family; M105, M646–M654, M648, M671-adjacent)
- **HV** Frequency plan: favorite bands list, per-band default modulation/deviation presets, hop set for sweeps.
- **HV** RAW capture replay count / gap thresholds for capture trimming (what counts as signal vs gap when a `.sub` is recorded).
- **HV** Weather/protocol decoder toggles per protocol (M648) + LF protocol checklist defaults (M671's protocols: which are attempted first).
- **NTH** RSSI floor for capture start (auto-record threshold).
- **NOT** Transmit on frequencies outside the regional sub-GHz plan; any knob that exports raw key-fob captures (decoders ship, captures don't).

## Keys & locks (PN532/NFC/RFID/iButton; M54/M55, M638–M645, M655, M657, Part F)
- **HV** Door Census posture-grade weights (M54/M55).
- **HV** Census-diff sensitivity (what change between snapshots is worth surfacing: new fob, changed lock, signal drift band).
- **NTH** Reader poll rate / field-on duty cycle; dictionary/wordlist file selection for the key-recovery rows (files from SD; the solvers themselves are owed code, not knobs).
- **NOT** Anything that weakens the census report's signing (M58) or backdates a snapshot.

## Cameras (M107, M141, camera census & posture rows)
- **HV** M107 warning distance calibration (default ~800 ft first warning) + trend-arrow smoothing (closer/steady/away over how many sightings).
- **HV** Confirmation prompt behavior (ask "camera seen?" at stop: always / only on first encounter / never) — feeds the label corpus.
- **NTH** Blind Spot car-mode screen thresholds (what RSSI trend flips ALL CLEAR → POLICE DETECTED beyond the adopted ≥2-hits rule).
- **NOT** A knob to include unverified fingerprints in the warning DB as confirmed (labels prune, they don't promote).

## Wardrive & KARR (M86/M113/M136, M141, M622–M624, M652; M93)
- **HV** Corpus retention per corpus (days; build-time defaults from the logging adoption — M17 series + wardrive tracks days-to-weeks): the dashboard is where the user reviews/adjusts them within the allowed range; setting a corpus to "forever" is NOT.
- **HV** KARR unknown-fingerprint capture: on/off per channel (BLE / sub-GHz) + minimum sightings before an unknown is kept + prevalence display preferences.
- **HV** Wardrive dedup window + best-RSSI position rule (position at best RSSI is the adopted rule; the knob is the RSSI improvement margin required to move the stored position).
- **NTH** M623 temperature context on/off on wardrive records; WiGLE upload prep defaults (dashboard mirrors the on-device T2 surface, doesn't duplicate).
- **NOT** Corpus export contents (patterns/hashes/counts only, coordinates dropped, peer IDs hashed — a "full export" toggle is NOT).

## Cellular (M442, M625)
- **HV** Per-tower anomaly sensitivity (how much SIB/timing/downgrade deviation from the tower's own longitudinal baseline alerts).
- **NTH** Tower log series depth (sightings kept per tower before summarization).
- **NOT** Anything transmit-side — the row is receive-only by scope; there is no TX knob because there is no TX.

## Mesh & comms (M65 Meshtastic, M626/M627 node, ESP-NOW rows)
- **HV** Node DNS policy feed selection (M627: which blocklist feeds, update cadence).
- **HV** Mesh relay behavior defaults (hop limit, rebroadcast mode) for the Meshtastic client.
- **NTH** MQTT/webhook forwarding endpoints for Sentry stack integration (URLs/tokens are config, entered once at a keyboard — dashboard-only by nature; stored on-device, shown masked).
- **NOT** Forwarding that sends logs off-device automatically *without* the forwarding state being visible on-device (it lives in the control room, plainly).

## Logging itself (Lane 1 store + the adopted logging tiers)
- **HV** Per-corpus retention caps — one home: the Logging panel lists every corpus with its cap, current size, and oldest record; caps adjustable within adopted bounds (also listed under Wardrive & KARR; this panel is the single surface).
- **HV** Near-miss cap + observation-record detail level per tier (SD present: full; cardless: ring summaries — the *sizes* are tunable, the honesty display of which mode is active is NOT).
- **HV** GPS stamping default (stamp when a fix exists, with a per-feature opt-out list; opting out drops the field, it never fakes one).
- **NTH** Export defaults (preferred format order, manifest always/on-request, corpus-export as the default share action).
- **NOT** Disabling the internal Sentry rotation tier or the verified-write check; backfilling timestamps.

## LED, notifications & display (M96 themes, pop-up surface, GPIO17 LED)
- **HV** Pop-up behavior: Sentry-tier banner dwell (default 12 s) and notice-tier dwell (6 s), queue depth before drop-oldest, quiet placement corner. Content discipline (clean, uncrowded) is NOT tunable away.
- **HV** LED: brightness cap + night dimming window are the knobs; semantic color mapping is NOT remappable (colour = category, pattern = urgency is a shared language; per-user remaps break the definition-pack/report ecosystem's shared vocabulary — NTH at most, default no).
- **NTH** Alert theme selection (M96) mirrored from S3 — dashboard is the better preview surface.
- **NOT** Making Sentry banners look like routine notices or vice versa (the two tiers must stay unmistakable).

## Platform & dashboard itself
- **HV** Update channel: stable / community (definition packs and firmware candidates) + check-on-connect on/off. Verified-only offering is NOT tunable (an "allow unverified images" knob repeals the signed-update rule — never).
- **HV** Definition pack auto-update on connect (on/off) + pack source list (official + community sources the user adds).
- **NTH** Dashboard live-view tail rate / timeline page size (bench comfort knobs).
- **NOT** A dashboard password that locks the owner out of their own device's data exports (threat model is the watcher's privacy, handled by wipe + local-only defaults; an auth wall is a product decision for Joshua, not a default knob — flagged in the catalog, not included).

---

# Script upload & community formats (Joshua, Dec 24, 2026, 4:43–4:44 AM ET)

The binding requirement set lives in `SPEC-LOCKED.md`, "Script & file upload per feature": per-feature scriptable declaration (same system as the knobs), drag-and-drop on the feature's tuning panel, drop → validate (size cap, syntax check) → verified-write → listed (name/size/run/remove) → honest deploy/run state, feature-scoped execution via the M246 engine seam, sharing via the config/pack file flow, and the **M629 distinction** (user-supplied scripts on the existing interpreter do NOT revive M629, cut under the Confidence Rule).

**OPEN ITEM — community format survey + feature → formats map (separate lane's deliverable, lands here).** Joshua's refinement (4:44 AM ET, stressed twice): accepted formats are designed around **this community and what they actually use**, not around what's convenient for us — per feature, the file types that community already works in; native community formats first-class; any conversion on the dashboard side and stated; a format that can't be honored with code-level confidence is marked so in the map, never silently accepted-and-mangled. **Status: LANDED during the Dec 24 spec consolidation** — the survey + map follow directly below this section ("Community format survey + feature → accepted-formats map"); the per-feature accepted types in the tuning declarations are filled from its §C map, its §D NOT-HONORED list carries Confidence-Rule force, and formats marked *(repo-doc evidence)* there must be re-verified against a Marauder/Bruce clone before a parser is built from them. The earlier consolidation draft of this paragraph (written before the survey landed) recorded it as the one open spec item; that flag is now closed by the section below. Original text, retained for the record: Expected territory to verify, not assume (from the coordinator entry): Flipper-native files (`.sub`, `.ir`, `.nfc`, `.rfid`/`.ibtn`), DuckyScript/BadUSB payload text files, Bruce-style `.js` (matches the M246 engine), wordlists + SSID lists (`.txt`), definition/signature data files. When the survey lane delivers, its map is appended in this section as the per-feature accepted-types source for the tuning declarations; until then the declarations carry scriptable yes/no + the pipeline, with accepted types unfilled — **this is the one open spec item from the Dec 24 consolidation**.

---

## Community format survey + feature → accepted-formats map (Dec 24, 2026)

*Lane: format survey (Joshua, Dec 24, 2026, 4:44 AM ET — upload formats
designed around what this community actually uses). Survey method:
read-only inspection of the pooled sources and of this repo at
`a0be31a`. Nothing in the pool was executed, built, or run.*

### A. Survey — what was actually found, and where

**A1. Flipper Zero firmware — CLONED in the pool, code-level evidence.**
`sources/flipperzero-firmware/` is a full clone. Its
`documentation/file_formats/` directory carries a written spec for
every native format below, and `lib/` + `applications/main/` carry the
parsers that implement them. This is the strongest evidence class in
this survey: spec + parser + sample files, all in-pool.

| Format | In-pool evidence (path in the clone) | Real sizes in-pool |
|---|---|---|
| `.sub` (Sub-GHz Key / RAW / BinRAW) | `documentation/file_formats/SubGhzFileFormats.md`; `lib/subghz/`; `applications/main/subghz/` | 87 `.sub` files: median 5,913 B, max 432,951 B |
| `.ir` (IR remote + universal library) | `documentation/file_formats/InfraredFileFormats.md`; `lib/infrared/`; universal libraries in `applications/main/infrared/resources/infrared/assets/` | `tv.ir` 170,570 B · `audio.ir` 72,512 B · `projector.ir` 37,365 B · `ac.ir` 321,081 B |
| `.nfc` (Flipper NFC device, v4) | `documentation/file_formats/NfcFileFormats.md`; `lib/nfc/`; dictionaries in `applications/main/nfc/resources/` | card files median ≈2,528 B; `mf_classic_dict.nfc` 38,847 B; `mf_ultralight_c_dict.nfc` 1,818 B |
| `.rfid` (LF RFID key) | `documentation/file_formats/LfRfidFileFormat.md`; `lib/lfrfid/` — 19 named key types (EM4100, H10301, Indala26, HIDProx, FDX-A/B, Keri, Gallagher, …) | single-key text files, ≈100 B class |
| `.ibtn` (iButton key, v2) | `documentation/file_formats/iButtonFileFormat.md`; `lib/ibutton/` — Dallas DS1990/DS1992/DS1996/DS1971/DSGeneric + Cyfral + Metakom | single-key text files, ≤≈1 KB class (DS1996 SRAM example) |
| BadUSB `.txt` (DuckyScript, Flipper dialect) | `documentation/file_formats/BadUsbScriptFormat.md`; parser `applications/main/bad_usb/helpers/ducky_script*.c`; 8 demo scripts + 32 keyboard-layout `.kl` files (256 B each) in `applications/main/bad_usb/resources/badusb/` | demos 628–2,125 B |
| `.js` (Flipper mJS apps/scripts) | `applications/system/js_app/` (24 example `.js`, 50 B–10,622 B) + `documentation/js/` — Flipper's own module API (`badusb`, `gui`, `storage`, …) | see left |
| `.fap` (compiled Flipper apps) | `applications/` loader + catalog model; referenced by our M659 | ARM/Flipper binaries — see §D |
| Extensionless Sub-GHz assets | `applications/main/subghz/resources/subghz/assets/`: `keeloq_mfcodes` (4,499 B), `keeloq_mfcodes_user.example` (576 B), `setting_user.example` (1,261 B), protocol asset files (`came_atomo`, `alutech_at_4n`, `nice_flor_s`, 202–650 B) | see left |
| `.irtest`, TarHeatshrink `.tar` | `documentation/file_formats/InfraredFileFormats.md` (test format), `TarHeatshrinkFormat.md` (Flipper OTA/asset packaging) | test/packaging only — see §D |

**A2. ESP32 Marauder — NOT cloned in `sources/`; repo-internal evidence
only.** As of this survey `sources/` contains no Marauder and no Bruce
clone (directory listing verified: AdGuardHome, HLK-LD245X, NoModem,
OpenStick/openstick-installer, rayhunter, tagtinker, openhaystack,
Flipper, and the radar/LiDAR repos only). Marauder formats are
evidenced by this repo's own verified pool research —
`docs/MERGE-POOL.md` (Marauder = MIT, MERGE; format-interop section),
`docs/COMMUNITY-RESEARCH.md` (Marauder issue evidence), `docs/SPEC-LOCKED.md`,
and the matrix winner attributions (M125/M161/M166/M168/M172) — not by
a source tree this lane could re-read. Formats attributed on that
basis are marked *(repo-doc evidence)* in §C and must be re-verified
against a Marauder clone before a parser is built from them.

**A3. Bruce — NOT cloned in `sources/`; repo-internal evidence only.**
Same status as Marauder. Bruce formats rest on matrix winner
attributions (M238 Custom IR winner, M246 JavaScript interpreter
winner — AGPL-3.0) and on this repo's own code comments
(`src/features/tools/tools_scripts.h`: "winner: Bruce's JavaScript
interpreter"; `src/features/red/ir_tools.h`: the Flipper `.ir` / Bruce
raw timing shape). Marked *(repo-doc evidence)* in §C.

**A4. TagTinker — CLONED in the pool.** `sources/tagtinker/` (Flipper
app + web tool; IR transport in `ir/`, NFC in `nfc/`). Its ESL output
is an IR pulse train generated from a label image — the image side is
a BMP in the M446 flow (barcode ID → BMP → IR), per the matrix row.

**A5. Formats this repo already parses / produces at `a0be31a`
(verified in `src/` + `data/`).**

- `.sub` — a real parser/writer exists: `redrf::parse_sub` /
  `write_sub` (`src/features/red/rf_toolkit.{h,cpp}`) handling
  Filetype / Version / Frequency / Preset / Protocol / Bit / Key / TE
  + `RAW_Data`. **It does not handle BinRAW (`Data_RAW`) or
  `Custom_preset_data`** — see §D.
- `.js` — listing + header parsing exists:
  `src/features/tools/tools_scripts.{h,cpp}` lists `*.js`, parses
  `// @name / @version / @author` from the first 2 KiB. The Bruce
  engine itself is **not vendored**: `script_run` returns
  `kRuntimeNotInstalled` honestly. Listing is real; running is not yet.
- Signed definition packs — our own binary format exists:
  `CTFPACK1` magic, Ed25519 signature over the body
  (`src/features/tools/tools_files.h`, M57/FT-75). Config backups are
  the separate checksummed `CTFBK1` blob (M180).
- JSON data files shipped in-repo: `data/karr_verdicts.json`
  (20,977 B, M93) and `data/atm_malware_wall.json` (5,678 B, M30).
- `.ir` — **no file parser exists yet** in `src/`: `redir` works on
  in-memory timing trains and states "the full code library ships as
  files on SD (Flipper `.ir` format)" (`ir_tools.h`). Target format,
  not yet a working parser.
- `.nfc` / `.rfid` / `.ibtn` — **no file parsers exist yet** in
  `src/`: `rednfc` implements NDEF, MIFARE sector logic, the embedded
  dictionary and EM4100 frame logic, not the Flipper file containers.
  Target formats, not yet working parsers.
- Exports (device → world, SPEC-LOCKED / M112): WigleWifi-1.6 CSV,
  pcap (LINKTYPE_IEEE802_11), JSON + CSV logs, KML. These are output
  contracts first; §C says which, if any, are also upload inputs.

**A6. The community's downstream formats (not device formats).**
`docs/MERGE-POOL.md` format-interop + `docs/COMMUNITY-RESEARCH.md`:
wardrive files are judged by WiGLE accepting the exact WigleWifi-1.6
CSV; handshake captures are judged by `hcxpcapngtool` converting pcap
→ **hashcat mode 22000** on a host. Mode 22000 is a host/dashboard
artifact, never a device upload format.

### B. Rules the map follows

1. **Native first-class.** A community format the device honors is
   accepted in its native form, byte-for-byte — never transcoded on
   upload.
2. **Conversion is dashboard-side, and is named as such** wherever it
   appears (pcap → 22000, playlist assembly, pack signing).
3. **Confidence Rule.** A format with no code-level basis in the pool
   or in this repo is named **NOT HONORED** in §D — the upload must
   reject it with that reason, never accept-and-mangle it.
4. **Caps are grounded** in the in-pool sizes in §A where a sample
   exists; a cap with no in-pool sample is labelled *(design cap)*.
5. **Run / Load-as-data / Deploy** is stated per format: *run* =
   executed/transmitted by the feature; *load as data* = parsed into
   tables the feature consults; *deploy* = placed/served (portal
   templates, files for transfer) without being executed on-device.

### C. Feature → accepted-formats map

| Feature (matrix rows) | Accepted native formats | Device does | Cap (grounding) |
|---|---|---|---|
| Sub-GHz capture & replay, saved signals, remote, playlist, broadcast library (M105, M330, M331, M592, M594, M647–M652) | `.sub` Key files (protocol-named: Princeton, KeeLoq, CAME, Nice, … per `lib/subghz` registry) | **Run** (replay/transmit via CC1101) + device also writes this format | 512 KiB (pool max 432,951 B) |
| — same | `.sub` RAW files (`Protocol: RAW`, `RAW_Data:` lines, ≤512 values/line per spec) | **Run** (raw replay) | 512 KiB (same pool) |
| — same | Sub-GHz asset files, extensionless, exact Flipper names: `keeloq_mfcodes_user`, `setting_user` | **Load as data** (decoder keys / extra frequencies+presets at app start, per Flipper spec) | 64 KiB (pool: 4,499 B / 1,261 B) |
| Sub-GHz Playlist (M650) | A playlist is **our own** `.txt`: one `.sub` path + delay per line — *not* a community format and not claimed as one; the darmiel catalog app's own playlist format has no source in the pool (see §D) | **Run** (chains the listed `.sub` files) — assembly/conversion is dashboard-side if built there | 16 KiB *(design cap)* |
| IR remote, custom IR, saved profiles, universal remote (M238, M310–M317, M457, M506–M508, M609) | `.ir` — `type: parsed` (NEC, NECext, NEC42(ext), Samsung32, RC5, RC5X, RC6, SIRC/15/20, Kaseikyo, RCA per Flipper spec) and `type: raw` (frequency / duty_cycle / data, ≤1,024 timings per signal per spec) | **Run** (transmit selected button) + **load as data** for universal libraries | 512 KiB (pool max: `ac.ir` 321,081 B — a 64 KiB cap would silently break the community's own universal libraries) |
| NFC toolkit, parser set, magic-card / PicoPass / Seader surfaces (M318–M324, M638–M642, M448, M509–M513) | `.nfc` Flipper NFC device v4 — device types ISO14443-3A/3B/4A, NTAG/Ultralight, Mifare Classic, Mifare DESFire (per Flipper spec) | **Load as data** (parse/inspect) + **deploy** to emulation/write flows on the bench radio path | 128 KiB (pool card/dict max 38,847 B; DESFire dumps are the large end) |
| MIFARE Classic dictionary attack (M321, M322) | Dictionary `.txt` / Flipper dictionary files (`mf_classic_dict.nfc`, `mf_ultralight_c_dict.nfc` shape): one hex key per line, `#` comments and blank lines ignored (per Flipper spec) | **Load as data** (key candidates) | 256 KiB (pool: 38,847 B) |
| LF RFID read/save/load/emulate, fuzzer, add-manually (M226, M233, M234, M327, M643–M645, M671) | `.rfid` Flipper RFID key v1 (`Key type:` one of the 19 spec types + hex `Data:`) | **Run** (emulate/replay) + device also writes this format | 4 KiB *(design cap; spec files are ≈100 B)* |
| LF RFID RAW capture (M643) | Flipper LF RAW waveform files (Flipper `lfrfid` raw mode + `documentation/LFRFIDRaw.md` in the clone) | **Run** (replay) / convert to `.rfid` where a protocol decodes — conversion stated on the feature, never silent | 512 KiB *(design cap; no sample file in the clone)* |
| iButton (M256, M655) | `.ibtn` Flipper iButton key v2 (DS1990/DS1992/DS1996/DS1971/DSGeneric, Cyfral, Metakom; v1 files are converted by Flipper on save — we accept v2 natively, v1 is dashboard-side conversion) | **Run** (emulate) + device also writes v2 | 4 KiB *(design cap; spec example ≤≈1 KB)* |
| BadUSB (M103, M304–M309, M213, M255) | DuckyScript `.txt`, **Flipper dialect** (spec in §A1): REM, DELAY / DEFAULT_DELAY, STRING / STRINGLN, STRING_DELAY family, REPEAT, SYSRQ, ALTCHAR / ALTSTRING / ALTCODE, HOLD / RELEASE, MEDIA, GLOBE, MOUSEMOVE / MOUSESCROLL, WAIT_FOR_BUTTON_PRESS, `ID` / `BLE_ID` / `BT_ID` first-line device ID, modifier + special keys | **Run** (HID execution; S3-class native-USB boards only — impossible on CYD, per M103) | 64 KiB (pool demos ≤2,125 B) |
| — same | Keyboard layouts `.kl` (256 B binary, Flipper BadUSB assets) | **Load as data** (layout for STRING rendering) | exactly 256 B per file (all 32 pool layouts are 256 B) |
| JavaScript scripts & JS App Store (M246, M247, M359) | Bruce-style `.js` *(repo-doc evidence)*: plain `.js` source, optional store header `// @name / @version / @author` in the first 2 KiB (parsed today by `tools_scripts`) | **Load as data** (list / store metadata) today; **run** only when the Bruce engine is vendored — until then the device says `kRuntimeNotInstalled`, per `tools_scripts.h`. Upload must show that state, not imply runnability | 256 KiB *(design cap; Flipper's own `.js` examples max 10,622 B)* |
| Evil Portal (M101, M166) | Portal template `.html` *(repo-doc evidence: Marauder winner for M166; the template library is the asset per M101)* + static assets the template references (`.css` / `.js` / images) as a template folder | **Deploy** (served by the portal; not executed on-device) | 128 KiB per template folder *(design cap; no template sample in the pool)* |
| Beacon spam list / SSID & AP lists (M125–M127, M158–M161, M275, M406, M491, M520, M549) | SSID list `.txt` *(repo-doc evidence: Marauder M125/M161)* — one SSID per line, plain text | **Load as data** (the list the spam/beacon features transmit from) + device also writes this format (M161 save/load) | 64 KiB *(design cap)* |
| Saved Wi-Fi profiles (M168, M487, M539) | No community interchange format exists for these in the pool — profiles are device state, exported/imported only inside our signed/checksummed backup (`CTFBK1`, M180) | **Load as data** (via config backup/restore only) | per M180 backup rules |
| Wordlist / dictionary bench (tools dictionary iteration; `tools_intel.h` M-class bench) | Wordlist `.txt` — one candidate per line, plain text | **Load as data** (candidates tried by the bench) | 1 MiB *(design cap; the on-device bench list is "small by design" per `tools_intel.h` — larger lists belong on the dashboard)* |
| Handshake / packet capture (M90, M91, M106, M582) | `.pcap` (LINKTYPE_IEEE802_11) — the device **writes** this; upload accepts it for storage/forwarding only | **Deploy** (store/forward). **Conversion is dashboard-side:** pcap → hashcat mode 22000 via hcxpcapngtool happens on the dashboard/host, never on-device, and a `.22000` file is not a device input | no upload cap below SD size; empty (0-byte) captures are failures, never successes (FT-73) |
| Wardriving (M86, M113, M114, M136, M141, M172, M271) | WigleWifi-1.6 CSV (14 columns + metadata line) — the device **writes** this exact format or WiGLE rejects it | **Deploy** (export / on-device WiGLE upload, M172/M271). Re-import of a wardrive CSV is not a device feature; dashboard-side only | n/a (export contract) |
| Definition / signature packs (M10, M51, M57) + KARR verdicts (M93) + ATM Malware Wall data (M30) + OUI/signature data (M562, M563) | **Our own signed pack only:** `CTFPACK1` binary (Ed25519-signed body, `tools_files.h`). The JSON datasets in `data/` (`karr_verdicts.json`, `atm_malware_wall.json`) are pack *sources*: they are packed + signed dashboard-side, then uploaded as a pack | **Load as data** (verified first; an unsigned or bad-signature pack applies nothing, FT-75) | 1 MiB *(design cap; in-repo JSON sources are 5,678–20,977 B)* |
| TagTinker ESL (M446) | Label image `.bmp` (the M446 IR flow: barcode ID → BMP → IR pulse train; TagTinker clone in-pool) + the device's own IR output (no file input) | **Load as data** (image rendered to the ESL IR transmission) | 256 KiB *(design cap)* |
| File browser / ESP-NOW file transfer (M181, M259, M260, M431, M528, M660) | **Any file, as an opaque file** — these features store/move bytes; accepting a file here confers no claim that any feature can run or parse it | **Deploy** (store / transfer verbatim) | SD capacity |
| Firmware / config (platform) | Our own firmware image + `CTFBK1` config backup (M180) only | **Deploy** (update / restore, checksum-verified before anything applies) | per build |

### D. Named NOT HONORED — with the reason (Confidence Rule)

Upload must reject each of these by name with the reason shown; none
may be silently accepted, transcoded, or half-parsed.

| Format | Why it is not honored |
|---|---|
| `.sub` **BinRAW** (`Protocol: BinRAW`, `Data_RAW:` blocks) | Flipper documents it, but this repo's only `.sub` parser (`parse_sub`) ignores `Data_RAW` entirely — accepting a BinRAW file today would silently drop its payload and replay nothing/wrong data. Not honored until a BinRAW parser + host tests land; the upload rejects BinRAW and says so. (Key and RAW `.sub` are honored, §C.) |
| `.sub` with `Custom_preset_data` | Same parser gap: `parse_sub` reads the `Preset` name but not the custom CC1101 register/PA-table data, so a custom-preset file would transmit with the wrong radio configuration. Rejected by name until the parser carries it. |
| **Hak5 DuckyScript 3.0** payloads (variables, `WHILE`/`FUNCTION`, extensions, Pager payload classes) | No source-level material exists in the pool — the same basis on which M629 was cut under the Confidence Rule (Dec 24, 2026, 3:08 AM ET). Only the Flipper DuckyScript 1.0-derived dialect (§C) is honored; a script using 3.0-only constructs is rejected, not approximated. |
| **Flipper `.js`** (mJS apps using Flipper module APIs) | A different runtime/API surface from the Bruce `.js` engine that is this project's one scripting runtime (M246, CR-5). No Flipper-API compatibility layer exists in the pool code we merge. Flipper `.js` files are rejected by name; Bruce-style `.js` is the honored dialect. |
| **Lua `.lua`** (GhostESP GhostScript, M364) | Deduped into M246 by CR-5: one runtime ships and JS won. No Lua interpreter is vendored or planned; `.lua` uploads are rejected, not run under JS. |
| **Python `.py`** as an on-device script (M618) | M618 is *host* automation over serial for the bus tools — there is no on-device Python runtime. A `.py` file may be stored/transferred as an opaque file (§C, file browser) but is never listed as a runnable script. |
| **`.fap`** compiled Flipper apps (M659's model, not its binaries) | Flipper binaries are compiled for Flipper's ARM/STM32 target and loader; an ESP32 cannot load them and no loader basis exists. M659 adopts the *packaged-app + catalog model* for our own packages — it does not make Flipper binaries runnable. `.fap` uploads are rejected by name. |
| **Unsigned definition/signature data** (raw `.json`, raw key/SSID/verdict lists offered *as* a definition pack) | Definition packs change what the device believes (M57). The only honored container is the Ed25519-signed `CTFPACK1` pack (FT-75). Raw JSON is a pack *source* for dashboard-side packing + signing, never a directly trusted upload. |
| **Proxmark3 / Chameleon-native dumps** (`.bin` / `.eml` / `.json` PM3 shapes) as NFC/RFID inputs | No parser or format spec for them exists in the pool or this repo; the community interchange format in this ecosystem is Flipper `.nfc` / `.rfid`. PM3-shape files are rejected by name rather than guessed at. (A PM3 `.bin` may still be stored as an opaque file.) |
| **Flipper `.irtest`** and **TarHeatshrink `.tar`** | `.irtest` is Flipper's unit-test data format and `.tar`/heatshrink is its firmware/asset packaging — neither is a user asset format for any feature here. Rejected by name instead of being mistaken for `.ir` / an asset pack. |
| **GhostESP custom asset-pack format** (M340) | M340 was deduped into the theming system (M3, CR-5); no asset-pack format spec or parser exists in the pool. No pack format is honored until one is specified from code; theme uploads are not accepted under a guessed format. |
| **The darmiel Sub-GHz playlist app's own playlist format** (M650) | The catalog app is adopted with "license check at build" and no source in the pool, so its playlist file shape cannot be honored with code-level confidence. M650 instead uses our own plainly-labelled `.txt` playlist (§C). |

### E. Coverage summary

- Asset-accepting features mapped in §C: **18 feature groups**
  covering 60+ matrix rows.
- Community formats honored natively: **`.sub` (Key + RAW), `.ir`,
  `.nfc`, `.rfid`, `.ibtn`, DuckyScript `.txt` (Flipper dialect),
  `.kl` layouts, Bruce-style `.js`, portal `.html` templates, SSID
  list `.txt`, wordlist/dictionary `.txt`, Flipper Sub-GHz asset
  files, `.bmp` (ESL only)** — plus our own signed `CTFPACK1` packs
  and `CTFBK1` backups, and the export contracts (WigleWifi-1.6 CSV,
  pcap) stated as exports, not inputs.
- Formats named not honored in §D: **12 entries**, each with its
  reason — including two *partial* `.sub` gaps (BinRAW, custom
  presets) where the rest of the format is honored.
- Evidence honesty: Flipper + TagTinker formats rest on cloned
  sources in `sources/`; Marauder + Bruce formats rest on this repo's
  verified pool research and winner attributions only — no Marauder or
  Bruce clone was in `sources/` at survey time, and §C marks every
  row that depends on that basis.


# Four locked additions — code-ready briefs (Joshua, Dec 24, 2026, 5:01–5:02 AM ET — adopted, locked)

Spec of record: `SPEC-LOCKED.md`, "Four locked connections" (§§1–4) plus dashboard requirements 9–10 and the agent-control cross-reference. These briefs are the code-ready declarations a builder codes against; no item here is spec-only parked. The profiles↔places link (G11) stays REJECTED — nothing below touches it.

## FA-1 — KARR verdict DB as a definition pack (M93 over the M57/M58 pipe)

**Declaration — verdict data rides the pack container.** The verdict DB is a pack payload, not a firmware payload and not a KARR-private file format:

```
pack_type:        "verdict"            // one line type among the pack system's types;
                                       // the pack body already carries a `verdict` line type
pack_id:          "karr-verdicts"
payload_file:     "karr_verdicts.json" // the canonical DB (repo/data/karr_verdicts.json shape)
record_schema:    // rides the pack container unchanged — one JSON object per record:
  { fingerprint_id, channel: "ble"|"subghz", fingerprint: {...},
    verdict, confidence, prevalence_weight, source_refs[] }
container:        the definition-pack container, unmodified
                  (header + body + signature); no KARR-only fields in the container
```

**Signing / verification — reuse, not reinvention.** Verdict packs are signed and verified by the **same** pack signing path as every definition pack (M57 loading, M58 integrity). No second key, no second verifier, no unsigned-load path. The standing rule applies verbatim: an unbound verifier loads nothing — a verdict pack whose signature does not verify is **not loaded**, and KARR keeps running on the last verified pack (or the empty-DB honest state on a fresh device).

**Update / rollback.** Delivered by the dashboard update button (firmware **and** packs — SPEC-LOCKED dashboard requirement 7) and managed in the control room (requirement 5). Apply is the pack system's flow: download → verify signature → atomic apply; **the previous verified pack version is retained and is the rollback target** on a failed or rejected apply (the FT-75 definition-update flow). A verdict pack never partially applies: KARR sees the old DB or the new DB, never a mix.

**Contribution intake path — the round trip, named.** Capture (M93 unknown-fingerprint capture, logging-for-improvement Tier 1 item 1) → **Corpus Export** (patterns/hashes/counts only; coordinates dropped, peer IDs hashed) → review into a verdict pack by the KARR research program (which owns the DATA and the ~80% bar) → signed pack → update channel → every device's KARR. This decides the **pipe only**; coverage and verdict content remain the research program's.

**Producer status:** pack machinery = M57/M58 machinery (existing design); the verdict pack type + this declaration are what a builder adds. No new transport is built for KARR.

## FA-2 — Agent-run bench labels for Sentry outcomes

**Label taxonomy — agent runs.** Every label an agent run writes carries:

```
struct AgentRunLabel {            // written into the observation record's label slot (SentryLabel)
  outcome:      PASS | FAIL | CRASH | ASSERT_FAIL
  ground_truth: CONFIRMED | FALSE_ALARM   // vs the scenario the run itself set up
  run_id:       agent-control run / sequence id
  sequence_ref: sequence file id + step index
  checkpoint_ref: checkpoint id in the run trace (screenshot + state snapshot live there)
  det_class:    Sentry detection class 1–12, or the feature/detector id
}
mapping:  a detection the run's ground truth says was real  -> SentryLabel CONFIRMED
          a detection the ground truth says was not real    -> SentryLabel FALSE_ALARM
          PASS/FAIL/CRASH/ASSERT_FAIL describe the RUN's step outcome and ride
          alongside the label so a label can be audited to its scenario
```

**Producer.** The **agent-control layer** is the producer (not the Sentry detectors, not the user). It writes labels at sequence checkpoints / run end, through the same observation-record write path as human labels (`observation_record` label slot; internal ring holds summaries + labels, SD tier holds full records).

**Caps interplay — deliberate, not sampled (binding).** The ~200/day cap samples **near-miss records** (score-band captures). Agent-run labels are **deliberate ground-truth labels**: written in full, never sampled, never dropped by the sampler, never counted against the near-miss cap. Retention: the Sentry-labels corpus policy (30 d / 5,000) applies as written. A label is a fact **for its run** (the run established the ground truth); it is stored with its run/sequence/checkpoint refs, never as an inference.

## FA-3 — Silent clock/time sync on dashboard connect

**Sync message — in the connect handshake.** The dashboard connect handshake carries one time field; there is no separate user-visible sync step:

```
handshake (host -> device, on connect):  { ..., host_time_unix_ms: <host clock at connect> }
device behaviour on receipt:
  - if the device clock is unsynced / boot-relative: set the clock from host_time_unix_ms
  - mark the sync point in the log stream (a clock-sync marker record carrying
    the pre-sync device time and the host time it was set to)
  - no user action, no confirmation, no pop-up (plumbing, not a transient notice)
```

**Drift handling.** Re-sync happens on **every** connect (each connect re-offers host time). Between connects the device clock free-runs; drift is bounded by connect frequency and is **not** corrected retroactively. If a later connect's host time would move the device clock **backwards** across already-written records, the device still does not rewrite records — the sync marker records the step, and ordering falls to sequence numbers (below).

**Monotonic-sequence guard.** Lane 1 log records already carry **monotonic sequence numbers**; those numbers are the ordering of record. Wall timestamps are display/evidence time; where pre-sync (unsynced-clock) and post-sync timestamps meet, consumers order by sequence number, never by re-sorting on timestamps alone. **Pre-sync timestamps are honest as stated:** they are the device's unsynced clock at write time, they are **not** marked estimated by rewriting them, and they are **never rewritten after sync** — the sync marker is the only place the correction is recorded.

## FA-4 — One-press Bug-Report Bundle (Safe Export family)

**Action.** Dashboard action name: **Bug-Report Bundle**. One press → one share-ready archive. A Safe Export-family action: built **by** the Safe Export machinery, presented as **its own action**, distinct from Safe Export itself and from Corpus Export.

**Bundle contents (the list a builder codes against):**

```
bug-report bundle (Safe Export archive format + hash manifest):
  manifest.json          // the Safe Export manifest machinery: file list + SHA-256 per file (M58)
  logs/                  // device logs, passed through the Safe Export redaction pipeline
  state.json             // device state: firmware version, board, storage state (SD present /
                         //   what is logging / rotating), active tuning profile name,
                         //   last crash / watchdog-reset reason where recorded
  screenshot.png         // current framebuffer frame (see screenshot path + cost below)
  versions.txt           // firmware + definition-pack versions (verdict packs included)
```

**Redaction inheritance.** The bundle's logs and state pass through **Safe Export's redaction pipeline with the same strip rules** — the user's own devices, own networks, and location are stripped, exactly as a Safe Export strips them. No second redactor, no weaker bundle-specific rules, no identity material added by the bundle path. If a field's redaction is Safe Export's, the bundle inherits Safe Export's behaviour for it, including its honest not-available states.

**Screenshot inclusion — path and honest cost.** The screenshot is taken through the **agent-control / dashboard framebuffer path** (SPEC-LOCKED agent-control capability 2b: on-demand full frame from the live draw path). **Hardware cost, stated honestly (board #1):** the framebuffer is 240×320 RGB565 = 153,600 B over the CH340 UART channel — one full frame costs roughly **3–13 s** of channel time at the documented serial rates. The bundle action therefore shows real progress while the frame transfers (dashboard motion rules: honest progress, never a bare spinner), and a bundle whose screenshot transfer fails still completes with the screenshot **named as missing in the manifest** — never a silent omission, never a fabricated frame.

**Format.** The Safe Export **archive + manifest** machinery, unmodified: same container, same hash manifest, same verify story. A recipient verifies the bundle the way they verify a Safe Export.

---

# Refrigerator control — implementation brief (Dec 24, 2026 adoption order)

**Adopted by Joshua (Dec 24, 2026, 5:27 AM ET), scope in his words: "any of the local and available open stuff."** Source basis: the source hunt in `DEVICE-INSPIRATION-NOTES.md`, section "Dec 24, 2026 — Refrigerator control source hunt" (read first; this brief follows its findings and licenses). **Matrix row: M676.** The local channels lead; the openly available protocol models (GE ERD, LG ThinQ profile) are adopted as reference material. Cloud-only paths that need a vendor account are **REFERENCE-ONLY** unless the hunt says otherwise — the local paths are the buildable core. **Commercial refrigeration folds in later** (separate parallel hunt lane); the fold-in point is named at the end of this brief and on M676 — this row does not wait for it.

**Sources pulled into the pool (`~/workspace/esp32-firmware-project/sources/`, outside git), Dec 24, 2026.** HEADs and file counts recorded at clone time; clones are read as plain text only (no build/execute inside the clones).

| Pool dir | Repo | HEAD | Files | License | Status |
|---|---|---|---|---|---|
| `localthings` | https://github.com/mbillow/localthings | `03f3605` | 866 | MIT | **BUILDABLE** (Samsung local core) |
| `smartthings-local` | https://github.com/mbillow/smartthings-local | `2a2a04f` | 121 | MIT | **BUILDABLE** (Samsung OCF protocol library; `localthings` manifest pins `smartthings-local>=0.1.27`) |
| `homeconnect_local_hass` | https://github.com/chris-mc1/homeconnect_local_hass | `00cacd6` | 91 | MIT | **BUILDABLE** (Home Connect Local integration) |
| `homeconnect_websocket` | https://github.com/chris-mc1/homeconnect_websocket | `e3521b8` | 49 | **no LICENSE file in the clone** | **REFERENCE-ONLY** until a license is confirmed (the hunt records its successor library `home-disconnect` as MIT; the WebSocket protocol knowledge is adopted through the MIT integration above, not by copying this library) |
| `homeconnect-profile-downloader` | https://github.com/bruestel/homeconnect-profile-downloader | `9faa3c1` | 15 | MIT | **BUILDABLE** (one-time profile/key acquisition tool) |
| `gehome` | https://github.com/simbaja/gehome | `7ee773b` | 452 | MIT | **REFERENCE** (GE ERD protocol model — the SDK the hunt names as `gehomesdk`; the GitHub repo is `simbaja/gehome`, the PyPI package is `gehomesdk`) |
| `ha_gehome` | https://github.com/simbaja/ha_gehome | `b6839e7` | 217 | MIT | **REFERENCE** (ERD entity mapping over SmartHQ cloud) |
| `green-bean` | https://github.com/FirstBuild/green-bean | `0244d7e` | 5 | GPL-2.0 | **BUILDABLE** (GE wired GEA bus SDK) |
| `gea-plugin-refrigerator` | https://github.com/GEMakers/gea-plugin-refrigerator | `560eaf5` | 5 | GPL-2.0 | **BUILDABLE** (GEA fridge plugin) |
| `thinqconnect` | https://github.com/thinq-connect/pythinqconnect | `bfeb37f` | 54 | Apache-2.0 | **REFERENCE-ONLY for control** (LG ThinQ profile model; cloud-only channel) |
| `wideq` | https://github.com/sampsyo/wideq | `aa4967d` | 25 | MIT | **REFERENCE-ONLY** (legacy ThinQ v1; aging out per the hunt) |
| `smartthings` | https://github.com/veista/smartthings | `2d26ef8` | 50 | **no LICENSE file in repo root** | **REFERENCE-ONLY** (Samsung cloud OCF profile model; no usable license, cloud path degrading per the hunt) |

**Failed / corrected clone attempts (iron rule — logged, work continued):** `simbaja/gehomesdk` does not exist as a GitHub repo (clone: "could not read Username") — the SDK lives at `simbaja/gehome` (PyPI name `gehomesdk`), cloned instead. `mbillow/smartthings-local` failed on the first probe and succeeded on retry (HEAD `2a2a04f` above). `chris-mc1/home-disconnect` does not resolve as a repo; the library the pooled integration actually depends on is `homeconnect-websocket==1.5.8` (per `homeconnect_local_hass/pyproject.toml`), cloned as `homeconnect_websocket` above.

## Channel 1 — Samsung local OCF / CoAP (LOCAL, buildable core)

**Matrix row:** M676 (channel 1 of 4)
**Evidence basis: code-read.** `localthings` + `smartthings-local` (both MIT, in pool). The hunt: code-level YES — "highest-confidence local path found"; a Dec 18, 2026 field report confirms a TP1X_REF_21K fridge running fully local with setpoints working.
**What the device does with it:** CTF, on the user's own LAN, discovers a Samsung SmartThings-connected refrigerator and presents its writable OCF resources as controls: fridge/freezer **setpoints**, Power Cool / Power Freeze, and the modes the appliance exposes. Transport is OCF over CoAP/DTLS with an X.509 client certificate, direct to the appliance's IP — no Samsung cloud, no account after setup. Older (~2018–2022) appliances expose the second local interface (HTTPS on TCP 8888 with a device token), also in the pooled code's scope per the hunt.
**Local-first framing:** this is the headline channel — fully local after credential setup. **Honest friction (from the project itself, via the hunt):** an existing OCF credential is required and "most owners cannot acquire one yet"; certificate-based appliances can fetch the public `AC14K_M` CA cert, pre-shared-key appliances are the gap. The UI must state credential state honestly (paired / needs-certificate / PSK-not-obtainable) and never present an unpaired fridge as controllable.
**Hardware/adapter notes:** none — bare board on the LAN (Wi-Fi). ESP32-shaped per the hunt's cross-cutting note (CoAP/DTLS is the portable part).

## Channel 2 — Home Connect Local WebSocket (LOCAL, buildable core)

**Matrix row:** M676 (channel 2 of 4)
**Evidence basis: code-read.** `homeconnect_local_hass` (MIT, in pool) on the `homeconnect_websocket` library (REFERENCE-ONLY, no license file in clone — protocol adopted via the MIT integration and the hunt's record that the successor `home-disconnect` library is MIT). Maintained forks list refrigerator/freezer as confirmed working on real hardware (hunt §6).
**What the device does with it:** CTF controls Bosch / Siemens / Neff / Gaggenau / Thermador (BSH) refrigerators over the appliance's **local WebSocket protocol** (TLS; TLS-PSK or AES with a per-appliance key): **refrigerator and freezer setpoint temperatures**, Super Cool / Super Freeze, Fresh / Eco / Vacation modes.
**Local-first framing:** one-time setup downloads the appliance profile (which contains its encryption key) via the Home Connect cloud using the pooled `homeconnect-profile-downloader` (MIT); after that, fully local — the cloud step is a setup credential fetch, not a runtime dependency, and the brief/row say so plainly. The official Home Connect cloud API path (REST + SSE, OAuth, ~1,000 req/day) is **REFERENCE-ONLY** — not a build channel.
**Hardware/adapter notes:** none — bare board on the LAN.

## Channel 3 — GE wired GEA bus (WIRED, buildable core, adapter-gated)

**Matrix row:** M676 (channel 3 of 4)
**Evidence basis: code-read.** FirstBuild `green-bean` SDK + `GEMakers/gea-plugin-refrigerator` (both GPL-2.0, in pool). Hunt verdict: code-level YES for the bus protocol and load control; **NO for a one-call OEM setpoint write** — the plugin's `setpointTemperature` is read/subscribe-only, and this brief does not claim otherwise.
**What the device does with it:** over the appliance's RJ45 GEA bus port (GE's internal appliance bus — **not Ethernet**), CTF reads/subscribes fridge state, writes `commandFeatures`, calls the dispenser functions (cold/cubed/crushed), and — in the SDK's Native Mode — takes direct control of loads (compressor, fans, dampers, defrost heaters), i.e. re-implements the control loop under GE's own 18-point safety guide. Consumer Mode exposes high-level operational-mode changes.
**Hardware/adapter notes: ADAPTER-GATED.** The bus is a wired serial bus on an RJ45 connector; it needs a bus adapter between the ESP32 UART and the GEA port (the discontinued ~$20 Green Bean USB-HID adapter is the original; FirstBuild's later ESP32-C3-based Home Assistant Adapter on the same bus is the proof the approach fits ESP32-class hardware). Per the Adapter Detection & Gray-Out Rule: with no bus adapter attached, this channel's controls stay visible but **grayed out, labeled in general words only ("needs a wired appliance-bus adapter")** — never a model/part number; the LAN channels (1, 2, 4-reference) are unaffected. Applies to the RJ45-port GEA generation of (mostly higher-end) GE fridges only — stated on the row, not implied broader.

## Channel 4 — Protocol models: GE ERD + LG ThinQ profile (REFERENCE)

**Matrix row:** M676 (channel 4 of 4 — reference material, not a build channel)
**Evidence basis: code-read (models), docs for limits.** GE ERD: `simbaja/gehome` (the `gehomesdk` SDK) + `simbaja/ha_gehome` (both MIT, in pool) — `FridgeApi` covers fridge/freezer/convertible-drawer temperatures & setpoints **with setpoint limits**, ice maker & Turbo Cool switches, Sabbath switch, lights, door sensors, water-filter life. LG ThinQ: `thinqconnect` (Apache-2.0, official, in pool) — the `DEVICE_REFRIGERATOR` profile exposes per-compartment `temperature.target_temperature`, `refrigeration.rapid_freeze`, `express_mode`, eco/power-save, Sabbath.
**What the device does with them:** the ERD code table and the ThinQ property profile are the **portable protocol models** — the data-point definitions, setpoint limits, and property names CTF's fridge-control UI and any future brokered path are modelled on (the hunt's cross-cutting note: the protocol models are the portable, code-level assets). They ground the control surface's shape (per-compartment setpoints with device-reported limits, mode switches) across all channels.
**Cloud-only = REFERENCE-ONLY flags, explicit:** the ERD model's live channel is the GE SmartHQ **cloud** (appliance must be SmartHQ-registered; GE's official Digital Twin integration additionally needs a SmartHQ Developer account) and ThinQ is **cloud only** (Personal Access Token, "All device control rights" scope; **no LG local/LAN API exists** — NFC Tag-On is read-only diagnostics). Neither is a build channel in this adoption: no vendor-account cloud path ships. `wideq` (MIT, in pool) is reference-only twice over — legacy ThinQ v1, aging out. The Samsung SmartThings cloud fork (`veista/smartthings`, no LICENSE file) is likewise reference-only: its `SamsungOcfTemperatureNumber` is the OCF profile-model reference for channel 1's cloud twin, nothing more.
**Hardware/adapter notes:** none for the models themselves; any future brokered cloud path would ride the M626-class companion-node pattern per the hunt's cross-cutting note, and would need Joshua's separate go — not implied by this adoption.

## Cross-channel rules for M676

- **Own appliances only, local first:** every buildable channel talks to the user's own refrigerator on the user's own network or wire. No channel in this row reaches a third party's appliance, and no cloud account is created or used by the buildable core.
- **Setpoint limits come from the device/profile, never hard-coded:** ERD setpoint limits, OCF resource min/max/step, ThinQ profile ranges — the UI bounds are read from the channel's own model per appliance (hunt: ranges are model-dependent throughout).
- **Writes are verified by read-back:** a setpoint/mode change is shown as applied only after the channel reads the new state back (platform verified-execution rule); a failed writeback is reported as failed, not silently retried.
- **Credential honesty:** Samsung OCF credential state and the Home Connect one-time profile fetch are setup states the UI names plainly; nothing in this row scrapes, guesses, or stores a vendor-cloud password.
- **COMMERCIAL REFRIGERATION FOLD-IN (pending, does not block this row):** commercial refrigeration control (Danfoss AK-SM / Copeland-Dixell XWEB class controllers) is being hunted in a **separate parallel lane** (Dec 24, 2026). When that hunt lands, its buildable channels fold into M676 as additional numbered channels (or a sibling row if the merge pass judges the device class distinct), and this brief gains a fold-in addendum. The hunt's survey already records the honest starting point: those controllers have their own web UIs and **no open-source control code was found to adopt** — the fold-in may land as reference-only, and this row must not pre-claim it.

---

# Commercial refrigeration — fold-in brief (M678 control / M679 supervisor census, Dec 24, 2026)

**Joshua's fridge rule (Dec 24, 2026, 5:35 AM ET), applied verbatim in substance: "some of it might just be detection only and that's fine — where we can get control we do it."** This is the fold-in the M676 brief and row named as pending. Source basis: `DEVICE-INSPIRATION-NOTES.md`, section "Dec 24, 2026 — Commercial refrigeration source hunt" (read first; this brief follows its findings and licenses, Confidence Rule applied throughout). **Matrix rows: M678 (control) + M679 (detection-only).** Numbering: M677 was taken by the sibling lighting-control lane (`lane/lighting-control-spec` @ 590e35f, verified before numbering); M678/M679 are the next free numbers. Total of record becomes 679 when all Wave 2 rows land.

**The hunt's headline, which decides the split:** commercial refrigeration is two layers. Case / cold-room / rack controllers speak plain **Modbus RTU over RS-485** with vendor-published read/write register maps that also exist as open-source code for the top three families — **control is real there (M678)**. The supervisor / head-end layer (Danfoss AK-SM 800A, Dixell XWEB, Emerson E2/Site Supervisor) has **no open-source control client anywhere** — the only public code is security research and honeypots — so that layer is **detection/fingerprinting only (M679)**, boundary stated on the row.

**Sources pulled into the pool (`~/workspace/esp32-firmware-project/sources/`, outside git), Dec 24, 2026.** HEADs and file counts recorded at clone time; clones are read as plain text only (no build/execute inside the clones).

| Pool dir | Repo | HEAD | Files | License | Status |
|---|---|---|---|---|---|
| `wb-mqtt-serial` | https://github.com/wirenboard/wb-mqtt-serial | `bfb6f95` | 1082 | MIT (repo LICENSE, "MIT-WB") | **BUILDABLE** — the register-map data tables for all three M678 control families (templates verified in-clone, below) |
| `danfoss-ak-sm-decoy` | https://github.com/eppser/danfoss-ak-sm-decoy | `0c486b9` | 32 | MIT | **DETECTION** (M679) — AK-SM server-side fingerprint material |
| `coldframe` | https://github.com/hedgerow-dev/coldframe | `001c71f` | 9 | MIT | **DETECTION** (M679) — AK-SM 800A + Dixell XWEB 500 personas, fingerprint ground truth |
| `cve-2025-41450-poc` | https://github.com/nero22k/CVE-2025-41450_poc | `78d6f53` | 2 | **no LICENSE file in the clone** | **REFERENCE-ONLY** (M679 detection research only; never a control source — it is an auth-bypass PoC, and no license) |

## M678 Channel 1 — Danfoss EKC / AK-CC case controllers (CONTROL, buildable core)

**Evidence basis: code-read.** `wb-mqtt-serial` templates verified in the pooled clone: `templates/config-danfoss-ekc-202b.json`, `…-202d.json`, `…-204a1.json` (EKC 204A1 = AK-CC 210), `config-danfoss-erc-211/213/214-wb-ref.json`. The EKC 202B template models the thermostat group (r01 differential, r02/r03 setpoint bounds), the defrost group (d01–d06), alarm thresholds (A13/A14) and the RTC as writable holding-register parameters, with live temps / relay states / alarm bits as read channels. Danfoss's own per-model parameter lists (AK-CC 250 doc RZ8CZ102; AK-CC25 Pro Modbus interface description) print R/W + min + max per parameter — the map is claimed **only where a template or that published list backs it** (data-table rule below).
**What it changes:** setpoint r00 "Cutout °C" read/write (−50.0…+50.0 °C, 0.1 scale), defrost start trigger (PNU 1013, write 1), main switch r12 (1 start / 0 stop / −1 manual output), the whole defrost schedule as ordinary W-flagged parameters. Reads: air/display/S3/S4 temps, controller state, relay states, alarm bitfield (PNU 20000).
**Channel:** Modbus RTU over RS-485 — register address = PNU − 1; FC03 read, FC06 write single register; bus address is parameter o03 (1–240). EKC 202 needs the EKA 178A Modbus insert card; AK-CC 460 has Modbus built in; AK-SM channel spec for this family: 38400 baud, even parity, 8 data bits.
**AK-PC caveat (named, not claimed):** pack/rack controllers are the same PNU family on the same channel per the AK-SM datasheet, but **no AK-PC-specific open template was individually verified** — AK-PC is **docs-flagged inside this channel**, not a claimed map, until a template or published AK-PC list is verified into the data table.

## M678 Channel 2 — Eliwell IDNext / IDPlus / EWCM (CONTROL, buildable core)

**Evidence basis: code-read.** `wb-mqtt-serial` templates verified in the pooled clone: `templates/config-eliwell-idplus-9xx.json` (+ `-wb-ref`), `config-eliwell-id-974-lx-wb-ref.json`, `config-eliwell-id-985-lx-wb-ref.json`. Eliwell's own IDNext manual (IDNXP-02EN) prints the complete Modbus address/size/sign table.
**What it changes:** parameters written with FC16, reads FC03. Setpoint **SEt at address 32769 (0x8001)**, differential diF at 32770, alarm thresholds after; live setpoint-in-use reads at 4114. Reads: probes Pb1/Pb2/Pb3 at 4109/4110/4111 (×0.1 °C), status word 4115, outputs word 4120, alarm word 4121, compressor runtime 4171. EWCM rack controllers (4120/4150/4180, 9100 EO) use the same scheme — parameter CF54 selects Modbus vs the proprietary Televis protocol; the EWCM 9100 EO template description states rack switch / alarm reset / setpoint change over Modbus RTU.
**Channel:** Modbus RTU — IDNext TTL serial via a bus adapter to RS-485; EWCM has an RS-485 port that speaks Televis by default until CF54 is flipped (the flip is a controller-side setup state the UI names, never faked).

## M678 Channel 3 — Carel ir33 / PJ / µC2SE / µRack, Modbus side only (CONTROL, buildable core)

**Evidence basis: code-read.** `wb-mqtt-serial` templates verified in the pooled clone: `templates/config-carel-ir33.json`, `config-carel-mu-rack.json` (~110 KB map, the largest in the hunt), `config-carel-pj-easy.json`, `config-carel-pj-basic.json`, `config-carel-uc2se.json`. Carel publishes Modbus variable tables for the ir33 family (analogue variable register = its Carel index, integer = index + 100, digital = coils at the same number).
**What it changes:** on the Modbus side, parameters are readable and writable per Carel's tables. **Explicitly NOT claimed:** the proprietary CAREL supervisor protocol (no open implementation exists — Carel's tooling and Wiren Board's converter firmware are closed) and **pCO** (no universal map exists by design — pCO maps are application-defined per OEM program; MPXPRO's public manual does not print the supervisory table either).
**Channel:** RS-485; ir33 needs the IROPZ48500/IROPZ485S0 card in the programming-key socket; 19200 8N2; address = parameter H0 (default 1).

## M678 cross-channel rules (all three control channels)

- **RS-485 ADAPTER-GATED (platform rule):** every M678 channel rides a wired RS-485 bus through a MAX485-class transceiver adapter on the CYD — there is no bare-board path. Per the Adapter Detection & Gray-Out Rule: with no RS-485 adapter attached, these channels' controls stay visible but **grayed out, labeled in general words only ("needs an RS-485 serial adapter")** — never a model/part number; the M676 LAN channels and M679 detection are unaffected.
- **Register maps are DATA TABLES, each row citing its code-level source:** the maps ship as data (definition-pack shape, M57 pipe), transcribed from the pooled `wb-mqtt-serial` templates named per channel above and/or the vendor-published R/W lists the hunt cites. **A map — or a single register — without a code-level source does not get claimed**; it enters the table only when its template/list is verified, exactly as AK-PC above is held out until then.
- **Own equipment, own bus only:** Modbus has no authentication — write access is physical bus access. This row controls refrigeration on a bus the user owns, which matches the project's own-devices scope; it is not a third-party access row.
- **Writes verified by read-back:** a setpoint/defrost/switch change is shown as applied only after the channel reads the new state back (platform verified-execution rule).

## M679 — Commercial supervisor layer (DETECTION ONLY, boundary on the row)

**Evidence basis: code-read (detection material).** `coldframe` (MIT, in pool) re-implements the AK-SM 800A and XWEB 500 server sides from real-unit observation — StoreView Web over HTTPS, the XML management interface (`POST /xml.cgi`, ~17 actions), the `nginx` header/title/TLS fingerprint, XWEB login at `/cgi-bin/login.lua`; `danfoss-ak-sm-decoy` (MIT, in pool) is a second AK-SM fingerprint source; the CVE-2025-41450 PoC (no license, REFERENCE-ONLY) documents the AK-SM XML surface from the security side.
**What it does:** fingerprint and log supervisor-class head-ends found on the user's own LAN — **Danfoss AK-SM 800A** (HTTPS StoreView surface, XML interface presence, SNMP agent on the nonstandard UDP 5136, enterprise OID 1.3.6.1.4.1.9615, Service Tool port 1041), **Dixell XWEB** (EVO/Pro login surface), **Emerson/Copeland E2 / E3 / Site Supervisor** (presence only — no open client or fingerprint code beyond vendor/CVE write-ups, named as the weakest-grounded of the three). Census records join the M54/M55 census-diff logging pattern.
**BOUNDARY, stated plainly:** detection/fingerprinting ONLY. No open-source control client exists for any supervisor in this class; the AK-SM XML `write_value` action existing on paper does **not** make it a control channel — the only code touching it is an auth-bypass PoC, which is exploit material, not an adoption source, and it is pooled reference-only. This row never writes to a supervisor. (Context the hunt records: this layer was mass-compromised Oct 11–12, 2026 via exposed units — detection of an exposed supervisor on the user's own network is a posture finding, which is the point of the row.)

## Docs-only flagged — named in code-prep, NOT buildable (Confidence Rule)

These are named so a coding lane does not mistake them for sources. None is claimed on M678 or M679 as a buildable item:

- **Dixell XR / Prime CX case controllers — PARTIAL / docs-leaning.** Vendor Modbus document specifies FC03 read + FC06/16 write (setpoints + defrost parameter set writable at protocol level), but **no open-source Dixell code exists and there are zero Dixell templates in `wb-mqtt-serial`**, and setpoint addresses are model-specific (XR60CX 0x0301, XR77CX 0x0372, XR170C 0x036C per closed integrator profiles) and not published per-model by Dixell. Per-model verification against a physical unit is required before any Dixell register is claimed. (The common XR60CX also has no RS-485 terminals — TTL via the XJ485-CX converter.)
- **Heatcraft intelliGen — DOCS-ONLY.** The iIC integration-card manual publishes complete BACnet + Modbus maps with per-parameter R/W flags, but **zero code exists** — implementable from the manual, nothing to adopt. BAS access exists only via the add-on iIC card.
- **KE2 Therm — DOCS-LEVEL.** Serial models speak Modbus RTU natively and the KE2-EM gateway's published BACnet PICS lists WriteProperty support, but **no published Modbus register map surfaced and no open client exists**; the Ethernet controllers' "RESTful JSON API" is vendor-documented only.
- **Nothing at code level (named for completeness):** Honeywell Novar, Eckelmann E*LDS/Virtus + Wurm FRIGOLINK, Micro Thermo MT Alliance, Copeland Connect+ (invite-only licensed cloud API — docs, not a source), Carel pCO maps (application-defined by design). No row, no claim.

---

# Three locked-in areas — code-ready checklist (consolidation, Dec 24, 2026)

Consolidation of the three areas Joshua locked in on Dec 24, 2026, extending the code-ready checklist set that starts with "Four locked additions — code-ready briefs" above. Per item: disposition (**CONTROL** / **DETECTION-ONLY** / **DOCS-ONLY-FLAGGED**) and whether a coding lane can start on it **without further decisions**. Ground truth per area: M674 = `docs/POS-CENSUS.md` + its matrix row (`lane/pos-detection-spec` @ f55c66f); M675/M677 = their matrix rows (`lane/lighting-detection-spec` @ ca1cb01; `lane/lighting-control-spec` @ 590e35f); M676/M678/M679 = the two fridge briefs in this document.

## Area 1 — M674 Register / POS Census (ALL detection-only; Joshua's hard boundary on the row)

| Item | Disposition | Code-ready? |
|---|---|---|
| Verifone OUI blocks (5 MA-L + 3 MA-M China, IEEE registry) | DETECTION-ONLY | **YES** — build the M57 vendor definition pack from the IEEE registry; no OUI dataset exists in repo/pool yet, pack build is the first coding task |
| Ingenico OUI blocks (7 MA-L, exhaustively searched) | DETECTION-ONLY | **YES** — same pack |
| Epson OUI (`00:00:48` grounded; further blocks pack-build inputs to re-verify) | DETECTION-ONLY | **YES** for the grounded block; extra blocks only after IEEE re-verification at pack build |
| Toshiba TEC OUI `C8:3A:1B` | DETECTION-ONLY | **YES** — same pack (plain-"Toshiba" laptop blocks explicitly excluded) |
| Receipt-printer corroboration: TCP 9100 raw ESC/POS listener + ePOS-over-HTTP presence, read from M35 LAN census data | DETECTION-ONLY (corroboration only, never a standalone verdict; never a print session) | **YES** |
| Square / Block — signal A: Square OUI `44:59:25` (dedicated Square hardware only — Terminal/Register/Handheld/Kiosk; Square's own network-requirements page, article 8348) | DETECTION-ONLY | **YES** — GROUNDED by `lane/pos-square-refine` @ 6410279 (POS-CENSUS.md Signal 7; the first pass's "not OUI-detectable" is withdrawn). Tablet/phone-based Square POS keeps its maker's OUI — Signals 5/6 below are its tells |
| Square / Block — signal B: Square-supported receipt printers (Epson TM-T88 / Star TSP100 class) via signals 1–3 above | DETECTION-ONLY (printer detection, not Square-hardware detection) | **YES** as printer corroboration |
| Square — signal 5: Square Reader BLE name pattern | DETECTION-ONLY | **YES** — GROUNDED by `lane/pos-square-refine` @ 6410279 (POS-CENSUS.md Signal 5; strong for "a Square Reader is nearby," silent on which host it serves) |
| Square — signal 6: Square-server traffic (DNS/SNI destinations `*.squareup.com` / `api.squareup.com` from a LAN host) | DETECTION-ONLY (inference, never a standalone register verdict; observation only, nothing sent) | **YES** — GROUNDED by `lane/pos-square-refine` @ 6410279 (POS-CENSUS.md Signal 6) |
| Modern NCR / NCR Voyix OUI blocks (only legacy `08:00:0E` grounded) | DOCS-ONLY-FLAGGED (ungrounded) | NO — waits on an IEEE-grounded block |
| Toshiba Global Commerce Solutions specific blocks | DOCS-ONLY-FLAGGED (registrant exists; blocks not retrieved) | NO — same |
| POS-specific hostnames / mDNS service types / BLE patterns | DOCS-ONLY-FLAGGED (ungrounded; record fields ship empty) — EXCEPT the Square Reader BLE name pattern, grounded per the Square signal-5 row above | NO — ground from captures first (Confidence Rule) |

**Lane that can start now:** a POS census coding lane, on the grounded OUI pack + printer corroboration, with the boundary as written (no interaction, no Red pair, ever). No further decision needed for the YES items.

## Area 2 — M675 Lighting Census (detection-only) + M677 Lighting Control (own-light control follow-on)

| Item | Disposition | Code-ready? |
|---|---|---|
| M675 LAN/Wi-Fi lighting + commercial-controller gateways as LAN hosts (M149/M282/M35 machinery, hub pattern) | DETECTION-ONLY | **YES** |
| M675 Zigbee/Thread lighting via ZCL On/Off 0x0006 / Level Control 0x0008 tells (M74/M527 machinery, adapter-gated) | DETECTION-ONLY | **YES** |
| M675 BLE lighting advertisements (M5/M135 machinery) | DETECTION-ONLY | **YES** for advertisement presence |
| M675 vendor BLE service-UUID / manufacturer-data fingerprints | DOCS-ONLY-FLAGGED (not in pool; definition-pack research on the M57 pipe, capture-verified first) | NO — research item |
| M675 DALI fixtures / Lutron Clear Connect protocol decode | NOT CLAIMED (wired bus emits nothing hearable; proprietary RF, no public source) — their gateways remain LAN detections | NO — by rule, not by backlog |
| M675 dumb fixtures (no radio, no network presence) | UNDETECTABLE, stated on the row | n/a |
| M677 Philips Hue bridge local API (`phue`, MIT, in pool) | **CONTROL** (own lights, own bridge token) | **YES** — `lane/lighting-control-spec` @ 590e35f landed the spec/row; coding lane can start |
| M677 LIFX LAN protocol (`lifxlan`, MIT, in pool) | **CONTROL** (own LAN, no account) | **YES** |
| M677 Zigbee ZCL direct — On/Off 0x0006, Level 0x0008, Color 0x0300 (`zigpy`, GPL-3.0, in pool; adapter-gated per M74/M527) | **CONTROL** (user's own Zigbee network/key only) | **YES** |
| M677 BLE Mesh Generic OnOff + Generic Level clients (`mynewt-nimble`, Apache-2.0, in pool) | **CONTROL, IN PART** (user's own provisioned mesh/AppKey) | **YES** for those two models only |
| M677 BLE Mesh Light Lightness / CTL / HSL client models; direct vendor BLE bulbs; DALI direct; Lutron direct | DOCS-ONLY-FLAGGED (no code-level client source in pool) | NO — named, not claimed |

**Lane that can start now:** a lighting coding lane on M675's grounded classes and all four M677 YES channels. No further decision needed — Joshua closed the control sub-question Dec 24, 2026, 5:31 AM ET ("Yeah we want control of the lights").

## Area 3 — Refrigerators: M676 residential + M678/M679 commercial (this fold-in)

| Item | Disposition | Code-ready? |
|---|---|---|
| M676 Samsung local OCF/CoAP (`localthings` + `smartthings-local`, MIT, in pool) | **CONTROL** (local; credential state named in UI) | **YES** |
| M676 Home Connect Local WebSocket (`homeconnect_local_hass`, MIT, in pool; one-time cloud profile fetch, then local) | **CONTROL** (local) | **YES** |
| M676 GE wired GEA bus (`green-bean` + `gea-plugin-refrigerator`, GPL-2.0, in pool; adapter-gated; OEM setpoint read-only in plugin — not claimed) | **CONTROL** (bus loads/commandFeatures/dispenser; adapter-gated) | **YES** |
| M676 GE ERD + LG ThinQ profile models (`gehome`, `thinqconnect`, in pool) | REFERENCE (cloud-only live channels; REFERENCE-ONLY) | Model/UI shaping only — no cloud path ships |
| M678 Danfoss EKC/AK-CC Modbus RTU (`wb-mqtt-serial` templates, MIT, in pool) | **CONTROL** (RS-485 adapter-gated, gray-out label) | **YES** — maps ship as data tables citing the templates |
| M678 Eliwell IDNext/IDPlus/EWCM Modbus RTU (`wb-mqtt-serial` templates, MIT, in pool) | **CONTROL** (RS-485 adapter-gated) | **YES** |
| M678 Carel ir33/PJ/µC2SE/µRack Modbus side (`wb-mqtt-serial` templates, MIT, in pool) | **CONTROL** (RS-485 adapter-gated; CAREL protocol + pCO excluded) | **YES** |
| M678 Danfoss AK-PC pack controllers | DOCS-ONLY-FLAGGED (same PNU family; no template individually verified) | NO — until its map is verified into the data table |
| M679 Danfoss AK-SM 800A fingerprinting (`coldframe` + `danfoss-ak-sm-decoy`, MIT, in pool; CVE PoC reference-only) | DETECTION-ONLY (boundary on the row; never writes) | **YES** |
| M679 Dixell XWEB fingerprinting (`coldframe` XWEB persona, MIT, in pool) | DETECTION-ONLY | **YES** |
| M679 Emerson E2/E3/Site Supervisor presence | DETECTION-ONLY (weakest-grounded; no open client/fingerprint code) | Presence-level only — no deeper claim |
| Dixell XR/Prime CX control | DOCS-ONLY-FLAGGED (partial; no open code, per-model addresses unpublished) | NO |
| Heatcraft intelliGen | DOCS-ONLY-FLAGGED (complete published maps, zero code) | NO |
| KE2 Therm | DOCS-ONLY-FLAGGED (protocols standard; no map, no code) | NO |

**Lane that can start now:** a fridge coding lane on M676's three buildable channels and M678's three Modbus families + M679's two grounded fingerprints, all without further decisions. The docs-only-flagged items are named here so they are never silently built.

---

# Thermostat + Garage — code-prep brief (M680 census / M681 control / M682 garage control, Dec 24, 2026)

**Joshua's rule applied (Dec 24, 2026, fridge-rule form, carried to these two areas by the lane order): "some of it might just be detection only and that's fine — where we can get control we do it."** This is the code-prep fold-in for the two Home thing-tiles that had no dedicated row. **Matrix rows: M680 (thermostat census) + M681 (thermostat control) + M682 (garage door control).** Numbering: M674–M679 taken (verified against base `lane/nav-home-category` @ 120624b, all sibling branches/worktrees, and BUILD-LOG-2026-12-24.md); M680–M682 are the next free numbers. Total of record becomes 682 when all Wave 2 rows land.

**Existing coverage, checked first (the lane's first job):**
- **Thermostat: NONE.** No thermostat row existed in the matrix. BACnet appeared only as docs-only material inside the M678/M679 brief (Heatcraft intelliGen, KE2 Therm). The Thermostat thing-tile (NAVIGATION-MODEL.md Home section) was explicitly "a destination awaiting its row." M680/M681 are that row pair.
- **Garage: detection EXISTS, control did not.** M54 Door Census already censuses garage openers (DOOR-CENSUS.md class table: Chamberlain/MyQ, sub-GHz fob systems, Wi-Fi + 315/390 MHz CC1101), DOOR-SIGNATURES.md already grades the garage class (MyQ/Aladdin Wi-Fi hub pattern; Security+ rolling vs legacy DIP static — "the single most valuable verdict in this class"), and M105/M49/M55/M56/M93 machinery surrounds it. **No garage census row is duplicated.** M682 is control-only; the Blue Garage tile stays the M54 home-context view.

**Sources pulled into the pool (`~/workspace/esp32-firmware-project/sources/`, outside git), Dec 24, 2026.** HEADs and file counts recorded at clone time; clones are read as plain text only (no build/execute inside the clones).

| Pool dir | Repo | HEAD | Files | License | Status |
|---|---|---|---|---|---|
| `venstar_colortouch` | https://github.com/hpeyerl/venstar_colortouch | `e5817c6` | 43 | MIT | **BUILDABLE** (M680 fingerprint + M681 Channel 1) |
| `aiohomekit` | https://github.com/Jc2k/aiohomekit | `eee152f` | 167 | Apache-2.0 | **BUILDABLE** (M680 HomeKit model + M681 Channel 2) |
| `ecobee-local` | https://github.com/addition-official/ecobee-local | `e9daf65` | 55 | MIT | **BUILDABLE** (M681 Channel 2 application proof — Ecobee over HAP) |
| `bacnet-stack` | https://github.com/bacnet-stack/bacnet-stack | `ac7d0d1` | 1927 | GPL-2.0-or-later WITH GCC-exception-2.0 (per-file SPDX; no top-level LICENSE file in the clone) | **BUILDABLE** (M680 class 4 + M681 Channel 4, commercial/building) |
| `zigpy` | (already pooled before this lane) | — | — | GPL-3.0 | **BUILDABLE** (M680 class 3 + M681 Channel 3 — ZCL Thermostat cluster 0x0201 verified in the existing clone, `zigpy/zcl/clusters/hvac.py`) |
| `esphome-ratgdo` | https://github.com/ratgdo/esphome-ratgdo | `615fc44` | 381 | GPL-2.0 | **BUILDABLE** (M682 Channels 1–2) |
| `mqtt-ratgdo` | https://github.com/ratgdo/mqtt-ratgdo | `5231b3b` | 50 | GPL-2.0 | **BUILDABLE** (M682 Channel 2 corroboration — rolling/static code) |
| `OpenGarage-Firmware` | https://github.com/OpenGarage/OpenGarage-Firmware | `de0f3f6` | 398 | GPL-3.0 | **BUILDABLE** (M682 Channel 3) |

**Attempted and NOT pooled (named, not claimed):** a Radio Thermostat (CT50-class) Python client was attempted at a guessed repository URL in this pass — the repository does not exist (clone failed), and no other verified code-level source for that class was pooled. Radio Thermostat local HTTP is therefore **not claimed** on M680/M681 until a real source is pooled and code-read.

## M680 — Thermostat Census (DETECTION ONLY)

Census-family row in the M31/M54/M675 format. Per-class grounding (all code-read in the pooled clones):
1. **HomeKit thermostats** — HAP accessory on the LAN (mDNS `_hap._tcp`); Thermostat service UUID `0000004A-0000-1000-8000-0026BB765291` and its required characteristic set, as modelled in `aiohomekit/aiohomekit/model/services/data.py` (THERMOSTAT entry) + `model/characteristics/data.py`. Unpaired census = presence + service model only.
2. **Venstar ColorTouch** — the local API surface itself is the fingerprint: `venstar_colortouch` code calls `/query/info` (model/firmware) and `/query/sensors`.
3. **Zigbee thermostats** — ZCL Thermostat cluster **0x0201** tell (`zigpy` hvac.py `class Thermostat`, cluster_id 0x0201), rides M74/M527 machinery.
4. **Commercial/building BACnet** — Who-Is + ReadProperty Device object via `bacnet-stack` apps (`whois`, `readprop`, `epics`); "thermostat" claimed only where the device's own object list/type says so. BACnet/IP = LAN; MS/TP = RS-485 adapter-gated.
Records join the M54/M55 census-diff logging pattern. Home vs commercial/building are **sections of the one Thermostat screen** (Home model).

## M681 — Thermostat Control (own thermostats, local first)

- **Channel 1 — Venstar ColorTouch local REST (BUILDABLE).** Evidence: code-read. `venstarcolortouch.py`: `set_control()` POSTs `/control`; `set_setpoints(heattemp, cooltemp)`, `set_mode(mode)` (the code's own rule: a mode write must also carry heattemp+cooltemp), `set_fan(fan)`; reads via `/query/info`, `/query/sensors`. Posture named: the device local API is unauthenticated plaintext HTTP by default (optional PIN/digest where configured).
- **Channel 2 — HomeKit HAP (BUILDABLE) — Ecobee-class + all HAP thermostats.** `aiohomekit` is the controller library (pairing; get/put on the Thermostat service characteristics); `ecobee-local` proves the application against Ecobee3 lite + Smart Premium: pair once (code on the thermostat), then temperature/mode/fan/hold + published comfort characteristics. Limits carried from that code: single-controller pairing (pairing here unpairs Apple Home), no scheduling over HAP except vendor-published characteristics, Smart Premium air quality NOT published over HAP (not claimed).
- **Channel 3 — Zigbee ZCL Thermostat 0x0201 (BUILDABLE, adapter-gated).** `zigpy` attribute access flags are the evidence: occupied_cooling 0x0011 / occupied_heating 0x0012 `rws`, unoccupied 0x0013/0x0014 `rw`, limits 0x0015–0x0018 `rw`, system_mode 0x001C `rws`. Own Zigbee network/key only (M677 rule).
- **Channel 4 — BACnet, commercial/building (BUILDABLE, own systems only).** `bacnet-stack` C stack + `apps/writeprop`/`readprop`/`whois`. No abstract object map is claimed: the writable object/property is read from the live device first (M678 data-table discipline); a property not read is not offered.
- **Cross-channel:** bounds read from the device, never hard-coded; every write verified by read-back; own devices only.
- **REFERENCE-ONLY:** Nest SDM API, Ecobee vendor cloud API, Honeywell/Resideo Lyric cloud API — no cloud path ships. **DOCS-ONLY-FLAGGED:** Heatcraft intelliGen, KE2 Therm (unchanged from M678/M679). **NOT POOLED:** Radio Thermostat local HTTP (above).

## M682 — Garage Door Control (own opener, local first; detection = M54)

- **Channel 1 — ratgdo Security+ 2.0 (BUILDABLE, wired opener adapter-gated).** Evidence: code-read. `esphome-ratgdo/components/ratgdo`: `Secplus2Door` protocol implementation (door_control / door_encoder / door_protocol headers), state+position from the signal wire, obstruction, light, lockout, motion where the wall panel provides it. The adapter wires to the opener's own wall-control terminals; CTF's surface is the local control surface that code defines — never the MyQ cloud.
- **Channel 2 — ratgdo Security+ 1.0 + dry contact (BUILDABLE, adapter-gated).** Same component: `Secplus1Door`, `DryContactDoor` (`dry_contact.cpp`; reed/limit-switch state). Corroborated by `mqtt-ratgdo` (`src/rolling_code.cpp`, `src/static_code.cpp`). **Security+ 3.0 NOT claimed — upstream states unsupported, no pooled code implements it.**
- **Channel 3 — OpenGarage controller (BUILDABLE, LAN).** `OpenGarage-Firmware`: door/vehicle state from ultrasonic distance (`OpenGarage.cpp read_distance()`, `main.cpp` door-status histogram logic), local web/JSON surface + relay actuation. The vendor-cloud path in that firmware's ecosystem is not used.
- **Cross-channel:** state read from the channel's own source; a command shows done only on the resulting state change; obstruction (where exposed) is surfaced and blocks an "applied" claim for close; own opener / own premises only. **No sub-GHz opener transmission is added** — RF stays on M105/M56 under existing scopes.
- **REFERENCE-ONLY:** MyQ cloud API, Genie Aladdin Connect cloud — no cloud path ships (their *detection* remains M54). **NOT CLAIMED:** Nexx / Tailwind / Meross-class controllers — no verified code-level local source pooled this pass.

## Docs-only / reference-only — named, NOT buildable (Confidence Rule)

| Item | Disposition | Code-ready? |
|---|---|---|
| Heatcraft intelliGen (BACnet/Modbus maps published, zero code) | DOCS-ONLY-FLAGGED (carried from M678/M679) | NO |
| KE2 Therm (no published map, no code) | DOCS-ONLY-FLAGGED (carried from M678/M679) | NO |
| Google Nest — SDM API | REFERENCE-ONLY (vendor cloud; no local API in open code) | NO — no cloud path ships |
| Ecobee vendor cloud API / Honeywell Lyric cloud API | REFERENCE-ONLY (cloud-only) | NO — local HAP channel is the buildable path |
| Radio Thermostat / CT50-class local HTTP | NOT POOLED this pass (attempted clone: repository does not exist) | NO — until a code-level source is pooled + verified |
| Chamberlain MyQ cloud / Genie Aladdin Connect cloud | REFERENCE-ONLY | NO — detection stays M54 |
| Nexx / Tailwind / Meross-class garage controllers | NOT CLAIMED (no verified local code pooled) | NO |
| Security+ 3.0 openers | NOT CLAIMED (upstream: unsupported; no pooled code) | NO |

## Thermostat + Garage — code-ready checklist (this fold-in)

Per item: disposition and whether a coding lane can start **without further decisions**. A code lane starts on this output immediately.

| Item | Disposition | Code-ready? |
|---|---|---|
| M680 HomeKit thermostat census (aiohomekit model, Apache-2.0, in pool) | DETECTION-ONLY | **YES** |
| M680 Venstar fingerprint via local API surface (venstar_colortouch, MIT, in pool) | DETECTION-ONLY | **YES** |
| M680 Zigbee thermostat via ZCL 0x0201 tell (zigpy, in pool; adapter-gated) | DETECTION-ONLY | **YES** |
| M680 BACnet/IP Who-Is census (bacnet-stack, in pool); MS/TP adapter-gated | DETECTION-ONLY | **YES** (IP) / adapter-gated (MS/TP) |
| M681 Venstar local REST control (setpoints/mode/fan) | **CONTROL** (own thermostat, LAN) | **YES** |
| M681 HomeKit HAP control incl. Ecobee (aiohomekit + ecobee-local, in pool; one-time pairing with on-device code) | **CONTROL** (own thermostat, LAN) | **YES** |
| M681 Zigbee ZCL thermostat writes (own network/key; adapter-gated) | **CONTROL** | **YES** |
| M681 BACnet WriteProperty (target read live from device first; IP = LAN, MS/TP adapter-gated) | **CONTROL** (own building systems) | **YES** |
| M682 ratgdo Security+ 2.0 control + state (wired opener adapter) | **CONTROL** (own opener) | **YES** — adapter-gated |
| M682 ratgdo Security+ 1.0 + dry-contact control + state | **CONTROL** (own opener) | **YES** — adapter-gated |
| M682 OpenGarage local control + state (own controller, LAN) | **CONTROL** | **YES** |
| All docs-only / reference-only / not-claimed items in the table above | — | NO — named so they are never silently built |

**Lane that can start now:** a thermostat/garage coding lane on M680's four grounded census classes, M681's four control channels, and M682's three control channels, with M54 as the existing garage detection layer. No further decision needed for the YES items. **CODE-READY: YES for both areas** (thermostat M680/M681, garage M682), per the dispositions above.
