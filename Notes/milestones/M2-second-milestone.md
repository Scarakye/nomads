# Milestone 2 (MS2)

Status: closed (approved by the user 2026-12-23) · branch `milestone/M2-second-milestone` · started 2026-12-23 15:31 UTC. The target list is final (user, 2026-12-23).
The user's go, 2026-12-23: "I can't pause updates so just ignore it. The editor is closed." Then: "Ok go!"
Rules: `Notes/producer/milestones.md`. The user's words, unchanged, are under "Briefs"; "Done when" is the Producer's draft for them to correct.
Numbers marked * are proposals.

## Targets

### T1 · Screen flicker, blur and tearing · Must | closed
Player sees: a steady picture at any time of day, and a sharp one while the camera pans.
Done when: the cause of each is found and written down; no flicker in a still camera at midday, clear, and at night in rain; panning doesn't tear (VSync on, in the Editor and in the game);
the graphics card needs 14 ms* or less per frame at 1920x1080 on the user's PC, by day, by night and in rain; the user finds panning clear enough.
Your eye: both, in your own Editor window. A headless Editor can't show tearing.
Don't: change the art style, or lower quality without saying so.
Known, from the test with the user in their Editor window (2026-12-23, midday, clear, "Show whole map" on; 60 Hz monitor):
- All of it shows only while panning. Camera still for 30 s: no flashes.
- **Blur: mostly not in the picture the game draws.** A screenshot taken while panning is sharp, and a slow pan looks sharper. Motion blur off: no change. FXAA
  instead of frame blending: worse, "I see ghosts". Likely cause, not proven: frames take 19 to 20 ms (graphics card 17.8 ms, 1920x1040, fog on), but a 60 Hz
  monitor with VSync needs 16.7 ms or less, so some pictures are shown twice. What is left after that is the monitor and the pan speed (`PanSpeed` 2500).
- `r.VSyncEditor 1`: tearing and dark bands are gone ("I think so"), but the whole screen still gets darker and lighter. Reading: the bands were
  tears between a darker and a lighter frame, so there are two causes: no VSync, and a brightness that changes while panning.
- **Brightness: cause found.** `r.EyeAdaptationQuality 0` stops the flicker, and it came back with `2`. `r.DynamicGlobalIlluminationMethod 0` (Lumen off) didn't help.
  By day the exposure is automatic; at night `ANomadsTimeWeather` holds it fixed (`NightGrade`). Likely fix: hold it by day too, one value per time of day and
  weather. T7 may share this cause (the blend from fixed to automatic at dawn): fix them together.
- The fog's shaking edge is T8.

### T2 · Gathering next to the resource · Must | closed
Player sees: a gathering nomad stands at the resource and faces it.
Done when: in a long run with all four types, every nomad in the gather animation is within reach of its resource and faces it, also when others
crowd it, it runs out, or it shrinks.
Lead, not proven: in the user's screenshot (2026-12-23, 15:0x UTC) Cloud, Sorrel, Elm and Ember stand in a group on open grass. The log says all four were working on a
Rock 3 to 4 m from where they started, for minutes, but no rock is visible. Rocks shrink to 20 % (`Min Shrink Scale`) while nomads mine them, so it may be a tiny
rock hidden between them, with everyone still standing at the full rock's distance.

### T3 · Needs when there is no food or water at hand · Must | closed
Player sees: a hungry or thirsty nomad ordered to the stockpile looks after itself, also when the stockpile and its own supply are empty.
Done when: delivers → nothing to eat or drink in stockpile or supply → goes to the nearest plant or water → goes back to its job.
Known: today it goes on working until the need is urgent (80 %), and only then looks for a source.

### T4 · Rescue · Must | closed
Player sees: a nomad that sees a collapsed one (15 m by day, 4 m in the dark) or hears a call (40 m) drops everything and helps, for 10 s. If it can't, it waits next to it and calls others.
Done when: the hand-over takes 10 s; gathering, ordered and tired nomads that notice it go; one without anything to give waits close by and calls; a
nomad that hears the call comes; when it's over, everyone
goes back to what they did, the player's order included.
Your eye: does the call read at a glance?
A rescue comes before an order: in the design bible since 2026-12-23 (the user's answer 4).
Note: replaces MS1's rules "ordered nomads don't go by themselves" and "only the fastest one goes".

### T5 · "In trouble" animation and Dead pose · Must | closed
Player sees: a collapsed nomad moves in a way that says "help", not "asleep". A dead one lies in its own pose, and its name stays in the list as "Dead".
Done when: both play on every body family; the pose changes at death; the list shows the name with the task "Dead", greyed, at the bottom*, and clicking it
pans to the body*.
Your eye: tell sleeping, in trouble and dead apart from the normal camera height.

### T6 · Nobody in the fire · Must | closed
Player sees: nomads walk around fires and sit beside them.
Done when: in a full night with all three fire sizes, no nomad's position is inside a fire.

### T7 · Campfire light at dawn · Must | closed
Player sees: as night turns to day, the ground around a fire doesn't go white, from any camera distance.
Done when: no blown-out area around the three fires from 04:00 to 08:00*, at the closest, middle and farthest camera.
Don't: make the fires dimmer at night.

### T8 · Softer fog · Must | closed
Player sees: sight fades out gradually instead of ending at a line. Edges are smooth and still, not pixelated or shaking, and beyond the map it is not a blue that looks black.
Done when: no hard step or visible pixels at any camera distance; what can be clicked stays as it is.
Your eye: does it feel like the end of sight?
Known: the fog is drawn after the tonemapper. The nomad outline shook for that reason and was fixed by drawing it earlier (`Notes/look-dev.md`, "Jitter
fix"). Likely the same here, not proven. Drawing it earlier can change the exposure, so check that too.

### T9 · Panel and log fixes · Stretch | closed
- The blue text under a resource's portrait is its name ("Tree", "Rock", "Grass"), not its type.
- No "No Rock yet after X s" lines. One line per unit gathered, with the total work time it took.
- Bug left from MS1: at a boredom chance of 100 %, about 1 roll in 1000 isn't bored.

### T10 · Memories, grouped · Stretch | closed
Player sees: one line per kind of object, such as "Tree · 6 seen · nearest 23 m · 8 left".
Done when: one line per kind; the numbers match what the nomad remembers; the distance follows the nomad.

### T11 · Resting near someone · Stretch | closed
Player sees: some nomads that want to rest sit down near one they can see, facing them.
Done when: it happens as often as its setting says (30 %*); otherwise they look for their own space, as now.

### T12 · Personal hunger and thirst · Stretch | closed
Player sees: nomads get hungry and thirsty at slightly different speeds.
Done when: each has its own fixed speed within ±15 %* of the normal one. Later this comes from traits, knowledge and personality: leave one place to plug that in.

### T13 · Stockpile piles · Stretch | closed
Player sees: piles of small pieces of plants, wood and rock instead of half spheres, and one open-top barrel for water.
Done when: the piles grow with the amount; the barrel keeps its size and its water level rises and falls in bands; all can be hovered and selected as now.

### T14 · Moonlight switch · Stretch | closed
Player sees: a cheat button that switches between a black night (now) and a little moonlight in which a nomad's own 4 m circle shows.
Your eye: which one stays.

### T15 · Particle campfire, as a test · Stretch | closed
Player sees: a campfire of real particles that lean with the wind, next to the present one.
Done when: both stand in the Gym; the present fires are unchanged.
Your eye: which one stays.

### T16 · Art for the plain cylinders · Stretch | closed
Done when: the 4 in the pond and the dark posts on some areas have real art.

### T17 · Still water for the pond · Stretch | closed
Player sees: a pond that ripples in place, without a current.
Don't: throw the flowing look away; it is for rivers.

### T18 · Bars above nomads only when needed · Stretch | closed
Player sees: bars above a nomad only while it is selected, hovered or in urgent need.
Done when: all three cases show them, and nothing else does; a cheat brings them all back.
Known: replaces "always on", which was "implemented for testing purposes". The user's further goal is no bars, with posture and animation instead.

### T19 · Ears and horns as their own body part · Stretch | closed
Player sees: nomads with different ears and horns, or none ("Bare").
Done when: one slot in the genes, ears and horns are combined sets, Bare can be chosen; repeatable random draws fit; a swap leaves nothing behind.
Don't: break the heads with built-in ears. Brief: top of `Notes/art-extra-bones-plan.md`.

### T20 · Wings · Stretch | closed
Player sees: a nomad with wings that fold and spread.
Done when: one pair on a rig that suits flying later; folded and spread wings don't cut through arms, tail or load.
Don't: flying, inheritance, longer limbs. Same brief as T19.

### T21 · Four-legged nomad, as a test · Stretch | closed
Player sees: one four-legged Cat, "A · Compact", standing and walking in the Gym next to a normal nomad.
Done when: one rig, one standing pose, one walk; paws hold on flat ground; then stop for the user's look.
Don't: a library of parts, or inheritance. Brief: top of `Notes/art-quadruped-anatomy-plan.md`.

### T22 · Rescue animations: helping and calling · Must | closed
Player sees: a helper bends over the collapsed nomad and helps it for the whole 10 s. A nomad that can't help visibly calls others.
Done when: both loop cleanly on every body family, start and stop with T4's states, and no pose gets stuck.
Your eye: can you tell helping, calling and gathering apart from the normal camera height?

### T23 · Stockpile animations: dropping off and taking · Stretch | closed
Player sees: a nomad puts its load down at the stockpile, and picks up what it takes from there.
Done when: each plays once per drop-off or pick-up, facing the pile or barrel, on every body family; the nomad then carries on.
Don't: exact hand contact with each object.

### T24 · Animations for everyday life · Stretch | closed
Player sees: from a nomad's body alone that it is eating or drinking, carrying a heavy load, bored, handing something over to another nomad, or tired while walking.
Done when: each plays in its own situation on every body family, starts and stops cleanly, and feet don't slide in the two walks.

### T25 · Getting up · Stretch | closed
Player sees: a nomad stands up smoothly after a rescue and after a rest. "There is currently snapping."
Done when: no snap from lying to standing or from sitting to standing, on every body family; an order given meanwhile starts right after.

## Not in MS2: their own milestone, planned first (user: "Ok")
- **Nicer terrain materials**, all in one: snow, desert, bog, wetland, and also the pit, steep slope, stairs and paths ("Give them the new look too").
- **Modular water system** for bodies of water of different shapes: ponds and rivers, still and flowing.

## Answers for lane C (user, 2026-12-23)
- T5: unmistakable, also at the farthest zoom: lifts its head and reaches out weakly again and again, then sinks back.
- T22, calling: one raised arm and an open upper body, readable from every side. No speech icon now; floating icons for actions come later.
- T16: reeds in the pond, weathered posts on land, still readable as markers.
- T20 and T21 stay in MS2, done last: "It's ok that it will take longer this time."
- Hidden traits: "wait until traits do something", so not in MS2.

- T24: one shared hand-to-mouth movement for eating and drinking.

**Rule for this run:** "Ensure that Agent Manager is flagged when a significant bottleneck occurs." Working definition: a lane, or anything everyone needs (Editor,
build, QA), waits for more than 20 minutes. The Producer sends it what waits, on what, since when, and adds it to the Timeline.

## Lanes (agreed 2026-12-23: "Split is ok")
| Lane | Targets, in order | Files | Waits for |
|---|---|---|---|
| A Behaviour (Claude) | T4, T2, T3, T6 → T12, T11 | `RTS/NomadsUnit.*`, `Survival/`, `AI/`, `Log/`, `Appearance/` until T5's code is in | nothing; T5's clips start as placeholders |
| B Screen, world, HUD (Claude) | T1, T7 → T14, T9, T10, T18 | `Environment/`, `UI/`, `SidePanel/`, `Memory/`, render settings | T1: the user's eyes; T9's log lines: lane A's `Log/` |
| C Art (Codex) | T5, T22, T8 → T23, T25, T24, T13, T17, T16, T15 → T19, T20, T21 | clips, `Discovery/` and its material, stockpile, water, campfire and part assets | T19 to T21: `Appearance/` from lane A |

- T8 goes to Codex: it is mostly a look and a material, and lane C would otherwise have one Must. T7 and T14 stay together (same file).
- Codex's code gets a Claude review before each build. T5's code part (list, state) is lane A and B work.

**Codex's claims and own time estimates** (2026-12-23; minutes of work, without waiting, builds and QA)
| Target | Min | Files and assets |
|---|---|---|
| T5 | 25–45 | `Nomads/Biped/Animations`, clip settings on `BP_NomadsUnit` |
| T22 | 30–50 | the same |
| T8 | 35–70 | `Discovery/`: only the fog's drawing, and its material. Seeing and clicking stay as they are |
| T23 | 25–45 | as T5. Needs from lane A: what happens when it is interrupted |
| T13 | 35–65 | stockpile BP, new assets in `Environment/Resources/Stockpile`; its update code only if today's hooks can't show a barrel with bands |
| T17 | 15–30 | `BP_Water`, new still material in `Environment/Resources/Water` |
| T16 | 30–55 | `Lvl_Gym`, new assets in `Environment/Gym/MS2`. Collision and selection stay |
| T15 | 35–70 | `Environment/Campfire/MS2`, `Lvl_Gym`. Wind value: read-only, from lane B |
| T25 | 40–75 | two clips, same folder. An order waits until the nomad stands: lane A |
| T24 | 90–150 | five clips, same folder. Separate eating and drinking: 15–30 more |
| T19 | 60–120 | `Appearance/` after lane A, `Genetics/`, `DA_NomadGenetics`, Gen Tool, new meshes. Risk: heads with built-in ears, old saved data |
| T20 | 60–120 | `Appearance/` after lane A, new wing meshes and clips. Risk: fits the shared skeleton? cuts through arms and tail |
| T21 | 90–180 | new rig, mesh, two clips, own display BP, `Lvl_Gym`. Risk: proportions, walk, paws on the ground |

T8, Codex: drawing the fog earlier is a fair test against the shaking, but doesn't cure the blocky edge; that needs a softer blend in the 50 cm picture.

**Agreed names, so that nobody waits:** lane A adds these settings on `ANomadsUnit` ("Unit|Animation", like `GatherAnimation`; empty = as today) and plays them:
`DeadAnimation` (held) · `RescueAnimation` (loop) · `CallForHelpAnimation` (loop) · `DropOffAnimation` (once) · `TakeAnimation` (once) ·
`ConsumeAnimation`, `BoredAnimation` (loop) · `GiveAnimation` (once) · `LoadedWalkAnimation`, `TiredWalkAnimation` (loop) · `GetUpAnimation`, `StandUpAnimation` (once; after a
rescue, after a rest). `CollapsedAnimation` stays;
it now has to loop. Codex makes the clips and assigns them.

## Time estimate (from MS1's clock, 2026-12-23)
MS1: 19 targets in 6 h 35 min; nearly all game code was written in the first 55 min, all Musts closed after 5 h 36 min; an Editor ran for 288 of 393 min; Codex
was busy for about 70 min.
MS2, rough: Musts 4 to 6 h · everything 10 to 20 h, set by lane C, whose own work adds up to 9 h 30 min to 17 h 55 min; T19 to T21 are 3 h 30 min to 7 h of
that, and come last. Weak spots: T1 (cause unknown), T19 to T21 (new rigs; MS1 had nothing like it).

## Assumptions
- T13: one barrel per water slot. A stockpile with more than 50 water uses a second slot today, so it shows a second barrel; at 0 the barrel goes away and frees the slot. 5 water
  bands for 1 to 50 units, both settings. **For the review:** "single barrel" could also mean one for the whole stockpile; that needs a change to how slots fill up.
- T19 to T21 are Stretch: they are the largest art jobs, and nothing else waits for them.
- Lane A (M1 to M11, full text and where to change each: `Notes/nomad-behaviour.md`, "MS2 assumptions"). For the review: everyone who notices a collapse comes, also with nothing to give ·
  a helper that is itself 80 % hungry or thirsty eats first · the 3 minutes keep running during the 10 s help, so help can come too late · a new order never cuts the 10 s, but does end the
  waiting · rocks end at 40 % of their size instead of 20 % · a nomad that finds no room at a small rock drops the job.
- Lane A, second part (M12 to M21, same note). For the review: hunger and thirst have separate speeds per nomad · handing over stops the giver for 1 s, also during an order · eating at a
  stockpile shows eating, not taking · the log's work time is 60 s for every unit today, as all nomads work equally fast · all poses fade over 0.2 s.
- T1, lane B: exposure is held and follows only clock and weather; VSync on. Quality lowered for speed in `DefaultScalability.ini`: kept picture 1x instead of 2x the screen (12.7 → 11.2 ms,
  slightly less fine detail) and bounced light at High instead of Epic (12.7 → 11.1 ms, softer). T7: fires dim by day as much as the exposure opens.
- T19: first sets for Cat, Dog and Rabbit; two horn shapes (Crescent, LeafCrescent) shared by all three. The Dog's side ears are subtle.
- T23, contract for lanes A and C: drop-off and take clips play once (about 1.5 s, length read from the clip), in place, from standing to standing. The goods change hands at the
  start, as today, so an interruption loses nothing. The nomad faces the pile and stays until the clip ends; an order, rescue, urgent need or collapse cuts it with a 0.2 s blend.
- T25, for lane A: a rescue can end midway through a reach, so blend from the actual current pose into `GetUpAnimation`; its first frame matches the low end of the collapsed loop.
  Clip lengths: rescue 2 s (5 loops = 10 s), call 1.6 s, collapsed loop 2.8 s, dead 0.1 s held, get up 2.5 s, stand up 1.3 s (starts in the last pose of `A_Biped_SitDown`).
- T24, for lane A: give 1 s (match it to `GiveSeconds`), eat/drink 1.6 s, bored 4 s, loaded and tired walk 0.8 s with the present 140 cm stride. Keep the walk phase when
  switching walks, play rate = speed / 175 cm/s.
- T8: sight fades over 5 m inside the present radius (`EdgeSoftness`), so the outer 1 to 1.5 m is nearly black but can still be clicked.
- T8: the colour beyond the map is a clear dark blue, RGB 37/55/74, by day and night. Change it in the material `M_FogOfWar`, `VoidColour`.
- T15: the particle fire is a look test, without light or collision of its own. Its lean stops growing above a wind of 550. **For the review.**
- T7: by day, fires give a quarter of their light (`CampfireDayShare` 0.25); night unchanged. For the review: 04:00 looks pale from daylight alone. T14: moon angle `MoonPitch` -50, `MoonStrength` 0.4, an estimate. Both on the time and weather actor.
- T2, for the review: nomads give up on a crowded resource within 0.2 s (4 tries, 1 to 11 times per test run) instead of waiting for a free place; ordered jobs too. Not changed: nobody asked for waiting.
- T20, **for the review:** wings show only on one display figure in the Gym (asked of Codex 20:22 UTC), not on game nomads: the brief is one pair as a test. They have no dark outline yet.
- T19, **for the review:** with shared ears, or none, Cat, Dog and Rabbit look much alike.
- T19 and T20, **for the review:** wings show only on a head without a T19 set, so wings with new ears or horns don't combine yet. New random nomads always get a head set (their own family's ears are one of them).
- T1: flicker is judged as real light change: a moving picture against a still one from the same camera spot, and frame to frame, both at most 2 %. That the same ground looks up to 8 % brighter in one part of the screen than in another is not counted. **For the review**, as an eye-check.
- T1: the pan at 06:00 stays without proof: it passes (0.26 % per frame, 1.04 % against still), but so does the old automatic exposure there, so the test can't show a difference. The name click at 06:00 covers that hour.
- T1, **for the review:** the outline under the cursor is a little brighter at midday and at night, dimmer at 06:00. The nomads' own dark outline looks white at 06:00, before and after MS2; likely the same fault in `M_OutlineBand`, not touched.
- T21, **known and left for the review:** the cat's left hind paw slides 4 to 5 cm at the first step of each round.

## Timeline
- 15:31 UTC · go. Go check all green, start build = build 9's code. Lanes A, B and C start.
- 15:41 UTC · T2 cause proven: only rocks shrink sideways while mined, so they shrink away from the nomads (up to 1 m). T8 code reviewed. T5, T22, T23 clips made, not yet in the game. Codex waits for build 1 with its Musts since 15:37; it makes T25 and T24 clips meanwhile.
- 15:46 UTC · lane A code ready: T4, T2, T3, T6, T5 state, all animation settings. Build 1 waits for lane B's measuring run (the "before" numbers need build 9). T1 and T7 go into build 2.
- 15:51 UTC · build 1 starts, 6 min late: a crashed measuring script of lane B kept the Editor open. It now gets a time limit. No "before" GPU numbers from build 9; lane B compares on build 1.
- 15:56 UTC · build 1 done (T4, T2, T3, T6, T5 state and list, T8 fade), smoke check 19/19 at 16:00. Two of my own failed smoke scripts cost about 2 min. Flagged to the Agent Manager: Codex's Musts waited 20 min for this build. Editor order: Codex import, lane B measuring, QA.
- 16:02 UTC · Codex: all 13 clips imported and assigned on `BP_NomadsUnit`. T5 and T22 are at QA.
- 16:15 UTC · QA lost about 6 min (from 16:09): two finished measuring runs of lane B hung at exit. Closed, but Windows keeps a dead rest of each (3 GB) until the PC restarts. Lane A code ready for build 2: T12, T11, T9 log, T23 to T25. T5 list test: 10/10.
- 16:17 UTC · new Producer thread. Lane B code ready for build 2: T1, T7, wind fallback, T14, T9 name, T10, T18. All lanes are ready; build 2 waits for QA on build 1 (T4, T2, T3, T6). The two hung game runs came from lane B's own exit timer, now removed; not proven until its next `-game` run.
- 16:17 UTC · Codex: T20 wings proven offline (own five-bone rig on the chest, 1,122 clearance samples pass); real load and motion wait for the Editor. Steps: `nomads_v1/Saved/MS2Anatomy/T20/README.md`. T21 started offline.
- 16:19 UTC · lanes A and B idle: all their code is written, they wait for QA on build 1, then build 2. T13 test script ready (not run).
- 16:22 UTC · bottleneck, flagged to the Agent Manager: QA of T5 and T22 waited 20 min (since 16:02) for the one Editor: lane B's measuring until 16:09, its hung runs until 16:16, then lane A's four tests. T4's run took 5 min; T2 runs since 16:21.
- 16:25 UTC · T4 on build 1: 9 of 14 checks, lane A looks for the cause; T5 and T22 are tested on build 2. Codex: T21 proven offline (`nomads_v1/Saved/MS2Anatomy/T21/README.md`), now prepares its Editor scripts and a T19 code draft. Risk: the two dead processes have the game DLL loaded, so build 2 may need the user's PC restart.
- 16:36 UTC · QA on build 1: T2 16/16, T3 6/6, T6 15/15, T4 21/22 (seeing a collapse in the dark: script fault by the log, re-test on build 2). Build 2 starts.
- 16:41 UTC · build 2, first try: failed after 5 min on two small compile errors in lane B's `NomadsHudWidget.cpp`; the Producer fixed both. Second try runs. The locked DLL hasn't been tested yet (it never got to linking).
- 16:43 UTC · build 2 is blocked: all code compiles, but linking fails (LNK1104), as the two dead processes lock the game DLL. Needs the user: "rename is OK" or a PC restart. Phone alert not delivered (Remote Control off). Build 1 still works: QA tests T5, T22 and T4 in the dark on it, then Codex does T17, T16, T15. Lanes A and B idle: they wait for build 2.
- 17:00 UTC · build 1: T4 22/22. T5 + T22 67/106: the Dead pose never shows and a caller may get stuck in the call pose; lane A checks both, re-test on build 2. Codex's Editor turn (T17, T16) starts. Build 2 still waits for the user.
- 17:05 UTC · T17: the still ripple works in an unsaved test (39/39, no drift) and its material is saved, but `BP_Water` can't be saved: file in use, likely by the dead processes. `Lvl_Gym` is locked too, so T16 is only tried out unsaved. A PC restart is needed for these.
- 17:09 UTC · T16: reeds and two posts saved as new meshes, tried in an unsaved Gym (collision, labels and selection kept). T16 and T17 only need to be placed once the files are writable. QA re-runs T5 + T22 on build 1.
- 17:22 UTC · flagged to the Agent Manager (build 2 blocked since 16:41): all three lanes idle: everything left needs build 2 or writable files, so the user's PC restart. T19 and T20 code drafts reviewed OK, planned for build 3. QA still tests T5 + T22 on build 1.
- 17:31 UTC · T5 + T22 pass on build 1 (149/150, the red was a script fault; then 69/69). So T2, T3, T4, T5, T6 and T22 pass on build 1; of the Musts, T1, T7 and T8 are left. Lanes A, B and C idle until the user's PC restart; QA ports two old test scripts.
- 17:40 UTC · last two old test scripts ported (18/18, 23/23). Everything stands still: waits for the user's PC restart.
- 18:18 UTC · the user restarted the PC (18:14) and said "Resume". Dead processes gone. Everything stood still from 17:40 to 18:18. Build 2 starts.
- 18:20 UTC · build 2 done at 18:18, smoke check 19/19. Editor order: Codex (T8, T13, T17, T16, T15), lane B's checks, QA. Codex also copies T19 and T20 into the source for build 3.
- 18:28 UTC · T8 on build 2: sight edge soft and smooth; beyond the map is still black (drawing the fog later made it blue but the border ragged and moving). One more 10 min attempt with a border computed from the map's rectangle. T19 and T20 code is in the source for build 3.
- 18:30 UTC · T13: stockpile meshes and `BP_ResourcePile` saved, Codex's own check 54/54; QA tests it later. T8's void colour is tried now.
- 18:34 UTC · T8 works: blue beyond the map with a straight, still border (computed from the map's rectangle), cost about 0.2 ms, saved. QA next. All nine Musts are now built.
- 18:35 UTC · T17: the pond uses the still water, saved, Codex's check 30/30; the flowing `M_Water_Pond` is kept for rivers. T16 runs.
- 18:38 UTC · T16: reeds and posts placed in `Lvl_Gym`, saved; Codex's check 60/64, the 4 reds are the same before and after (overlapping areas). T17's material gets its flag for packaged builds, then T15.
- 18:46 UTC · T15: particle campfire next to the present ones, leans with the wind, Codex's check 12/12. It is only the flames: no light, no collision. Codex's Editor turn is over (T8, T13, T15, T16, T17 all saved); lane B has the Editor, then QA. Lane C idle until build 3 (T19 to T21).
- 18:59 UTC · lane B's check of build 2: two real bugs. T7: fires still wash out the ground from 04:00 to 06:00. T14: the moonlight is far too faint. Both fixes go into build 3 with T19 and T20. QA tests lane A's targets on build 2 meanwhile.
- 18:59 UTC · lane B code ready for build 3 (T7, T14). T1 measured on build 2 at 1920x1080, target 14 ms: day and rain 10.5 ms (slowest 5 %: 12.0), night 7.2 (8.7). Brightness changes 1.2 % while panning at midday, was 15.6 %. The `-game` run closed cleanly, so the hang is solved.
- 19:30 UTC · QA on build 2: T4 22/22, T6 15/15, T5 + T22 123/123, T12, T11, T9 log, T23 to T25 28/28 on all three body families, bored clip and 100 % boredom 6/6. T2 once 17/18, once 18/18: at a rock's last unit a nomad sometimes faces away; lane A looks for the cause in the Editor (6 min). Build 3 waited for these tests since 18:59; lanes B and C idle since then (over 20 min, one Editor).
- 19:41 UTC · build 3 starts: T7, T14, T19, T20, T2. T2's cause wasn't found (0 cases in 3 probe runs); a nomad now turns to its resource all through its work, QA runs T2 three times.
- 19:47 UTC · build 3 done at 19:46 (5 min), smoke check 19/19. Editor order: lane B (T7, T14, 10 min), QA (all open tests), Codex (T19 to T21).
- 19:53 UTC · new Producer thread. Lane B's check of build 3: T7 and T14 work, 25/25. QA has the Editor: T2 three times, T1, T7, T8, then the Stretch targets. Codex next, 45 to 60 min (its estimate). Lanes A and B idle: all their code is written, they wait for QA.
- 19:58 UTC · Codex: T19 to T21 fully prepared offline, all scripts syntax-checked. Lane C idle: waits for the Editor, after QA.
- 20:12 UTC · QA on build 3, all open tests done in 19 min with two Editors: T2 three times green, T7 9/9, T8 55/55, T9, T10, T14, T18 25/25, T13 54/54, T15 37/37, T16 128/128, T17 22/22. T1: settings, still camera and speed pass (slowest 5 % at most 11.2 ms); one minor red (brightness 2.3 to 3.9 % off in the first sample after a 45 m camera jump), lane B looks at it offline. Codex has the Editor for T19 to T21.
- 20:13 UTC · 21 targets closed and committed (not pushed), in 7 commits; T19 and T20 code in its own. Targets that share code share a commit; the commits in between weren't built one by one, the last one equals build 3.
- 20:14 UTC · T1: the red check was mostly the test's own fault (camera still gliding). What is left after an instant 45 m jump: 1.5 to 2.3 % at 06:00, 3.7 to 6.0 % at midday, gone after 0.25 s (automatic exposure: up to 22 %). The "1.2 % at midday" of 18:59 was too low. A player can't jump like that; panning and a name click get their own measurement after Codex's Editor turn.
- 20:16 UTC · T19: ears and horns saved (8 meshes, lookup, morph profiles), Codex's checks 132/132 with a fresh reload; the old looks are unchanged by its check. Not tested yet: old saves, Gen Tool clicks, portraits. T20 runs.
- 20:21 UTC · T20: wings saved in their own folder, Codex's check 15/15 after a fresh reload, no hits with arms or tail in 87 poses. They show only on a test nomad: off for all others. T21 runs.
- 20:28 UTC · T21: four-legged cat, a normal control and one winged figure stand in the Gym, saved; Codex's checks 30/30 after a fresh reload. All 25 targets are built. QA: T1 in motion, T19 to T21, then the full regression. Codex needed about 15 min of Editor time instead of 45 to 60.
- 20:29 UTC · the cat walks only once, for 2.4 s, 4 s after the start: easy to miss, so Codex makes it repeat after QA's first T19 to T21 round. Then T21 again and the full regression.
- 20:43 UTC · QA: T19 91/91, T20 57/57, both committed. T21 53/61, two minor bugs (paws jump at the start and end of the walk, soles 0.76 cm in the floor): Codex fixes them with the repeat. T1 in motion RED: panning is smooth per frame (0.1 to 0.25 %), but the ground drifts 2 % at midday and 15 % at 06:00 over 40 m, and a name click at midday has one 3.3 % step. Lane B looks for the cause (fix round 1).
- 20:47 UTC · T1: the 3.3 % step was a picture of the Editor's own window, not the game; without it the largest step is 0.67 %. Most of the drift comes from where the ground is on the screen (view angle), not from light changing over time; one run after Codex has to prove it (`probe_motion`, 4 to 6 min).
- 20:52 UTC · T21 fixed and saved: the cat's walk repeats every 8.4 s, soft start and stop, soles on the floor (Codex's check 28/28). Lane B has the Editor for T1's cause, then QA.
- 21:07 UTC · T1: a second cause of the flicker found: when an object under the cursor gets its outline, the whole picture changes brightness (13 % at midday, 39 % at 06:00). Likely its material `M_ResourceHighlight` counts the exposure twice. Panning itself passes at midday (0.07 % per frame, 0.86 % against a still picture). Lane B proves it and fixes the material, no build needed.
- 21:17 UTC · T1: the flash is fixed (outline on against off: 7.6 % to 0.02 % at midday, 29 % to 0.09 % at 06:00), saved and committed. QA runs T1, T21 and the full regression, the last round. QA waited for it since 20:48 UTC, Codex has nothing left to build.
- 21:25 UTC · T1 and T21 pass and are committed: all 25 targets are closed. The full regression runs.
- 21:53 UTC · QA final regression done: no red check needs a code or asset change. Flicker checks: the fire light follows the held exposure (`GetCampfireExposureScale`), the test expects a fixed value. Rest-walk checks: the test's neighbour stood 27 m away, not 3 m. Outdated MS1 tests go to QA. Review page delivered.

## Ideas
- none

## Settled in the MS1 review: stays as it is
T13 names · T10 time panel · T2 day length · T6 bored · T18 right-click · T19 remembered places · tired nomads may rescue · test area names show in the fog ·
a rescue takes 2 units · T5 dawn · at dawn a nomad chooses again · move, meet and deliver orders can get boring · food and water within 100 m, also unseen (for now).

## Briefs
The user, 2026-12-23: "We are going to begin building the target list for MS2, but don't start the work yet. First we will add to the list and agree upon it."

The MS1 review, unchanged (T numbers here are **MS1's**; the questions are below it):
> T13 names: Good
> T9 resource panel: Change - The blue display text under the portrait should show the name of the resource, not its resource type, e.g. "Tree" "Rock" "Grass"
> T11 tabs: Change - Keep the number of lines as small as possible by grouping memories by object type. Surfaced information in the panel is: object type, how many have been seen, distance to the nearest one and its capacity.
> T10 time panel: Good
> T7 gather animation: Change - Issue: Nomads observed using the gathering animation while standing in and facing an empty space. Check they are actually moving to and standing next to the resource they're gathering?
> T3 stockpile: Change - Works if the nomad has food/water in its supply, and presumably if there is some in the stockpile (there was not when I tested it). If neither condition is met, the nomad fulfils the work order without attending to its need.
> T12 log: Change - Remove the log entries saying "No [ResourceType] yet after X s". Just print a line when a resource unit is actually gathered, and the total work time it took to gather it.
> T8 pose: Change - It could just be sleeping. Needs to be clearer it is in trouble. Needs animation?
> T4 rescue: Change - Rescuing should take longer to complete (10s). Nomads should try to rescue each other even if they are tired. Nomads should notice a nearby nomad needs rescuing even if they are gathering, and rescuing interrupts any of their other actions. If they notice a nomad needs rescuing but cannot do it themselves, they wait nearby and call for help, which attracts other nomads' attention.
> T4 death: Change - Keep the nomad's name in the list but show their task as Dead. Create a new 'Dead' pose for the character model to use.
> T5 at the fire: Change - Issues: Nomads observed sitting on the fire (small). Nomads observed walking through fires.
> T14 campfires: Change - Issue: Light is extremely blown out/overexposed as the night turns to day. Not so bad when the camera is close-up, but still an issue. Very bad when the camera is at max distance.
> T5 dawn: Change
> T2 day length: Good
> T6 bored: Good
> T6 own space: Change - Add a random chance for a nomad who wants to rest to decide to rest near another nomad (within view), facing them.
> T18 fog by day: Change - The black fog of war is very harsh around vision areas, it should be more graduated so there's less of a harsh contrast, and vision area feels more like a fall-off rather than binary.
> T18 right-click: Good
> T18 edges: Change - Agree with the decision, but it doesn't look good. The circles are very pixellated and dim blue looks black.
> T19 remembered places: Good
> T17 terrain: Change - Ok for now but they don't look good. These terrain types should be folded into planned work for nicer terrain materials.
> T15 water: Change - Looks pretty weird right now, needs to be folded into the implementation plan and work for different shapes of bodies of water (modular system). The water looks like it's flowing in one direction, which is appropriate for a river but not for a pond. There needs to be a different effect for water without a current.
> T16 rocks: Good - Also create new meshes for resources at the stockpile to replace the existing hemispheres. They should represent the resource type that's been gathered, depicted as broken down into smaller pieces and piled up.
> Q1: ★ Add a little moonlight, so that the 4 m circle shows - Make a cheat to toggle between both options so I can compare.
> Q2: ★ Yes, late is better than never (now)
> Q3: Rebuild as real particles, which can react to wind - Show me the particle system as a test. Preserve the current implementation in case we go back to it.
> Q4: ★ Give them art in the next milestone
> Q5: ★ Leave them, they are test labels (now)
> Q6: ★ Leave it out
> Q7: ★ Fine (now)
> Q8: ★ Chooses again (now)
> Q9: ★ Keep it (now)
> Q10: ★ Fine for now
> Q11: ★ Give each one a small personal difference - In future, this will tie into each nomad's traits, knowledge and personality
> Q12: Give them the new look too
>
> Additionally, I noticed a major graphical issue: The screen is often flickering, this happens with any time of day or weather effect but is most noticeable at daytime, clear. Additionally, there's heavy blur and possible screen tearing when panning the camera.

The 12 questions they answer (options after the dash):
- Q1: Outside the firelight the night is completely black. You can't see a nomad's own 4 m circle either. — Keep it black (now) · ★ Add a little moonlight, so that the 4 m circle shows
- Q2: May a tired nomad (under 25 % stamina) go and rescue someone? It can run out on the way and rest: in the test, 26 s instead of 4 s. The limit is 3 minutes. — ★ Yes, late is better than never (now) · Only above about 40 % stamina
- Q3: Campfire flames: small moving pictures instead of Unreal's particle system. — ★ Keep them (now) · Rebuild as real particles, which can react to wind
- Q4: Some plain cylinders are left: 4 in the pond, and dark posts on some areas. — Leave them (now) · ★ Give them art in the next milestone
- Q5: The names of the test areas ("Hot area") show through the fog. — ★ Leave them, they are test labels (now) · Hide them in the fog
- Q6: A nomad that stops gathering before one unit is done logs "No Rock yet after 19.7 s". That is about 1 line in 5. — Keep the line (now) · ★ Leave it out
- Q7: A rescue takes 2 units from the stockpile: 1 for the collapsed nomad, 1 stays with the helper. — ★ Fine (now) · Take only 1
- Q8: At dawn, a nomad whose own job was stopped by the night: — ★ Chooses again (now) · Always goes back to that job
- Q9: Your orders to move, meet or deliver can get boring too (1 in 20), following your new boredom rule. — ★ Keep it (now) · Only gathering orders can get boring
- Q10: Hungry and thirsty nomads find food and water within 100 m, also in places nobody has seen. — ★ Fine for now · Only places a nomad has seen or remembers
- Q11: All nomads get hungry and thirsty at the same speed, so they can collapse in the same second. — Leave it (now) · ★ Give each one a small personal difference
- Q12: The pit, the steep slope, the stairs and the paths have their old look. — ★ Leave them (now) · Give them the new look too

The user's answers to the first question round, 2026-12-23, unchanged:
> 1. Merge MS1 into main, then make all changes in MS2
> 2. That was a mistake from me
> 3. Your rec
> 4. Your rec
> 5. Yes
> 6. Single open-top barrel at a fixed size. It doesn't grow or shrink, instead the water level it contains rises or lowers (using bands)
> 7. Ok
> 8. Two different symptoms: 1) The edge of the vision area (where it touches fog of war) is shaking/jittering constantly. 2) Even if Show whole map is turned on, there's a full-screen flicker where dark lines or bands appear for a split second. Hard to see exactly what it is in the moment, but very noticeable for a human
>
> Let's also add to the MS2 list: tasks with planned implementation that haven't actually been implemented yet. Codex Advisor has just pulled up that list.

The questions: 1 close MS1 first · 2 what should change at dawn · 3 stockpile and supply empty: nearest source, then back to the job · 4 a rescue also
interrupts the player's order, and the nomad resumes it afterwards · 5 notices what it can see, hears a call from 40 m · 6 water at the stockpile · 7 terrain and
water as their own milestone · 8 the flicker.
Codex Advisor's list: hidden traits · contextual bars · ears, horns and wings · four-legged anatomy.

The user, 2026-12-23: "Hidden traits: wait until traits do something". Then: "Does MS2 plan look reasonably distributed between Claude and Codex? Can you give
estimated times based on MS1?"

The user, 2026-12-23: "Split is ok, let's also add for Codex: animations for needing rescue, rescuing another nomad, calling for help, dropping off and taking from
the stockpile. Any other animations missing from current behaviours can be suggested. Give it its part". ("Needing rescue" is T5.)

The user, 2026-12-23, on the animation list and lane C's questions, unchanged:
> Animations: Add 1-5
> Questions:
> 1. Keep wings and cat in the current milestone. It's ok that it will take longer this time. Do it last. Ensure that Agent Manager is flagged when a significant bottleneck occurs.
> 2. Your rec
> 3. Your rec. In future we'll add floating icons for nomad actions, remember this for later.
> 4. Your rec
> 5. In addition to the animations listed above, take Codex's idea for getting up after a rescue. We also need getting up after rest, there is currently snapping.

1-5 = eating and drinking, walking with a heavy load, being bored, handing over, walking while tired. 2 = the "in trouble" gesture · 3 = the call · 4 = the cylinders.

The user, 2026-12-23: "One shared movement, target list is final, my editor is closed".

## Review round 1 (the user, 2026-12-23)
Their words, unchanged:
> T1 flicker: Good - No more flickers at any point during camera movement. Let me know what the issue was.
> T1 tearing and blur: Change - Dark bands and tears are gone. There's some natural blur from the moving camera. Would lowering the camera panning speed help? Maybe lowering all camera movement speeds?
> T1 name click: Good
> T5 in trouble: Good
> T4 rescue: Change - All nomads gathered round to help, but nobody could. Nomads need to figure out what the collapsed nomad needs, and go and get it (from the nearest resource or stockpile).
> T22 helping and calling: Change - All good, but can we add cheats to perform a specific action for each nomad?
> T25 getting up: Good
> T5 dead: Change - Good, add a cheat to kill the nomad.
> T2 gathering: Good - Note: Extra units (those that arrived last and couldn't fit) chose to watch the nomads gathering. that felt natural and expected from a player-given order.
> T3 nothing at hand: Good
> T13 stockpile: Good
> T23 dropping off and taking: Good
> T24 everyday moves: Change - Hard to make happen. Add cheats to perform different states mentioned.
> T9 panel and log: Good
> T10 memories: Change - Good but improve formatting: The memory itself is followed by a colon, e.g. "Burned area:". The next field is "Count: [Number]". The last field is "Closest: [Distance]".
> T18 bars: Good
> T6 fires: Good
> T14 moonlight: Change - I like moonlight on, but it's too powerful. It reads the same as remembered areas. Remembered areas should be in grayscale and duller, maybe blurry? Moonlight vision should be weaker in potency, perhaps radius and exposure
> T15 particle fire: Good - I like the mechanic of wind interacting with the fire. Let's keep it, implement as a real fire with the same behaviours and develop the wind interaction in future.
> T7 fires at dawn: Good
> T7 the light at 04:00: Good
> T8 edge of sight: Change - Your implementation was fine, but I still want a more gradual effect between "within vision" and "out of vision". Perhaps there needs to be desaturation or blur as vision area approaches the edges? Perhaps the fog of war visuals are too simplistic and harsh?
> T8 beyond the map: Change - Yes, but it's weird because the end of the map can be seen. On a full screen, the player should never be able to see past the edge of the map.
> T16 and T17 pond: Change - Ripples are nice, the lines still look weird. Reeds are nice, but from now on when we place a new asset that fits an existing paradigm (resource) then it should have all the same behaviours as other resources, e.g. selectable, character panel, gatherable
> T19 ears and horns: Good
> T19 Gen Tool: Change - Ears/Horns becomes a Default Parts slot (1 slots, 1 default).
> T20 wings: Good
> T21 four-legged cat: Change - Legs are good, but other body parts don't move as much, which makes it look robotic. Try more exaggerated animations in the tail, torso, head.
> T11 resting near someone: Change - Not sure if nomads know that they can join another nomad that moved off for its own space. They appear to only sit down next to each other if they were already both next to the gather site.
> T12 personal hunger: Change - Still some issues with nomads doing the same thing at same time (i.e. gathering/resting). We should implement tuneable rates for all nomad actions, in the future these will be tied into each nomad's traits, knowledge, personality etc.
> Q1: ★ A little moonlight - See my note above
> Q2: ★ The particle fire: build all three sizes, with light
> Q3: ★ One barrel per 50 (now)
> Q4: your recommendation: ★ When I ordered it, it waits for a free place - Nomad either waits, watches or does something else (e.g. idle, wander, any other own choice). There's a tuneable weight to that decision.
> Q5: ★ They stop while someone helps
> Q6: ★ Everyone (now) - Those who have something to give should be giving it. Those with nothing to give will call for help.
> Q7: ★ Yes (now) - In future, this decision is weighted depending on the nomad's traits/knowledge/personality
> Q8: ★ Give each family its own version of the shared ears
> Q9: ★ Fix both when wings become a real trait - Do the work required for wings to become a real trait.
> Q10: ★ Fix it with the next light work
> Q11: ★ Keep it as a test, and decide when you plan body types
> Additional feedback:
> - Observed a nomad retaining its "exhausted" tag and possibly exhausted state (for making decisions) even after it hard rested enough to reach "tired" range, and so on
> - If the game is started naturally and many nomads are given the same order, they'll keep doing the exact same thing at the exact same timings. There needs to be more randomness in how nomads' statuses drain and how much resources they can gather, eventually tied to their traits/knowledge/personality etc.
> - Balancing: Nomads rest too often. They should work for 3 mins before needing to rest, which takes 1 min. In that time, they should acquire 1 unit of resource. Thus if a nomad worked non-stop for a whole day (20 mins) without taking meals, they'd acquire 5 units of resource in that time.
> - Observed a bored nomad ignoring a player order, even though it was made after the nomad was already bored. Instead, the nomad should respect the order, although it will still remain bored until other mechanics release that state.

What the code says (checked 2026-12-23, nothing changed yet):
- Exhausted: `EndExhaustion()` runs only at the rest target (50 or 100 %), so the tag stays on all the way up. Real bug.
- Rescue: `FindRescueSupply` looks in supply, bag and stockpile, never at a plant or lake (assumption A1 in `Notes/nomad-behaviour.md`). Real gap.
- Bored: an order hides the word, but the pause keeps running, and the gather condition in `NomadsUnitStateTreeNodes.cpp` (about line 111) refuses while it runs. Likely cause, not proven.
- Balance now: 100 to 25 % stamina in 15 s of gathering, rest back in 15 s, 60 s per unit. New: 75 % over 180 s (0.42/s), back in 60 s (1.25/s), 180 s per unit.
- Food: hunger 0.05/s and thirst 0.08/s over a 1200 s day, 25 % per unit = 2.4 food + 3.8 water = 6.2 units a day per nomad. New gathering gives 5.

Answered 2026-12-23: all recommendations taken. All changes are targets in `Notes/milestones/M3-third-milestone.md`, which replaces the assumptions below where they differ.
Assumptions unless the user objects:
- Walking tires as little as gathering. All rates get a personal difference (± 20 %*), also the starting values of stamina, hunger and thirst.
- Rescue: whoever has the right thing gives it. Nobody has: the nearest helper fetches it, a quick grab at a plant, water or stockpile. The others call.
- Exhausted ends as soon as stamina is back in the tired range (above 5 %*); how long it rests stays the same.
- Camera: movement 30 %* slower, with a slider in the cheats. It stops before the map's edge comes into view.
- Sight and memory: Codex shows 2 or 3 looks as pictures (colour, then fading colour, then grey memory), the user picks one before it is built.
- Wings: a normal genetic part with its own chance, looks only. They go together with ears and horns, and get the outline.
- Cheats, for the selected nomad: kill, collapse, exhausted, tired, bored, and each action (eat, drink, call, help, give, take, drop off, rest, walk loaded).
