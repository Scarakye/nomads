#!/bin/bash
# MS4 final regression, part 2 (QA, 2026-12-28): the reruns of red old checks and every MS4 script, once, on the test copy, two Editors, one editor.lock.
# Usage: bash Notes/qa-harness/run_ms4_final.sh            (from anywhere; works in the test copy)
# Jobs are taken from a shared list by two workers (mkdir claims a job), so the Editors never idle. Results: nomads_v1/Saved/QA/ms4-b14/ in the copy
# (<job>.json for scripts that take NOMADS_RESULT, else their own result file, listed in summary.txt), logs <job>.log, one line per job in summary.txt.
cd /f/UnrealProjects/Nomads-test || exit 1
R=F:/UnrealProjects/Nomads-test; OUT=nomads_v1/Saved/QA/ms4-b14; L=Notes/producer/locks
# ONLY="name1 name2" runs just those jobs; WORKERS=1 uses one Editor; SUM=<file> writes the summary lines there (default summary.txt)
SUMF=$OUT/${SUM:-summary.txt}
mkdir -p $OUT; rm -rf $OUT/claims; mkdir -p $OUT/claims; : > $SUMF
if [ -e $L/build.lock ] || [ -e $L/editor.lock ]; then echo "waiting for a lock: $(cat $L/editor.lock 2>/dev/null)"; exit 1; fi
if tasklist | grep -qi '^UnrealEditor'; then echo "another Editor is open"; exit 1; fi
echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"MS4 final regression part 2, 2 Editors"}' > $L/editor.lock
JOBS=(
# name|script (relative to copy)|level|timeout|result (own file; NOMADS_RESULT is set to $OUT/<name>.json for all)|env...
"b14_t13|Notes/ms4-qa-tests/verify_ms4_qa_b14.py|/Game/Maps/Lvl_Gym|1500|Notes/ms4-qa-tests/qa_b14_result_t13.json|NOMADS_CASES=t13 NOMADS_SUFFIX=_t13"
"b14_rest|Notes/ms4-qa-tests/verify_ms4_qa_b14.py|/Game/Maps/Lvl_Gym|1500|Notes/ms4-qa-tests/qa_b14_result_rest.json|NOMADS_CASES=zone,sleep,group NOMADS_SUFFIX=_rest"
"rerun_lane_b|Notes/ms1-lane-b-tests/verify_lane_b.py|/Game/Maps/Lvl_Gym|900|nomads_v1/Saved/QA/ms1-lane-b/result.json|"
"rerun_t20|Notes/ms2-anatomy-tests/verify_t20.py|/Game/Maps/Lvl_Gym|900|nomads_v1/Saved/QA/ms2-anatomy/t20.json|"
"b13_full|Notes/ms4-qa-tests/verify_ms4_qa_b13.py|/Game/Maps/Lvl_Gym|1200|Notes/ms4-qa-tests/qa_b13_result.json|"
"t6_t7_qa|Notes/ms4-behaviour-tests/verify_ms4_t6_t7_qa.py|/Game/Maps/Lvl_Gym|1800|Notes/ms4-behaviour-tests/ms4_t6_t7_qa_result.json|"
"t12_qa|Notes/ms4-behaviour-tests/verify_ms4_t12_qa.py|/Game/Maps/Lvl_Gym|1200|Notes/ms4-behaviour-tests/ms4_t12_qa_result.json|"
"t8_qa|Notes/ms4-world-tests/verify_ms4_t8_qa.py|/Game/Maps/Lvl_World|900|$OUT/t8_qa.json|"
"t3_qa|Notes/ms4-world-tests/verify_ms4_t3_qa.py|/Game/Maps/Lvl_World|1200|$OUT/t3_qa.json|"
"t15_qa|Notes/ms4-world-tests/verify_ms4_t15_qa.py|/Game/Maps/Lvl_World|900|$OUT/t15_qa.json|"
"art|Notes/ms4-art-tests/verify_art.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-art-tests/verify_art_result.json|"
"menu_qa|Notes/ms4-menu-tests/verify_ms4_menu_qa.py|/Game/Maps/Lvl_Gym|600|nomads_v1/Saved/QA/ms4-menu/verify_ms4_menu_qa.json|"
"t5_qa|Notes/ms4-menu-tests/verify_ms4_t5_qa.py|/Game/Maps/Lvl_Gym|600|nomads_v1/Saved/QA/ms4-menu/verify_ms4_t5_qa.json|"
"t4_qa|Notes/ms4-menu-tests/verify_ms4_t4_qa.py|/Game/Maps/Lvl_Gym|900|nomads_v1/Saved/QA/ms4-menu/verify_ms4_t4_qa.json|"
"menu_world|Notes/ms4-menu-tests/verify_ms4_menu_world.py|/Game/Maps/Lvl_World|900|nomads_v1/Saved/QA/ms4-menu/verify_ms4_menu_world.json|"
"lane_t6_t7|Notes/ms4-behaviour-tests/verify_t6_t7.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-behaviour-tests/t6_t7_result.json|"
"lane_t9|Notes/ms4-behaviour-tests/verify_t9.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-behaviour-tests/t9_result.json|"
"lane_t12|Notes/ms4-behaviour-tests/verify_t12.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-behaviour-tests/t12_result.json|"
"lane_t12_orders|Notes/ms4-behaviour-tests/verify_t12_orders.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-behaviour-tests/t12_orders_result.json|"
"lane_t13|Notes/ms4-behaviour-tests/verify_t13.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-behaviour-tests/t13_result.json|"
"lane_t16_rescue|Notes/ms4-behaviour-tests/verify_t16_rescue.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-behaviour-tests/t16_rescue_result.json|"
"t14_build_search|Notes/ms4-search-tests/t14_build_search.py|/Game/Maps/Lvl_Gym|900|$OUT/t14_build_search.json|"
"t12_t14_site|Notes/ms4-search-tests/t12_t14_site_search.py|/Game/Maps/Lvl_World|700|$OUT/t12_t14_site.json|"
"t14_gives_up|Notes/ms4-search-tests/t14_gives_up.py|/Game/Maps/Lvl_World|900|$OUT/t14_gives_up.json|"
"lane_t8_pack|Notes/ms4-behaviour-tests/verify_t8_pack.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-behaviour-tests/t8_pack_result.json|"
"t12_qa_b|Notes/ms4-behaviour-tests/verify_ms4_t12_qa.py|/Game/Maps/Lvl_Gym|1200|Notes/ms4-behaviour-tests/ms4_t12_qa_result_b.json|NOMADS_SUFFIX=_b"
"t12_qa_c|Notes/ms4-behaviour-tests/verify_ms4_t12_qa.py|/Game/Maps/Lvl_Gym|1200|Notes/ms4-behaviour-tests/ms4_t12_qa_result_c.json|NOMADS_SUFFIX=_c"
"b13_group_a|Notes/ms4-qa-tests/verify_ms4_qa_b13.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-qa-tests/qa_b13_result_ga.json|NOMADS_CASES=group NOMADS_SUFFIX=_ga"
"b13_group_b|Notes/ms4-qa-tests/verify_ms4_qa_b13.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-qa-tests/qa_b13_result_gb.json|NOMADS_CASES=group NOMADS_SUFFIX=_gb"
"b13_group_c|Notes/ms4-qa-tests/verify_ms4_qa_b13.py|/Game/Maps/Lvl_Gym|900|Notes/ms4-qa-tests/qa_b13_result_gc.json|NOMADS_CASES=group NOMADS_SUFFIX=_gc"
)
worker() { # $1 = worker number
  local i=0 j
  for j in "${JOBS[@]}"; do
    i=$((i+1))
    mkdir $OUT/claims/$i 2>/dev/null || continue
    IFS='|' read -r name script level to result envs <<< "$j"
    if [ -n "$ONLY" ] && [[ " $ONLY " != *" $name "* ]]; then continue; fi
    local t0=$SECONDS res=$result
    [ "${result#\$OUT}" != "$result" ] && res=${result/\$OUT/$OUT}
    rm -f "$res" "$OUT/$name.json"
    env MSYS_NO_PATHCONV=1 NOMADS_RESULT=$R/$OUT/$name.json $envs powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_ed.ps1 -Script $R/$script -Log $R/$OUT/$name.log -Level $level -TimeoutSec $to > $OUT/$name.drv 2>&1
    [ -f "$res" ] && [ "$res" != "$OUT/$name.json" ] && cp "$res" "$OUT/$name.json"
    echo "$name: $(python -c "import json;d=json.load(open('$OUT/$name.json',encoding='utf-8-sig'));print(d.get('summary') or len(d.get('checks',{})))" 2>&1 | tail -1) · $((SECONDS-t0)) s · $(tail -1 $OUT/$name.drv)" >> $SUMF
  done
}
worker 1 &
if [ "${WORKERS:-2}" = 2 ]; then sleep 12; worker 2 & fi
wait
rm -f $L/editor.lock
echo "ALLDONE" >> $SUMF
