#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${HOME_NAV_TEST_OUT:-${TMPDIR:-/tmp}/ctf-home-nav-tests}"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/home_nav_tests.cpp" \
    "$REPO/src/features/home/home_nav.cpp" \
    -o "$OUT/home_nav_tests"
"$OUT/home_nav_tests"
