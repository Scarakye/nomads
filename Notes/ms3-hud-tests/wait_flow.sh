# One-off for MS3 build 2: runs the flow test after lane D's proof and QA's T1/T5/T6 (the Producer's order for the test copy).
P=/f/UnrealProjects/Nomads; C=/f/UnrealProjects/Nomads-test
qa_done() { python - <<'PY'
import json,sys
s=open('F:/UnrealProjects/Nomads/Notes/agents/dashboard/data.js',encoding='utf-8').read()
d=json.loads(s[s.index('(')+1:s.rindex(')')])
def cards(x):
    if isinstance(x,dict):
        if x.get('id')=='qa': yield x
        for v in x.values(): yield from cards(v)
    elif isinstance(x,list):
        for v in x: yield from cards(v)
sys.exit(0 if any((t.get('end') or '')>'2026-12-24T01:38' for c in cards(d) for t in c.get('done',[])) else 1)
PY
}
n=0
until { ls $C/nomads_v1/Saved/WorldTests/proof*.json >/dev/null 2>&1 && qa_done; } || [ $n -ge 90 ]; do sleep 30; n=$((n+1)); done
echo "queue reached after $((n*30)) s (cap 2700)"
bash $P/Notes/ms3-hud-tests/run.sh verify_ms3_flow copy "lane B flow" 900
cat $C/nomads_v1/Saved/QA/ms3-hud/verify_ms3_flow.json
