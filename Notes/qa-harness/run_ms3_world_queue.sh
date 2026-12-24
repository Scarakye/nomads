#!/bin/bash
# Runs run_ms3_world.sh jobs one after another; a job that is refused (lock held / two Editors) is tried again every 15 s until the total time is up.
# Usage: bash run_ms3_world_queue.sh <max-seconds> "script timeout level case" ["script timeout level case" ...]
cd "$(dirname "$0")/../.." || exit 1
END=$(( $(date +%s) + $1 )); shift
for job in "$@"; do
  while true; do
    out=$(bash Notes/qa-harness/run_ms3_world.sh $job 2>&1)
    if echo "$out" | grep -qE '^(STOP|waiting)|cannot overwrite'; then
      [ $(date +%s) -gt $END ] && { echo "TIME UP waiting for: $job ($(echo "$out" | tail -1 | cut -c1-120))"; exit 2; }
      sleep 15; continue
    fi
    echo "== $job"; echo "$out" | tail -12; break
  done
done
