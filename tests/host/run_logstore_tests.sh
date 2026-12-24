#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${LOGSTORE_TEST_OUT:-/tmp/ctf-logstore-tests}"
mkdir -p "$OUT"
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter -I"$REPO/src" \
  "$REPO/tests/host/logstore_tests.cpp" \
  "$REPO/src/features/platform/log_store.cpp" \
  "$REPO/src/features/tools/tools_storage.cpp" \
  "$REPO/src/features/tools/tools_gps.cpp" \
  "$REPO/src/features/tools/ctf_crypto.cpp" \
  -o "$OUT/logstore_tests"
"$OUT/logstore_tests"
