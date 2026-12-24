#!/usr/bin/env bash
# Host tests for the Sentry always-on layer (Lane 2, Dec 24, 2026).
# Pure-logic: no LVGL, no Arduino — plain g++ with sanitizers, same
# pattern as run_blue_tests.sh but scoped to the Sentry sources so
# the layer is exercised independently of the full Blue suite.
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TMPDIR:-/tmp}/ctf-sentry-tests"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" -I"$REPO/tests/host/sim" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/test_sentry_layer.cpp" \
    "$REPO/src/features/blue/notify.cpp" \
    "$REPO/src/features/blue/sentry.cpp" \
    "$REPO/src/features/blue/sentry_layer.cpp" \
    "$REPO/src/features/blue/sentry_evidence.cpp" \
    "$REPO/src/features/blue/sentry_forward.cpp" \
    "$REPO/src/features/blue/sentry_packs.cpp" \
    "$REPO/src/features/blue/sentry_detect.cpp" \
    "$REPO/src/features/blue/sentry_observe_record.cpp" \
    "$REPO/src/features/blue/noise_floor.cpp" \
    -o "$OUT/test_sentry_layer"
"$OUT/test_sentry_layer"
