#!/bin/bash
# QA 2026-12-23: t6_space 3x alone, then 3x beside a gather_anim Editor. One editor.lock. Results: nomads_v1/Saved/QA/space-trial/
cd /f/UnrealProjects/Nomads; L=Notes/producer/locks; O=nomads_v1/Saved/QA/space-trial; mkdir -p $O
SP=F:/UnrealProjects/Nomads; R=nomads_v1/Saved/QA/ms1-t5-t6/result.json
for i in $(seq 1 240); do   # 2 h, every 30 s
  [ ! -e $L/build.lock ] && [ ! -e $L/editor.lock ] && ! tasklist | grep -qi "UnrealEditor" && {
    set -o noclobber; echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"space trial 1 and 2 Editors"}' > $L/editor.lock 2>/dev/null && { set +o noclobber; break; }; set +o noclobber; }
  sleep 30
done
[ -f $L/editor.lock ] && grep -q '"QA"' $L/editor.lock || { echo "GAVE UP: lock still taken: $(cat $L/editor.lock)" > $O/status.txt; exit 1; }
hl() { powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script $SP/$1 -Result $SP/$2 -Log $SP/$3 -TimeoutSec 1500 > $3.drv 2>&1; }
for i in 1 2 3; do
  QA_CASE=space hl Notes/ms1-t5-t6-tests/verify_ms1_t5_t6.py $R $O/one_$i.log; cp $R $O/one_$i.json
done
echo "part1 done" > $O/status.txt
if tasklist | grep -qi "UnrealEditor.exe"; then echo "part2 skipped: another Editor open" >> $O/status.txt; rm -f $L/editor.lock; exit 0; fi
for i in 1 2 3; do
  ( sleep 10; QA_CASE=space hl Notes/ms1-t5-t6-tests/verify_ms1_t5_t6.py $R $O/two_$i.log; cp $R $O/two_$i.json ) &
  hl Notes/gather-anim-tests/verify_gather_anim.py nomads_v1/Saved/QA/gather-anim/result.json $O/gather_$i.log
  wait
done
echo "part2 done" >> $O/status.txt
rm -f $L/editor.lock
