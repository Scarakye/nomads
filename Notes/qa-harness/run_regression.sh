#!/bin/bash
# MS1 full regression, one editor.lock for the whole sequence (QA, 2026-12-23). Plan and minutes: Notes/qa.md "Regression plan".
# Usage: bash Notes/qa-harness/run_regression.sh [group]   group = fast | behaviour | t5t6 | all (default all)
# Each script writes its own result.json (path fixed in the script); this copies it to nomads_v1/Saved/QA/regression/<name>.json.
cd /f/UnrealProjects/Nomads
G=${1:-all}; OUT=nomads_v1/Saved/QA/regression; mkdir -p $OUT
run() { # name script resultpath [env assignments...]
  local n=$1 s=$2 r=$3; shift 3
  env "$@" powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script F:/UnrealProjects/Nomads/$s -Result F:/UnrealProjects/Nomads/$r -Log F:/UnrealProjects/Nomads/$OUT/$n.log -TimeoutSec 1500 > $OUT/$n.drv 2>&1
  cp $r $OUT/$n.json 2>/dev/null
  echo "$n: $(python -c "import json;print(json.load(open('$OUT/$n.json',encoding='utf-8-sig'))['summary'])" 2>&1 | tail -1)" >> $OUT/summary.txt
}
set -o noclobber
if ! echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"MS1 regression '$G'"}' > Notes/producer/locks/editor.lock; then echo "waiting for the Editor: $(cat Notes/producer/locks/editor.lock)"; exit 1; fi
set +o noclobber
: > $OUT/summary.txt
if [ $G = fast ] || [ $G = all ]; then
  run lane_b      Notes/ms1-lane-b-tests/verify_lane_b.py                 nomads_v1/Saved/QA/ms1-lane-b/result.json            # ~2 min, incl. 47 time-panel checks
  run weather     Notes/weather-panel-tests/verify_weather_panel.py       nomads_v1/Saved/WeatherPanelTest/result.json         # ~1.5 min
  run morph       Notes/hud-morph-tests/verify_random_morph_headless.py   nomads_v1/Saved/QA/random-morph/result.json          # ~2 min, ported, first run
  run gather_anim Notes/gather-anim-tests/verify_gather_anim.py           nomads_v1/Saved/QA/gather-anim/result.json           # ~3 min
fi
if [ $G = behaviour ] || [ $G = all ]; then
  run batch3      Notes/behaviour-tests/verify_batch3_headless.py         nomads_v1/Saved/QA/behaviour/result.json             # ~2 min
  run t3_t4       Notes/behaviour-tests/verify_ms1_t3_t4.py               nomads_v1/Saved/QA/ms1-t3-t4/result.json QA_ONLY=a QA_RESULT=F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-t3-t4/result.json   # ~7 min, no soak
fi
if [ $G = t5t6 ] || [ $G = all ]; then
  for c in night_large roll space spacerest other; do
    run t5t6_$c   Notes/ms1-t5-t6-tests/verify_ms1_t5_t6.py               nomads_v1/Saved/QA/ms1-t5-t6/result.json QA_CASE=$c   # ~15 min together
  done
fi
rm -f Notes/producer/locks/editor.lock
echo ALLDONE >> $OUT/summary.txt
