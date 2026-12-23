#!/bin/bash
# Chain after lane B of run_ms2_build3.sh: art tests, then lane B's exposure pictures (T7 fires, T1 steadiness). Caller holds editor.lock.
cd /f/UnrealProjects/Nomads
P=nomads_v1/Saved/QA/ms2-build3/progress.txt
until grep -q "LANE B DONE" $P; do sleep 5; done
bash Notes/qa-harness/run_ms2_art.sh t8_fog t17_pond t16_markers t15_fire
W=F:/UnrealProjects/Nomads
echo "$(date -u +%T) start measure_exposure fires,steady" >> $P
EXPO_TAG=qa_build3 EXPO_CASE=fires,steady powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "$W/Notes/ms2-world-hud-tests/measure_exposure.py" -Result "$W/nomads_v1/Saved/QA/ms2-world-hud/qa_build3/index.json" -Log "$W/nomads_v1/Saved/QA/ms2-build3/exposure.log" -TimeoutSec 1200 >> $P 2>&1
echo "$(date -u +%T) done measure_exposure" >> $P
echo "$(date -u +%T) CHAIN DONE" >> $P
