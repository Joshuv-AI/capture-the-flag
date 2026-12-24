#!/usr/bin/env bash
# Host tests for the M682 Garage Door Control engine.
# LVGL-free by design: plain g++ with sanitizers, like run_blue_tests.sh.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TMPDIR:-/tmp}/ctf-garage-tests"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/garage_tests.cpp" \
    "$REPO/src/features/garage/garage_control.cpp" \
    -o "$OUT/test_garage"
"$OUT/test_garage"
