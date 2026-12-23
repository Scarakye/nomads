#!/bin/bash
# MS1 full regression, one editor.lock for the whole sequence (QA, 2026-12-23). Plan and minutes: Notes/qa.md "Regression plan".
# Usage: bash Notes/qa-harness/run_regression.sh [group] [editors]
#   group = fast | behaviour | t5t6 | all (default all)
#   editors = 1 (default) | 2: two headless Editors side by side, for a full regression (see Notes/producer/locks.md)
# Each script writes its own result.json (path fixed in the script); this copies it to nomads_v1/Saved/QA/regression/<name>.json
# (regression-2/ with two Editors, so the one-Editor results stay for comparing).
cd /f/UnrealProjects/Nomads
G=${1:-all}; N=${2:-1}; ONE=nomads_v1/Saved/QA/regression; OUT=$ONE; [ $N = 2 ] && OUT=$ONE-redo; mkdir -p $OUT
LOCKS=Notes/producer/locks
run() { # name script resultpath [env assignments...]
  local n=$1 s=$2 r=$3 t0=$SECONDS; shift 3
  env "$@" powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script F:/UnrealProjects/Nomads/$s -Result F:/UnrealProjects/Nomads/$r -Log F:/UnrealProjects/Nomads/$OUT/$n.log -TimeoutSec 1500 > $OUT/$n.drv 2>&1
  rm -f $OUT/$n.json; cp $r $OUT/$n.json 2>/dev/null
  echo "$n: $(python -c "import json;print(json.load(open('$OUT/$n.json',encoding='utf-8-sig'))['summary'])" 2>&1 | tail -1) · $((SECONDS-t0)) s" >> $OUT/summary.txt
}
# One function per script. Seconds: measured on build 9, one Editor.
lane_b()      { run lane_b      Notes/ms1-lane-b-tests/verify_lane_b.py                 nomads_v1/Saved/QA/ms1-lane-b/result.json; }            # 111, incl. 47 time-panel checks
weather()     { run weather     Notes/weather-panel-tests/verify_weather_panel.py       nomads_v1/Saved/WeatherPanelTest/result.json; }         # 45
morph()       { run morph       Notes/hud-morph-tests/verify_random_morph_headless.py   nomads_v1/Saved/QA/random-morph/result.json; }          # 36
gather_anim() { run gather_anim Notes/gather-anim-tests/verify_gather_anim.py           nomads_v1/Saved/QA/gather-anim/result.json; }           # 177
batch3()      { run batch3      Notes/behaviour-tests/verify_batch3_headless.py         nomads_v1/Saved/QA/behaviour/result.json; }             # 60
t3_t4()       { run t3_t4       Notes/behaviour-tests/verify_ms1_t3_t4.py               nomads_v1/Saved/QA/ms1-t3-t4/result.json QA_ONLY=a QA_RESULT=F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-t3-t4/result.json; }   # 243, no soak
knowledge()   { run knowledge   Notes/knowledge-tests/verify_batch2_headless.py         nomads_v1/Saved/QA/knowledge/result.json; }             # 18, ~1 min (added 2026-12-23, MS2 build 3)
gen_session() { run gen_session Notes/morph-gen-tests/check_session_headless.py         nomads_v1/Saved/QA/gen-session/result.json; }           # 23, ~0.5 min, no PIE (added 2026-12-23, MS2 build 3)
t5t6()        { for c in night_large roll space spacerest other; do   # 273 together. One result file for all five: never split them over two Editors
                run t5t6_$c Notes/ms1-t5-t6-tests/verify_ms1_t5_t6.py                   nomads_v1/Saved/QA/ms1-t5-t6/result.json QA_CASE=$c; done; }
case "$G:$N" in
  fast:1)      A="lane_b weather morph gather_anim knowledge gen_session"; B="" ;;
  behaviour:1) A="batch3 t3_t4"; B="" ;;
  t5t6:1)      A="t5t6"; B="" ;;
  all:1)       A="lane_b weather morph gather_anim knowledge gen_session batch3 t3_t4 t5t6"; B="" ;;
  fast:2)      A="gather_anim knowledge"; B="lane_b weather morph gen_session" ;;
  behaviour:2) A="t3_t4"; B="batch3" ;;
  redo:2)      A="t3_t4 gather_anim"; B="lane_b t5t6" ;;
  all:2)       A="t3_t4 gather_anim batch3 knowledge"; B="t5t6 lane_b weather morph gen_session" ;;   # about 540 s and 495 s
  *) echo "Unknown: group '$G' with $N Editor(s). See the usage at the top."; exit 1 ;;
esac
if [ -e $LOCKS/build.lock ]; then echo "waiting for the build: $(cat $LOCKS/build.lock)"; exit 1; fi
if [ $N = 2 ] && tasklist | grep -qi '^UnrealEditor'; then echo "Another Editor is open. Two test Editors need up to 13 GB of memory, so run this with 1."; exit 1; fi
set -o noclobber
if ! echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"MS1 regression '$G', '$N' Editor(s)"}' > $LOCKS/editor.lock; then echo "waiting for the Editor: $(cat $LOCKS/editor.lock)"; exit 1; fi
set +o noclobber
: > $OUT/summary.txt; T0=$SECONDS
( for t in $A; do $t; done ) &
[ -n "$B" ] && ( sleep 10; for t in $B; do $t; done ) &   # 10 s apart, so the two Editors don't load at the same moment
wait
rm -f $LOCKS/editor.lock
if [ $N = 2 ]; then python - $ONE $OUT >> $OUT/summary.txt <<'PY'
import glob, json, os, sys
one, two = sys.argv[1:]
load = lambda p: {k: v[:4] for k, v in json.load(open(p, encoding="utf-8-sig")).get("checks", {}).items()}
for p in sorted(glob.glob(two + "/*.json")):
    q = os.path.join(one, os.path.basename(p))
    a, b = (load(q) if os.path.exists(q) else {}), load(p)
    for k in sorted(set(a) | set(b)):
        if a.get(k) != b.get(k):
            print("DIFFERENT " + os.path.basename(p)[:-5] + "." + k + ": one Editor " + str(a.get(k)) + ", two Editors " + str(b.get(k)))
PY
fi
echo "ALLDONE · $((SECONDS-T0)) s" >> $OUT/summary.txt
