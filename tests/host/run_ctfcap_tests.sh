#!/usr/bin/env bash
# Capture-lane tests (Konan lane, Dec 24, 2026).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="${OUT:-/tmp}"
BIN="$OUT/ctfcap_tests"
g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
    -I"$ROOT/src" -I"$ROOT/src/features" \
    "$HERE/ctfcap_tests.cpp" \
    "$ROOT/src/features/red/ctfcap.cpp" \
    "$ROOT/src/features/red/atg.cpp" \
    -o "$BIN"
"$BIN"
