#!/bin/bash
# QA 2026-12-23: MS2 build 2 gaps: T2 re-run, b2 per body family, bored clip + 100 % roll. Takes and releases editor.lock itself.
cd /f/UnrealProjects/Nomads
L=Notes/producer/locks/editor.lock; O=F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour; P=nomads_v1/Saved/QA/ms2-behaviour/progress2.txt
set -o noclobber
if echo "{\"holder\":\"qa\",\"since\":\"$(date -u +%FT%TZ)\",\"purpose\":\"MS2 build 2 gaps\"}" > $L; then
  set +o noclobber
  cp nomads_v1/Saved/QA/ms2-behaviour/t2.json nomads_v1/Saved/QA/ms2-behaviour/t2_run1.json
  run() { # script result log [env]
    echo "$(date -u +%T) start $1 $4" >> $P
    powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests/$1" -Result "$2" -Log "$3" -TimeoutSec 900 >> $P 2>&1
  }
  run verify_b2_gaps.py $O/b2_gaps.json $O/run_b2_gaps.log
  for f in Cat Dog Rabbit; do
    export QA_PICK=$f QA_RESULT=$O/b2_$f.json
    run verify_b2_stretch.py $O/b2_$f.json $O/run_b2_$f.log $f
    sleep 3
  done
  unset QA_PICK QA_RESULT
  run verify_t2_gather.py $O/t2.json $O/run_t2_gather_2.log
  rm -f $L
  echo "$(date -u +%T) LOCK RELEASED ALL DONE" >> $P
else
  echo "waiting for the Editor: lock held" >> $P
fi
