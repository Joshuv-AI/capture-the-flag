#!/usr/bin/env bash
# Watchdog for the stress suite: if the runner's heartbeat goes stale
# for >240s and the suite is not DONE, relaunch the runner (it resumes
# from the last completed round). Exits when DONE exists.
WORK=/tmp/ctf-stress
mkdir -p "$WORK"
echo $$ > "$WORK/supervisor.pid"
while [ ! -f "$WORK/DONE" ]; do
  now=$(date +%s)
  hb=0; [ -f "$WORK/heartbeat" ] && hb=$(cat "$WORK/heartbeat")
  # Liveness via the runner's pidfile, NOT pgrep: a pattern match on the
  # script name also matches unrelated shells whose command lines merely
  # mention it — that false positive kept the runner from ever launching
  # on the first attempt (Dec 23, 2026, caught in the first minutes).
  alive=0
  if [ -f "$WORK/runner.pid" ]; then
    kill -0 "$(cat "$WORK/runner.pid")" 2>/dev/null && alive=1
  fi
  if [ $((now - hb)) -gt 240 ] && [ "$alive" -eq 0 ]; then
    mkdir -p "$WORK/results"
    echo "$(date -Is) supervisor: (re)launching runner" >> "$WORK/results/SUPERVISOR.log"
    nohup bash "$(dirname "$0")/run_rounds.sh" >> "$WORK/results/runner.out" 2>&1 &
  fi
  date +%s > "$WORK/supervisor.heartbeat"
  sleep 20
done
echo "$(date -Is) supervisor: suite DONE, standing down" >> "$WORK/results/SUPERVISOR.log"
