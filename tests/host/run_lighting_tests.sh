#!/usr/bin/env bash
# Host tests for M675 Lighting Census + M677 Lighting Control engines.
# LVGL-free by design: plain g++ with sanitizers, like run_blue_tests.sh.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TMPDIR:-/tmp}/ctf-lighting-tests"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/lighting_tests.cpp" \
    "$REPO/src/features/lighting/lighting_census.cpp" \
    "$REPO/src/features/lighting/lighting_control.cpp" \
    -o "$OUT/test_lighting"
"$OUT/test_lighting"
