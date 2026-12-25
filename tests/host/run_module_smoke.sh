#!/usr/bin/env bash
# Module smoke: -fsyntax-only pass over every feature module against a
# MINIMAL declaration-only lvgl/Arduino stub (tests/host/module_smoke).
# Purpose: catch typos/symbol mistakes in module TUs on any host, no
# LVGL/libdeps needed. NOT a link or render check - the sim build
# (build_sim.sh) and device build remain the real gates, per the
# TESTING = FULL SURFACE rule. Added by the Konan lane, Dec 24, 2026
# after adapting modules on a Windows host without PlatformIO.
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../.." && pwd)"
STUB="$HERE"
fail=0
for m in $(find "$ROOT/src/features" -name "*_module.cpp" | sort); do
    for cfg in "-DBOARD_CYD_2432S028=1" "-DBOARD_CYD_2432S028=1 -DCTF_HOST_TEST=1"; do
        if ! g++ -std=c++17 -fsyntax-only $cfg -I"$STUB" -I"$ROOT/src" \
             -I"$ROOT/src/features" -I"$ROOT/include" "$m" 2>/tmp/smoke_err.txt; then
            echo "FAIL[${cfg:-device}]: $m"
            head -5 /tmp/smoke_err.txt
            fail=1
        else
            echo "ok[${cfg:-device}]: $(basename "$m")"
        fi
    done
done
[ "$fail" -eq 0 ] && echo "MODULE_SMOKE: ALL OK"
exit $fail
