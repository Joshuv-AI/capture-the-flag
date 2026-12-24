#!/usr/bin/env bash
# Host tests for Lane 5 (Part M Flipper parity) pure logic.
# See tests/host/partm_tests.cpp. Exit code = failures.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${PARTM_TEST_OUT:-/tmp/ctf-partm-tests}"
mkdir -p "$OUT"
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" -I"$REPO/src/features" \
    "$REPO/tests/host/partm_tests.cpp" \
    "$REPO/src/features/partm/partm_common.cpp" \
    "$REPO/src/features/partm/lfrfid.cpp" \
    "$REPO/src/features/partm/nfc_parity.cpp" \
    "$REPO/src/features/partm/subghz_parity.cpp" \
    "$REPO/src/features/partm/keys_misc.cpp" \
    "$REPO/src/features/partm/apps_parity.cpp" \
    "$REPO/src/features/tools/ctf_crypto.cpp" \
    "$REPO/src/features/tools/ctf_hashes.cpp" \
    "$REPO/src/features/tools/tools_storage.cpp" \
    "$REPO/src/features/tools/tools_identity.cpp" \
    "$REPO/src/features/tools/tools_report.cpp" \
    "$REPO/src/features/tools/tools_files.cpp" \
    "$REPO/src/features/tools/tools_intel.cpp" \
    "$REPO/src/features/tools/tools_gps.cpp" \
    "$REPO/src/features/tools/tools_mesh_bus.cpp" \
    "$REPO/src/features/tools/tools_scripts.cpp" \
    "$REPO/src/features/tools/tools_residual.cpp" \
    -o "$OUT/partm_tests"
"$OUT/partm_tests"
