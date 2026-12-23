#!/bin/bash
# T1 steadiness (lane B's measure_exposure.py case steady) repeated by QA, tags qa_s2, qa_s3. Caller holds editor.lock.
cd /f/UnrealProjects/Nomads; W=F:/UnrealProjects/Nomads; P=nomads_v1/Saved/QA/ms2-build3/progress.txt
for t in qa_s2 qa_s3; do
  echo "$(date -u +%T) start steady $t" >> $P
  EXPO_TAG=$t EXPO_CASE=steady powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "$W/Notes/ms2-world-hud-tests/measure_exposure.py" -Result "$W/nomads_v1/Saved/QA/ms2-world-hud/$t/index.json" -Log "$W/nomads_v1/Saved/QA/ms2-build3/exposure_$t.log" -TimeoutSec 600 >> $P 2>&1
  echo "$(date -u +%T) done steady $t" >> $P; sleep 5
done
echo "$(date -u +%T) STEADY DONE" >> $P
