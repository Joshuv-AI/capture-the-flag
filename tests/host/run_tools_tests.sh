#!/usr/bin/env bash
# Host tests for Lane 4 (Tools + platform) pure logic. See
# tests/host/tools_tests.cpp. Exit code = failures.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TOOLS_TEST_OUT:-/tmp/ctf-tools-tests}"
mkdir -p "$OUT"
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" \
    "$REPO/tests/host/tools_tests.cpp" \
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
    -o "$OUT/tools_tests"
"$OUT/tools_tests"
