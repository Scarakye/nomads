#!/bin/bash
# MS2 build 3 run by QA, two headless Editors side by side (both only test, save nothing). Caller holds editor.lock for the whole run.
# Usage: run_ms2_build3.sh A|B     A = T2 gather 3 times (copies each result), B = lane B hud, T13 piles
# Results: nomads_v1/Saved/QA/ms2-build3/ (copies), progress.txt
cd /f/UnrealProjects/Nomads
W=F:/UnrealProjects/Nomads; O=$W/nomads_v1/Saved/QA/ms2-build3; P=nomads_v1/Saved/QA/ms2-build3/progress.txt
run() { # script result log timeout
  echo "$(date -u +%T) start $1" >> $P
  powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "$W/Notes/$1" -Result "$2" -Log "$3" -TimeoutSec $4 >> $P 2>&1
  echo "$(date -u +%T) done $1" >> $P
}
if [ "$1" = A ]; then
  for i in 1 2 3; do
    run ms2-behaviour-tests/verify_t2_gather.py $W/nomads_v1/Saved/QA/ms2-behaviour/t2.json $O/t2_run$i.log 900
    cp nomads_v1/Saved/QA/ms2-behaviour/t2.json nomads_v1/Saved/QA/ms2-build3/t2_run$i.json; sleep 5
  done
  echo "$(date -u +%T) LANE A DONE" >> $P
else
  run ms2-world-hud-tests/verify_ms2_hud.py $W/nomads_v1/Saved/QA/ms2-world-hud/hud.json $O/hud.log 900
  cp nomads_v1/Saved/QA/ms2-world-hud/hud.json nomads_v1/Saved/QA/ms2-build3/hud_qa.json; sleep 5
  run ms2-stockpile-tests/verify_t13_piles.py $W/nomads_v1/Saved/QA/ms2-stockpile/t13.json $O/t13.log 900
  echo "$(date -u +%T) LANE B DONE" >> $P
fi
