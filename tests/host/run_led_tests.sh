#!/usr/bin/env bash
# Host tests for the LED service (semantic colour language). No LVGL,
# no Arduino: the service is LVGL-free by design, so this is a plain
# g++ build with sanitizers (alert_io.cpp is linked for the shared
# ambient dimming curve, blue_backlight_pct).
set -euo pipefail
cd "$(dirname "$0")"
REPO=$(cd ../.. && pwd)
OUT="${TMPDIR:-/tmp}/ctf-led-tests"
mkdir -p "$OUT"
g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -I"$REPO/src" \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$REPO/tests/host/test_led.cpp" \
    "$REPO/src/features/led/led_service.cpp" \
    "$REPO/src/features/blue/alert_io.cpp" \
    -o "$OUT/test_led"
"$OUT/test_led"
