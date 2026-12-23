# QA note

What QA knows between tests. How it works: `.claude/skills/qa/SKILL.md`. Owner: QA. Current state only.

## For other agents: how to ask for a test
Build first, with the output in `nomads_v1/Saved/Logs/build-latest.txt`: QA reads the build time there and tests only what is built. Then send to the QA thread (id in `Notes/agents/roster.md`) with `t3_thread_send`,
`freshContext: true`, `mode: queue`:
```
Read .claude/skills/qa/SKILL.md and follow it.
from: <your role> · thread: <your thread id> · request: test | re-test | regression
Feature: <name> · note: Notes/<feature>.md · what changed: <one line>
The user asked for: "<their words>"
Build: <time of the first build that contains this feature, or this fix>
Files: <the source files this feature changed>
Bugs fixed (re-test only): <names from QA's report>
```
QA may edit the feature's test folder until it reports, and moves eye-checks from your feature note to "Left for the user" below.
Then end your turn: QA's report wakes you. Fix the bugs, build, ask for a re-test. When the report says "send to the Producer", stop fixing and
send the Producer the bug and what you tried; the Producer decides what happens next.

## Regression
Last run: 2026-12-22, build 21:43 UTC: weather panel 39/39. Orders/rest/haul/watching ported and run 2026-12-23, build 00:06 UTC: 24/24 (twice). Not a full regression: 4 scripts still need porting (the Producer sends them between features).

## Coverage
"Headless" = runs by itself in a windowless Editor, so it is part of the regression. "Needs porting" = written for the Editor tools (called in
steps from outside), so it can't run in the regression until it is rewritten on the headless template. The user wants this done at
the start of the first milestone; the Producer sends the request.
Ports use the shared driver `Notes/qa-harness/qa_harness.py` (sleep/until/ok, PIE start/stop, receipt, quit) and run with
`Notes/qa-harness/run_headless.ps1 -Script <py> -Result <json> -Log <log>` (call it with `powershell -NoProfile -ExecutionPolicy Bypass -File`).
Old Editor-tool scripts still to port (keep every check): time bar, random morphs, knowledge rates, Gen Tool session.

| Feature | Script | Runs | Last result |
|---|---|---|---|
| Time & weather panel | `Notes/weather-panel-tests/verify_weather_panel.py` | Headless | 39/39, 2026-12-22 by QA, build 21:43 UTC (own 31 + 8 QA break checks, `qa_*`) |
| Time bar | `Notes/timescale-tests/verify_timescale.py` | Needs porting | 29/29, 2026-12-22, by its own session |
| Random morphs | `Notes/hud-morph-tests/verify_random_morph.py` | Needs porting | 13/14, 1 skipped, 2026-12-22, by its own session |
| Orders, rest, haul, watching | `Notes/behaviour-tests/verify_batch3_headless.py` (replaces `verify_batch3.py` + `verify_batch3_focus.py`; ~2 min) | Headless | 24/24, 2026-12-23 by QA, build 00:06 UTC, green in 2 runs in a row |
| Knowledge rates | `Notes/knowledge-tests/verify_batch2.py` | Needs porting | See `Notes/nomad-knowledge.md` |
| Gen Tool session | `Notes/morph-gen-tests/check_session.py` | Needs porting | See `Notes/nomad-gen-tool.md` |

## Open bugs
None recorded by QA yet.

## Left for the user
Weather panel (eye-checks, a script can't judge them; full list in `Notes/weather-panel.md`): 1) open panel at 1080p: no overlap with cheat column, lists, log, time-scale panel; F12 hides it. 2) Snow/Rain/Storm show ground effect at once, Clear removes it. 3) Night brightness slider visibly darkens midnight. 4) Wind direction turns rain/snow slant. 5) Sand + Start sand funnel: funnel appears. 6) Campfire sliders change glow. 7) Reset restores all.
Batch 3: checks are in `Notes/playtest-batch.html`.

## Lessons
- Porting from the Editor tools to one headless run: waits get long and wanderers move, so (1) put units where the test needs them
  (a nomad's random spot can make a "walk" 0 m long), (2) hold every nomad not in the test still (`set_held_still(True)`), or a wanderer joins
  the rock and changes rates and watch targets, (3) record "state the first time it changed" in a poll loop instead of reading it after a long wait,
  (4) a read one frame after a state change is late at 4x: allow a few points (resume at 50 % read as 45..56).
- A new check that changes a value other checks read later (e.g. clock rate) must restore it, or set it again where the later check needs it.
- F12 (`OnCheatsKey`) can't be called from Python: not tested headless.
