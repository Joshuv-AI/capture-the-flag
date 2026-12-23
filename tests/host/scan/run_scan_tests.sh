#!/usr/bin/env bash
# Lane 1 host unit tests (scan core pure logic). See scan_unit.cpp.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../../.. && pwd)
OUT="${SCAN_TEST_OUT:-/tmp/ctf-scan-test}"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -DCTF_HOST_TEST=1 -DBOARD_CYD_2432S028=1 \
    -I"$REPO/include" -I"$REPO/src" -I"$REPO/tests/host/sim" \
    "$REPO/tests/host/scan/scan_unit.cpp" \
    "$REPO/src/core/feed_format.cpp" \
    "$REPO/src/core/baseline.cpp" \
    "$REPO/src/features/scan/fingerprints.cpp" \
    "$REPO/src/features/scan/subghz_bands.cpp" \
    -o "$OUT/scan_unit"
"$OUT/scan_unit"
