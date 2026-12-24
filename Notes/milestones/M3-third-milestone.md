# Milestone 3 (MS3)

Status: review · branch `milestone/M3-third-milestone` · started 2026-12-24 01:20 UTC · written 2026-12-23. MS2 is approved. Map system and game flow added and answered 2026-12-23. **The target list is final** (user, 2026-12-23: "take your recs and put outstanding items on the dashboard for me to review"). Left-out items: answered, `Notes/design-briefs.md`, "Left out of MS3".
Rules: `Notes/producer/milestones.md`. The user's words, unchanged: "Review round 1" in `Notes/milestones/M2-second-milestone.md`, and "Briefs" below.
Numbers marked * are proposals to tune. "Done when" is the Producer's draft for the user to correct.

## Targets

### T1 · Exhausted ends when the nomad has rested enough · Must | closed
Player sees: "exhausted" turns into "tired", and then goes away, while the nomad rests.
Done when: the tag and the decisions both follow the stamina: exhausted ends above 5 %*, tired above 25 %. How long it rests stays the same.
Cause: `EndExhaustion()` runs only at the rest target.

### T2 · A bored nomad obeys a new order · Must | closed
Done when: every kind of order given to a bored nomad starts at once. It stays bored until something else ends that. An order it already had can still be broken by boredom (design bible).
Cause (found in the code and the user's log): a new order rolls the boredom dice again, so a bored nomad drops it at once. Not `IsBoredPause`.

### T3 · A rescue that works · Must | closed
Player sees: helpers work out what the collapsed nomad needs, and bring it.
Done when: whoever has the right thing gives it. Nobody has: the nearest helper fetches it from the nearest plant, water or stockpile (a quick grab, not a gather job).
One nomad calls at most. The others don't join in: they do whatever helps the rescue, else they go on with their own work. The 3 minutes to live stop while someone hands over.
Test: 6 nomads around one, all with empty hands, with and without a stockpile.

### T4 · The new pace of work · Must | closed
Done when: 3 min of work, then 1 min of rest, 1 unit gathered in that time. A nomad that works a whole day (20 min) without meals gets 5 units.
Values: work and walking drain 0.40/s* (at 0.42 a nomad tires just before its unit is done), stops eating at 30* (`StopBelow`, was 10: a second unit was wasted), rest 1.25/s, 180 s per unit, carries 3, one unit of food or water relieves 75 %, eats and drinks from 75 %* (now 50 %, or part of each unit is wasted).
Test: a soak over 2 game days: units gathered, eaten and stored per nomad, collapses. Expected need: about 2 units a day each.
Placeholder balance: the whole economy gets rebalanced later (below). So every number is a setting, and no time goes into fine-tuning.

### T5 · Every nomad at its own pace · Must | closed
Done when: 12 nomads with the same order drift apart by themselves. Each has its own rate for walking, gathering, resting, stamina, hunger and thirst (± 20 %*), and its own starting values.
One list of settings, ready to be driven by traits, knowledge and personality later. Setting the variation to 0 makes everyone equal, for tests.

### T6 · Cheats for actions and states · Must | closed
Done when: with a nomad selected, buttons for: kill, collapse, exhausted, tired, bored; eat, drink, call, help, give, take, drop off, rest, walk loaded, walk tired, get up. Lane A makes the functions, lane B the panel.

### T7 · Memories, better written · Must | closed
Done when: each line reads `Burned area: Count: 3 Closest: 10 m`, as three clear fields.

### T8 · Camera: slower, and never past the edge · Must | closed
Done when: all camera movement is 30 %* slower, with a speed slider in the cheats. On a full screen, at every zoom, turn and tilt, the edge of the map never comes into view.

### T9 · Sight, memory and moonlight look different · Must | closed
Player sees: at a glance what is in sight, what is remembered, and what is moonlit.
Done when: sight fades gradually (colour, then duller), remembered places are grey and dull, moonlight is weaker (brightness and reach) and can't be mistaken for memory.
**The user picked C, Charcoal** (2026-12-24): remembered places are the darkest, moonlight reaches the shortest. Pictures: `nomads_v1/Saved/MS3Sight/C_day.png`, `C_night.png`. Brightness is tuned after T19.

### T10 · The particle campfire becomes the real one · Stretch | closed
Done when: Small, Medium and Large use it, with their light, reach and flicker, everything a campfire does today, and the lean in the wind. More wind effects: later.

### T11 · Reeds are a resource · Stretch | closed
Done when: reeds give plants, and can be hovered, selected, gathered, remembered and eaten from, with the character panel, like every plant.

### T12 · Pond without the odd lines · Stretch | closed
Done when: the lines are gone and the ripples stay. The user judges a picture.

### T13 · Ears and horns as a default slot · Stretch | closed
Done when: the Gen Tool lists them under Default parts: 1 slot, 1 default.

### T14 · No free place at a resource · Stretch | closed
Done when: a nomad ordered there waits, watches, or does something of its own choice, by a weight in the settings. (Watching felt natural to the user.)

### T15 · Joining a nomad that sits apart · Stretch | closed
Done when: a nomad that wants to rest also sees one that moved away earlier, walks over and sits with it.

### T16 · Wings as a real trait · Stretch | closed
Done when: wings are a genetic part with their own chance, have the outline, and go with every set of ears and horns. Looks only.

### T17 · Each family's own version of the shared ears · Stretch | closed
Done when: a Cat, a Dog and a Rabbit with the same set can be told apart.

### T18 · A livelier four-legged cat · Stretch | closed
Done when: tail, torso and head move clearly with the walk, and the left hind paw doesn't slide. It stays a test.

### T19 · No white outline at 06:00 · Stretch | closed
Done when: the nomads' outline is dark at every hour. The likely fix changes the brightness of the whole picture, so do it before T9 and T10 are tuned.

### T20 · Generated maps · Must | closed
Player sees: every journey has different maps: ground, heights, ponds, trees, rocks, plants, places with effects.
Done when: 9 maps (3 x 3), each about the size of the Gym (128 x 96 m), with one campfire and one empty stockpile. A map is built in the game from one seed (same seed = same map). Checked by script on 50 seeds: every resource can be reached, there is water and food, and a good place to start.
How: a small C++ generator on the 4 m grid of `Notes/environment-plan.md`, no new plugin. Needs NavMesh built while playing. Resources, fires and status areas are the existing Blueprints.

### T21 · A world of stitched maps · Must | closed
Done when: one world seed decides all maps and how they lie next to each other; the edges of neighbours match. One map is loaded at a time. No nomad ever leaves its map by itself.

### T22 · Moving the tribe · Must | closed
Player sees: they open a world map and pick a neighbouring map. The nomads first pack: they fill bag and supply from the stockpile, food and water first. Then all walk to that edge, and the next map loads.
Nobody is left behind: the tribe leaves once everyone alive is at the edge; a collapsed nomad is saved first, or dies. The stockpile stays. Packing gets its own setting: later the player decides. The nomads arrive as the same individuals: looks, name, needs, knowledge, memories, what they carry.

### T23 · A map remembers · Must | closed
Player sees: coming back, the map is how they left it, changed by the time they were away: plants grow back quickly, trees slowly, rocks never; stored food slowly spoils; explored areas stay.
Bodies become skeletons, then dust, also while the tribe is there. The art for this is approved ("Approve art creation as needed").
Done when: going away and back is checked by script for each thing that is kept, after a short and a long absence.

### T24 · Main menu and Start Journey · Must | closed
Done when: the game starts in the main menu; "Start Journey" loads the first map with 6 random nomads. "Quit" too.

### T25 · Game over · Must | closed
Done when: the last nomad dies: a screen with a short summary of the journey, and a button back to the main menu. No saving in MS3: quitting ends the journey. A new journey after that starts clean.

### T26 · Tested art goes into the maps · Must | closed
The user, 2026-12-23: "Any previously tested plans should now be implemented."
Producer's reading, confirmed by "take your recs": the parts that passed the material test (`Notes/material-test.md`) and fit the generated maps: patterns for grass, forest and dirt ground, bands on cliffs, colour gradient on trees, damp shores.
Not: two-tone shading on nomads (user: keep the present look until an artist works on the style), rivers (own milestone, with modular water), the four-legged cat (user: "Keep it as a test"), longer limbs (put off by the user). Wings and ears are T16, T13, T17.

### T27 · One .exe at the end · Must | closed
Done when: the Build Manager cooks one build that starts in the menu and plays a whole journey to game over. The user's yes: 2026-12-23.

## Lanes (draft)
| Lane | Targets, in order | Waits for |
|---|---|---|
| D World (Claude) | T20, T21, T22, T23 | nothing; T23: T22 |
| A Behaviour (Claude) | T1, T2, T3, T4, T5, T6 (functions), T22 (packing), T14, T15 | nothing |
| B HUD, camera and flow (Claude) | T24, T25, T7, T8, T6 (panel), T22 (world map screen) | T6: lane A's functions; T22: lane D |
| C Art (Codex) | T26, T9, T23 (skeleton, dust), T19, T10, T11, T12, T13, T16, T17, T18 | T9: the user's pick |
Each lane gives an estimate per target before "go".

## Estimates and claims (minutes; builds, QA and waiting not included)
Claims start at "go".
**First small build, before everything else:** the interface of lane D (plus A's and B's headers) and the proof: swap the map under 6 nomads 4 times, NavMesh ready within 5 s. If it fails: a level load per map, about +40 min.
One writer per file until that build: **lane A** `NomadsUnit.*`, `NomadsUnitStateTreeNodes.*` (lane D's lines too) · **lane D** `NomadsResource.*`, `NomadsGameMode.*`, `NomadsMemoryComponent.*`, `NomadsTimeWeather.*`.
**Lane D, 34 offline + 46 Editor:** interface and proof 5 / 8 · T20 10 / 15 · T21 3 / 3 · T22 8 / 10 · T23 8 / 10. Plan and interface: `Notes/world-maps.md`. Codex agreed to it: one linear GroundMask per map (R forest, G dirt, B closeness to the shore) with MapMin and MapSize.
**Lane A, 26 writing + 42 Editor** (Musts 21 + 34): T1 1 / 1 · T2 1 / 2 · T3 5 / 6 · T4 2 / 10 · T5 3 / 3 · T6 4 / 4 · T22 5 / 8 · T14 4 / 5 · T15 1 / 3. Plan: `Notes/nomad-behaviour.md`, "MS3 plan", also the older checks that turn red on purpose.
Lane A's headers for the first build: new `RTS/NomadsPace.h`, `RTS/NomadsCheats.h`; changed `NomadsUnit.h`, `NomadsUnitStateTreeNodes.h`, `NomadsGameplayTags.h`, `NomadsSurvivalComponent.h`, `NomadsStatusComponent.h`. After it, one `ST_Nomad` script (state Leaving). `DoCheat` is complete in that build.
At "go", send lanes A and D their start with `freshContext: true` (338k and 253k after planning). Tell B: its black screen must also swallow clicks, because an order wakes a held nomad. Tell A: section "Lane A writes these lines for lane D" in `Notes/world-maps.md`. Its top risk: T3, the hand-over when a helper drops out.
**Lane B, 23 writing + 39 Editor:** T24 3 / 6 · T25 3 / 7 · T7 2 / 2 · T8 6 / 11 · T6 3 / 4 · T22 6 / 9. Plan: `Notes/hud-world.md`, "MS3 plan".
Lane B's headers for the first build: new `NomadsMenuGameMode`, `NomadsFlowWidgets`, `NomadsWorldMapWidget`, `NomadsIdButton`; changed `NomadsCameraPawn.h`, `NomadsHudWidget.h`, `NomadsSidePanelSource.h`. Also `DefaultEngine.ini` (start map).
Lane B needs from A: a list of the 16 cheat actions and `DoCheat(action)`. From D, agreed and in its note: the day of each death, why travel is refused, map bounds that cover all the ground including its lowest edge, invisible walls 4 m inside those bounds.
Codex, T9: may change `Moonlight`, `MoonStrength`, `MoonTint`, `MoonPitch`; not the exposure (`NightEV100`, EV100 clock keys).
T27: `Make-Build.ps1` must cook 3 maps (now 1), and test scripts that rely on the default map must name `Lvl_Gym`.
**The user's answers to the lanes' questions** (2026-12-24, all ★; their words under "Briefs"): start on the middle map · an unvisited map shows nothing on the world map · ponds refill as quickly as plants · an early test .exe after T22, tested by agents only · 60° lens: tilt no flatter than 22°, zoom-out at most 36 m · Esc opens a panel: Continue, Main menu, Quit (lane B, +4 min) · one nomad fetches, another one stays and calls · tired doesn't stop an order (as today).
**Lane C (Codex), 124 offline + 66 Editor.** Order: T26, T9, T23, T19, T10, T11, T12, T13, T16, T17, T18.
| Target | Offline / Editor | Claims | Waits for |
|---|---|---|---|
| T26 | 13 / 7 | `Environment/MS3/Materials`, canopy slots of `BP_Wood_*` | D's generator, only for the check |
| T9 | 15 / 8 | `M_FogOfWar`, drawing part of `NomadsDiscovery.*`, moon settings in `NomadsTimeWeather.*` | the user's pick; brightness tuned after T19 |
| T23 art | 11 / 4 | `Environment/MS3/Remains/` | D swaps the meshes |
| T19 | 7 / 6 | `LookDev/M_OutlineBand` | nothing; T9 and T10 checked again if the whole picture's brightness changes |
| T10 | 8 / 5 | `BP_Campfire_{Small,Medium,Large}`, `Environment/Campfire/MS3` | T19 for the light check |
| T11 | 7 / 5 | `BP_Reeds`, `Environment/Resources/Reeds`, markers in `Lvl_Gym` | D's spawn hook, a turn on the Gym |
| T12 | 5 / 5 | `M_Water_Still`, `BP_Water` if needed | T19 |
| T13 | 11 / 5 | `NomadGenetics*`, `NomadGenSession.*`, `NomadGenToolWidget.*`, `NomadBiped{Lookup,AppearanceComponent}.*`, `DA_NomadGenetics`, `DA_NomadBipedLookup` | code review, build |
| T16 | 20 / 9 | T13's files, `DA_NomadGeneticsProof` (the one the game uses), `DA_NomadBipedLookup`, `Biped/Wings`, `NomadBipedRig.*`, one hunk in `NomadsPortraitStudio.cpp` | T13, lane B done with the portrait file |
| T17 | 13 / 6 | `NomadBipedLookup.cpp`, `Biped/HeadSets`, `DA_NomadBipedLookup`, `DA_NomadMorphs` | T13 |
| T18 | 14 / 6 | `MS2/Quadruped`: walk and idle clips, `LS_Q_CompactPass` | nothing |

## Assumptions
- The Gym stays as the test map, with 12 nomads; the menu never opens there.
- T22: packing uses only what is in the stockpile. Gathering more first would hold the tribe up for 3 minutes per unit.
- T23: skeleton after 2 days*, dust after 6*.
- T21: day, time and weather carry on from map to map. All maps use the present art; biomes come later.
- T25 shows: days survived, maps visited, resources gathered, and each nomad's name with how it died.
- T3: with nothing useful to do, a helper goes back to its own work instead of standing around.
- T4: walking tires a nomad as little as gathering does.
- T16: 20 %* of nomads get wings, the same chance as other extra parts; a setting in `DA_NomadGeneticsProof`.
- T27: a test command in the game (`nomads.JourneyTest`, not in a final Shipping build) plays a whole journey, so that agents can test the .exe without the desktop.
- T8: the camera stops at the edge; no scenery is built beyond the map.

## For the review page
- T19 changes the brightness of the whole picture (final, ground sample): 06:00 from 138 to 85, noon from 140 to 152. Show dawn before and after, and ask if the darker dawn is right: `nomads_v1/Saved/MS3Outline/probe_final/`, `original_` and `final_` `0360min.png` (06:00), `0720min.png` (noon).
- By hand (no script can hold a mouse button): hold the camera-rotate button and press Esc. The panel stays closed, and the cursor is free after letting go.

- T9 costs about 0.6 ms per frame (Gym, 12 nomads, 1093 x 624, RTX 2070): 10.5 ms with it, 9.8 without; 1 of 1128 frames over 16.7 ms. Measured with the present code only, not against MS2: `nomads_v1/Saved/MS3Sight/Performance/result.json`.

- Arriving on a new map: the tribe stands at the bottom edge of the screen, and a nomad can sit behind the activity log (the camera can't go past the map's edge, T8). Ask if that bothers the user.

- A click on a nomad's name near a map corner: at the start tilt (55°) the nomad is always on screen, at 40° and flatter it can stay just outside, because the camera stops at the map's edge. Ask: fine, or should the click tilt the camera down? · The gentle stop after a camera move isn't slowed (T8). Fine?
- When the tribe arrives at an edge, the camera zooms in and stays that close (read from the code, not measured). Ask if the user wants it to zoom back out.
- What only the eye can judge in the art: `Notes/qa.md`, "Left for the user", MS3 art 1 to 11.
- Fog: only places around remembered things (5 m circles) stay remembered, not bare ground a nomad walked over. Ask if that is right for "explored areas stay".
- T26: forest and dirt show patches, plain grass is almost flat at close zoom. The amount is a setting (`PatchAmount`, 0.7). Ask if grass needs more.
- T3: a nomad that is fetching for a collapsed one finishes that before it follows a new move order (about 13 s). In MS2 the order won and someone else took over. Ask if that is right.
- T14: a nomad you ordered to a full resource does something of its own choice 1 time in 4, and then drops the order. Ask if that is right.
- T10: two test limits were relaxed after the first numbers: a flame in calm air may be off by 8 % of its height (was 5 px), and strong wind (800) only has to lean it as far as 550. T12: no drift is proven by day only; rain and night are for the eye.
- T16: a nomad keeps the wing data it was made with; swapping that data during play isn't supported.

## Ideas for later
- Ponds: other mechanics will decide how they refill (user, 2026-12-24).
- **Large rebalance of the economy.** The user, 2026-12-23: "We'll need to rebalance the economy on a large scale in the future. We're currently playing with 12 nomads and a plentiful map. in the real game, there will be much fewer resources to start with"
- Wind and fire: more interaction. · Traits, knowledge and personality decide the rates (T5), the choice at a full resource (T14), and whether a hungry helper eats first.

## Briefs
The user, 2026-12-23: "All ★, the Editor is closed. Also implement camera movement change in the next milestone. Your plan, feedback: All good except call behaviour. If another nomad is already calling, other nomads don't need to join in. They'll prioritise any action that rescues the collapsed nomad."
All ★ = one unit relieves 75 % · a nomad carries 3 · reeds give plants. "Your plan" = the plan in the Producer's message, now in the targets above.

The user, 2026-12-23, added to MS3:
> For MS3 we need to prove the map system. That means:
> - The player can choose to move the tribe to a different map
> - The entire world (stitched maps) is procedurally generated
> - Nomads never wander off the map they're currently in, but previous maps do retain some data. When the tribe revisits a map they previously visited, some environmental mechanics are preserved and update their state based on how long the tribe has been away (out of the map).
>
> Separately, we'll develop the game flow. That means...
> 1. Upon starting the .exe., the player lands on the main menu
> 2. Clicking 'Start Journey' on the main menu loads them into the first map with a randomly-generated tribe of 6 nomads
> 3. If all nomads die, show a game over screen with summarised stats and a button to return to the main menu

The user, 2026-12-23, on the Producer's nine questions about maps and flow (questions and ★ below):
> 3. Yes, and nomads should perform actions to carry as much as possible  before moving on (this will later be overridden by player decisions)
> 4. Yes but also bodies decay into skeletons, then eventually biological dust. Approve art creation as needed.
> 5. Yes
> 6. Yes
> 7. Yes
> 8. Yes
>
> All looks good. Any previously tested plans should now be implemented. Let me know your concerns

1 world map, pick a neighbour, walk to the edge · 2 nobody left behind · 3 only what they carry · 4 what changes while away · 5 nine maps · 6 one campfire and empty stockpile per map · 7 no saving yet · 8 one .exe · 9 the new targets and behaviour fixes first, most art Stretch.

The user, 2026-12-24, on the lanes' eight questions (1 start map · 2 unvisited maps · 3 ponds refill · 4 early test .exe · 5 camera lens · 6 Esc · 7 one stays and calls · 8 tired and orders):
> 1. Your rec
> 2. You rec
> 3. Your rec for now, in future there will be other mechanics that affect this
> 4. I will not test it myself, but agents can
> 5. Your rec
> 6. Your rec
> 7. YOur rec,
> 8. YOur rec

The user, 2026-12-24, on T9's looks A Clear, B Haze, C Charcoal, and to start: "Go C then start ms3". On the phone, away from the PC, until they say they are back.

## Timeline
- Draft written from the MS2 review. List final. Before "go": fresh team, estimates, T9's pictures and the user's pick, go check.
- 01:20 UTC · the user's "go", look C for T9. Four lanes start. Build 1 = lane D's interface and proof, the headers of A and B, all 16 cheat actions (T6).
- 01:32 UTC · build 1 done, 12 min after "go" (first try stopped on one ambiguous call, fixed). Reviews found and fixed 4 bugs in lane A's code; B and D had small ones. Editor order: D (assets), Codex (T26, T23), B (`Lvl_Menu`), A (`ST_Nomad`). Test copy: smoke check, D's proof, B's T8, QA. Codex's T9 code is ready for build 2.
- 01:37 UTC · build 2 done (33 s of compiling): T2 to T4 and T3's rescue, Codex's T9, lane B's screens, T7. T8 passed lane B's own check in the Gym. Editor order: B, A, Codex. Test copy: D's proof, QA, B, A.
- 01:47 UTC · build 3 done. D's proof passed: 4 swaps under 6 nomads, NavMesh in 0.06 s, no level load per map needed. Lanes A and B have written all their targets; Codex saved T26, T23's art and T19. The long part now is testing: one test copy, four lanes waiting for it.
- 01:54 UTC · build 4 done (63 s): generated maps (T20, T21), T13, Esc fix. Reviews found two real bugs in the generator, fixed before the build. The test copy was refreshed to build 4 before D's walk to the edge ran on the hand-made maps, so that check moves to the generated ones.
- 02:06 UTC · build 5 done (86 s): T23, T16's code. `check_seeds`: 450 maps on paper without a problem, 54 built. Lane B's flow test 35/42. Open bug, Must: with an empty stockpile the tribe never leaves (T22); lane A looks for the cause in the test copy, its fix is build 6. Codex saved T9, T10, T11.
- 02:09 UTC · build 5 crashes when a level loads (bad object reference in garbage collection). A fresh session looks for the cause; tests go on with build 4 in the test copy, Codex works offline.
- 02:14 UTC · build 6 done: the crash came from a header with new content but an old timestamp, so two files weren't recompiled; no bug in T16 or T23. Lane A's packing fix (T22) is in. Codex Advisor refreshed. Lost: 8 min for builds and Codex, no test time.
- 02:23 UTC · build 7 done (13 s): T17's code. Codex saved T12 and T16 and goes on with T17's assets, then T18. Lane A tests build 6 in the test copy since 02:15.
- 02:36 UTC · Claude limit until 2026-12-24 04:00 UTC. Codex takes over: T23 map memory only. Snapshot in `nomads_v1/Saved/handover/T23.diff` and `T23/`. T17 and T18 are Codex's own targets, saved and reported for QA. T27 stays open.
- 02:41 UTC · T23 handed back. Build 7 test copy passed `remember` 53/53 and an extended run 66/66 including distant recall, short absences and live decay. No code or asset changes needed. [Results](../world-maps.md). All interrupted Claude work handed back. After reset, Producer to coordinate QA including [T12, T16, T17 and T18](../art-ms3.md#one-qa-request--ms3-t12-t16-t17-and-t18), and call for the isolated T9 performance check.
- 04:00 UTC · Claude is back, 96 min lost for its lanes (Codex worked on until 02:41). First Codex's T9 frame time, alone; then build 8 with lane A's fix for a crowded stockpile. From then on tests run in two streams: lanes in the test copy, QA's art checks in the real project.
- 04:04 UTC · build 8 done (18 s): the crowd fix for packing (T22). T9 measured: 0.6 ms per frame. Tests run in two streams: lanes A, D, B in the test copy, QA's art checks in the real project.
- 04:18 UTC · build 8 in the lanes' tests: packing, T2 and T3 (20/20), 54 built maps, map swaps all green. One bug: a nomad below a plateau can't be ordered to a rock on it (T20); lane D fixes it for build 9. QA's art checks and lane B's flow test are running.
- 04:22 UTC · build 9 done (41 s): orders to rocks on a plateau (T20). Lane B's flow test 42/42: menu, journey, walk to the next map, game over. Now: D's re-test, the 2-day soak (T4), QA's art checks. Producer refreshed.
- 04:31 UTC · build 9 tested: orders to rocks on a plateau work, up and down (T20). Found: from a plateau a nomad gives up on a pond below; fix reviewed, for build 10. The 2-day soak (T4) runs. QA's art batch 1: green, except that the campfires hardly lean in the wind (T10, Codex is on it).
- 04:34 UTC · build 10 done (22 s): ponds below a plateau (T20) and the self-test for the .exe (T27). World maps tests both now; the soak goes on with build 9.
- 04:39 UTC · 2-day soak (T4) 4/4: 12 nomads, no death, no collapse. Campfire wind fix saved (T10). The four-legged cat is 112/112 (T18). Lane B tests lane A's targets in the test copy, QA goes on with the art in the real project.
- 04:41 UTC · build 11 done (10 s): only the .exe's self-test corrected. Ponds below a plateau work, also for a thirsty nomad (T20). Testing is shared: lane B tests A's work, lane A tests B's, QA the art and then the maps. Producer refreshed.
- 04:53 UTC · QA's art checks done: T9 to T13 and T17 to T19 closed, first five commits (T10, T11, T12, T18, T19; T9 waits for the world code, T13 and T17 for the wings re-test T16). QA goes on with the generated maps (T20 to T23, T26). In the test copy: lane B's test of lane A's work, then the self-played journey.
- 04:55 UTC · The game plays a whole journey by itself: 5/5 on build 11 (menu, start, travel, game over, back). The Build Manager makes the .exe (T27) as soon as the real project is free.
- 05:06 UTC · The first MS3 .exe works (T27, build 11): it starts in the menu and plays a whole journey to game over by itself, 5/5, no errors. T27 stays on testing until the last code change is in. QA has the real project for the generated maps, lane B still tests lane A's work in the test copy.
- 05:16 UTC · build 12 done (12 s): windows wider than 16:9 no longer see past the map's edge (T8), found by lane A, re-test next. QA tests T22 on generated maps, lanes A and B go on testing each other's work. The .exe gets cooked once more at the end.
- 05:41 UTC · Lane A's work is tested by lane B without a bug and committed: T2 to T5, T14, T15 closed, packing (T22) green too. Lane A still tests lane B's work, QA the generated maps. Lane B drafts the review page.
- 05:45 UTC · Lane B's work is tested by lane A and committed: T6, T7, T8 (build 12, also on wide screens), T24, T25 closed. Open: QA's round on the generated maps (T20 to T23, T26, T16), then the final regression and the last .exe. Lanes A, B and D idle: nothing left to build.
- 06:40 UTC · QA's round on the generated maps is done: T16, T20 to T23 and T26 closed. One bug, fixed in build 13 (38 s, one line, by the Producer): skeletons and dust floated 90 cm above the ground; QA's check is green, 9/9. Committed: world group with T9 and T26, ears and wings group. The final regression runs in the test copy. Lanes A, B, D and the Codex Advisor idle: nothing left to build.
- 08:02 UTC · Final regression done (80 min instead of 35): 991 of 1035 old checks green, 37 of the reds are on purpose (new MS3 rules), MS3's own scripts green except two. Three small bugs, all in lane A's code: job forgotten after a delivery when standing on the stockpile, an order lost in a crowd (T14), a helper that comes from too far (T3). Lane A fixes them for build 14, then the last .exe.
- 08:30 UTC · Build 14 (08:08, 43 s): lane A's three bugs are closed. The job after a delivery and the order in a crowd are fixed; the helper from 43 m was right (it had walked within 14 m first), so the test was corrected. Lane A's re-tests are green and the fixes are committed. The last .exe (T27) is being made from build 14.
- 08:35 UTC · The last .exe (T27) works: build 14, its own journey 5/5, no errors. All 27 targets closed. Review page delivered.
