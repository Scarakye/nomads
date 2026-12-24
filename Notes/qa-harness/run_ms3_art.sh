#!/bin/bash
# MS3 art batch in ONE turn (QA, 2026-12-24): one headless Editor, ~6 min, then the picture analysis (Blender's Python, Editor closed).
# Usage, from the REAL PROJECT:  cd /f/UnrealProjects/Nomads && bash Notes/qa-harness/run_ms3_art.sh [parts]
#   parts = comma list of assets,t13,fog,objects (default: all). Example: bash Notes/qa-harness/run_ms3_art.sh fog,objects
# Takes the copy's editor.lock itself (noclobber: if somebody holds it, it prints "waiting for the Editor: <holder>" and stops), releases it at the end.
# Result: nomads_v1/Saved/QA/ms3-art/result.json (+ t10_images.json from the analyser), log run_ms3_art.log, pictures in ms3-art/fog and ms3-art/objects.
# The Editor stops by itself when the script ends. The sync step has already swapped F:/UnrealProjects/Nomads for ...-test in the scripts.
cd "$(dirname "$0")/../.." || exit 1
W=$(pwd -W 2>/dev/null || pwd); W=${W//\\//}
O=$W/nomads_v1/Saved/QA/ms3-art; LOCKS=Notes/producer/locks
BL="C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe"
mkdir -p "$O" "$LOCKS"
# REAL PROJECT ONLY (Producer's exception 2026-12-24): refuse in any other folder, with a build running, or with two Editors already open (the limit is two in all).
case "$W" in */Nomads) ;; *) echo "STOP: run this in F:/UnrealProjects/Nomads (the real project), not in $W"; exit 1;; esac
if [ -f $LOCKS/build.lock ]; then echo "STOP: build.lock is held: $(cat $LOCKS/build.lock)"; exit 1; fi
if [ "$(tasklist | grep -ci '^UnrealEditor')" -ge 2 ]; then echo "STOP: two Editors are already open (limit)"; exit 1; fi
set -o noclobber
if ! echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"MS3 art batch (T26 T23 T9 T19 T13 T10 T11)"}' > $LOCKS/editor.lock; then echo "waiting for the Editor: $(cat $LOCKS/editor.lock)"; exit 1; fi
set +o noclobber
[ -n "$1" ] && export QA_CASE="$1"
rm -f "$O/result.json" "$O/t10_images.json"
powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "$W/Notes/ms3-art-tests/verify_ms3_art.py" -Result "$O/result.json" -Log "$O/run_ms3_art.log" -TimeoutSec 1200
rm -f $LOCKS/editor.lock
# picture analysis only when the objects part ran (it writes numbers.fire_pictures)
if [ -f "$O/result.json" ] && grep -q fire_pictures "$O/result.json"; then "$BL" -B Notes/ms3-art-tests/analyse_ms3_t10.py; fi
python - "$O/result.json" "$O/t10_images.json" <<'PY'
import json, os, sys
for p in sys.argv[1:]:
    if not os.path.exists(p): print(p, "MISSING"); continue
    d = json.load(open(p, encoding="utf-8-sig")); c = d.get("checks", {})
    bad = [k for k, v in c.items() if not v.startswith("PASS")]
    print(os.path.basename(p), d.get("summary"), "| errors:", d.get("errors"))
    for k in bad: print("  RED", k, "->", c[k][:160])
PY
