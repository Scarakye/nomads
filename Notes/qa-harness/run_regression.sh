#!/bin/bash
# MS1 full regression, one editor.lock for the whole sequence (QA, 2026-12-23). Plan and minutes: Notes/qa.md "Regression plan".
# Usage: bash Notes/qa-harness/run_regression.sh [group] [editors]
#   group = fast | behaviour | t5t6 | ms2 | all (default all). ms2 = the MS2 scripts (added 2026-12-23, NOT RUN YET as a group); all = MS1 + MS2
#   editors = 1 (default) | 2: two headless Editors side by side, for a full regression (see Notes/producer/locks.md)
# Each script writes its own result.json (path fixed in the script); this copies it to nomads_v1/Saved/QA/regression/<name>.json
# (regression-2/ with two Editors, so the one-Editor results stay for comparing).
cd /f/UnrealProjects/Nomads
G=${1:-all}; N=${2:-1}; ONE=nomads_v1/Saved/QA/regression; OUT=$ONE; [ $N = 2 ] && OUT=$ONE-2; mkdir -p $OUT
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
# --- MS2 scripts (added 2026-12-23; the function names are new, not yet run through this file). Seconds: rough, from the single runs in Notes/qa.md.
ms2_t4()      { run ms2_t4      Notes/ms2-behaviour-tests/verify_t4_rescue.py           nomads_v1/Saved/QA/ms2-behaviour/t4.json; }
ms2_t2()      { run ms2_t2      Notes/ms2-behaviour-tests/verify_t2_gather.py           nomads_v1/Saved/QA/ms2-behaviour/t2.json; }
ms2_t3()      { run ms2_t3      Notes/ms2-behaviour-tests/verify_t3_needs.py            nomads_v1/Saved/QA/ms2-behaviour/t3.json; }
ms2_t6()      { run ms2_t6      Notes/ms2-behaviour-tests/verify_t6_fire.py             nomads_v1/Saved/QA/ms2-behaviour/t6.json; }
ms2_b2()      { run ms2_b2      Notes/ms2-behaviour-tests/verify_b2_stretch.py          nomads_v1/Saved/QA/ms2-behaviour/b2.json
                run ms2_b2gaps  Notes/ms2-behaviour-tests/verify_b2_gaps.py             nomads_v1/Saved/QA/ms2-behaviour/b2_gaps.json; }
ms2_anim()    { run ms2_anim    Notes/ms2-anim-tests/verify_t5_t22_anim.py              nomads_v1/Saved/QA/ms2-anim/t5_t22.json; }              # ~12 min
ms2_hud()     { run ms2_hud     Notes/ms2-world-hud-tests/verify_ms2_hud.py             nomads_v1/Saved/QA/ms2-world-hud/hud.json
                run ms2_t5_list Notes/ms2-world-hud-tests/verify_ms2_t5_list.py         nomads_v1/Saved/QA/ms2-world-hud/t5_list.json; }
ms2_piles()   { run ms2_piles   Notes/ms2-stockpile-tests/verify_t13_piles.py           nomads_v1/Saved/QA/ms2-stockpile/t13.json; }
ms2_art()     { for t in t8_fog t15_fire t16_markers t17_pond t1_still; do   # the picture analysis (Blender) is not part of this: run run_ms2_art.sh for it
                run ms2_art_$t Notes/ms2-art-tests/verify_$t.py nomads_v1/Saved/QA/ms2-art/${t%%_*}.json; done; }
ms2_anat()    { for t in t19 t20 t21; do run ms2_anat_$t Notes/ms2-anatomy-tests/verify_$t.py nomads_v1/Saved/QA/ms2-anatomy/$t.json; done; }   # t19+t20 only test; t21 needs the Gym map
case "$G:$N" in
  fast:1)      A="lane_b weather morph gather_anim knowledge gen_session"; B="" ;;
  behaviour:1) A="batch3 t3_t4"; B="" ;;
  t5t6:1)      A="t5t6"; B="" ;;
  ms2:1)       A="ms2_t4 ms2_t2 ms2_t3 ms2_t6 ms2_b2 ms2_piles ms2_anat ms2_anim ms2_hud ms2_art"; B="" ;;
  all:1)       A="lane_b weather morph gather_anim knowledge gen_session batch3 t3_t4 t5t6 ms2_t4 ms2_t2 ms2_t3 ms2_t6 ms2_b2 ms2_piles ms2_anat ms2_anim ms2_hud ms2_art"; B="" ;;
  fast:2)      A="gather_anim knowledge"; B="lane_b weather morph gen_session" ;;
  behaviour:2) A="t3_t4"; B="batch3" ;;
  ms2:2)       A="ms2_t4 ms2_t2 ms2_t3 ms2_t6 ms2_b2 ms2_piles ms2_anat"; B="ms2_anim ms2_hud ms2_art" ;;
  final:2)     A="t3_t4 gather_anim ms2_t4 ms2_t2 ms2_t3 ms2_t6 ms2_b2 ms2_piles ms2_anat"; B="t5t6 lane_b ms2_anim ms2_hud ms2_art" ;;   # the 4 corrected MS1 scripts + group ms2, one lock (2026-12-23)
  rerun:2)     A="t3_t4 ms2_art"; B="lane_b ms2_hud ms2_anat gather_anim" ;;   # MS3 final regression, second round: scripts with unexplained or corrected reds (2026-12-24)
  all:2)       A="t3_t4 gather_anim batch3 knowledge ms2_t4 ms2_t2 ms2_t3 ms2_t6 ms2_b2 ms2_piles ms2_anat"; B="t5t6 lane_b weather morph gen_session ms2_anim ms2_hud ms2_art" ;;   # about 540 s and 495 s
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
