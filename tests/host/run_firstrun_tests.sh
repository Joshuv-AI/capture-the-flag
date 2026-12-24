#!/usr/bin/env bash
# Host tests for the first-run checklist (DC-5 / G8). See
# tests/host/firstrun_tests.cpp. Exit code = failures.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${FIRSTRUN_TEST_OUT:-/tmp/ctf-g8-firstrun-tests}"
mkdir -p "$OUT"
g++ -O1 -g -std=c++17 -Wall -Wextra -Wno-unused-parameter \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    -I"$REPO/src" -I"$REPO/include" -DBOARD_CYD_2432S028=1 \
    "$REPO/tests/host/firstrun_tests.cpp" \
    "$REPO/src/features/platform/first_run.cpp" \
    "$REPO/src/features/dashboard/dash_firstrun.cpp" \
    -o "$OUT/firstrun_tests"
"$OUT/firstrun_tests"
