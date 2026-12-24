# bash run_qa.sh <script without .py> [extra Editor args] : run one of this folder's tests in the TEST COPY (run from anywhere).
# Unlike run.sh: the lock is taken atomically, and the run is refused when the copy's scripts still point at the real
# project (another session's sync was rewriting them, so the Editor would open the wrong project).
C=/f/UnrealProjects/Nomads-test; W=F:/UnrealProjects/Nomads-test
# MODE=real runs in the real project (its own lock, no sync; tests save nothing)
[ "$MODE" = real ] && { C=/f/UnrealProjects/Nomads; W=F:/UnrealProjects/Nomads; }
L=$C/Notes/producer/locks/editor.lock
PS1=$C/Notes/qa-harness/run_headless.ps1
while true; do
  while [ -f $L ] || [ -f $C/Notes/producer/locks/build.lock ] || [ $(tasklist | grep -ci UnrealEditor) -ge 2 ]; do sleep 7; done
  [ "$MODE" = real ] || python F:/UnrealProjects/Nomads/Notes/qa-harness/sync_test_copy.py tests || { sleep 7; continue; }
  ( set -o noclobber; echo "{\"holder\":\"ms3-a\",\"since\":\"$(date -u +%FT%TZ)\",\"purpose\":\"test lane B: $1\"}" > $L ) 2>/dev/null || continue
  sleep 8   # a sync that started just before the lock finishes its path rewrite
  if [ "$MODE" != real ] && grep -qE 'UnrealProjects[\\/]+Nomads([\\/"'"'"']|$)' $PS1 $C/Notes/ms3-hud-tests/$1.py $C/Notes/qa-harness/qa_harness.py; then
    echo "copy still points at the real project: retry"; rm -f $L; sleep 7; continue
  fi
  mkdir -p $C/nomads_v1/Saved/QA/ms3-hud
  break
done
EXTRA=$2
if [ -n "$EXTRA" ]; then
  # own runner with other window arguments (the shared one has a fixed 1920x1080)
  sed "s/'-ResX=1920', '-ResY=1080'/$EXTRA/" $PS1 > $C/nomads_v1/Saved/QA/ms3-hud/run_custom.ps1
  PS1=$C/nomads_v1/Saved/QA/ms3-hud/run_custom.ps1
fi
powershell -NoProfile -ExecutionPolicy Bypass -File ${PS1/\/f\//F:/} $W/Notes/ms3-hud-tests/$1.py $W/nomads_v1/Saved/QA/ms3-hud/$1.json $W/nomads_v1/Saved/Logs/ms3_$1.log -TimeoutSec 1500
# only remove the lock if it is still ours
grep -q '"ms3-a"' $L 2>/dev/null && rm -f $L
