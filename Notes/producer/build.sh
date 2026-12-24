#!/bin/bash
# usage: bash Notes/producer/build.sh "<purpose>" "<your thread id>" : takes build.lock, waits up to 400 s for the Editor slot, builds, releases, prints errors, refreshes the test copy
cd /f/UnrealProjects/Nomads; L=Notes/producer/locks; LOG=nomads_v1/Saved/Logs/build-latest.txt
[ -e $L/build.lock ] && { echo "STOP: build.lock held"; cat $L/build.lock; exit 1; }
echo "{\"holder\":\"$2\",\"name\":\"Producer\",\"since\":\"$(date -u +%FT%TZ)\",\"purpose\":\"$1\"}" > $L/build.lock
trap "rm -f $L/build.lock" EXIT
DEAD= # PIDs of dead Editor processes to skip, e.g. "123|456"
# Editors that block this build: all except those that run the test copy (Nomads-test), which has its own game DLL. A failed query counts as "blocked".
editors() {
  local out; out=$(powershell -NoProfile -Command 'Get-CimInstance Win32_Process -Filter "Name like '\''UnrealEditor%'\''" -ErrorAction Stop | Where-Object { $_.CommandLine -notmatch "Nomads-test[\\/]+nomads_v1[\\/]+nomads_v1\.uproject" } | ForEach-Object { "$($_.Name) $($_.ProcessId)" }; "checked"' 2>/dev/null | tr -d '\r')
  case "$out" in *checked*) ;; *) echo "could not list the Editors"; return 0;; esac
  echo "$out" | grep -i "UnrealEditor" | grep -vE " (${DEAD:-0})$"
}
s=$(date +%s)
while [ -e $L/editor.lock ] || editors >/dev/null; do sleep 5; [ $(( $(date +%s)-s )) -gt 400 ] && { echo "TIMEOUT waiting for the slot"; cat $L/editor.lock; editors; exit 2; }; done
echo "waited $(( $(date +%s)-s )) s for the slot"
b=$(date +%s)
"/c/Program Files/Epic Games/UE_5.9/Engine/Build/BatchFiles/Build.bat" nomads_v1Editor Win64 Development "-Project=F:\\UnrealProjects\\Nomads\\nomads_v1\\nomads_v1.uproject" -WaitMutex > $LOG 2>&1
echo "built in $(( $(date +%s)-b )) s, $(date -u +%H:%M) UTC"
grep -E "error|warning C[0-9]+|Result:" $LOG | sort -u | tail -25 | cut -c1-260
rm -f $L/build.lock; python Notes/qa-harness/sync_test_copy.py || true   # STOP here is no build error: QA refreshes the copy before its next test
