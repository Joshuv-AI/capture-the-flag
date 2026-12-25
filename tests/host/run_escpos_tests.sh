#!/usr/bin/env bash
# Host tests for the ESC/POS + PJL core (Konan lane, Dec 24, 2026).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="${OUT:-/tmp}"
BIN="$OUT/escpos_logic"
g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
    -I"$ROOT/src" -I"$ROOT/src/features" \
    "$HERE/escpos_logic.cpp" \
    "$ROOT/src/features/red/escpos.cpp" \
    -o "$BIN"
"$BIN"
