# bash run.sh <script without .py> <copy|real> "<purpose>" [timeout s]     (run from the real project)
# Takes that folder's editor.lock (waits for it), runs headless, frees the lock. Tests use the test copy (Notes/producer/locks.md);
# test copy only. Result: <folder>/nomads_v1/Saved/QA/ms4-menu/<script>.json
H=/f/UnrealProjects/Nomads; W=F:/UnrealProjects/Nomads
[ "$2" = copy ] && W=$W-test
L=$W/Notes/producer/locks
while true; do
  while [ -f $L/editor.lock ] || [ -f $L/build.lock ]; do sleep 5; done
  # test copy: refresh the scripts first (refuses while a lock is held: then wait again)
  [ "$2" != copy ] && break
  python F:/UnrealProjects/Nomads/Notes/qa-harness/sync_test_copy.py tests && break
  sleep 5
done
echo "{\"holder\":\"MS4 Menu\",\"since\":\"$(date -u +%FT%TZ)\",\"purpose\":\"$3\"}" > $L/editor.lock
powershell -NoProfile -ExecutionPolicy Bypass -File $W/Notes/qa-harness/run_headless.ps1 $W/Notes/ms4-menu-tests/$1.py $W/nomads_v1/Saved/QA/ms4-menu/$1.json $W/nomads_v1/Saved/Logs/ms4menu_$1.log ${4:-420}
rm -f $L/editor.lock
