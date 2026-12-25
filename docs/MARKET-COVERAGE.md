# MARKET-COVERAGE MAP — POS/forecourt/ESL/PBX (Konan lane, Dec 24, 2026)

Goal (Joshua): focus on the MAJORITY of each vertical's deployed
infrastructure — ideally >50% of X interactable. This file pins the
vendor shares per vertical and grades our reach against each. Shares
are approximate industry figures stated as such; interactions live or
die by protocol grounding, cited per row.

## Vertical A — Receipt/printers (DONE, >90% plane)
- Raw 9100 + ESC/POS is the industry default (Epson standard;
  Star/SII compat); kitchen/receipt/hospitality overwhelmingly rides
  it. COVERED: escpos core (receipt/cut/kick/pole/PJL-file legs).
- Residual minority: some IPP/LPD fleets — ban-engine already probes
  631/515; PJL covers HP-class lasers. Market coverage: >90%.

## Vertical B — Fuel/forecourt (highest value, staged)
- ATG consoles: Veeder-Root dominates US tank gauging (roughly half
  or more of the installed base). COVERED TODAY: atg core speaks the
  documented TLS grammar incl. config legs (M686).
- Dispensers: North American pump market ≈ Gilbarco + Wayne combined
  (~80%+). Grounding status: dispenser control protocols are
  vendor-proprietary (Gilbarco/Wayne interfaces; Europe leans IFSF).
  NOT yet coded — needs the grounding pass (captures/manuals).
  TARGET NAMED: dispenser leg for Gilbarco/Wayne = the >80% play.
- Forecourt controller middlemen: IFSF-standardized portions in EU;
  US installs mostly vendor-stacks. Ledger A2 tracks.

## Vertical C — Registers/POS systems
- US/back-office mix roughly: Toast, Square, Clover (Fiserv), NCR
  Aloha, Oracle Micros, Lightspeed hold the large share; top 4-5
  vendors clear 50% of new SME installs (approx).
- Interaction surfaces by vendor:
  - ALL of them, practically, print via 9100/ESC/POS -> our printer
    plane already reaches >50% of register INSTALLATIONS through
    their printers (hardware plane). DONE.
  - Clover (Fiserv): developer-documented ADB-over-TCP history on
    station hardware; ADB wire format public (CNXN handshake).
    CODING NOW: adb probe + parser in banner core (grounded wire
    fmt). Reach: Clover = major SME share.
  - Toast/Square/Micros: console/cloud APIs exist but key/token
    gated or cloud-mediated - keep on the ledger (B3), not fakeable
    on-LAN today. Square LAN telemetry already in M674 census.

## Vertical D — ESL / shelf price labels
- Vendor shares approx: Pricer + SoluM + Hanshow ≈ 75-80% of the
  market between them (SES-imagotage rest).
- PHY reach: SoluM = BLE-based (our BLE backend), Hanshow = 2.4G
  proprietary + BLE variants, Pricer = IR-optical (our IR TX/RX!)
  — hardware reach exists for ~all majors; WRITE formats need
  capture grounding (Confidence Rule). Detection-only classifiers
  ship with the pack pipe (company-id/adv-name packs) so the
  community grounds vendors over time.
- Pricing-write activation plan: one captured session per vendor
  converts to codec work (~1 day each per current evidence).

## Vertical E — Phones/PBX (DONE, SIP = the standard)
- SIP is effectively universal for VOIP control (>90% of PBX war);
  Asterisk/FreePBX dominate the self-hosted majority. COVERED:
  sip sub-engine (OPTIONS, realm PBX ID, extension enumeration).

## Scorecard (interactable share today)
| Vertical | Interactable now | Why |
|---|---|---|
| Printers | >90% | 9100/ESC/POS + PJL (built) |
| Fuel ATG | ~half+ of consoles | Veeder-Root TLS grammar (built) |
| Fuel dispensers | 0% -> target 80% | grounding pass owed (named) |
| POS hw plane | >50% | printers+docks via ESC/POS; Clover ADB now |
| POS console apps | minor | token/cloud gated; ledger B3 |
| ESL | detection broad; write 0% | captures owed per vendor |
| PBX | >90% | SIP/Asterisk (built) |

## Next actions to raise the floor
1. ADB leg (today, below).
2. ESL: ground ONE vendor first (SoluM BLE — reversed academically;
   fetch captures) -> codec.
3. Dispensers: acquire Wayne/Gilbarco interface docs or captures
   (ledger A2 fetch queue) -> dispenser leg.
4. POS consoles: Toast partner-API sandbox study (public docs) for
   the compliant plane; token strategy = BYO-account like packs.
