#!/bin/bash
# One run each of the two ports added to run_regression.sh (QA, MS2 build 3). Caller holds editor.lock. Results: nomads_v1/Saved/QA/ms2-build3/ports_*.json
cd /f/UnrealProjects/Nomads; W=F:/UnrealProjects/Nomads; O=nomads_v1/Saved/QA/ms2-build3
for x in "knowledge Notes/knowledge-tests/verify_batch2_headless.py nomads_v1/Saved/QA/knowledge/result.json" "gen_session Notes/morph-gen-tests/check_session_headless.py nomads_v1/Saved/QA/gen-session/result.json"; do
  set -- $x
  powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script $W/$2 -Result $W/$3 -Log $W/$O/ports_$1.log -TimeoutSec 600 >> $O/progress.txt 2>&1
  cp $3 $O/ports_$1.json
done
echo "$(date -u +%T) PORTS DONE" >> $O/progress.txt
