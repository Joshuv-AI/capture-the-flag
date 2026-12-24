#!/usr/bin/env bash
# Host tests for the Part L logging fold-in producers (partl_obs).
# Lane 1B's observation_record + Lane 1's log_store are NOT vendored
# into this branch: they are overlaid from the lane/observation-record
# worktree's exact files at build time (Lane 6R's pattern). Point
# OBS_OVERLAY at that worktree (default: the standard location).
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OVERLAY="${OBS_OVERLAY:-$HOME/workspace/esp32-firmware-project/wt-obs-record/src}"
test -f "$OVERLAY/features/platform/observation_record.h" || {
  echo "observation_record overlay missing at $OVERLAY" >&2; exit 1; }
OUT="${TMPDIR:-/tmp}/ctf-partl-obs-tests"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$OVERLAY" -I"$REPO/src" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/test_partl_obs.cpp" \
    "$REPO/src/features/partl_obs.cpp" \
    "$REPO/src/features/blue/cellular_detect.cpp" \
    "$REPO/src/features/red/beacon_response.cpp" \
    "$REPO/src/features/red/companion_radio.cpp" \
    "$OVERLAY/features/platform/observation_record.cpp" \
    "$OVERLAY/features/platform/log_store.cpp" \
    "$REPO/src/features/tools/tools_storage.cpp" \
    "$REPO/src/features/tools/tools_gps.cpp" \
    "$REPO/src/features/tools/ctf_crypto.cpp" \
    -o "$OUT/test_partl_obs"
"$OUT/test_partl_obs"
