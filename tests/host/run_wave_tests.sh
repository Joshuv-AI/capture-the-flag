#!/usr/bin/env bash
# Host tests for the parallel-wave orphan engines (beacon_response,
# evil_enterprise, companion_radio, lidar_map, wired_eth) — Konan lane,
# Dec 24, 2026. Mirrors the ASan/UBSan house pattern; OUT override for
# lane-parallel runs.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="${OUT:-/tmp}"
BIN="$OUT/wave_logic"
g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
    -I"$ROOT/src" -I"$ROOT/src/features" \
    "$HERE/wave_logic.cpp" \
    "$ROOT/src/features/red/beacon_response.cpp" \
    "$ROOT/src/features/red/evil_enterprise.cpp" \
    "$ROOT/src/features/red/companion_radio.cpp" \
    "$ROOT/src/features/red/lidar_map.cpp" \
    "$ROOT/src/features/red/wired_eth.cpp" \
    -o "$BIN"
"$BIN"
