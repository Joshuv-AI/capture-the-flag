#!/usr/bin/env bash
# Host tests for the Red Wi-Fi Attacks pure logic (Konan lane, Dec 24,
# 2026). Mirrors run_ble_tests.sh shape: ASan/UBSan, OUT dir override
# for lane-parallel runs (OUT=/some/dir ./run_wifi_tests.sh).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="${OUT:-/tmp}"
BIN="$OUT/wifi_attacks_logic"
g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
    -I"$ROOT/src" -I"$ROOT/src/features" \
    "$HERE/wifi_attacks_logic.cpp" \
    "$ROOT/src/features/red/wifi_attacks.cpp" \
    -o "$BIN"
"$BIN"
