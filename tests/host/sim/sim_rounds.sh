#!/usr/bin/env bash
# Runner for the LVGL UI simulation lane (see TEST-PLAN.md). Stages:
#
#   Stage 0 — STOCK GATE: build with the product lv_conf.h verbatim
#   and run `ui_sim probe`. While Finding F-1 stood (ui_init exhausted
#   the original 48 KB pool), this stage recorded the finding and the
#   gate was red. F-1 was fixed Dec 23, 2026 (pool raised to 96 KB);
#   this stage must now PASS.
#
#   Stage 1 — SESSION on the STOCK build (re-pointed from the sim-only
#   pool128 diagnostic config after the F-1 fix, Dec 23, 2026 — the
#   whole session now runs at the real product pool size):
#     1a. Walk-U seed 1: UNBOUNDED fake feed (the real device's
#         behavior — the scan core re-reports every AP forever).
#         Died of Finding F-2 before the fix; after the F-2 fix
#         (BSSID dedupe + 50-row LRU cap) it must complete.
#     1b. Walk-B seeds $SIM_SEEDS (default "1 2 3"), $SIM_ACTIONS
#         (default 10000) each, feed budget $SIM_FEED_BUDGET rows
#         (default 60). These must pass fully.
#     1c. Flood probe: accelerated unlimited feed. Before the F-2 fix
#         it characterized the exhaustion point; after the fix the
#         list must stay at the 50-row cap and the probe survives.
#
# Results land in ${SIM_OUT:-/tmp/ctf-sim}/results/. Exit code =
# number of failed components (the F-1 stock finding counts as one
# while it stands; F-2 is reported in the summary and in
# docs/STRESS-TESTS.md).
set -u
cd "$(dirname "$0")"
SIM_DIR="$PWD"
OUT="${SIM_OUT:-/tmp/ctf-sim}"
RES="$OUT/results"
mkdir -p "$RES"
SEEDS="${SIM_SEEDS:-1 2 3}"
ACTIONS="${SIM_ACTIONS:-10000}"
BUDGET="${SIM_FEED_BUDGET:-60}"
fails=0
summary="$RES/SUMMARY.log"
: > "$summary"

# ---------------- Stage 0: stock gate
echo "=== stage 0: stock-config gate (product lv_conf.h) ==="
SIM_OUT="$OUT/stock" bash build_sim.sh > "$RES/build-stock.log" 2>&1 || {
    echo "stock build FAILED — see $RES/build-stock.log" | tee -a "$summary"
    exit 1
}
timeout 120 "$OUT/stock/ui_sim" probe > "$RES/stock-probe.log" 2>&1
rc=$?
if [ "$rc" = 0 ]; then
    echo "stock gate: PASS — ui_init completes at the product pool size" | tee -a "$summary"
else
    pool_line=$(grep "lv pool at assert" "$RES/stock-probe.log" | tail -1)
    echo "stock gate: FINDING F-1 — ui_init dies at stock config (rc=$rc) ${pool_line}" | tee -a "$summary"
    fails=$((fails + 1))
fi

# ---------------- Stage 0b: boot animation (FT-01 DECIDED, Lane 5)
echo "=== stage 0b: boot animation tap-skip ==="
timeout 60 "$OUT/stock/ui_sim" boot > "$RES/boot.log" 2>&1
rc=$?
echo "boot: rc=$rc $(grep 'BOOT RESULT' "$RES/boot.log" | tail -1)" | tee -a "$summary"
[ "$rc" != 0 ] && fails=$((fails + 1))

# ---------------- Stage 1: session on the stock build
echo "=== stage 1: session on stock build (product pool size) ==="
SESS="$OUT/stock/ui_sim"
timeout 120 "$SESS" probe > "$RES/sess-probe.log" 2>&1
echo "session probe: $(grep PROBE "$RES/sess-probe.log" | tail -1)" | tee -a "$summary"

# 1a. Walk-U (unbounded feed): F-2 confirmation run.
echo "=== walk-U seed=1 (unbounded feed, F-2 confirmation) ==="
timeout 1800 "$SESS" walk 1 "$ACTIONS" > "$RES/walkU-seed1.log" 2>&1
rc=$?
last_b=$(grep "B progress" "$RES/walkU-seed1.log" | tail -1)
death=$(grep -E "SIM-FINDING|AddressSanitizer: SEGV" "$RES/walkU-seed1.log" | head -1)
echo "walk-U seed=1: rc=$rc last_progress: ${last_b:-none}" | tee -a "$summary"
echo "walk-U seed=1: death: ${death:-none}" | tee -a "$summary"
# Post-F-2-fix, Walk-U is a gate, not just evidence: it must complete.
[ "$rc" != 0 ] && fails=$((fails + 1))

# 1b. Walk-B (bounded feed): the monkey-coverage gate.
for seed in $SEEDS; do
    log="$RES/walk-seed$seed.log"
    echo "=== walk-B seed=$seed actions=$ACTIONS feed_budget=$BUDGET ==="
    timeout 1800 "$SESS" walk "$seed" "$ACTIONS" "$BUDGET" > "$log" 2>&1
    rc=$?
    result=$(grep "SIM RESULT" "$log" | tail -1)
    echo "walk-B seed=$seed: rc=$rc ${result:-NO RESULT LINE}" | tee -a "$summary"
    [ "$rc" != 0 ] && fails=$((fails + 1))
done

# 1b-vis. Per-screen visitation table from the Phase-A walk
# (wave-final debt #8): the walk prints VISITED lines for every
# registered screen it loaded; lift them into the summary.
echo "=== visitation table (Phase-A walk, seed 1) ==="
{
    echo "--- per-screen visitation (Phase-A walk, walk-seed1) ---"
    grep -E "^VISITED " "$RES/walk-seed1.log" | sort -u | awk '{print "visited  " $2}'
    grep -E "^VISITATION:" "$RES/walk-seed1.log" | tail -1
} | tee -a "$summary"

# 1c. Flood probe.
echo "=== flood probe ==="
timeout 900 "$SESS" flood > "$RES/flood.log" 2>&1
rc=$?
result=$(grep "C RESULT" "$RES/flood.log" | tail -1)
last=$(grep -E "C progress|C pre" "$RES/flood.log" | tail -1)
echo "flood: rc=$rc ${result:-NO RESULT LINE} | last: ${last:-none}" | tee -a "$summary"
if [ "$rc" != 0 ] && [ -z "$last" ]; then fails=$((fails + 1)); fi

echo "SIM ROUNDS DONE fails=$fails — logs in $RES"
cat "$summary"
exit "$fails"
