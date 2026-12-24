#!/bin/bash
# MS3 world maps (QA, 2026-12-24): runs ONE script of Notes/ms3-world-qa-tests/ in a windowless Editor on Lvl_World (or another level), REAL PROJECT, under its editor.lock. Saves nothing.
# Usage: cd /f/UnrealProjects/Nomads && bash Notes/qa-harness/run_ms3_world.sh <script-name-without-.py> <timeout-s> [level] [QA_CASE]
# Result nomads_v1/Saved/QA/ms3-world/<script>[_<case>].json, log .log. Lock taken with noclobber and removed also after a failure. Refuses with build.lock or two Editors open.
cd "$(dirname "$0")/../.." || exit 1
W=$(pwd -W 2>/dev/null || pwd); W=${W//\\//}
# QA_COPY=1: run in the test copy instead (sync the scripts first: python Notes/qa-harness/sync_test_copy.py tests, from the real project)
if [ -n "$QA_COPY" ]; then cd /f/UnrealProjects/Nomads-test || exit 1; W=F:/UnrealProjects/Nomads-test; else case "$W" in */Nomads) ;; *) echo "STOP: run in the real project"; exit 1;; esac; fi
S=$1; TO=${2:-600}; LEVEL=${3:-/Game/Maps/Lvl_World}; CASE=$4
O=$W/nomads_v1/Saved/QA/ms3-world; LOCKS=Notes/producer/locks; mkdir -p "$O" "$LOCKS"
N=$S; [ -n "$CASE" ] && N=${S}_$CASE
if [ -f $LOCKS/build.lock ]; then echo "STOP: build.lock held: $(cat $LOCKS/build.lock)"; exit 1; fi
if [ "$(tasklist | grep -ci '^UnrealEditor')" -ge 2 ]; then echo "STOP: two Editors already open"; exit 1; fi
set -o noclobber
if ! echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"MS3 world maps '$N'"}' > $LOCKS/editor.lock; then echo "waiting for the Editor: $(cat $LOCKS/editor.lock)"; exit 1; fi
set +o noclobber
trap 'rm -f $LOCKS/editor.lock' EXIT
rm -f "$O/$N.json"
export NOMADS_RESULT="$O/$N.json" QA_CASE="$CASE"
powershell -NoProfile -ExecutionPolicy Bypass -Command "
\$a = @('$W/nomads_v1/nomads_v1.uproject', '$LEVEL', '-ExecCmds=\"py $W/Notes/ms3-world-qa-tests/$S.py\"', '-RenderOffscreen', '-ResX=1280', '-ResY=720', '-unattended', '-nosplash', '-nosound', '-NoSteam', '-abslog=$O/$N.log')
\$p = Start-Process 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' -ArgumentList \$a -PassThru -WindowStyle Hidden
\$t = 0; \$g = 40
while (\$t -lt $TO -and -not \$p.HasExited -and \$g -gt 0) { Start-Sleep 1; \$t++; if (Test-Path '$O/$N.json') { \$g-- } }
if (-not \$p.HasExited) { Stop-Process -Id \$p.Id -Force -ErrorAction SilentlyContinue; 'STOPPED after ' + \$t + ' s' } else { 'exited after ~' + \$t + ' s' }
\$id = \$p.Id; \$w = 0; while (\$w -lt 60 -and (Get-CimInstance Win32_Process -Filter \"ProcessId=\$id\")) { Start-Sleep 1; \$w++ }
"
rm -f $LOCKS/editor.lock
python - "$O/$N.json" <<'PY'
import json, os, sys
p = sys.argv[1]
if not os.path.exists(p): print("NO RESULT FILE"); sys.exit()
d = json.load(open(p, encoding="utf-8-sig")); c = d.get("checks", {})
bad = [k for k, v in c.items() if not v.startswith("PASS")]
print(os.path.basename(p), "%d/%d green" % (len(c) - len(bad), len(c)), "| errors:", d.get("errors"))
for k in bad: print("  RED", k, "->", c[k][:200])
PY
