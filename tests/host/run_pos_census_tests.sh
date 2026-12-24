#!/usr/bin/env bash
# Host tests for M674 POS Census (pure logic + LogStore diff seam).
# Also asserts the no-active-probe invariant: the POS module sources
# must contain no connect/socket/print/probe code paths at all.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TMPDIR:-/tmp}/ctf-pos-tests"; mkdir -p "$OUT"
if grep -nE 'connect[[:space:]]*\(|socket[[:space:]]*\(|WiFiClient|send[[:space:]]*\(|tcp_begin|open_session|print_job' \
    "$REPO/src/features/blue/pos_census.cpp" "$REPO/src/features/blue/pos_census.h" \
    "$REPO/src/features/blue/pos_census_log.cpp" "$REPO/src/features/blue/pos_census_log.h"; then
  echo "FAIL no-active-probe invariant: forbidden code path in POS module"; exit 1
fi
echo "ok   no-active-probe invariant (source grep: no connect/socket/probe paths)"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
  -I"$REPO/src" -fsanitize=address,undefined -fno-sanitize-recover=all \
  "$REPO/tests/host/pos_census_tests.cpp" \
  "$REPO/src/features/blue/pos_census.cpp" \
  "$REPO/src/features/blue/pos_census_log.cpp" \
  "$REPO/src/features/platform/log_store.cpp" \
  "$REPO/src/features/tools/tools_storage.cpp" \
  "$REPO/src/features/tools/tools_gps.cpp" \
  "$REPO/src/features/tools/ctf_crypto.cpp" \
  -o "$OUT/pos_census_tests"
"$OUT/pos_census_tests"
