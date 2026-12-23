#!/usr/bin/env bash
# Build the screenshot tool (shot.cpp) against the stock sim LVGL lib.
# Reuses the LVGL static library built by build_adv.sh into
# ${ADV_OUT:-/tmp/ctf-sim-adv}; run build_adv.sh first if it is absent.
set -euo pipefail
cd "$(dirname "$0")"
ADV_DIR="$PWD"
SIM_DIR=$(cd .. && pwd)
REPO=$(cd ../../../.. && pwd)
LVGL="$REPO/.pio/libdeps/cyd_2432s028/lvgl"
OUT="${ADV_OUT:-/tmp/ctf-sim-adv}"
[ -f "$OUT/liblvgl.a" ] || { echo "run build_adv.sh first (needs $OUT/liblvgl.a)" >&2; exit 2; }

g++ -O1 -g -std=gnu++17 -Wall -Wextra -Wno-unused-parameter \
    -DLV_CONF_INCLUDE_SIMPLE \
    "-DLV_ASSERT_HANDLER_INCLUDE=\"sim_assert.h\"" \
    -I"$REPO/include" -I"$LVGL" -I"$SIM_DIR" -I"$ADV_DIR" -I"$REPO/src" \
    -DBOARD_CYD_2432S028=1 \
    -fsanitize=address,undefined -fno-sanitize-recover=all \
    "$ADV_DIR/shot.cpp" \
    "$SIM_DIR/stubs.cpp" \
    "$REPO/src/app/ui.cpp" \
    "$REPO/src/app/hold_confirm.cpp" \
    "$REPO/src/features/atm_wall.cpp" \
    "$OUT/liblvgl.a" -lm -lpng \
    -o "$OUT/shot"
echo "built: $OUT/shot"
