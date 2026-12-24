# Milestone 3 (MS3)

Status: running · branch `milestone/M3-third-milestone` · started 2026-12-24 01:20 UTC · written 2026-12-23. MS2 is approved. Map system and game flow added and answered 2026-12-23. **The target list is final** (user, 2026-12-23: "take your recs and put outstanding items on the dashboard for me to review"). Left-out items: answered, `Notes/design-briefs.md`, "Left out of MS3".
Rules: `Notes/producer/milestones.md`. The user's words, unchanged: "Review round 1" in `Notes/milestones/M2-second-milestone.md`, and "Briefs" below.
Numbers marked * are proposals to tune. "Done when" is the Producer's draft for the user to correct.

## Targets

### T1 · Exhausted ends when the nomad has rested enough · Must | working
Player sees: "exhausted" turns into "tired", and then goes away, while the nomad rests.
Done when: the tag and the decisions both follow the stamina: exhausted ends above 5 %*, tired above 25 %. How long it rests stays the same.
Cause: `EndExhaustion()` runs only at the rest target.

### T2 · A bored nomad obeys a new order · Must | open
Done when: every kind of order given to a bored nomad starts at once. It stays bored until something else ends that. An order it already had can still be broken by boredom (design bible).
Cause (found in the code and the user's log): a new order rolls the boredom dice again, so a bored nomad drops it at once. Not `IsBoredPause`.

### T3 · A rescue that works · Must | open
Player sees: helpers work out what the collapsed nomad needs, and bring it.
Done when: whoever has the right thing gives it. Nobody has: the nearest helper fetches it from the nearest plant, water or stockpile (a quick grab, not a gather job).
One nomad calls at most. The others don't join in: they do whatever helps the rescue, else they go on with their own work. The 3 minutes to live stop while someone hands over.
Test: 6 nomads around one, all with empty hands, with and without a stockpile.

### T4 · The new pace of work · Must | open
Done when: 3 min of work, then 1 min of rest, 1 unit gathered in that time. A nomad that works a whole day (20 min) without meals gets 5 units.
Values: work and walking drain 0.40/s* (at 0.42 a nomad tires just before its unit is done), stops eating at 30* (`StopBelow`, was 10: a second unit was wasted), rest 1.25/s, 180 s per unit, carries 3, one unit of food or water relieves 75 %, eats and drinks from 75 %* (now 50 %, or part of each unit is wasted).
Test: a soak over 2 game days: units gathered, eaten and stored per nomad, collapses. Expected need: about 2 units a day each.
Placeholder balance: the whole economy gets rebalanced later (below). So every number is a setting, and no time goes into fine-tuning.

### T5 · Every nomad at its own pace · Must | working
Done when: 12 nomads with the same order drift apart by themselves. Each has its own rate for walking, gathering, resting, stamina, hunger and thirst (± 20 %*), and its own starting values.
One list of settings, ready to be driven by traits, knowledge and personality later. Setting the variation to 0 makes everyone equal, for tests.

### T6 · Cheats for actions and states · Must | working
Done when: with a nomad selected, buttons for: kill, collapse, exhausted, tired, bored; eat, drink, call, help, give, take, drop off, rest, walk loaded, walk tired, get up. Lane A makes the functions, lane B the panel.

### T7 · Memories, better written · Must | open
Done when: each line reads `Burned area: Count: 3 Closest: 10 m`, as three clear fields.

### T8 · Camera: slower, and never past the edge · Must | working
Done when: all camera movement is 30 %* slower, with a speed slider in the cheats. On a full screen, at every zoom, turn and tilt, the edge of the map never comes into view.

### T9 · Sight, memory and moonlight look different · Must | open
Player sees: at a glance what is in sight, what is remembered, and what is moonlit.
Done when: sight fades gradually (colour, then duller), remembered places are grey and dull, moonlight is weaker (brightness and reach) and can't be mistaken for memory.
**The user picked C, Charcoal** (2026-12-24): remembered places are the darkest, moonlight reaches the shortest. Pictures: `nomads_v1/Saved/MS3Sight/C_day.png`, `C_night.png`. Brightness is tuned after T19.

### T10 · The particle campfire becomes the real one · Stretch | open
Done when: Small, Medium and Large use it, with their light, reach and flicker, everything a campfire does today, and the lean in the wind. More wind effects: later.

### T11 · Reeds are a resource · Stretch | open
Done when: reeds give plants, and can be hovered, selected, gathered, remembered and eaten from, with the character panel, like every plant.

### T12 · Pond without the odd lines · Stretch | open
Done when: the lines are gone and the ripples stay. The user judges a picture.

### T13 · Ears and horns as a default slot · Stretch | open
Done when: the Gen Tool lists them under Default parts: 1 slot, 1 default.

### T14 · No free place at a resource · Stretch | open
Done when: a nomad ordered there waits, watches, or does something of its own choice, by a weight in the settings. (Watching felt natural to the user.)

### T15 · Joining a nomad that sits apart · Stretch | open
Done when: a nomad that wants to rest also sees one that moved away earlier, walks over and sits with it.

### T16 · Wings as a real trait · Stretch | open
Done when: wings are a genetic part with their own chance, have the outline, and go with every set of ears and horns. Looks only.

### T17 · Each family's own version of the shared ears · Stretch | open
Done when: a Cat, a Dog and a Rabbit with the same set can be told apart.

### T18 · A livelier four-legged cat · Stretch | open
Done when: tail, torso and head move clearly with the walk, and the left hind paw doesn't slide. It stays a test.

### T19 · No white outline at 06:00 · Stretch | open
Done when: the nomads' outline is dark at every hour. The likely fix changes the brightness of the whole picture, so do it before T9 and T10 are tuned.

### T20 · Generated maps · Must | working
Player sees: every journey has different maps: ground, heights, ponds, trees, rocks, plants, places with effects.
Done when: 9 maps (3 x 3), each about the size of the Gym (128 x 96 m), with one campfire and one empty stockpile. A map is built in the game from one seed (same seed = same map). Checked by script on 50 seeds: every resource can be reached, there is water and food, and a good place to start.
How: a small C++ generator on the 4 m grid of `Notes/environment-plan.md`, no new plugin. Needs NavMesh built while playing. Resources, fires and status areas are the existing Blueprints.

### T21 · A world of stitched maps · Must | open
Done when: one world seed decides all maps and how they lie next to each other; the edges of neighbours match. One map is loaded at a time. No nomad ever leaves its map by itself.

### T22 · Moving the tribe · Must | open
Player sees: they open a world map and pick a neighbouring map. The nomads first pack: they fill bag and supply from the stockpile, food and water first. Then all walk to that edge, and the next map loads.
Nobody is left behind: the tribe leaves once everyone alive is at the edge; a collapsed nomad is saved first, or dies. The stockpile stays. Packing gets its own setting: later the player decides. The nomads arrive as the same individuals: looks, name, needs, knowledge, memories, what they carry.

### T23 · A map remembers · Must | open
Player sees: coming back, the map is how they left it, changed by the time they were away: plants grow back quickly, trees slowly, rocks never; stored food slowly spoils; explored areas stay.
Bodies become skeletons, then dust, also while the tribe is there. The art for this is approved ("Approve art creation as needed").
Done when: going away and back is checked by script for each thing that is kept, after a short and a long absence.

### T24 · Main menu and Start Journey · Must | open
Done when: the game starts in the main menu; "Start Journey" loads the first map with 6 random nomads. "Quit" too.

### T25 · Game over · Must | open
Done when: the last nomad dies: a screen with a short summary of the journey, and a button back to the main menu. No saving in MS3: quitting ends the journey. A new journey after that starts clean.

### T26 · Tested art goes into the maps · Must | working
The user, 2026-12-23: "Any previously tested plans should now be implemented."
Producer's reading, confirmed by "take your recs": the parts that passed the material test (`Notes/material-test.md`) and fit the generated maps: patterns for grass, forest and dirt ground, bands on cliffs, colour gradient on trees, damp shores.
Not: two-tone shading on nomads (user: keep the present look until an artist works on the style), rivers (own milestone, with modular water), the four-legged cat (user: "Keep it as a test"), longer limbs (put off by the user). Wings and ears are T16, T13, T17.

### T27 · One .exe at the end · Must | open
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
| T16 | 20 / 9 | T13's files, `Biped/Wings`, `NomadBipedRig.*`, one hunk in `NomadsPortraitStudio.cpp` | T13, lane B done with the portrait file |
| T17 | 13 / 6 | `Biped/HeadSets`, `DA_NomadBipedLookup`, `DA_NomadMorphs` | T13 |
| T18 | 14 / 6 | `MS2/Quadruped`: walk and idle clips, `LS_Q_CompactPass` | nothing |

## Assumptions
- The Gym stays as the test map, with 12 nomads; the menu never opens there.
- T22: packing uses only what is in the stockpile. Gathering more first would hold the tribe up for 3 minutes per unit.
- T23: skeleton after 2 days*, dust after 6*.
- T21: day, time and weather carry on from map to map. All maps use the present art; biomes come later.
- T25 shows: days survived, maps visited, resources gathered, and each nomad's name with how it died.
- T3: with nothing useful to do, a helper goes back to its own work instead of standing around.
- T4: walking tires a nomad as little as gathering does.
- T8: the camera stops at the edge; no scenery is built beyond the map.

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
