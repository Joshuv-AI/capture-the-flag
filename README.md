# Capture The Flag (working title)

Open-source ESP32 security firmware: Blue Team defense and Red Team tools in
one handheld device, built by merging the best implementations from the
existing open-source firmware ecosystem — and adding the things none of them
have.

> **Status: built — host/sim verified, bench verification owed.**
> As of Dec 24, 2026 the full feature union is implemented in-tree:
> 682 parity-matrix rows (M1–M682), each with exactly one navigation
> home; 155 registered device screens; a web dashboard with tuning
> profiles, script upload and paired-agent control; the always-on
> Sentry layer; and signed logging/exports. The firmware builds with
> PlatformIO (board #1, CYD 2432S028: RAM 35.3% / Flash 75.2% at the
> Dec 24, 2026 final gate) and the full host test suites plus the
> LVGL UI simulation pass green (see `docs/FEATURE-COMPLETENESS.md`
> and `docs/COMPLETION-2026-12-23.md` for the per-row accounting).
> What is NOT yet proven: physical-hardware (bench) behavior — real
> touch/radio/SD behavior on the board — and the items the docs name
> as planned, gated, reference-only or bench-owed; those are labeled
> as such wherever a user can meet them, never presented as working.
> The working title is also not final — "CTF" is the name of the
> whole genre, and a distinct project handle is still to be chosen.

## Why this exists

The ESP32 security scene has excellent firmwares (Bruce, ESP32 Marauder,
SquachWatch, GhostESP, Evil-M5Project, ESP32-DIV, and more) with deep,
clunky, engineer-first interfaces, and no shared ground between them: each
has features the others lack, and migrating means losing some. This project
merges them — best implementation wins, per feature, with license provenance
tracked per module — and aims the result at the gaps none of them fill.

## The parity commitment

Anyone migrating from any merged firmware should lose **zero features**.
The target is the full feature union of the merge pool, accounted for by
name in a comparison matrix. The only exception is hardware: a feature that
needs a module a board doesn't have (sub-GHz without a CC1101, RFID without
a PN532, 5 GHz on a 2.4 GHz radio) ships on every board that can run it, and
the board-support matrix says so openly.

## What's different

- **Blue Team / Red Team home.** Boot lands on two choices: Blue (defense)
  on top, Red (offense) below. One tap to what you're doing.
- **Baseline Learning — "Know Your Normal."** The device learns a place's
  normal RF environment, then reports what *changed* instead of dumping raw
  device lists.
- **Detection done properly.** Live streaming feed, tap-a-device detail
  views, fingerprint definitions updated like antivirus signatures, signed
  tamper-evident logs with plain-language reports.
- **Originals the incumbents don't ship:** CSI room sensing, duty-cycled
  Sentry Mode with watchlist/follower detection, Locate Mode, guided
  scenario sweeps (Hotel, New Home, Car Check), attack-against-you
  detection, and — for Red — Overwatch Mode and hold-to-confirm execution.
- **An interface that isn't a menu tree.** LVGL touchscreen UI built to
  named craft rules (streaming results, honest progress, reserved-space
  layout, no white-flash transitions). See docs/UI-REEL-NOTES.md.

Full spec: [docs/SPEC-LOCKED.md](docs/SPEC-LOCKED.md) ·
Curated feature set: [docs/CURATED-FEATURES.md](docs/CURATED-FEATURES.md) ·
Merge pool: [docs/MERGE-POOL.md](docs/MERGE-POOL.md)

## Boards

Deliberately narrow support (~10 boards, final list in progress) instead of
every board ever made. Board #1, and the current build target:

- **Cheap Yellow Display (ESP32-2432S028)** — classic ESP32, 240×320 touch.

## Building

Requires [PlatformIO](https://platformio.org/).

```sh
pio run -e cyd_2432s028        # build
pio run -e cyd_2432s028 -t upload   # flash over USB serial
```

## Contributing

The merge method, license-provenance rules, and code rules are in
[CONTRIBUTING.md](CONTRIBUTING.md). Module-by-module provenance is tracked
in [docs/PROVENANCE.md](docs/PROVENANCE.md).

## License

AGPL-3.0 — see [LICENSE](LICENSE). Open source is this project's ideology,
not just its license. Upstream modules keep their own licenses and are
credited in the provenance ledger; proprietary projects in the wider scene
were used as feature inspiration only, and none of their code is included.
