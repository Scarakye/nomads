#!/bin/bash
# MS3 final regression, step 2 (QA 2026-12-24): MS3's own scripts that last ran before build 11 / touch the code changed since. Test copy, two Editors, one editor.lock.
# Usage: bash Notes/qa-harness/run_ms3_final.sh      Results: nomads_v1/Saved/QA/ms3-final/<name>.json + summary.txt (in the copy)
C=/f/UnrealProjects/Nomads-test; W=F:/UnrealProjects/Nomads-test; cd $C
L=Notes/producer/locks/editor.lock; OUT=nomads_v1/Saved/QA/ms3-final; mkdir -p $OUT
if [ -e Notes/producer/locks/build.lock ] || tasklist | grep -qi '^UnrealEditor'; then echo "busy"; exit 1; fi
set -o noclobber
if ! echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"MS3 final regression step 2"}' > $L; then echo "waiting for the Editor: $(cat $L)"; exit 1; fi
set +o noclobber
: > $OUT/summary.txt
run() { # name script result [timeout]
  local n=$1 t0=$SECONDS
  powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script $W/$2 -Result $W/$3 -Log $W/$OUT/$n.log -TimeoutSec ${4:-600} > $OUT/$n.drv 2>&1
  rm -f $OUT/$n.json; cp $3 $OUT/$n.json 2>/dev/null
  echo "$n: $(python -c "import json;d=json.load(open('$OUT/$n.json',encoding='utf-8-sig'));print(d.get('summary') or str(len(d.get('checks',{})))+' checks')" 2>&1 | tail -1) · $((SECONDS-t0)) s" >> $OUT/summary.txt
}
( run b1 Notes/ms3-behaviour-tests/verify_b1.py Notes/ms3-behaviour-tests/b1_result.json 500
  run t2t3 Notes/ms3-behaviour-tests/verify_t2t3.py Notes/ms3-behaviour-tests/t2t3_result.json 500
  run t14t15 Notes/ms3-behaviour-tests/verify_t14t15.py Notes/ms3-behaviour-tests/t14t15_result.json 500
  run t22_pack Notes/ms3-behaviour-tests/verify_t22_pack.py Notes/ms3-behaviour-tests/t22_pack_result.json 600 ) &
( sleep 10
  run flow_qa Notes/ms3-hud-tests/qa_lane_b_flow.py nomads_v1/Saved/QA/ms3-hud/qa_lane_b_flow.json 700
  run flow_verify Notes/ms3-hud-tests/verify_ms3_flow.py nomads_v1/Saved/QA/ms3-hud/verify_ms3_flow.json 700
  QA_CASE=rescue QA_RESULT=$W/nomads_v1/Saved/QA/ms1-t3-t4/rescue.json run t3t4_rescue Notes/behaviour-tests/verify_ms1_t3_t4.py nomads_v1/Saved/QA/ms1-t3-t4/rescue.json 700 ) &
wait
rm -f $L
echo "ALLDONE · $SECONDS s" >> $OUT/summary.txt
