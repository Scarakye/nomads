#!/bin/bash
# MS2 art tests (T8 fog, T15 fire, T16 markers, T17 pond): Editor part, then (for t8_fog, t15_fire, t17_pond) the picture analysis with Blender's Python.
# Usage: bash Notes/qa-harness/run_ms2_art.sh t8_fog [t15_fire t16_markers t17_pond ...]   Caller holds editor.lock (one Editor per call; two calls may run side by side).
# Results: nomads_v1/Saved/QA/ms2-art/<t>.json (Editor part), <t>_images.json (pictures), run_<name>.log. Progress: Saved/QA/ms2-art/progress.txt
cd /f/UnrealProjects/Nomads
W=F:/UnrealProjects/Nomads; O=$W/nomads_v1/Saved/QA/ms2-art; P=nomads_v1/Saved/QA/ms2-art/progress.txt
BL="C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe"
mkdir -p nomads_v1/Saved/QA/ms2-art
for t in "$@"; do
  short=${t%%_*}; echo "$(date -u +%T) start $t" >> $P
  powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "$W/Notes/ms2-art-tests/verify_$t.py" -Result "$O/$short.json" -Log "$O/run_$t.log" -TimeoutSec 900 >> $P 2>&1
  [ -f Notes/ms2-art-tests/analyse_$short.py ] && [ -f nomads_v1/Saved/QA/ms2-art/$short.json ] && "$BL" -B Notes/ms2-art-tests/analyse_$short.py >> $P 2>&1
  echo "$(date -u +%T) done $t" >> $P; sleep 5
done
echo "$(date -u +%T) ART DONE" >> $P
