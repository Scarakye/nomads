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

## Regression plan for the MS1 review (written 2026-12-23, file work; not run yet)
Run: `bash Notes/qa-harness/run_regression.sh [fast|behaviour|t5t6|all]` (one editor.lock for the whole sequence, results copied to `nomads_v1/Saved/QA/regression/`, one line per run in `summary.txt`). The harness now reveals the whole map at PIE start (fog of war; `QA_FOG=1` or `start_pie(reveal=False)` keeps it, only for the fog's own test) and `start_pie(calm=True)` sets the 4 boredom chances to 0 (used by lane B and gather anim; boredom tests set their own).
| Run | Minutes | Why it is in |
|---|---|---|
| lane B (+ time panel, flicker) | 2 | last green on build 5 |
| weather panel | 1.5 | build 5; now reveals the fog |
| random morphs (ported, first run) | 2 | new port |
| gather animation | 3 | build 5; NomadsUnit changed since |
| batch 3 (orders, rest, haul, watching) | 2 | build 5 |
| T3 + T4 (no soak) | 7 | collapse states, T3 meal, death not re-run since build 5; NomadsUnit changed in builds 7 and 8 |
| T5 + T6 parts night_large, roll, space, spacerest, other | 15 | not re-run since build 6; build 7 changed NomadsUnit + state tree |
| T12 + T13 | 5.5 | after build 9 (T12 fix round 2), instead of now |
Total about 38 min Editor time (+ T12 on build 9). Skipped as unchanged and green: T5 needs/orders/jobs/nolight/night_small (build 7), T14 (build 7; the light code was not touched in build 8), T15-T17 (hud-world-1 runs its own), T18 + T19 (hud-world-1's), the T3/T4 soak (green on build 6).
Checked against MS1's changes: names are read through `get_nomad_name()` (no "Nomad N" text anywhere), the time-panel script is already the one-row version (`ts_` checks), the log checks use T12's wording, the seek range is not assumed anywhere (batch 3's 1500 cm "far" is a move order), boredom is 0 where exact order matters.
Not covered: knowledge rates, Gen Tool session (still in Editor-tool steps); real mouse/keys, looks and motion (the "Left for the user" list); F12; the 3 intermittent checks listed under Regression.

## Coverage
"Headless" = runs by itself in a windowless Editor, so it is part of the regression. "Needs porting" = written for the Editor tools (called in
steps from outside), so it can't run in the regression until it is rewritten on the headless template. The user wants this done at
the start of the first milestone; the Producer sends the request.
Ports use the shared driver `Notes/qa-harness/qa_harness.py` (sleep/until/ok, PIE start/stop, receipt, quit) and run with
`Notes/qa-harness/run_headless.ps1 -Script <py> -Result <json> -Log <log>` (call it with `powershell -NoProfile -ExecutionPolicy Bypass -File`).
Old Editor-tool scripts still to port (keep every check): knowledge rates (299 lines, in steps), Gen Tool session. Random morphs and the time bar are ported.

| Feature | Script | Runs | Last result |
|---|---|---|---|
| Time & weather panel | `Notes/weather-panel-tests/verify_weather_panel.py` | Headless | 39/39, 2026-12-23 by QA, build 00:40 UTC (own 31 + 8 QA break checks, `qa_*`); 39/39 again on build 5 (00:51 UTC) |
| Time panel, one row (MS1 T10) | `Notes/timescale-tests/verify_timescale_headless.py` (replaces `verify_timescale.py`, old cells; also runs inside the lane B script) | Headless | 47/47, 2026-12-23 by QA, build 00:33 (arrows, speed button, pause, session, clock, camera real time, 16x walk, teardown) |
| MS1 lane B: day length, light question, resource panel, info tabs, campfire flicker | `Notes/ms1-lane-b-tests/verify_lane_b.py` (~2 min; result `nomads_v1/Saved/QA/ms1-lane-b/`) | Headless | 152/152 incl. the 47 time-panel checks, + 1 not testable, 2026-12-23 by QA, build 00:33 UTC (2 runs); 152/152 on build 5 (2nd run; 151/152 in the 1st, intermittent `ts_walk_arrives_16x`) |
| Random morphs | `Notes/hud-morph-tests/verify_random_morph_headless.py` (ported 2026-12-23 from `verify_random_morph.py`, all checks kept) | Headless, first run pending | 13/14, 1 skipped, 2026-12-22, by its own session (old script) |
| Orders, rest, haul, watching | `Notes/behaviour-tests/verify_batch3_headless.py` (replaces `verify_batch3.py` + `verify_batch3_focus.py`; ~2 min) | Headless | 24/24, 2026-12-23 by QA, build 00:40 UTC (sets the 4 Unit\|Boredom chances to 0 first, incl. `other_bored_chance` since build 5); 24/24 on build 5 (2nd run; 22/24 in the 1st, intermittent) |
| Gather animation (MS1 T7) | `Notes/gather-anim-tests/verify_gather_anim.py` (~3 min) | Headless | 32/32, 2026-12-23 by QA, build 00:40 UTC (3 families x 4 resource types, walk/arrive, 6 exits, stress); 32/32 again on build 5 |
| Stockpile meal, collapse, rescue, death (MS1 T3 + T4) | `Notes/behaviour-tests/verify_ms1_t3_t4.py` (full ~9 min incl. 2.5 min soak; env `QA_ONLY=a` = no soak, `QA_ONLY=soak` = only the soak (~3 min), `QA_CASE=seek,rescue,gatherer,single,round1,death,...` = only those parts, `QA_MODES=gathering,wandering,watching,resting` for `round1`, `QA_RESULT=<json>` = result path; default result `nomads_v1/Saved/QA/ms1-t3-t4/result.json`) | Headless (not in the regression: ~10 min) | Build 5: 59 of 65. Round 1 re-test on build 6, 2026-12-23: bug checks green (RMB order ends, helper reads Rescuing, ordered gatherer resumes, single rescuer, 5 rescue cases 3.0-5.7 s), seek radius 10000 for all 12, free helper gathering/wandering/watching rescues within 1 s (3 of 4 modes fully green; tired resting: 1 red, minor bug above), soak 12/12 alive. Not re-run on build 6: collapse states, T3 meal, death (round 1 did not touch them) |
| Night light + boredom + personal space (MS1 T5 + T6) (build 7 re-test: `needs` 6 of 6 runs green (7/7 each), orders + jobs + nolight + night_small + tag checks green (43/43 of the run), new part `nopath` = QA_CASE `nopath`: night 1 logged once in the run where the nomad was stuck; "next night" not testable: a teleport into a pocket does not land) | `Notes/ms1-t5-t6-tests/verify_ms1_t5_t6.py` (parts via env `QA_CASE=night_small,night_large,orders,needs,nolight,roll,space,spacerest,jobs,other`; all parts ~25 min, so run in 2-3 pieces; result `nomads_v1/Saved/QA/ms1-t5-t6/result.json`, overwritten by each run) | Headless (not in the regression: ~25 min) | 83 of 84 green (T5 41/41, T6 42/43), build 6, 2026-12-23: 1 bug, 1 more in T5 (below, intermittent), 3 questions. The checks went green over several runs of single parts (the script was fixed in between); T5 checks that were red in some runs are listed under Open bugs |
| Nomad names + one log line per action (MS1 T13 + T12) | `Notes/ms1-t12-t13-tests/verify_ms1_t12_t13.py` (~5.5 min; result `nomads_v1/Saved/QA/ms1-t12-t13/result.json`) | Headless | build 8 (05:34 UTC): 34/37 and 35/37 (2 runs), all T13 checks green; T12: the pair-line bug is mostly fixed, 1-2 checks red = bug below |
| Campfire effects (MS1 T14) | `Notes/ms1-t14-tests/verify_ms1_t14.py` (~1 min; result `nomads_v1/Saved/QA/ms1-t14/result.json`; light flicker also in lane B) | Headless | 25/25, 2026-12-23 by QA, build 7: flame sprites visible on all 3 sizes, original mesh kept, reach 585/950/1388 cm, lit circle = reach x 0.7 (409/665/972), Small < Medium < Large, Large inside/outside lit/dark, flicker 15 % on all 3 and the radius never changes |
| Knowledge rates | `Notes/knowledge-tests/verify_batch2.py` | Needs porting | See `Notes/nomad-knowledge.md` |
| Gen Tool session | `Notes/morph-gen-tests/check_session.py` | Needs porting | See `Notes/nomad-gen-tool.md` |

## Open bugs
**MS1 T4 (behaviour-3), re-test round 1 on build 6, 2026-12-23**
- **tired-helper-runs-out-mid-rescue - minor - fix rounds 0.** Steps: a free nomad resting at 20 % stamina (tired, not exhausted), a collapsed nomad 12 m away. Expected (round 1 note: "tired or resting nomads now count as free"): it helps. Actual: it starts at once (Rescuing at 0.4 s) but the 12 m walk costs about 20 % stamina: "Exhausted (stamina 0%): stopped to rest until 100%" 2.3 s later, it rests 20 s, then goes again ("Going to help" twice); target up after 25.7 s (instead of ~4 s). Not a death (timer 180 s), but 3 tired helpers or a longer walk could miss it. Evidence: check `r1_free_resting_target_saved` (value read: up_after 25.7 s), log lines in `run_r1_free.log`. Question for the user rather than a bug if "tired" helpers should help at all: see Q7.

**MS1 T12 (behaviour-3), found on build 6, 2026-12-23**
- **log-heading-to-line-left-over - minor - fix rounds 1.** (was log-pair-lines-left-for-gather-and-deliver; build 8 fixed "Gathering for", "Delivered ... in X s", and the "Heading to ... for X s" tails.) Steps: any nomad that picks its own resource ("own choice") and is then interrupted or arrives Idle before gathering. Expected (user: "no pair left for one action"): one line, ended with a result. Actual: "Heading to Rock (own choice, 2 m)" stays as its own line, followed by "Idle for 3.5 s" and the next action (seen in 3 single cases in 2 runs: meet, deliver, plus the scan; run 1 also had one "Resting for 17.2 s" pair line, not seen in run 2: intermittent). Evidence: checks `t12_meet_no_heading_to_or_meeting_for_line`, `t12_mixed_scan_no_heading_to_lines_left_for_gather_or_stockpile` (red in both runs); the scan check also catches lines still in progress, so its 5 samples are not all leftovers. `numbers.t12_meet_lines`, `t12_deliver_lines`. Share of "No X yet after" lines in the 3-min scan: 23.1 % (812 of 3513) and 19.6 % (820 of 4189), plus 9 "Stopped on the way" lines: a lot, mostly from nomads that run out of stamina in the scan.

**Questions for the user (through the Producer)**
- Q4 (T6) The request quoted "Orders to eat, drink, rescue, meet, move or deliver never [get boring]". The user's later rule (2026-12-23, "a nomad can only become bored if its action is enrichment or forced") makes move, meet and deliver orders Forced, so they can be dropped (5 % per order by default). QA tested the later rule: move and deliver orders were dropped with the chance at 100 %, and a deliver order while thirsty was never dropped. Is that the intent?
- Q5 (T5) At dawn a nomad whose own job was paused by the night does not always take it back: in 3 of 6 runs it picked a plant 5 m from the fire instead of walking 33 m back to its wood (and once the same swap happened by day). Must a paused job come back at dawn, or may the nomad choose anew when it is free again?
- Q6 (answered by build 7) A nomad with no path to the light now logs "Getting dark" once (1 line in 150 game s; was 20 lines in 3 min). "Again the next night" is not tested: see the T5 + T6 row.
- Q1 (answered by round 1) Reaction time is now 0.4-1.0 s from collapse to "Rescuing" for a free helper gathering, wandering, watching or resting tired, and the target is up in 3.9-4.7 s (was 46-84 s).
- Q2 A rescue from the stockpile takes 2 units out (the helper's usual supply pick-up) and gives 1: stockpile -2, helper keeps 1. OK?
- Q3 (answered) Balance, from the soak: with the 100 m seek range nobody collapses in 2 game days (12 of 12 alive), see "Soak numbers".
- Q7 A tired helper (20 % stamina) can run out of stamina on the way and rests 20 s mid-rescue (bug above). Should a tired nomad help at all, or only above some stamina (say 40 %)?

## Soak numbers (balance, no orders, 12 nomads, 2 game days at 16x, boredom chances at default)
Build 6 (2026-12-23, 04:40 UTC): collapses 0 - rescues 0 - deaths 0 - 12 of 12 alive at the end (150 s real). Water need cycles 0 -> ~78 % and back: they drink (seek range 100 m). Plants need ended 5-70 %. Per-150-s snapshots are in `nomads_v1/Saved/QA/ms1-t3-t4/result_r1_soak.json`. The rescue path was not exercised by the soak (nobody fell): it is covered by the checks.
Build 5 for comparison: 11 collapses, 0 rescues, 11 deaths, 1 alive (they never drank: 15 m seek range).

## Left for the user
Stockpile and collapse (T3 + T4): 1) Right-click the stockpile with a loaded nomad (thirsty 60 %+): does it read as "delivers, then drinks, then back to work"? 2) The collapse pose (`A_Biped_Collapse`): does it look like a nomad lying down, and is it clear that it needs help? 3) Real mouse: click a collapsed nomad, right-click another nomad onto it: does the helper walk over? 4) After death: the body stays, can't be clicked or selected; the list and the bars lose it (a script counted 12 rows to 10, a script can't judge the look). 5) Does a nomad on the way to the dead one walk through the body without a hitch?
Weather panel (eye-checks, a script can't judge them; full list in `Notes/weather-panel.md`): 1) open panel at 1080p: no overlap with cheat column, lists, log, time-scale panel; F12 hides it. 2) Snow/Rain/Storm show ground effect at once, Clear removes it. 3) Night brightness slider visibly darkens midnight. 4) Wind direction turns rain/snow slant. 5) Sand + Start sand funnel: funnel appears. 6) Campfire sliders change glow. 7) Reset restores all.
Campfire effects (T14): at night, camera on each fire (Small, Medium, Large): do the flames move, spark and glow, and read as a fire at the normal RTS camera? Does the glow circle look like the same size as the lit circle the nomads settle in? A script proves the parts exist and the numbers, not the look or the motion.
Gather animation (T7): at the normal RTS camera, order a nomad to gather: does the grab with the hands read clearly?
Night light + boredom (T5 + T6): 1) At night, with the camera on a campfire: do the nomads settle around it and look at home (stroll, rest, watch), not crowded on one spot or lined at the edge? 2) The "(bored)" text above a nomad and in the character panel: readable, and does the log line say why ("Got bored of gathering Wood: wandering off")? 3) A nomad that walks away to rest ("Wants some space"): does the 5-10 m walk look like a choice, not a glitch? 4) Does a nomad that delivers a half-full bag look deliberate? 5) Dawn: do the nomads leave the fire in a natural way?
Names + log (T13 + T12): 1) Start the game twice: 12 nature names (e.g. Birch, Finch), different the second time; same name in the list, character panel, label above the nomad and the log (the bars can't be read headless). 2) Read a nomad's activity log for 2 min: does it read as one line per action ("Rested to 100% by resting for 15.2 s")?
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
- **Editor lock (my second mistake 2026-12-23):** `set -o noclobber; echo ... > editor.lock && echo LOCKED` does NOT stop the lines after it, so the run went ahead without the lock. Always `if echo ... > Notes/producer/locks/editor.lock; then <run>; rm -f ...editor.lock; else <report "waiting for the Editor"> ; fi`.
- **T5/T6 script lessons:** (1) `put()` checks floor (line trace) and navmesh: a nomad teleported where the map has no floor falls and is destroyed (south of the Small campfire there is none), and a spot on a floor island gives a partial nav path, so test nomads must start on `reachable()` ground. (2) The Status freeze cheat (`set_frozen(True)`, used by `calm`) also stops stamina from coming back: unfreeze a nomad whose rest you test. (3) One gathered unit takes ~60 game seconds: a full bag is ~10 min, so job tests run at 16x with waits of 700 s game. (4) Activity-log lines persist across parts: take a baseline of the lines and only count new ones. (5) A nomad may swap a job it was given for one of its own choice (a nearer resource): check the target before judging. (6) A stockpile with water/plants lets a "thirsty" nomad meet the need and stops it being a need: empty it and re-assert the need every tick. (7) `pick_space_spot` returns a Vector, or None when it declines. (8) Pending frames: "Wandering" at 4x with stamina exactly at the tired fraction can hide a stall: log speed and move status too.
- The result path of a script is fixed in the script (`H.start`), not the `-Result` argument of `run_headless.ps1`: a second run overwrites the first. Copy `result.json` away before the next run.
- **Test timing (T4 round 1):** `until(pred, timeout, step)` adds `step` per loop and sleeps in real time, so a "300 game seconds at 4x" wait is up to 300 REAL seconds. A background command is killed at its `timeout` and takes the headless Editor with it: use a background timeout of 1800000 for runs over 10 min, and wait in 10-min foreground polls.
- **Free-helper tests:** a wanderer takes any resource within 5 m (`ResourceSightRadius`) at once, so to catch "Wandering" stand 10 m or more from every resource; to get "Watching" use the batch 3 recipe (watch chance 1, interval 0.2, helper arrives Idle, stamina 80 %). `put()` can silently fail on a spot without floor: check the distance after a teleport (`place_near`).
