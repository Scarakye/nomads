#!/bin/bash
# T16 re-test of the real old-lookup case only (QA_ONLY=scratch), real project, own lock. Result nomads_v1/Saved/QA/ms3-art2/t16_scratch.json
cd "$(dirname "$0")/../.." || exit 1
W=$(pwd -W 2>/dev/null || pwd); W=${W//\\//}; O=$W/nomads_v1/Saved/QA/ms3-art2; L=Notes/producer/locks; mkdir -p "$O" $L
[ -f $L/build.lock ] && { echo "STOP: build.lock held"; exit 1; }
[ "$(tasklist | grep -ci '^UnrealEditor')" -ge 2 ] && { echo "STOP: two Editors open"; exit 1; }
set -o noclobber
echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"T16 old lookup real case"}' > $L/editor.lock || { echo "waiting for the Editor"; exit 1; }
set +o noclobber; trap 'rm -f $L/editor.lock' EXIT
export QA_ONLY=scratch
powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "$W/Notes/ms3-art-tests/verify_ms3_t16.py" -Result "$O/t16_scratch.json" -Log "$O/run_t16_scratch.log" -TimeoutSec 300
rm -f $L/editor.lock
python - "$O/t16_scratch.json" <<'PY'
import json, os, sys
p = sys.argv[1]
if not os.path.exists(p): print("NO RESULT"); sys.exit()
d = json.load(open(p, encoding="utf-8-sig")); c = d.get("checks", {}); bad = [k for k, v in c.items() if not v.startswith("PASS")]
print("t16_scratch", "%d/%d" % (len(c) - len(bad), len(c)), "errors:", d.get("errors"))
for k in bad: print("  RED", k, "->", c[k][:300])
PY
