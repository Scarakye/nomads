#!/bin/bash
# MS3 art batch 2 (QA, 2026-12-24): T12 pond, T16 wings, T17 family ears, T18 Compact Cat. ONE headless Editor at a time, in the REAL PROJECT, under its own editor.lock.
# Usage: cd /f/UnrealProjects/Nomads && bash Notes/qa-harness/run_ms3_art2.sh [t12 t16 t17 t18]     (default: all four, ~20 min)
# Takes editor.lock itself (noclobber; stops if somebody holds it), releases it after the last Editor has closed, also after a failure.
# Refuses: another folder, build.lock held, two Editors already open. Each script saves nothing; each Editor has a time limit (run_headless.ps1 -TimeoutSec).
# Results: nomads_v1/Saved/QA/ms3-art2/<t>.json, logs run_<t>.log, pictures ms3-art2/t12/ (+ t12_images.json from analyse_ms3_t12.py, Blender's Python, Editor closed).
cd "$(dirname "$0")/../.." || exit 1
W=$(pwd -W 2>/dev/null || pwd); W=${W//\\//}
O=$W/nomads_v1/Saved/QA/ms3-art2; LOCKS=Notes/producer/locks
BL="C:/Program Files/Blender Foundation/Blender 5.3/5.3/python/bin/python.exe"
mkdir -p "$O" "$LOCKS"
case "$W" in */Nomads) ;; *) echo "STOP: run this in F:/UnrealProjects/Nomads (the real project), not in $W"; exit 1;; esac
if [ -f $LOCKS/build.lock ]; then echo "STOP: build.lock is held: $(cat $LOCKS/build.lock)"; exit 1; fi
if [ "$(tasklist | grep -ci '^UnrealEditor')" -ge 2 ]; then echo "STOP: two Editors are already open (limit)"; exit 1; fi
set -o noclobber
if ! echo '{"holder":"QA","since":"'$(date -u +%FT%TZ)'","purpose":"MS3 art batch 2 (T12 T16 T17 T18)"}' > $LOCKS/editor.lock; then echo "waiting for the Editor: $(cat $LOCKS/editor.lock)"; exit 1; fi
set +o noclobber
trap 'rm -f $LOCKS/editor.lock' EXIT
parts="$@"; [ -z "$parts" ] && parts="t12 t16 t17 t18"
for t in $parts; do
  case $t in t12) to=420;; t16) to=600;; t17) to=800;; t18) to=420;; *) echo "unknown part $t"; continue;; esac
  rm -f "$O/$t.json"
  echo "$(date -u +%T) start $t"
  powershell -NoProfile -ExecutionPolicy Bypass -File Notes/qa-harness/run_headless.ps1 -Script "$W/Notes/ms3-art-tests/verify_ms3_$t.py" -Result "$O/$t.json" -Log "$O/run_$t.log" -TimeoutSec $to
  echo "$(date -u +%T) done $t"
  sleep 5
done
rm -f $LOCKS/editor.lock
if [ -f "$O/t12.json" ] && grep -q picture_dir "$O/t12.json"; then "$BL" -B Notes/ms3-art-tests/analyse_ms3_t12.py; fi
python - "$O" $parts t12_images <<'PY'
import json, os, sys
d = sys.argv[1]
for t in sys.argv[2:]:
    p = os.path.join(d, t + ".json")
    if not os.path.exists(p): print(t, "MISSING"); continue
    r = json.load(open(p, encoding="utf-8-sig")); c = r.get("checks", {})
    bad = [k for k, v in c.items() if not v.startswith("PASS")]
    print(t, r.get("summary"), "| errors:", r.get("errors"))
    for k in bad: print("  RED", k, "->", c[k][:170])
PY
