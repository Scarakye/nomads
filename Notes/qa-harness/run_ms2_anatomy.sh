#!/bin/bash
# MS2 anatomy tests (T19 head sets, T20 wings, T21 Compact Cat). Usage: bash Notes/qa-harness/run_ms2_anatomy.sh t19 [t20 t21 t21_snap]
# Caller holds editor.lock. One Editor per call; t19 and t20 may run side by side in two calls (both only test, nothing saved) but NEVER next to Codex's saving Editor.
# t21_snap = census of the Gym (QA_SNAP=write) - run it on the map BEFORE T21 is installed. Results: nomads_v1/Saved/QA/ms2-anatomy/<t>.json, run_<t>.log
cd /f/UnrealProjects/Nomads
W=F:/UnrealProjects/Nomads; O=$W/nomads_v1/Saved/QA/ms2-anatomy; mkdir -p nomads_v1/Saved/QA/ms2-anatomy
for t in "$@"; do
  s=$t; extra=""; res=$O/$t.json
  if [ "$t" = "t21_snap" ]; then s=t21; export QA_SNAP=write; res=$O/t21_snapshot.json; else unset QA_SNAP; fi
  case $t in t19) to=700;; t20) to=500;; *) to=420;; esac
  echo "$(date -u +%T) start $t" >> nomads_v1/Saved/QA/ms2-anatomy/progress.txt
  powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "$W/Notes/ms2-anatomy-tests/verify_$s.py" -Result "$res" -Log "$O/run_$t.log" -TimeoutSec $to >> nomads_v1/Saved/QA/ms2-anatomy/progress.txt 2>&1
  echo "$(date -u +%T) done $t" >> nomads_v1/Saved/QA/ms2-anatomy/progress.txt; sleep 5
done
unset QA_SNAP
