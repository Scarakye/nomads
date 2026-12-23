#!/bin/bash
# QA 2026-12-23: T5+T22 anim script, then T4. Caller holds editor.lock.
cd /f/UnrealProjects/Nomads
P=nomads_v1/Saved/QA/ms2-anim/progress.txt
for spec in "ms2-anim-tests/verify_t5_t22_anim.py:ms2-anim/t5_t22.json:ms2-anim/run_t5_t22.log" "ms2-behaviour-tests/verify_t4_rescue.py:ms2-behaviour/t4.json:ms2-behaviour/run_t4_rescue3.log"; do
  IFS=: read s r l <<< "$spec"
  echo "$(date -u +%T) start $s" >> $P
  powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "F:/UnrealProjects/Nomads/Notes/$s" -Result "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/$r" -Log "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/$l" -TimeoutSec 1500 >> $P 2>&1
  echo "$(date -u +%T) done $s" >> $P
  sleep 5
done
echo "$(date -u +%T) ALL DONE" >> $P
