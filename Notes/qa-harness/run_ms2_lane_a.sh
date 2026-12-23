#!/bin/bash
# One headless Editor at a time (Producer 2026-12-23: the 2 stuck Editor-Cmd processes hold 6 GB). Usage: run_ms2_lane_a.sh t4_rescue t2_gather ...
# Caller holds Notes/producer/locks/editor.lock. Result of each: nomads_v1/Saved/QA/ms2-behaviour/<t>.json (t4, t2, t3, t6), log run_<name>.log. Progress: Saved/QA/ms2-behaviour/progress.txt
cd /f/UnrealProjects/Nomads
OUT=F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour
for t in "$@"; do
  short=${t%%_*}
  echo "$(date -u +%T) start $t" >> nomads_v1/Saved/QA/ms2-behaviour/progress.txt
  powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests/verify_$t.py" -Result "$OUT/$short.json" -Log "$OUT/run_$t.log" -TimeoutSec 1500 >> nomads_v1/Saved/QA/ms2-behaviour/progress.txt 2>&1
  echo "$(date -u +%T) done $t" >> nomads_v1/Saved/QA/ms2-behaviour/progress.txt
  sleep 5
done
echo "$(date -u +%T) ALL DONE" >> nomads_v1/Saved/QA/ms2-behaviour/progress.txt
