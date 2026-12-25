# FLASH EDITIONS — the 3 flash-ready builds (Konan lane, Dec 24, 2026, ~5:45 PM ET)

Joshua's order: THREE flash-ready editions. #1 = HIS board (priority),
the other two = the most popular bigger ESP-class boards that support
AI Brain + the features his CYD can't carry. Editions are PER-FLASH
profiles layered on the capability-flag contract (features gate on
`BOARD_HAS_*`, never names — the contract already exists in
include/boards/*).

## The three editions

| Edition | Boards (env) | Include | Excludes | Status toward flash-ready |
|---|---|---|---|---|
| **CORE** *(priority — Joshua's)* | `cyd_2432s028` (+ `esp32_devkit` headless sibling) | Full Blue + Red wireless suite (WiFi/BLE/RF/IR/NFC attacks), capture (PCAP+HCCAPX), LAN+censuses, dashboard, capture lane, tools | AI Brain runtime (no PSRAM — grayed truthful), 5 GHz/15.4 census, keyboard-gated text tools | COMPILES TODAY at 69.8% flash (verified gate Dec 23); this lane's +tiles already added and smoke-green; READY pending bench session |
| **PLUS** | `m5stack_cores3`, `lilygo_t_display_s3`, `waveshare_s3_touch_lcd_43` | Everything in CORE **plus AI Brain bundled** (llama.cpp runner + orb + mic matrix + fit advisor), native-USB BadUSB class, dashboards at hi-res | 5 GHz/15.4 census (not these chips) | The S3 trio: envs + headers + capability contract done; COMPILE owes each board's LovyanGFX HAL config (honest per BOARD-ENVS) — this edition's lane task |
| **MAX** | `m5stack_core2` (classic-ESP32 flagship) + heads: `esp32_c6_devkitc`, `esp32_c5_devkitc` | Everything in PLUS-minus-AI (Core2 has PSRAM but ESP32 dual-core Weak for llama — AI = companion-route honest) **plus** C6 802.15.4 census (Zigbee/Thread) **and** C5 dual-band 5 GHz detection — features no other edition has | AI-local on C5/C6 heads (headless, no display anyway) | Same HAL-owes as PLUS; C6/C5 heads stay headless adapters |

## Edition mechanics (no fork sprawl)

ONE codebase. Edition selection = which envs you flash + the flag
contract deciding features. A builder picking "Plus" just flashes the
CoreS3 env. No separate branches, no #ifdef sprawl beyond the existing
capability flags; a 4th edition is a doc row, not new code paths.

## Road to flash-ready (honest)

1. CORE: bench session (18-line checklist + 66 FT cases) — needs
   Joshua + physical CYD. NOTHING else gates it.
2. PLUS/MAX: per-board HAL configs (ILI9342C, ST7789-parallel, RGB
   panel, GT911) are the single real gap — each ~a focused session
   (upstream configs exist in LovyanGFX examples to adapt); then the
   same bench pattern per physical board.
3. AI-inclusive PLUS builds additionally carry the bench-gated
   llama.cpp vendor step (AIBRAIN-RUNTIME-PORT.md plan).

## PLUS/MAX per-board spec verification (extreme-checking pass, Dec 24)

| Board | HAL route | Display evidence | Touch evidence | Power | Status |
|---|---|---|---|---|---|
| CoreS3 | M5GFX (MIT) - factory AXP2101/FT6336/AW9523 sequences | ILI9342C 320x240 | FT6336 via M5GFX | AXP2101 by M5GFX | CONFIG-WRITTEN; compile+bench owed |
| Core2 | M5GFX | ILI9342C 320x240 | FT6336 via M5GFX | IP5306 by M5GFX | CONFIG-WRITTEN; compile+bench owed |
| T-Display-S3 | hand config from LilyGO factory pin_config.h (cloned, byte-checked) | ST7789 i80-8bit 320x170 pins 39-48/8/9/7/6/5 BL 38 | CST816 I2C 17/18 int 16 rst 21 (FLAG FIXED: was wrongly 0) | power_on pin 15 | CONFIG-WRITTEN; compile+bench owed |
| Waveshare 4.3 RGB | ST7262 RGB + GT911 - PENDING authoritative pin table (vendor fetch blocked this session; Bruce sparse clone in flight). 800x480 RGB565 needs full-frame PSRAM double-buffer (~750KB x2) - LVGL buffer sizing follows Panel_RGB contract |  | GT911 I2C | backlight PWM | IN PROGRESS - explicit TODO, never guessed |

Wrong-flag caught and fixed in this audit: T-Display-S3 BOARD_HAS_TOUCH
was 0 although the factory demo ships CapacitiveTouch (CST816) - flags
get audited against vendor demos, not memory.