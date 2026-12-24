#!/usr/bin/env bash
# Host tests for Lane 2 (Blue) pure-logic engines. No LVGL, no
# Arduino: the engines are LVGL-free by design, so this is a plain
# g++ build with sanitizers.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TMPDIR:-/tmp}/ctf-blue-tests"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" -I"$REPO/tests/host/sim" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/test_blue.cpp" \
    "$REPO/src/core/baseline.cpp" \
    "$REPO/src/core/feed_format.cpp" \
    "$REPO/src/features/led/led_service.cpp" \
    $(ls "$REPO"/src/features/blue/*.cpp | grep -v blue_module | grep -v pos_census_log) \
    -o "$OUT/test_blue"
"$OUT/test_blue"
