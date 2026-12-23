#!/bin/bash
# QA 2026-12-23: MS2 build 2, lane A part 1. Takes and releases editor.lock itself. One headless Editor at a time.
cd /f/UnrealProjects/Nomads
L=Notes/producer/locks/editor.lock
set -o noclobber
if echo "{\"holder\":\"qa\",\"since\":\"$(date -u +%FT%TZ)\",\"purpose\":\"MS2 build 2 lane A tests\"}" > $L; then
  set +o noclobber
  bash Notes/qa-harness/run_ms2_lane_a.sh b2_stretch t4_rescue t6_fire t2_gather
  bash Notes/qa-harness/run_ms2_t5t22_t4.sh
  rm -f $L
  echo "$(date -u +%T) LOCK RELEASED" >> nomads_v1/Saved/QA/ms2-behaviour/progress.txt
else
  echo "waiting for the Editor: lock held" >> nomads_v1/Saved/QA/ms2-behaviour/progress.txt
fi
