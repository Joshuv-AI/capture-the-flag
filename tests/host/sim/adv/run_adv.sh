#!/usr/bin/env bash
# Adversarial-producer runs: the EXISTING sim phases (sim_main.cpp,
# unmodified) against the fault-injecting producers in adv_stubs.cpp.
# Modes are selected purely through environment variables.
#
# Matrix (walk = Phase A scripted checks + Phase B random walk):
#   scan EMPTY     walk, budget 400   — UI must idle gracefully forever
#   scan MALFORMED walk, budget 400   — hostile fields through every path
#   scan CHURN     walk, budget 2000  — dedupe/LRU churn under reordering
#   scan FLOOD     walk, budget 6000  — unique-network flood through walk
#   scan FLOOD     flood probe        — Phase C against the flood producer
#   fpv LOCKFLOOD  walk, budget 200   — FPV list rebuild at maximum rate
#   fpv FLICKER    walk, budget 200   — FPV list 0<->full oscillation
#
# Results land in ${ADV_OUT:-/tmp/ctf-sim-adv}/results/. Exit code =
# number of failed runs. A crash is a FINDING: it is recorded in the
# summary, not hidden.
set -u
cd "$(dirname "$0")"
OUT="${ADV_OUT:-/tmp/ctf-sim-adv}"
RES="$OUT/results"
mkdir -p "$RES"
ACTIONS="${ADV_ACTIONS:-3000}"
fails=0
summary="$RES/SUMMARY.log"
: > "$summary"

ADV_OUT="$OUT" bash build_adv.sh > "$RES/build.log" 2>&1 || {
    echo "adv build FAILED — see $RES/build.log" | tee -a "$summary"
    exit 1
}
BIN="$OUT/ui_sim_adv"

run() {
    local name="$1" budget="$2"; shift 2
    local log="$RES/$name.log"
    echo "=== $name (feed budget $budget) ==="
    env "$@" timeout 1200 "$BIN" walk 1 "$ACTIONS" "$budget" > "$log" 2>&1
    local rc=$?
    local result death
    result=$(grep "SIM RESULT" "$log" | tail -1)
    death=$(grep -E "SIM-FINDING|AddressSanitizer|runtime error" "$log" | head -1)
    echo "$name: rc=$rc ${result:-NO RESULT LINE}${death:+ | first-finding: $death}" | tee -a "$summary"
    [ "$rc" != 0 ] && fails=$((fails + 1))
}

run scan-empty     400  ADV_SCAN_MODE=2
run scan-malformed 400  ADV_SCAN_MODE=3
run scan-churn     2000 ADV_SCAN_MODE=4
run scan-flood     6000 ADV_SCAN_MODE=1
run fpv-lockflood  200  ADV_FPV_MODE=4 ADV_SCAN_MODE=0
run fpv-flicker    200  ADV_FPV_MODE=5 ADV_SCAN_MODE=0

# Phase C flood probe against the flood producer (probe sets its own
# flood flag + unlimited budget; ADV_SCAN_MODE=1 makes every result a
# unique network, the worst case for the feed list).
echo "=== scan-flood-probe (phase C) ==="
ADV_SCAN_MODE=1 timeout 900 "$BIN" flood > "$RES/scan-flood-probe.log" 2>&1
rc=$?
result=$(grep "C RESULT" "$RES/scan-flood-probe.log" | tail -1)
last=$(grep -E "C progress" "$RES/scan-flood-probe.log" | tail -1)
echo "scan-flood-probe: rc=$rc ${result:-NO RESULT LINE} | last: ${last:-none}" | tee -a "$summary"
[ "$rc" != 0 ] && [ -z "$result" ] && fails=$((fails + 1))

echo "ADV RUNS DONE fails=$fails — logs in $RES"
cat "$summary"
exit "$fails"
