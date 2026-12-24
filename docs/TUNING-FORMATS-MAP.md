# Tuning uploads — feature → accepted-formats map

Joshua, Dec 24, 2026 (4:44 AM ET refinement): upload formats are
designed around what this community actually uses, surveyed from the
pooled ecosystems — not around what is convenient to implement. The
user drops the file from their Flipper / Marauder / Bruce workflow and
it just works. Anything that cannot be honored with code-level
confidence is named as such below — never silently accept-and-mangle.

Implemented by `src/features/dashboard/dash_tuning.{h,cpp}` (the
capability catalog) and the `/api/asset/*` routes in `dash_api.cpp`.
This map and the catalog are the same data in two forms; the catalog
is authoritative at runtime.

## Survey basis (what was actually checked)

- **Flipper Zero firmware — POOLED and read:**
  `sources/flipperzero-firmware/documentation/file_formats/` contains
  the format specs for SubGhz (`.sub`), Infrared (`.ir`), LF RFID
  (`.rfid`), NFC (`.nfc`), iButton (`.ibtn`), and BadUSB
  (`BadUsbScriptFormat.md`). All native Flipper files use the Flipper
  File Format: text header lines including `Filetype: ...`. Sample
  files verified in-tree (unit-test `.sub`/`.nfc`, bundled `.ir`
  assets). BadUSB scripts are plain `.txt` in extended DuckyScript —
  "no compilation is required", `\n` or `\r\n`.
- **Bruce — MERGE-listed, engine seam IN REPO:** `tools_scripts.h`
  (M246) records the decision: the one on-device scripting runtime is
  Bruce's JavaScript interpreter; script files are `.js` with
  `// @name` / `// @version` / `// @author` header tags. The Bruce
  source tree is **not** vendored in `sources/` and the JS engine is
  not vendored either — the seam reports `kRuntimeNotInstalled`
  honestly until it lands.
- **ESP32 Marauder — MERGE-listed, source NOT pooled:**
  `MERGE-POOL.md` lists justcallmekoko/ESP32Marauder (MIT, MERGE), but
  no Marauder tree exists under `sources/` (checked Dec 24, 2026).
  Marauder's community file habit is plain-text lists on SD (SSID
  lists, wordlists) — accepted here as load-as-data `.txt` only, which
  needs no Marauder code to honor. Anything beyond plain-text lists is
  NOT claimed until the tree is pooled and read.

## The map

| Feature | Format | Action on device | Size cap | Notes |
|---|---|---|---|---|
| subghz | `.sub` | load as data | 256 KiB | Flipper File Format; parsed by the Sub-GHz stack, ready to replay (replay itself is adapter-gated on the CC1101 path, per the platform adapter rule) |
| infrared | `.ir` | load as data | 256 KiB | Flipper IR library file; signals load into the IR database. Community universal-remote `.ir` libraries drop in unchanged |
| nfc | `.nfc` | load as data | 64 KiB | Parsed and shown. **Emulation is NOT honored yet** — no NFC emulation path has landed; the file is data, not a deployable credential |
| lfrfid | `.rfid` | load as data | 16 KiB | Flipper LF key file; parsed by the LF stack |
| ibutton | `.ibtn` | load as data | 16 KiB | Flipper iButton key file; parsed by the 1-Wire stack |
| badusb | `.txt` | deploy | 64 KiB | DuckyScript payload text in the Flipper BadUSB format (pooled spec); deploys over USB HID when the feature runs it |
| scripts | `.js` | run | 128 KiB | M246 engine (Bruce JS), scoped to the feature's own actions. Engine not vendored yet: upload/store/list all work; run reports "not installed" plainly until the engine lands |
| wifi | `.txt` | load as data | 256 KiB | One entry per line — SSID lists / wordlists in the Marauder community habit; loaded as data, no conversion |
| sentry | — | no uploads | — | Definition packs arrive through the pack flow, not user files. Panel shows the reason, no drop zone |
| wardrive | — | no uploads | — | Wardrive writes logs; it does not take user files. Panel shows the reason, no drop zone |

## Rules the map is built under

- **Native formats first-class.** Every format above is accepted in
  its native form; the dashboard performs **no conversion** on any of
  them — bytes pass through unchanged and are stored verified
  (SHA-256 read-back via `verified_write`).
- **Validation matches the format's real shape.** Flipper File Format
  files must carry the `Filetype:` header line; `.txt` must be plain
  text; `.js` must pass the syntax check. A file that fails is
  rejected with a plain reason and nothing is stored or listed.
- **Not honored = said out loud.** NFC emulation (above), Marauder
  formats beyond plain-text lists, and M629-style payload scripting
  (cut under the Confidence Rule — user `.js` on the M246 seam is a
  different feature and does not revive it) are the current honest
  gaps. Each gets a row here the day it can be honored for real.
