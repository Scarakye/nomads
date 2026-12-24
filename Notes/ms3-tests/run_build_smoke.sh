#!/bin/bash
# usage: bash Notes/ms3-tests/run_build_smoke.sh "<thread id>" : smoke check of the build in the test copy, about 1 min. Takes and releases the copy's editor.lock.
C=/f/UnrealProjects/Nomads-test; L=$C/Notes/producer/locks/editor.lock
if [ -e $L ] || [ -e $C/Notes/producer/locks/build.lock ]; then echo "copy is locked"; cat $C/Notes/producer/locks/*; exit 1; fi
echo "{\"holder\":\"$1\",\"name\":\"Producer\",\"since\":\"$(date -u +%FT%TZ)\",\"purpose\":\"smoke check\"}" > $L
trap "rm -f $L" EXIT
R='F:\UnrealProjects\Nomads-test\nomads_v1\Saved\ms3_build_smoke.json'; LOG=$C/nomads_v1/Saved/Logs/ms3_build_smoke.log
export NOMADS_RESULT="$R"
powershell -NoProfile -ExecutionPolicy Bypass -File $C/Notes/qa-harness/run_headless.ps1 'F:/UnrealProjects/Nomads-test/Notes/ms3-tests/build_smoke.py' "$R" 'F:\UnrealProjects\Nomads-test\nomads_v1\Saved\Logs\ms3_build_smoke.log' -TimeoutSec 300
rm -f $L; date -u
grep -E "FAIL|summary" "$C/nomads_v1/Saved/ms3_build_smoke.json"
echo "Error lines: $(grep -c 'Error:' $LOG)"; grep "Error:" $LOG | cut -c1-200 | tail -5
