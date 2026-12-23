#!/bin/bash
# QA 2026-12-23: T5+T22 anim script only. Caller holds editor.lock.
cd /f/UnrealProjects/Nomads
P=nomads_v1/Saved/QA/ms2-anim/progress.txt
echo "$(date -u +%T) start t5_t22" >> $P
powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "F:/UnrealProjects/Nomads/Notes/ms2-anim-tests/verify_t5_t22_anim.py" -Result "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-anim/${QA_TAG:-t5_t22}.json" -Log "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-anim/run_t5_t22_${QA_TAG:-2}.log" -TimeoutSec 1500 >> $P 2>&1
echo "$(date -u +%T) ALL DONE" >> $P
