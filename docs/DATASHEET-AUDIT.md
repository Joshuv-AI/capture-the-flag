# Datasheet Audit — board #1 vs. the three datasheets (Dec 23, 2026)

**Scope:** everything the project assumes about board #1 (spec, docs,
code, adapter plans) checked against the primary sources in
`~/workspace/esp32-firmware-project/datasheets/`:

- **ESP32 Series Datasheet v5.3** (Espressif) — the SoC.
- **ESP32-S Specification V1** (Ai-Thinker) — the module (ESP32-WROOM-32
  class, ESP32-D0WDQ6).
- **DS-AJ001 Rev 1.0** (ShillehTek) — the ESP32-2432S028 board itself
  (V0.1 schematic basis; two-USB revision).

**Contention note:** `include/boards/cyd_2432s028.h`, `platformio.ini`,
`src/hal/lgfx_config.h`, and `docs/FPV-WATCH.md` were dirty in the
working tree with the display lane's uncommitted controller-selection
work while this audit ran. Fixes touching those files were applied to
the working tree only (composing with that lane's changes, nothing
overwritten) and are marked **working-tree** below — they must ride
with that lane's commit. All other fixes are committed by this lane.

## Per-item results

| # | Item | What docs/code assumed | What the datasheet says | Verdict |
|---|---|---|---|---|
| 1 | Display controller default, board #1 | `BOARD_DISPLAY_CONTROLLER` defaulted to ILI9341 | Joshua's unit is the two-USB revision; box label "7789" = **ST7789** (DS-AJ001 Features, §5.2). ILI9341 is the *original* single-USB revision | **FIXED (working-tree)** — default flipped to ST7789; ILI9341 stays selectable; header comment + `platformio.ini` + `lgfx_config.h` comments updated to match. Bench checklist wording updated (see #2) |
| 2 | Bench first-flash flow | Checklist assumed an ILI9341-default build: flash, check colours, rebuild with ST7789 flag if inverted | With the default now ST7789 the flow inverts; the `firmware.bin` shipped in `bench/` was built from efb42b2, *before* the flip (ILI9341 default) | **FIXED** — `bench/BENCH-CHECKLIST.md` (outside the repo) rewritten: ST7789-first flow, ILI9341 rebuild path, and a ⚠ warning that the folder's `firmware.bin` is stale and must be rebuilt before first flash |
| 3 | Module identity & memory | WROOM-32 class, D0WDQ6, 520 KB SRAM, 4 MB flash, no PSRAM | SoC DS: 520 KB SRAM, 448 KB ROM, 16 KB RTC SRAM. Module DS: 520 KB SRAM, flash default 32 Mbit (4 MB). CYD header flags `BOARD_HAS_PSRAM 0` | ✅ already correct |
| 4 | Radio envelope | 2.4 GHz Wi-Fi b/g/n only, BT 4.2 BR/EDR + BLE, no 5 GHz | SoC DS + module DS: exactly that. SPEC-LOCKED's hardware-truth line states it verbatim; every 5 GHz / PSRAM / capacitive-touch / BadUSB reference in the matrix and board headers is gated to boards that have them (C5 / S3 / M5) | ✅ already correct |
| 5 | Touch wiring | GPIO 25/32/39/33/36 (CLK/MOSI/MISO/CS/IRQ) in the board header | DS-AJ001 §5.3: DCLK 25, DIN 32, DOUT 39, CS 33, PENIRQ 36 | ✅ already correct |
| 6 | Touch IRQ pull-up | No code sets `INPUT_PULLUP` on GPIO36 (grep clean) | GPIO34–39 have **no internal** pull-ups/downs (SoC DS via DS-AJ001 §2.3) — but the board fits an **external** 10 kΩ pull-up (R3) on PENIRQ (DS-AJ001 §5.1), so the line is sound as wired | ✅ already correct (and now documented in ADAPTERS.md so nobody "fixes" it) |
| 7 | Display bus + backlight | lgfx_config: SCK 14, MOSI 13, MISO 12, DC 2, CS 15, RST −1; backlight PWM on GPIO21 | DS-AJ001 §5.1/§5.2: identical; panel reset is the EN net (RST −1 correct); GPIO21 is the backlight MOSFET gate (10 kΩ pull-down) — brought out on P3 pin 1 but **not free** | ✅ already correct |
| 8 | Adapter pin budget | Feature specs and ADAPTERS.md spoke of adapters by interface (SPI/I2C/UART) with no consolidated pin map; only CC1101 and RX5808 had concrete pins | Free/expansion lines are **only** GPIO22, GPIO27 (external 10 kΩ pull-up, R18), GPIO35 (input-only, no pull), plus shared GPIO17 (LED line). GPIO21 is backlight, not free (DS-AJ001 §5.1, P3 table) | **FIXED in f9bd901** — final verified pin map recorded in `docs/ADAPTERS.md`: onboard owners, the full budget, and per-adapter verdicts. Headline: **board #1 fits ONE bus adapter at a time** — every SPI fit wants the same 22/27/35, and the CC1101's tied-low CSn means it owns those lines outright while fitted |
| 9 | CC1101 wiring (built) | 22=SCLK, 27=SI, 35=SO, CSn tied GND, GDO unwired/RSSI polled (`subghz_scan.cpp`, SCAN-CORE.md) | All three lines are in the verified free list; SO on input-only GPIO35 is the correct direction; polling replaces the interrupt no free input could spare | ✅ already correct |
| 10 | RX5808 wiring (built) | 27=DATA, 22=CLK, 17=LE, 35=RSSI (header + FPV-WATCH.md) | 22/27/35 verified free; GPIO35 is ADC1_CH7 (DS-AJ001 §5.1) — right pin for analog RSSI. GPIO17 is an RGB LED line, so LE is a shared-line tap, exactly as FPV-WATCH.md's (uncommitted) wiring section records | ✅ already correct — with the collision consequence now in ADAPTERS.md: RX5808 and CC1101 are **mutually exclusive fits** (same 22/27/35) |
| 11 | LoRa adapter plan | ADAPTERS.md listed SX1276/SX1262 as a plain SPI adapter | A full LoRa wiring (SPI + CS + RST + DIO0 interrupt) **does not exist** in the board #1 budget: no output remains for CS and no input for DIO0 once 22/27/35 carry SPI | **FIXED in f9bd901** — ADAPTERS.md records the only honest form: sole SPI fit, CS on shared GPIO17, RST tied to EN/power-on, DIO0 polled (the CC1101 pattern) |
| 12 | PN532 / GPS / CAN / W5500 / IR / Geiger / ESM pin plans | Interface named, pins unassigned | Budgeted in the new ADAPTERS.md map: PN532 in I2C mode (22/27, IRQ 35, no RST line); Si4732 shares that I2C bus legitimately; GPS / PMS5003 / CAN contend for the 22/27 UART pool (or P5 UART0, shared with the CH340C); W5500 is SPI-class with CS on GPIO17; Geiger pulse input is GPIO35's third claimant and needs a push-pull/externally-pulled source; **ESM daughterboard interface pins are unassigned in its spec — nothing is reserved** | **FIXED in f9bd901** (ESM flagged as unbudgeted, not silently assumed) |
| 13 | Partitions vs. real flash | `huge_app.csv` (~3 MB single app) on the CYD env | Real flash is 4 MB; the build's own numbers (1,287,455 / 3,145,728 B) match huge_app on 4 MB exactly | ✅ already correct |
| 14 | Firmware OTA | CURATED-FEATURES #10 inherits SquachMesh's "UPDATE SQUAD fleet-propagated OTA"; matrix M179 carries firmware update as a platform feature | huge_app is a **single-app** layout — there is no ota_0/ota_1 slot pair, so on-device firmware OTA cannot run on board #1 as partitioned. (Definition/data-pack updates are files, not firmware — unaffected) | ⚠ **needs Joshua's decision** — see Decisions |
| 15 | Grid-Down / Sentry power claims | GRID-DOWN.md made no numeric power or runtime claims; Sentry described as duty-cycled | SoC DS Table 4-2: modem-sleep (dual-core 240 MHz) 30–68 mA; light-sleep 0.8 mA; deep-sleep (RTC timer + memory) 10 µA. Module DS: deep-sleep min 6.5 µA, supply must deliver >500 mA. DS-AJ001: board draw ~115 mA typ (original-revision figure, conditions unstated). ULP cannot run the radio — the locked duty-cycle correction is datasheet-consistent | **FIXED in f9bd901** — GRID-DOWN.md gained a Power budget section with these numbers **plus the board-level caveat**: µA figures are module-only; the assembled board (CH340C, regulator, leakage) sleeps far higher and is unmeasured, so no runtime-hours claim is valid until the bench measures real board sleep current |
| 16 | RF / scan thresholds | Locate & Spectrum RSSI bands at −50/−70/−85 dBm; test-case floors to −90 dBm; CC1101 carrier threshold −95 dBm | BLE sensitivity −94 dBm typ (SoC DS Table 5-11); Wi-Fi DSSS 1 Mbps −98 dBm typ, CCK −90, OFDM 6 Mbps −93 (module DS). All UI bands sit above the real floors — nothing promises reception the radio can't deliver. The −95 dBm figure is CC1101-domain, not an ESP32 claim. Wi-Fi TX: PA 15.5–21.5 dBm (module DS); no code sets TX power | ✅ already correct |
| 17 | Alert outputs (Lane 2) | `alert_io` decision layer claims no GPIO; LED/speaker/light-sensor are onboard, bound by the platform HAL | DS-AJ001 §5.1 confirms all three onboard: RGB LED on GPIO4/16/17, speaker amp from GPIO26 (DAC2), light sensor on GPIO34 | ✅ already correct |
| 18 | ST7789 inversion polarity | The display lane's lgfx ST7789 branch sets `cfg.invert = true` ("panel needs inversion on") | DS-AJ001 §5.2 cites the published community settings for **this revision** (CYD2USB User_Setup.h) as `TFT_INVERSION_OFF`. The two sources disagree; no datasheet settles panel inversion — only the physical panel does | ⚠ **needs bench verification** (not a code change by this lane — the file is the display lane's): the bench checklist's colour check (line 3) already captures it. If colours are inverted on the ST7789 build, flip `cfg.invert`, **not** the controller flag |
| 19 | RGB LED colour of GPIO17 | Project ground truth + FPV-WATCH.md call GPIO17 the **green** channel | DS-AJ001 §5.1 attributes green to GPIO16 and blue to GPIO17, noting the colour names "come from the community board files; the schematic does not label the LED colours" | ⚠ **needs bench verification** — immaterial to the FPV plan (GPIO17 is an LED line either way and LE sharing is unchanged); matters only when the HAL binds alert colours by pin. Bench: light each channel, record which is which. No code binds LED colours by pin today |
| 20 | Display SPI clock | lgfx bus at 55 MHz write | DS-AJ001 cites a 24 MHz pixel clock in one community library config — a library setting, "not a rating." LovyanGFX practice on this panel family is 40–55 MHz | ✅ no conflict — bench lines 3–4 (artefacts, lag) cover it if the physical panel disagrees |

## Decisions needed from Joshua

1. **Firmware OTA vs. partitions (item 14).** Board #1's `huge_app`
   layout has no OTA slots. Options: (a) switch board #1 to a dual-OTA
   layout (~1.5 MB × 2) — today's firmware is 1.29 MB, leaving almost
   no growth room for the 624-feature union; (b) keep huge_app and
   scope firmware updates on board #1 to USB/serial, with OTA only on
   larger-flash boards; (c) defer — keep huge_app now, revisit when
   the firmware-update feature is actually built. Data-pack Definition
   Updates work under every option.
2. **Bench verifications owed** (not decisions, but only the physical
   board settles them): ST7789 inversion polarity (item 18), RGB LED
   channel colours (item 19), RX5808 RSSI/divider bench items already
   owed in FPV-WATCH.md, and board-level sleep current for any
   Sentry/Grid-Down runtime claim (item 15).

## Counts

- ✅ Already correct: **11** (items 3, 4, 5, 6, 7, 9, 10, 13, 16, 17, 20)
- 🔧 Fixed: **6** (items 1, 2, 8, 11, 12, 15) — commits `f9bd901`
  (ADAPTERS.md pin map, GRID-DOWN.md power budget) plus working-tree
  edits to the display lane's files for item 1 and the bench checklist
  edit for item 2 (bench/ is outside the repo)
- ⚠ Needs Joshua's decision / bench: **3** (items 14, 18, 19)

## Decision resolution — item 1 (OTA vs partitions), Joshua, Dec 23, 2026
Measured at HEAD 7848878: current firmware 2,195,847 bytes (the 1.29 MB figure was the pre-build-out scaffold). Dual-OTA does not fit this 4 MB board at current size: the decided 1.5 MB slots overflow by 622,983 B; even the largest possible dual layout (2,064,384 B slots, sacrificing spiffs + coredump) overflows by 131,463 B. Joshua first chose dual-OTA (Dec 23, ~3:33 PM ET), then, given these numbers, settled it the other way (~3:45 PM ET): **board #1 keeps the single-app huge_app layout; firmware updates are plug-in (USB/serial) only on board #1.** Firmware OTA (M179) is deferred to larger-flash board variants (8–16 MB short-list boards, where dual-OTA is roomy). Data-pack Definition Updates are unaffected. Revisit trigger: a ≥8 MB flash board becomes a primary target, or firmware trims ~28%+.

## Supersession note — GPIO17 / CN1 decisions (Joshua, Dec 23, 2026, ~3:29 PM ET; applied in commits 6d6744b + 7848878)

This note supersedes the pre-decision GPIO17 state described in the
decision list and per-item results above (notably items 10, 11, and
12, which recorded RX5808 LE, LoRa CS, and W5500 CS as borrowing the
shared GPIO17 LED line). The audit history above is left as written,
as a record; the live decisions are:

- **GPIO17 is RESERVED for the RGB LED** — it is not available to any
  adapter, in any plan, reduced form included.
- **CN1 is the standard primary adapter port** (GND, GPIO22, GPIO27,
  3V3); **P3 is the companion port** (its unique line is GPIO35,
  input-only, for analog / interrupt / status duties; P3 carries no
  power pin and no adapter standardises on P3 alone).
- Consequences: **LoRa and W5500 Ethernet do not fit board #1** —
  both are board-variant adapters for boards with a real driven CS
  output (no legal CS line remains on board #1). **FPV RX5808 uses
  an adapter-derived LE** (derived on the adapter from CLK by an
  idle-detect circuit), not a GPIO17 LE tap.
- Live record: the pin map in `docs/ADAPTERS.md` ("Board #1 pin map")
  is the current authority for these decisions.

The "Decision resolution — item 1 (OTA)" section above is unaffected
by this note; this note covers only the GPIO17 / CN1 items.
