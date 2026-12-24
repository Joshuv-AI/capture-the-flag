#!/usr/bin/env bash
# Host tests for M680 Thermostat Census + M681 Thermostat Control.
# LVGL-free engines: plain g++ with sanitizers, like run_pos_census_tests.sh.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TMPDIR:-/tmp}/ctf-thermostat-tests"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/thermostat_tests.cpp" \
    "$REPO/src/features/thermostat/thermostat_census.cpp" \
    "$REPO/src/features/thermostat/thermostat_control.cpp" \
    "$REPO/src/features/thermostat/thermostat_log.cpp" \
    "$REPO/src/features/platform/log_store.cpp" \
    "$REPO/src/features/tools/tools_storage.cpp" \
    "$REPO/src/features/tools/tools_gps.cpp" \
    "$REPO/src/features/tools/ctf_crypto.cpp" \
    -o "$OUT/test_thermostat"
"$OUT/test_thermostat"
