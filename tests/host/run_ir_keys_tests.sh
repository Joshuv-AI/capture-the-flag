#!/usr/bin/env bash
# Host tests: IR .ir parser/encoders + Part M keys additions.
# See tests/host/ir_keys_tests.cpp. Exit code = failures.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${IRKEYS_TEST_OUT:-/tmp/ctf-irkeys-tests}"
mkdir -p "$OUT"
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" -I"$REPO/src/features" \
    "$REPO/tests/host/ir_keys_tests.cpp" \
    "$REPO/src/features/red/ir_file.cpp" \
    "$REPO/src/features/red/ir_tools.cpp" \
    "$REPO/src/features/partm/keys_misc.cpp" \
    "$REPO/src/features/partm/partm_common.cpp" \
    -o "$OUT/ir_keys_tests"
"$OUT/ir_keys_tests"
