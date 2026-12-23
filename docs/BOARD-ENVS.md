# Board Envs — the ~10-board short list

Lane 7, Dec 23, 2026. SPEC-LOCKED board section: narrow support (~10
boards, most popular ESP boards + a couple of others), NOT Bruce's 60+.
Board #1 is the CYD ESP32-2432S028 (dev + main). The ESP32 desk Bitcoin
miner is OUT of the project (Joshua, Dec 23, 2026) and is not a target.

Features gate on the `BOARD_HAS_*` capability flags in
`include/boards/<board>.h`, never on board names. Selection chain:
`include/boards/board_config.h`, driven by the `BOARD_*` macro each
PlatformIO env defines in `platformio.ini`.

## The list

| # | Env | Board | Chip | Why it's on the list |
|---|-----|-------|------|----------------------|
| 1 | `cyd_2432s028` | Cheap Yellow Display ESP32-2432S028 | ESP32 | Board #1 — Joshua's dev + main board (spec-locked). |
| 2 | `esp32_devkit` | Generic ESP32 DevKit (esp32dev) | ESP32 | Konan default. Cheapest, most-owned classic ESP32; headless adapter/sensor node on breakout pins. |
| 3 | `m5stack_core2` | M5Stack Core2 | ESP32 | Konan default. Most popular classic-ESP32 unit in the Marauder/Bruce ecosystem; 320x240 capacitive touch, PSRAM, SD. |
| 4 | `m5stack_cores3` | M5Stack CoreS3 | ESP32-S3 | Task-named (S3 class). Current M5 flagship: native USB + PSRAM lift the classic limits, same Core form factor. |
| 5 | `m5stack_cardputer` | M5Stack Cardputer | ESP32-S3 | Task-named (Cardputer-class). The ecosystem's keyboard board (Bruce's flagship); text entry gates on `BOARD_HAS_KEYBOARD`. |
| 6 | `lilygo_t_display_s3` | LilyGO T-Display-S3 | ESP32-S3 | Konan default. Most popular cheap S3 display board — the low-cost route onto the S3 tier. |
| 7 | `waveshare_s3_touch_lcd_43` | Waveshare ESP32-S3-Touch-LCD-4.3 | ESP32-S3 | Konan default. The large-display S3 (800x480 capacitive touch): dashboard/spectrum/census surfaces get real room. |
| 8 | `esp32_s3_devkitc` | ESP32-S3-DevKitC-1 | ESP32-S3 | Konan default. Generic S3 devkit: adapter/module development (CC1101, PN532, LoRa, RX5808) with native USB, no panel in the way. |
| 9 | `esp32_c6_devkitc` | ESP32-C6-DevKitC-1 | ESP32-C6 | Task-named (802.15.4). Native Zigbee/Thread radio — ADAPTERS.md calls a C6 variant the strongest single board-path argument. |
| 10 | `esp32_c5_devkitc` | ESP32-C5-DevKitC-1 | ESP32-C5 | Task-named (dual-band). First dual-band (2.4+5 GHz) ESP32 + native 802.15.4; SPEC-LOCKED names it a candidate and parks 5 GHz detection on this list. |

## Compile gate — Dec 23, 2026

Command per env: `PLATFORMIO_CORE_DIR=~/.platformio pio run -e <env>`
(espressif32 platform 9.0.0).

| Env | Result | Notes |
|-----|--------|-------|
| `cyd_2432s028` | **SUCCESS** | Flash 69.8% / RAM 34.3% of the 3 MB huge_app partition at HEAD 7848878 (wave-final gate numbers — updated Dec 23, 2026; the earlier RAM 22.7% / Flash 40.2% figures were the pre-lane-merge scaffold build, per WAVE-FINAL-COVERAGE.md §6 disagreement #3). Board #1 builds exactly as before; this lane's CYD-header change only added capability flags it already satisfied (display=1, keyboard=0, 802.15.4=0). |
| `esp32_devkit` | config-only | Stops at `src/hal/lgfx_config.h:91` `#error "No LovyanGFX config for the selected board yet."` — headless; needs a no-display HAL path, not a panel config. |
| `m5stack_core2` | config-only | Same HAL gate. Owed: ILI9342C + FT6336 (I2C) LovyanGFX config. |
| `m5stack_cores3` | config-only | Same HAL gate. Owed: ILI9342C + FT6336 (I2C) LovyanGFX config. |
| `m5stack_cardputer` | config-only | Same HAL gate. Owed: ST7789 LovyanGFX config + a key-driven navigation path (no touch, UI shell is touch-first). |
| `lilygo_t_display_s3` | config-only | Same HAL gate. Owed: ST7789 (8-bit parallel) LovyanGFX config + a button-driven navigation path. |
| `waveshare_s3_touch_lcd_43` | config-only | Same HAL gate. Owed: RGB-panel timing + GT911 (I2C) LovyanGFX config. |
| `esp32_s3_devkitc` | config-only | Same HAL gate. Headless; needs a no-display HAL path. |
| `esp32_c6_devkitc` | config-only | Same HAL gate. Headless; needs a no-display HAL path. |
| `esp32_c5_devkitc` | config-only | Same HAL gate. Headless; needs a no-display HAL path. |

"Config-only" is the honest state, not a pass: the env, the `BOARD_*`
macro, the board header, and the full capability-flag contract are in
place, so capability-gated feature code can be written against these
boards today; the firmware image does not build until that board's HAL
config lands in `src/hal/lgfx_config.h`. No non-CYD env currently
compiles end-to-end, and the CYD build was not touched to force any
through. Per-board notes are also in each header's CONFIG-ONLY comment.

## Capability flags (the contract)

Every header defines the same set; features test these, never names:

`BOARD_HAS_DISPLAY`, `BOARD_HAS_TOUCH`, `BOARD_HAS_KEYBOARD`,
`BOARD_HAS_NATIVE_USB`, `BOARD_HAS_PSRAM`, `BOARD_HAS_5GHZ_WIFI`,
`BOARD_HAS_802154`, `BOARD_HAS_SD`, `BOARD_HAS_FPV_RX`, plus
`BOARD_DISPLAY_WIDTH/HEIGHT/ROTATION` and, where fitted, touch/FPV pin
defines. Notable gates this unlocks: BadUSB-class features on
`BOARD_HAS_NATIVE_USB` (S3/C6/C5 boards), 5 GHz detection only on
`esp32_c5_devkitc`, native Zigbee/Thread census on
`esp32_c6_devkitc` + `esp32_c5_devkitc`, keyboard text entry only on
`m5stack_cardputer`.
