#!/usr/bin/env bash
# Host tests for Lane 4 (Part L) pure-logic engines. No LVGL, no
# Arduino: plain g++ build with sanitizers, same shape as
# run_blue_tests.sh.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TMPDIR:-/tmp}/ctf-partl-tests"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/test_partl.cpp" \
    "$REPO/src/features/blue/cellular_detect.cpp" \
    "$REPO/src/features/tools/node_link.cpp" \
    "$REPO/src/features/red/lidar_map.cpp" \
    "$REPO/src/features/red/companion_radio.cpp" \
    "$REPO/src/features/red/beacon_response.cpp" \
    "$REPO/src/features/red/evil_enterprise.cpp" \
    "$REPO/src/features/red/wired_eth.cpp" \
    -o "$OUT/test_partl"
"$OUT/test_partl"
