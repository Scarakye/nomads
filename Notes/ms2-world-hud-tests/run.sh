# bash run.sh <script without .py> <result json under Saved/QA/ms2-world-hud> "<purpose>" [timeout s] [game]
# Takes editor.lock (waits for it), runs, frees the lock. Normal: headless Editor. "game": the game itself at 1920x1080, only for GPU times and only
# when no other Unreal runs. The lock stays if the game's process hangs at exit ("STUCK"): tell the Producer, then delete it.
H=/f/UnrealProjects/Nomads; W=F:/UnrealProjects/Nomads; L=$H/Notes/producer/locks
R=qa-harness/run_headless.ps1; X=
[ "$5" = game ] && R=ms2-world-hud-tests/run_game.ps1 && X=-Alone
while [ -f $L/editor.lock ] || [ -f $L/build.lock ]; do sleep 3; done
echo "{\"holder\":\"${HOLDER:-world-hud-2}\",\"since\":\"$(date -u +%FT%TZ)\",\"purpose\":\"$3\"}" > $L/editor.lock
powershell -NoProfile -ExecutionPolicy Bypass -File $W/Notes/$R $W/Notes/ms2-world-hud-tests/$1.py $W/nomads_v1/Saved/QA/ms2-world-hud/$2 $W/nomads_v1/Saved/Logs/ms2_$1.log ${4:-420} $X
[ $? = 3 ] || rm -f $L/editor.lock
