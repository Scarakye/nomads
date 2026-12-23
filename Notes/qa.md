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
Last run: 2026-12-23, build 5 (00:51 UTC): weather panel 39/39, orders/rest/haul/watching 24/24, gather animation 32/32, lane B 152/152 (incl. 47 time-panel checks). Intermittent, red once in two runs and green on the second: batch 3 `watching_starts_and_logs` + `shared_boost_x1_1` (the worker never reached its rock: first element False), lane B `ts_walk_arrives_16x` (nomad didn't move in 4 s real). Cause unknown (guess: a wanderer or the new boredom roll taking the unit). Not a full regression: 3 scripts still need porting, and the T3/T4 script (~10 min) is not part of it.

## Coverage
"Headless" = runs by itself in a windowless Editor, so it is part of the regression. "Needs porting" = written for the Editor tools (called in
steps from outside), so it can't run in the regression until it is rewritten on the headless template. The user wants this done at
the start of the first milestone; the Producer sends the request.
Ports use the shared driver `Notes/qa-harness/qa_harness.py` (sleep/until/ok, PIE start/stop, receipt, quit) and run with
`Notes/qa-harness/run_headless.ps1 -Script <py> -Result <json> -Log <log>` (call it with `powershell -NoProfile -ExecutionPolicy Bypass -File`).
Old Editor-tool scripts still to port (keep every check): random morphs, knowledge rates, Gen Tool session. (Time bar is ported.)

| Feature | Script | Runs | Last result |
|---|---|---|---|
| Time & weather panel | `Notes/weather-panel-tests/verify_weather_panel.py` | Headless | 39/39, 2026-12-23 by QA, build 00:40 UTC (own 31 + 8 QA break checks, `qa_*`); 39/39 again on build 5 (00:51 UTC) |
| Time panel, one row (MS1 T10) | `Notes/timescale-tests/verify_timescale_headless.py` (replaces `verify_timescale.py`, old cells; also runs inside the lane B script) | Headless | 47/47, 2026-12-23 by QA, build 00:33 (arrows, speed button, pause, session, clock, camera real time, 16x walk, teardown) |
| MS1 lane B: day length, light question, resource panel, info tabs, campfire flicker | `Notes/ms1-lane-b-tests/verify_lane_b.py` (~2 min; result `nomads_v1/Saved/QA/ms1-lane-b/`) | Headless | 152/152 incl. the 47 time-panel checks, + 1 not testable, 2026-12-23 by QA, build 00:33 UTC (2 runs); 152/152 on build 5 (2nd run; 151/152 in the 1st, intermittent `ts_walk_arrives_16x`) |
| Random morphs | `Notes/hud-morph-tests/verify_random_morph.py` | Needs porting | 13/14, 1 skipped, 2026-12-22, by its own session |
| Orders, rest, haul, watching | `Notes/behaviour-tests/verify_batch3_headless.py` (replaces `verify_batch3.py` + `verify_batch3_focus.py`; ~2 min) | Headless | 24/24, 2026-12-23 by QA, build 00:40 UTC (sets the 4 Unit\|Boredom chances to 0 first, incl. `other_bored_chance` since build 5); 24/24 on build 5 (2nd run; 22/24 in the 1st, intermittent) |
| Gather animation (MS1 T7) | `Notes/gather-anim-tests/verify_gather_anim.py` (~3 min) | Headless | 32/32, 2026-12-23 by QA, build 00:40 UTC (3 families x 4 resource types, walk/arrive, 6 exits, stress); 32/32 again on build 5 |
| Stockpile meal, collapse, rescue, death (MS1 T3 + T4) | `Notes/behaviour-tests/verify_ms1_t3_t4.py` (full ~9 min incl. 2.5 min soak; env `QA_ONLY=a` = no soak, `QA_CASE=single,death,...` = only those parts; result `nomads_v1/Saved/QA/ms1-t3-t4/result.json`, overwritten by each run) | Headless (not in the regression: ~10 min) | 59 of 65 green, build 5 (00:51 UTC), 2026-12-23: 2 bugs, 3 reds that follow from them, 2 questions; see Open bugs |
| Knowledge rates | `Notes/knowledge-tests/verify_batch2.py` | Needs porting | See `Notes/nomad-knowledge.md` |
| Gen Tool session | `Notes/morph-gen-tests/check_session.py` | Needs porting | See `Notes/nomad-gen-tool.md` |

## Open bugs
**MS1 T4 (behaviour-3), found on build 5 (00:51 UTC), 2026-12-23**
- **rescue-order-never-ends · major · fix rounds 0.** Steps: a free nomad is sent with RMB (`issue_meet_order`) to a collapsed nomad (or a nomad with an ordered gather job is sent); the target gets up. Expected (note T4, "back to the same job, still counted as ordered"): the Rescue order ends; a gatherer's order reads Gather again, a free nomad has no order. Actual: `get_active_order()` stays `RESCUE` after the rescue (2 s and 25 s later) while it gathers or idles. Evidence: checks `t4_rmb_rescue_order_ends_afterwards`, `t4_after_rescue_job_still_counts_as_ordered` (red in 2 of 2 runs); in run 2 the same helper then did not help by itself for 120 s (an ordered nomad is skipped by `GetRescueSeconds`). Autonomous rescues are fine (`helper_order_after` = NONE). Likely cause (code read, not proven): `SetUnitState` ends an order only when the unit leaves the order's state tag, and the unit never gets that tag (next bug).
- **rescuing-state-tag-never-set · minor · fix rounds 0.** The helper's `get_unit_state()` stays Idle / Gathering / Wandering for the whole rescue (walks 8 m, hands over): sampled every 0.1 s, never `Rescuing`. Expected: `Unit.State.Rescuing` (feature note; state label; `IsRescuing()` which is the "only one goes" claim). Evidence: `t4_helper_unit_state_reads_Rescuing_while_helping`, red in 3 of 3 runs. Guess: the Set State task of the saved ST_Nomad "Rescuing" state has no effect.

**Questions for the user (through the Producer)**
- Q1 How fast should a free nomad react to a collapse? Seconds from collapse to "up" with a free helper 10 m away that has the unit in hand: 5.1 / 7.2 / 12.2 / 15.2 (16x / own supply / stockpile / bag), but 46, 84 and 72+ (night) in other runs, also with 3 free helpers. The feature note's own test says "within 15 s". The helper seems to act only when its idle or wander step ends (guess). Death timer is 180 s, so one collapse is still saved, but several at once will not be.
- Q2 A rescue from the stockpile takes 2 units out (the helper's usual supply pick-up) and gives 1: stockpile -2, helper keeps 1. OK?
- Q3 Balance, from the soak: see "Soak numbers" below.

## Soak numbers (balance, no orders, 12 nomads, 2 game days at 16x, build 5, boredom chances at default)
Collapses 11 · rescues 0 · deaths 11 · 1 alive at the end. Ten nomads fell at 1248 s (all Thirsty 100 %, needs rise 0.081 %/s the same for everybody, so all hit 100 % in the same second) and died together at 1428 s; the 11th fell at 2185 and died at 2366. Water need of the 10 was 84 % at 1050 s and 96 % at 1201 s while most were Resting or Gathering; only 2 nomads drank (at ~84 %). Nobody rescued: the two survivors were Resting or Gathering with a full bag (the rescue check seems to run only for an idle or wandering nomad: guess). Per-150-s snapshots (state, Water %, Plants %, supply, bag) are in the result file under `soak_2days_16x_no_orders` (run 3; the file is overwritten by the next run).

## Left for the user
Stockpile and collapse (T3 + T4): 1) Right-click the stockpile with a loaded nomad (thirsty 60 %+): does it read as "delivers, then drinks, then back to work"? 2) The collapse pose (`A_Biped_Collapse`): does it look like a nomad lying down, and is it clear that it needs help? 3) Real mouse: click a collapsed nomad, right-click another nomad onto it: does the helper walk over? 4) After death: the body stays, can't be clicked or selected; the list and the bars lose it (a script counted 12 rows to 10, a script can't judge the look). 5) Does a nomad on the way to the dead one walk through the body without a hitch?
Weather panel (eye-checks, a script can't judge them; full list in `Notes/weather-panel.md`): 1) open panel at 1080p: no overlap with cheat column, lists, log, time-scale panel; F12 hides it. 2) Snow/Rain/Storm show ground effect at once, Clear removes it. 3) Night brightness slider visibly darkens midnight. 4) Wind direction turns rain/snow slant. 5) Sand + Start sand funnel: funnel appears. 6) Campfire sliders change glow. 7) Reset restores all.
Gather animation (T7): at the normal RTS camera, order a nomad to gather: does the grab with the hands read clearly?
Batch 3: checks are in `Notes/playtest-batch.html`.
MS1 lane B (T2, light, T9, T10, T11, flicker): 1) Time panel: one row at the bottom right of the activity log, readable, no overlap with log, cheats or weather panel; the speed button turns red with "II" while paused. 2) Info tabs: Memories/Knowledge/Personality/Genetics fit and read well; Personality says "Nothing here yet". 3) Memories tab with an EMPTY memory says "(none yet)": can't be read by a script until the fog exists (sight refills the memory at once). 4) Resource portrait: framing of a tall tree, grass, water, rock. 5) Campfire flicker looks like a flame, not a strobe, at 1x and 16x. 6) At night, does the camp look lit out to where nomads stand (H2 in `Notes/hud-world.md`)?

## Lessons
- **Editor lock (my mistake 2026-12-23):** never write `editor.lock` with a plain `echo >`: it overwrites another agent's lock, and my cleanup then deletes it.
  Take it with `set -o noclobber; echo ... > Notes/producer/locks/editor.lock` (fails if the file exists), and if it fails, report "waiting for the Editor: <holder>" and stop.
  Leave 2 minutes between runs when another session asks for it.
- **Never rewrite a note with `open(p, 'w')` before the text is ready** (my mistake 2026-12-23: a unicode error after the open emptied `Notes/qa.md`; rebuilt from the earlier read). Build the string first, write after; avoid non-ASCII in Python-written notes on Windows.
- Porting from the Editor tools to one headless run: waits get long and wanderers move, so (1) put units where the test needs them
  (a nomad's random spot can make a "walk" 0 m long), (2) hold every nomad not in the test still (`set_held_still(True)`), or a wanderer joins
  the rock and changes rates and watch targets, (3) record "state the first time it changed" in a poll loop instead of reading it after a long wait,
  (4) a read one frame after a state change is late at 4x: allow a few points (resume at 50 % read as 45..56).
- A new check that changes a value other checks read later (e.g. clock rate) must restore it, or set it again where the later check needs it.
- **Behaviour scripts need the Unit|Boredom chances at 0** (`wander_off_chance`, `deliver_part_chance`, `space_before_rest_chance`, and `other_bored_chance` since build 5): a bored nomad drops a job, so "exact order" checks (watching, rest then resume) go red. Set them in the script for every nomad.
- A written check that can't go red isn't a check: when a state can't be produced (empty memory under no fog), record a number and put it on "Left for the user".
- F12 (`OnCheatsKey`) can't be called from Python: not tested headless.
- **Rescue tests (T4):** the activity log keeps only 40 lines, so counting log lines over a long test is wrong: compare against a snapshot of the lines before. A unit that was sent with RMB stays "ordered" (see the open bug): use fresh units for each helper role. `get_unit_state()` can't show who is rescuing (bug): look at positions or the target's log ("Saved by ...").
- The result path of a script is fixed in the script (`H.start`), not the `-Result` argument of `run_headless.ps1`: a second run overwrites the first. Copy `result.json` away before the next run.
