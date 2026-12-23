# Provenance Ledger

Every module in this firmware that derives from an upstream open-source
project is recorded here: what it came from, under what license, and whether
the code was merged (reused under its license) or reimplemented clean
(behavior studied, code written from scratch). No module ships without a row.

Rules (see CONTRIBUTING.md):
- MERGE is allowed only for projects with an open license compatible with
  this project's AGPL-3.0 distribution.
- REIMPLEMENT is the only option for proprietary or license-unverified
  sources — they are inspiration only, and their code is never copied,
  adapted, or paraphrased into this tree.
- Rows are added in the same commit that introduces the module.

| Module | Source project | License | Merge / Reimplement | Notes |
|---|---|---|---|---|
| _(scaffold)_ UI shell, scan core, HAL | Original work, this repo | AGPL-3.0 | — | v0.1 skeleton; no upstream code yet |
| ATM Malware Wall (data pack + UI) | Global ATM Malware Wall, cybercrime-tracker.net (public listing) | Public defensive-research data | Reimplement (data curation) | Family names/dates from the public wall; summaries are original text. Indicators only — no samples, no upstream code. |
| BLE scan producer (`src/features/scan/ble_scan.cpp`) | ESP32Marauder (justcallmekoko), Bluetooth Sniffer M135 + iBeacon M139 | MIT | Merge (port) | Scan model ported (passive scan, per-advert callback, drain list); adapted to this tree's ScanResult queue + Arduino core 3.x BLE API. |
| BLE classified detection + fingerprint pack (`src/features/scan/fingerprints.cpp`) | GhostESP Revival bledetect M298; OUI-Spy Unified Blue M562/M108 (Axon/Flock signature data); Bluetooth SIG assigned numbers | GPL-3.0 (GhostESP) / MIT (OUI-Spy, Marauder) | Merge (data + model) | Six signature classes per M562; Axon set (CID 0x034D, UUIDs 0xFC81/0xFE6B/0xFE6C, OUI 00:25:DF) and Flock CID 0x09C8 from OUI-Spy's published signature lists; lock/door brand names from this repo's DOOR-SIGNATURES.md curation. Confidence/threshold grading is original (Lane 1). |
| Sub-GHz band classifier (`src/features/scan/subghz_bands.cpp`) | Original work, this repo | AGPL-3.0 | — | Band-level classification only; CC1101 register recipe in subghz_scan.cpp is the datasheet-standard RX setup, bench-owed. |
