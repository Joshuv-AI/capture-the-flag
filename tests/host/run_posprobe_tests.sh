#!/usr/bin/env bash
# Host tests: ATG (Veeder-Root TLS) + Banner Grabber + SIP (Konan lane).
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
OUT="${OUT:-/tmp}"
BIN="$OUT/posprobe_logic"
g++ -std=c++17 -g -O1 -fsanitize=address,undefined \
    -I"$ROOT/src" -I"$ROOT/src/features" \
    "$HERE/posprobe_logic.cpp" \
    "$ROOT/src/features/red/atg.cpp" \
    "$ROOT/src/features/red/banner.cpp" \
    -o "$BIN"
"$BIN"
