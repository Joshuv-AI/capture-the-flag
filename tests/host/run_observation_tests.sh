#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${OBS_TEST_OUT:-/tmp/ctf-obs-tests}"
mkdir -p "$OUT"
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter -I"$REPO/src" \
  "$REPO/tests/host/observation_tests.cpp" \
  "$REPO/src/features/platform/observation_record.cpp" \
  "$REPO/src/features/platform/log_store.cpp" \
  "$REPO/src/features/tools/tools_storage.cpp" \
  "$REPO/src/features/tools/tools_gps.cpp" \
  "$REPO/src/features/tools/ctf_crypto.cpp" \
  -o "$OUT/observation_tests"
"$OUT/observation_tests"
