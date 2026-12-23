#!/usr/bin/env bash
# 20-round stress / bug-hunt suite for Capture The Flag.
# Each round: firmware build, host unit tests, ASan/UBSan fuzz batch
# (fresh seed per round), ATM pack mutation suite, UI inventory check.
# A failed lane is LOGGED and the round continues (iron rule); the
# suite never stops early. Progress is resumable: STATE holds the last
# completed round; the supervisor restarts us if the heartbeat dies.
set -u
cd "$(dirname "$0")/../.." || exit 1
ROOT="$PWD"
WORK=/tmp/ctf-stress
mkdir -p "$WORK/results" "$WORK/fuzz"
STATE="$WORK/state"; HB="$WORK/heartbeat"
echo $$ > "$WORK/runner.pid"
PIO=/tmp/pio-venv/bin/pio
export PLATFORMIO_CORE_DIR=~/.platformio
beat() { date +%s > "$HB"; }
last_done=0; [ -f "$STATE" ] && last_done=$(cat "$STATE")

# Build the fuzz target once per invocation (ASan+UBSan).
g++ -std=c++17 -g -O1 -fsanitize=address,undefined -fno-sanitize-recover=all \
    -Isrc/features tests/host/census_fuzz.cpp src/features/camera_census.cpp \
    -o "$WORK/census_fuzz" 2> "$WORK/results/harness-build.log" || {
  echo "HARNESS BUILD FAILED" >> "$WORK/results/SUMMARY.log"; }

for round in $(seq $((last_done + 1)) 20); do
  LOG="$WORK/results/round-$(printf %02d "$round").log"
  echo "=== ROUND $round $(date -Is) ===" > "$LOG"
  fails=0
  # Lane 1: firmware build.
  beat
  if [ -x "$PIO" ]; then
    "$PIO" run -e cyd_2432s028 >> "$LOG" 2>&1 && echo "build: OK" >> "$LOG" \
      || { echo "build: FAIL" >> "$LOG"; fails=$((fails+1)); }
  else
    echo "build: SKIP (pio venv missing)" >> "$LOG"
  fi
  # Lane 2: host unit tests.
  beat
  "$WORK/census_fuzz" unit >> "$LOG" 2>&1 && echo "unit: OK" >> "$LOG" \
    || { echo "unit: FAIL" >> "$LOG"; fails=$((fails+1)); }
  # Lane 3: fuzz batch (seed rotates by round).
  beat
  rm -rf "$WORK/fuzz/cases"; 
  python3 tests/host/gen_fuzz.py $((1000 + round)) 600 "$WORK/fuzz/cases" >> "$LOG" 2>&1
  fuzzbad=0
  for f in "$WORK/fuzz/cases"/*.xml; do
    if ! "$WORK/census_fuzz" < "$f" >> "$LOG" 2>&1; then
      fuzzbad=$((fuzzbad+1))
      cp "$f" "$WORK/results/crash-round$round-$(basename "$f")"
    fi
  done
  echo "fuzz: $fuzzbad crashes of 600" >> "$LOG"
  [ "$fuzzbad" -gt 0 ] && fails=$((fails+1))
  # Lane 4: pack mutation suite.
  beat
  python3 tests/host/pack_mutate.py $((5000 + round)) 120 >> "$LOG" 2>&1 \
    && echo "pack: OK" >> "$LOG" || { echo "pack: FAIL" >> "$LOG"; fails=$((fails+1)); }
  # Lane 5: UI inventory.
  beat
  python3 tests/host/ui_inventory.py >> "$LOG" 2>&1 \
    && echo "inventory: OK" >> "$LOG" || { echo "inventory: FAIL" >> "$LOG"; fails=$((fails+1)); }
  echo "ROUND $round DONE fails=$fails $(date -Is)" >> "$LOG"
  echo "round $round: fails=$fails" >> "$WORK/results/SUMMARY.log"
  echo "$round" > "$STATE"
  beat
done
echo "ALL 20 ROUNDS COMPLETE $(date -Is)" >> "$WORK/results/SUMMARY.log"
touch "$WORK/DONE"
beat
