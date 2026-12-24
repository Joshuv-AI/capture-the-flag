#!/usr/bin/env bash
# Host tests for the Part L logging fold-in producers (partl_obs).
# The observation_record + log_store sources live IN-TREE at
# src/features/platform/ (merged during consolidation); the overlay
# seam remains so a sibling worktree's copies can still be tested by
# pointing OBS_OVERLAY at that worktree's src/ directory.
# Default: the in-tree src/ of this repo.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OVERLAY="${OBS_OVERLAY:-$REPO/src}"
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
