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
Files: <the source files this feature changed>
Bugs fixed (re-test only): <names from QA's report>
```
QA may edit the feature's test folder until it reports, and moves eye-checks from your feature note to "Left for the user" below.
Then end your turn: QA's report wakes you. Fix the bugs, build, ask for a re-test. When the report says "send to the Producer", stop fixing and
send the Producer the bug and what you tried; the Producer decides what happens next.

## Regression
Last run: 2026-12-22, build 21:43 UTC: 1/1 headless scripts green (weather panel 39/39). The other 5 scripts need porting.

## Coverage
"Headless" = runs by itself in a windowless Editor, so it is part of the regression. "Needs porting" = written for the Editor tools (called in
steps from outside), so it can't run in the regression until it is rewritten on the headless template. The user wants this done at
the start of the first milestone; the Producer sends the request.

| Feature | Script | Runs | Last result |
|---|---|---|---|
| Time & weather panel | `Notes/weather-panel-tests/verify_weather_panel.py` | Headless | 39/39, 2026-12-22 by QA, build 21:43 UTC (own 31 + 8 QA break checks, `qa_*`) |
| Time bar | `Notes/timescale-tests/verify_timescale.py` | Needs porting | 29/29, 2026-12-22, by its own session |
| Random morphs | `Notes/hud-morph-tests/verify_random_morph.py` | Needs porting | 13/14, 1 skipped, 2026-12-22, by its own session |
| Orders, rest, haul, watching | `Notes/behaviour-tests/verify_batch3.py`, `verify_batch3_focus.py` | Needs porting | See `Notes/nomad-behaviour.md` |
| Knowledge rates | `Notes/knowledge-tests/verify_batch2.py` | Needs porting | See `Notes/nomad-knowledge.md` |
| Gen Tool session | `Notes/morph-gen-tests/check_session.py` | Needs porting | See `Notes/nomad-gen-tool.md` |

## Open bugs
None recorded by QA yet.

## Left for the user
Weather panel (eye-checks, a script can't judge them; full list in `Notes/weather-panel.md`): 1) open panel at 1080p: no overlap with cheat column, lists, log, time-scale panel; F12 hides it. 2) Snow/Rain/Storm show ground effect at once, Clear removes it. 3) Night brightness slider visibly darkens midnight. 4) Wind direction turns rain/snow slant. 5) Sand + Start sand funnel: funnel appears. 6) Campfire sliders change glow. 7) Reset restores all.
Batch 3: checks are in `Notes/playtest-batch.html`.

## Lessons
- A new check that changes a value other checks read later (e.g. clock rate) must restore it, or set it again where the later check needs it.
- F12 (`OnCheatsKey`) can't be called from Python: not tested headless.
