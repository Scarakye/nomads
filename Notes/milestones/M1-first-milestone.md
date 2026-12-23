# MS1 · first milestone

Status: running · branch: `milestone/M1-first-milestone` · started: 2026-12-22 23:58 UTC (the user: "Ok go")
Rules of a run: `Notes/producer/milestones.md`. Numbers marked (set) are first guesses and become settings in the Details panel.
Also in this run: QA ports the 5 old test scripts first (`Notes/qa.md`); the batch 3 playtest (`Notes/playtest-batch.html`) goes into the
review page.

## The user's list, unchanged (2026-12-22)
"Here are my MS1 targets. The weather panel is already target 1.

- Must
  - Night light: When it gets dark, nomads without an order stay near light. My orders still send them into the dark.
  - Collapse and rescue: When a nomad reaches 100% hungry or thirsty, it collapses. Another nomad can save it with food or water. If nobody does, it dies.
  - Day length: A full day lasts 20 minutes at normal speed.
  - Stockpile: When I right-click the stockpile with a loaded nomad, it delivers first, then eats or drinks if it needs to.
  - Nomad behaviour: Nomads have a chance to choose to move away from other nomads before resting, or to wander off before finishing gathering a full bag of resources, or to deliver a partial bag of resources, etc. Essentially, they can get bored of what they're doing or desire some personal space.
  - Art, gathering: When a nomad is gathering a resource, they play an animation that depicts grabbing something with their hands.
  - Art, collapse: When a nomad collapses, I can see from its pose that it needs help.
  - Art, character panel: When a resource is selected, the character panel updates to show a portrait of the resource, the resource type it contains and current amount. It also shows what Knowledge experience can be gained from interacting with it.

Stretch
  - Cheat, Time scale: Make this panel way more compact by only showing the buttons for left arrow, current speed scale, right arrow. I don't need to see every single option persistently.
  - HUD, Knowledge/Genetics panel: Split the UI panel across multiple tabs for Memories (see stretch target), Knowledge (as-is), Personality (currently empty, placeholder for future feature) and Genetics (as-is).
  - Activity Log: Combine similar entries such as "Rested to 100%" and "Resting for X s". Instead, the entry should read "Rested to 100% by resting for X s".
  - Nomad names: Randomly generate some names upon level start.
  - Art, VFX for campfire: Replace the existing campfire mesh with actual particle effects that move, glow, emit light in a radius
  - Art, VFX for water: Replace the existing water mesh with animated shader that actually looks like water.
  - Art, rocks: Replace all placeholder rocks with real ones
  - Art, terrain: Apply the terrain materials previously explored. Create and implement meshes and materials for other types of terrain that apply status effects e.g. desert = burned, wetlands = wet, bog = poisoned, snow = cold
- Discovery: Places and resources stay hidden until a nomad has seen them. Fog of war is applied across the whole map, but a small radius around each nomad acts as their vision area. Weather effects can affect vision, e.g. all nomads' vision area reduces significantly at nighttime if they are not within a source of light. A cheat shows everything.
- Memory: Nomads remember points of interest (e.g. resources, terrain features) they have seen before. This will eventually be hooked into a wider system where nomads can make decisions based on their memories, and some memories can become tribal knowledge. In the meantime, memories are logged and displayed in the Memory section of the UI panel containing Knowledge and Genetics."


## The user's answers, unchanged (2026-12-22)
The options were the ones under "Questions and answers" below (A = the recommendation, B = the other).
"1. A
2. A
3. A
4. A
5. B
6. B, unless the order is directly addressing a need
7. A
8. B
9. B, unless the fog is in memory (see stretch target for memory)
10. A
11. A

Assumptions are all ok, except:
- time panel should show session time and the in-game clock

12. A

Codex plan seems fine. Your plan seems fine."

Before "go" (2026-12-22):
"1. Boredom breaks the player's order, but this should be logged. Eventually there will be visual and audio feedback to reinforce what has happened.
2. Can't do more here [pausing Windows updates]
3. It's closed [the Editor]
Two more things rule before 'go':
- if Claude is about to run out of session usage, it may hand over to codex to complete the task
- clarify what will happen and what I receive when the milestone is complete"

## Targets
"Player sees" is in the user's list above; "Done when" is the Producer's draft for the user to correct. Q = open question below.

### T1 · Weather panel · Must | closed
Done when: built, QA green (39/39 on 2026-12-22). Commit it first on the milestone branch.
Your eye: `Notes/weather-panel-check.html`.
Result: needs your eye. Commit `0eb38bd`.

### T2 · Day length · Must | closed
Done when: at 1x a full 24 h takes 1200 s; the weather panel's Day length and Reset show the same. Don't: change how fast needs rise.
Result: done, with the light question for T5. Commit `543f78d`.

### T3 · Stockpile: deliver, then eat or drink · Must | closed
Done when: RMB with a loaded bag → the bag is empty first, then it eats or drinks if a need is at 50 % or more (set), then goes back to its job.
Empty bag: as today. Don't: change eating from a plant.
Result: done. Commit `6487b05`.

### T4 · Collapse and rescue · Must | closed (Q3, Q4, Q5)
Brief (draft): need at 100 % is dangerous, and nomads look after each other. At 100 % Hungry or Thirsty the nomad drops whatever it does, orders
too, and can't be ordered. A helper brings the missing thing (own supply → its bag → stockpile) and gives 1 unit: the nomad gets up. Nobody comes in
time: it dies for good, and its body stays on the map. It must not become a chore: nomads help without being told.
Done when: 100 % → collapsed at once; 1 unit → up again with the need below 100 %; no help → dead after the set time (180 s at 1x); a dead nomad is gone
from the list, selection and orders but its body stays, with no errors in the log; rescue works by itself and by RMB.
Don't: change what happens below 100 %.
Result: done. Commit `594c6eb`. One question left for the review: may a tired nomad help (review page list)?

### T5 · Night light · Must | closed: needs your eye (Q1, Q2). Commits `9b5528a`, `b0bc92f`
Done when: after dark, every nomad without an order goes to the nearest light and rests, wanders and chooses work only inside it; at dawn it is free
again; a move or gather order into the dark is carried out. No light on the map: as today.
Your eye: does the camp at night look natural?

### T6 · Boredom and personal space · Must | closed: needs your eye (Q6; rule changed 2026-12-23). Commits `9b5528a`, `b0bc92f`
Brief (draft): nomads should feel like someone, not like machines. Only three things for now: walk 5–10 m (set) away from others before resting ·
stop gathering before the bag is full and wander off · deliver a partly filled bag. Every nomad gets its own hidden level of patience and need for
space, so that they differ. The log says why ("Got bored of gathering Wood"). An order to
gather can get boring too, unless it directly addresses a need (gathering water while thirsty, plants while hungry). Orders to eat, drink, rescue,
meet, move or deliver never do.
**The user's new rule (2026-12-23), wins over the draft above:** "Change to boredom rules: every action a nomad can perform is tagged as autonomous or ordered (by the player). From there, a secondary tag indicates whether the action is survival, enrichment or forced. Survival means the nomad must take that action to address a direct urgent need. Enrichment means the action is not dependent on current needs or standing orders. Forced means the nomad is following a player's orders regardless of its current status, or that the nomad must complete an action (not survival) before following the player's order, e.g. deliver, or that the nomad is following the player's order despite necessary rests or meals (which take precedent). From there, a nomad can only become bored if its action is enrichment or forced"
Reading of it as a table: `Notes/design-briefs.md`, "Action tags and boredom".
Done when: over many tries each of the three happens about as often as its setting says, and differs between nomads; at 0 % none happens.
The user, 2026-12-23: "Designer recommendations are ok [rescuing is survival; survival starts at a need of 50 %]. Also, show when nomad is bored using (bored) in
relevant text displays".
A bored nomad shows "(bored)" wherever "(tired)" would show. A survival action is never dropped; enrichment and forced ones can be, orders to move, meet and deliver included.
Your eye: natural, or annoying? Don't: hide it when an order is dropped; the log says so.

### T7 · Gather animation · Must | closed (Q12)
Done when: a gathering nomad plays a looping grab with its hands on every body family and for all four resource types, not while walking there,
and stops cleanly when it stops for any reason (full bag, new order, resource gone).
Don't: exact hand contact with each object; that is for later.
Your eye: does it read as grabbing from the normal camera height?
Result: needs your eye. Commit `040fc40`.

### T8 · Collapse pose · Must | closed (Q7)
Done when: a collapsed nomad plays the pose, and stands or walks normally once saved, also after a second collapse; no pose gets stuck. T4 starts with the sit pose as a placeholder.
Your eye: do you see at a glance that it needs help?
Result: needs your eye. 9/9 on build 6, two collapses and rescues, tried on one body (Rabbit torso). Clip in commit `040fc40`, game code in `594c6eb`.

### T9 · Resource in the character panel · Must | closed
Done when: selecting a resource or work site shows its live portrait, type, amount left (it counts down) and the knowledge it gives with its rate
("Gathering Wood: 1 % per minute"). Selecting a nomad brings the nomad back.
Result: done. Commit `d31c430`.

### T10 · Compact time panel · Stretch | closed: needs your eye. Commit `d37d34b`
Done when: only ◀, the current speed, ▶, the session time and the in-game clock show; both arrows work and grey out at the ends; the clock
matches the weather panel's hour.

### T11 · Tabs: Memories, Knowledge, Personality, Genetics · Stretch | closed: needs your eye. Commit `d513561`
Done when: one tab shows at a time; Knowledge and Genetics have the same content as now; Personality says "Nothing here yet"; the open tab stays open
when another nomad is selected.

### T12 · Combined log entries · Stretch | working (fix round 2). First part in commit `b0bc92f`
Done when: one line "Rested to 100% by resting for X s"; the same for other pairs that describe one action. No pair of lines for one action is left.

### T13 · Nomad names · Stretch | closed: needs your eye (Q8). Commit `b0bc92f`
Done when: 12 different nature words (Reed, Ember) as names at every start, the same name in the list, panel, label and log.

### T14 · Campfire effects · Stretch | closed: needs your eye. Commit `9f852fd`
User, 2026-12-23, after the preview: "Campfire light footprint should grow with asset dimensions".
Done when: moving flames, sparks and glow on all three sizes; the light flickers; a bigger fire lights a bigger circle (Small < Medium < Large), and
nomads count as lit in that same circle. The flicker doesn't change the radius.

### T15 · Water · Stretch | closed: needs your eye. Commit `1503774`
Done when: the pond has a moving water surface that fits the cartoony style, and can still be selected and gathered from.

### T16 · Rocks · Stretch | closed: needs your eye. Commit `32434d0`
Done when: no placeholder sphere is left; every rock is selectable, shrinks as before, and matches the approved medium rock.

### T17 · Terrain types · Stretch | closed: needs your eye (Q10, Q11). Commit `1d3094d`
Brief (draft): the ground tells the player what it does before any text does. First the explored palette on all ground, then desert, wetland, bog and
snow, each with its own look and its status effect. Not a map generator, and the effects do nothing new.
Done when: standing in each terrain builds up its effect; paths and stairs work as before; the agreed Gym surfaces have the approved materials, and
there is a walkable piece of each new terrain.

### T18 · Discovery · Stretch | testing (Q9)
Brief (draft): the player discovers the world as the nomads do. Everything starts covered. Each nomad uncovers a circle around it: 15 m by day, 4 m at
night outside light, 15 m inside light (all set). A place goes fully dark again
when no nomad is there, unless a living nomad remembers it (T19): then it stays visible but dimmed, as last seen. Hidden things can't be hovered, selected or ordered; you
can send nomads into the unknown. A cheat button shows everything. Not included: hidden traits, clouds or rain changing vision.
Done when: a resource outside every circle can't be seen or clicked until a nomad gets near, and is hidden again when it leaves; the night radius changes; the cheat works both ways.

### T19 · Memory · Stretch | testing
Brief (draft): the start of nomads who decide from what they know. Each nomad remembers what it saw itself: what, where, when, and how much was left.
Seeing it again updates the memory; seeing that it is gone removes it. Memories change nothing it does yet, and aren't shared. They do
keep remembered places visible (dimmed) in the fog of T18; when the nomad dies, its memories go too. After T11 and T18.
Done when: walking past a resource adds one line to that nomad's Memories tab and to the log; no doubles; another nomad doesn't get it;
the remembered place stays dimmed in the fog instead of dark.

## Questions and answers
| Q | Question | Answer |
|---|---|---|
| 1 | Ordered gatherer when it gets dark | A: keeps working |
| 2 | Very hungry or thirsty (80 %+) at night, nothing in the light | A: goes into the dark |
| 3 | Who rescues | A: nomads without an order within 30 m by themselves, or anyone you send with RMB |
| 4 | Time until death | A: 3 minutes at 1x |
| 5 | The body | B: it stays |
| 6 | What gets boring | B: orders too (about 1 job in 4), "unless the order is directly addressing a need" |
| 7 | Collapse pose | A: on its side, one arm reaching up |
| 8 | Names | B: nature words (Reed, Ember) |
| 9 | Fog after leaving | B: fully dark again, "unless the fog is in memory" |
| 10 | Where the terrains go | A: in the Gym, in place of the effect test areas |
| 11 | Desert | A: Hot |
| 12 | Grab | A: quick reach and pull |

## Lanes
| Lane | Targets, in order | Files | Waits for |
|---|---|---|---|
| A Behaviour (Claude) | T3, T4, T5, T6 → T13, T12 | `Survival/`, `AI/`, `Status/`, `Log/`, `RTS/NomadsUnit.*`, `RTS/NomadsRTSController.*`, `RTS/NomadsGameMode.*`, `ST_Nomad` | T5: light question from lane B |
| B HUD and world (Claude) | T1 commit, T2 + "is it dark, where is light" for T5, T9 → T10, T11 (hud-world-1); T18, T19 (discovery-1) | `UI/`, `SidePanel/`, `Environment/`; new `Discovery/`, `Memory/` | T18: a few lines in lane A's `RTS/` files |
| C Art (Codex) | T8, T7 → T14, T15, T16, T17 | animations, campfire, water, rock and terrain assets; `Lvl_Gym` when assigned | Editor turns after QA; the animation settings on the nomad come from lane A |

**How the lanes share**
- One owner per file at a time. T4 also touches the HUD list (dead nomads leave it): lane B makes that change, lane A tells it the event to use.
- Musts first. Lane B runs out of Musts early, so it goes on to its Stretch targets while lane A finishes.
- A fresh session per target, or per two small ones, so that no session gets long. New systems (T4, T6, T18, T19): Opus plans, Sonnet builds.
- Order of the first build point: T1 (built already), T2, T3, the light question for T5, T9, and the clip settings for T8 and T7.

**Agreed between the lanes, so that nobody waits** (names are fixed; whoever owns the file writes them)
- Lane B, `ANomadsTimeWeather`: `bool IsDark() const` · `bool IsLit(const FVector& Location) const` · `bool FindNearestLight(const FVector& Origin,
  FVector& OutLocation, float& OutRadius) const` (false when the map has no light), all callable from Blueprint and Python.
- Lane A, `ANomadsUnit` ("Unit|Animation", like `RestingAnimation`): `CollapsedAnimation`, `GatherAnimation` · `bool IsCollapsed() const` ·
  `bool IsDead() const`. Lane B leaves dead nomads out of the HUD list and selection panel with `IsDead()`.

**Codex's claims, agreed in planning (put on the board at "go")**
- T8, T7: new clips in `Content/Nomads/Biped/Animations/`. Lane A adds the collapsed and gathering states with a setting for each clip.
- T14: `BP_Campfire_Small/Medium/Large`, new sprite mesh and materials in `Environment/Campfire`. Light position and radius come from lane B's code; the radius grows with the fire's size (user, 2026-12-23).
- T15: `BP_Water` and a new material in `Environment/Resources/Water`. Shape, collision and gathering stay.
- T16: `BP_Rock_*`, new sizes next to `SM_Rock_Medium`; `Lvl_Gym` for the placed ones.
- T17: `Lvl_Gym`, terrain materials (Gym, LookDev), new assets in `Nomads/Terrain`. Uses the existing effect areas; rates belong to lane A.

## Assumptions
- T17: each terrain is told apart by colour and by surface details, so it still reads in dim light (Codex).
- Memory and Discovery are Stretch targets, after the ones above them in the list.
- T7: one grab animation for all four resource types.
- T9: stockpile and campfire keep showing nothing in the panel.
- T10: clicking the speed number pauses and resumes (approved).
- T6: an order dropped out of boredom is gone; the nomad doesn't come back to it by itself. Going to the light after dark counts as survival. Move, meet, deliver, watching and work sites bore in 1 of 20 (`OtherBoredChance`).
  "(bored)" shows until the 60 s pause is over or the nomad gets a new order.
- T18: the circle that stays dimmed around a remembered place is 5 m (set).
- T11: Knowledge is the tab that is open at the start.
- T14: the wood and stones under the flames stay a mesh. T15: the pond keeps its shape ("Water is good", batch 3).
- T14: **not what the user literally asked for:** flames, sparks and glow are many small moving sprites on one mesh, animated by the material (`SM_FireSprites`,
  `M_FireSprites`), not Unreal's particle system (Niagara) as planned. They look and move like particles; they can't react to wind or be tuned like a Niagara
  effect. For the review page: keep, or rebuild in Niagara. Pictures: `nomads_v1/Saved/MS1Campfire/T14-Embers/final.png`.
- T14: the light flickers 92–108 % in real time, so 16x doesn't strobe; steady with reduced effects (`CampfireFlicker`).
- T14: light radius = 950 cm x the fire's width / Medium's width: about 585 / 950 / 1390 cm. Brightness grows with it (factor squared), so the edge is
  visibly lit. The weather panel's campfire sliders set Medium and scale the others. In build 3.
- T19: the panel shows at most 30 lines, so a very long memory list is cut off.
- T4: hungry or thirsty nomads look for food, water and stockpiles up to 100 m away (was 15 m; the only lake is up to 60 m from the plants), also places they
  have never seen · `BP_NomadsUnit`, Survival: `ResourceSeekRadius`, `StockpileSeekRadius`. Later, memories (T19) could decide this instead.
- T4: a nomad resting or working by its own choice drops that to rescue someone; ordered or exhausted ones don't. A rescue takes 2 units from the stockpile and gives 1.
- T5: at dawn a nomad may choose a new job instead of going back to the one the night interrupted.
- T4: helpers bring units from their supply, their bag or the stockpile, not straight from a lake or plant (setting: none, `FindRescueSupply`) · a
  nomad's own supply doesn't save it · each unit restarts the 3 minutes · what the dead carried is lost.
- T5: a nomad you send into the dark walks back once it has arrived (`ShouldGoToLight`) · its own jobs in the dark are paused until morning.
- T6: "addresses a need" = that nomad's own need is 50 % or more (Survival `ActThreshold`) · 1 in 4 is split evenly between wandering off and
  delivering early · moving away before a rest: also 1 in 4 (`Unit|Boredom`) · a bored nomad takes no new job by itself for 60 s.
- T4: when the last nomad dies, only a log line says so. A new tribe is a future feature.

## Go check (2026-12-22)
- ✅ every Must has "Done when", no question open · ✅ every lane has a first and a next target; Codex has no open question
- ✅ Editor closed, no lock held · ✅ last build succeeded (21:43 UTC) and QA's headless test ran on it, 39/39; game code unchanged since
- ✅ no sleep or hibernation while plugged in, no Windows restart pending. Updates aren't paused, so Windows could still restart by itself
- ✅ handover to Codex set up and `usage_check.py` runs (Claude OK, Codex OK); a real handover is unproven
- ✅ T6 may break the player's order, as long as the log says so (user); the Designer adds the exception to the bible

## When Claude runs out of usage
Codex finishes the interrupted targets (user's rule, 2026-12-22, quoted above). How: `Notes/producer/milestones.md`, section of the same name.

## Timeline
- 2026-12-22 23:58 UTC · go. Lanes A, B, C started; QA ports the old test scripts.
- 2026-12-23 00:06 UTC · build 1 OK (second try; first failed on one parameter name, fixed by the Producer): T2, T3, T9, light question, clip
  settings. 1 min waiting for QA's Editor. QA's ports paused after the first one, so that feature tests come first.
  The source as built is kept in git as `refs/ms1/build1`: hud-world-1 goes on in the same UI files, so commit T2, T3 and T9 from there
  (`git restore --source=refs/ms1/build1 --staged -- <files>`), one commit per target.
- 00:11 UTC · plan for T4, T5, T6 ready (`Notes/ms1-behaviour-plan.md`); behaviour-3 builds T4 in build 2, then T5 and T6 are `.cpp` only.
- 00:09 UTC · Codex imported both clips and assigned them on `BP_NomadsUnit` (`A_Biped_Collapse`, `A_Biped_Gather`; proof:
  `nomads_v1/Saved/MS1Anim/receipt.txt`). T8 is played by the game from T4 on. Codex goes on with T14.
- 00:08 UTC · T10, T11 written, not built. T18 and T19 go to one new session, discovery-1 (they depend on each other). Next build when QA is done with
  build 1 and T4 is written.
- 00:12 UTC · fresh Producer took over. hud-world-1 idle: its targets are written or with QA, and T12/T13 need `RTS/NomadsUnit.*`, which T4 has open.
- 00:16 UTC · QA didn't test T2, T3, T9 on build 1: its rule refuses files that were edited after the build, and the sessions had gone on to their next
  targets. All of them move to build 2. For the Agent Manager: this rule and "write the next target while QA tests" (milestones.md, step 3) clash.
- 00:22 UTC · build 2 OK (first try, 173 s waiting for QA's Editor): T4, T10, T11, T14 flicker, T18, T19, headers for T5 and T6.
  Source as built: `refs/ms1/build2`. Commit from there, one commit per target, as for build 1. QA's rule is fixed: requests name their build.
- 00:33 UTC · build 3 OK (first try, no waiting): T5, T6, T14 light radius by size. Source as built: `refs/ms1/build3`. All Musts are written; QA tests
  everything on this build. ST_Nomad edited (T4). QA overwrote behaviour-3's editor.lock 00:25–00:29, two saves failed, about 5 min lost, nothing damaged.
- 00:40 UTC · build 4 OK (second try; the first missed one include line, fixed by the Producer): T13, T12. Source as built: `refs/ms1/build4`.
- 00:46 UTC · the user changed the boredom rule (through the Designer). T6 goes back to behaviour-3 for build 5; QA leaves it out until then.
- 00:50 UTC · QA passed T2, light question, T9, T10, T11, T14 flicker: 152/152 on build 00:33. T2 and the flicker committed (`543f78d`, `1329d98`).
- 00:51 UTC · build 5 OK (second try; the first called a private function, made public by the Producer): T6 with action tags. Source as built: `refs/ms1/build5`.
  Codex's T14/T15 slot started 1 min later because of it.
- 00:57 UTC · Codex's slot done (5 min): T14 effects in the three campfire BPs, T15 water material in `BP_Water`. The Gym's basin covers the pond by 2 cm: hidden in the Gym turn.
- 01:48 UTC · QA on build 5: T3 passed, T4 59/65 with 2 bugs (fix round 1, build 6). T3, T7, T9 committed. This test took QA about 50 min; every other
  target waited for it.
- 01:53 UTC · T4 fix round 1 written. Codex works in Lvl_Gym since 01:50 (T16, T17, basin); build 6 starts by itself after it, then QA.
- 01:56 UTC · Codex's Gym turn done in 5 min: 4 rocks swapped (Res_Rock_2 kept), 4 new terrain skins, new ground on 6 slabs, Tier 2 and 2 ramps. Left as they were:
  the pit, the steep test slope, stairs and paths (`nomads_v1/Saved/MS1Terrain/receipt.md`).
- 01:56 UTC · build 6 OK (first try, no waiting): T4 fix round 1, "(bored)". Source as built: `refs/ms1/build6`.
- 03:29 UTC · QA on build 6: T5 41/41 but one bug that shows up in 4 of 6 runs (a nomad that drank outside stops at the light's edge), T6 42/43 with one small bug.
  Fix round 1 → build 7. This test took QA 1 h 40 min while three lanes waited. Changed: hud-world-1 tests T15-T17, and QA waits for a lock instead of
  sending requests back.
- 04:43 UTC · QA on build 6: T4 passed, 12 of 12 nomads alive after 2 days without orders (build 5: 1 of 12). Took 1 h 10 min. Committed. QA also started
  hud-world-1's T15-T17 script from an old request while hud-world-1 waited to run it: hud-world-1 takes over the results, QA goes on with T13 + T12.
  Codex's T8 pose check passed at 04:47. T5/T6 fix round 1 has been code ready since 03:34, waiting for the Editor.
- 04:56 UTC · QA on build 6: T13 passed; T12 has one minor bug (gather and deliver still leave two lines), fix round 1 goes into build 8.
- 04:57 UTC · build 7 OK (first try, no waiting): T5 + T6 fix round 1. Source as built: `refs/ms1/build7`. QA re-tests T5 + T6, then T14.
- 05:14 UTC · hud-world-1 on build 6: T15, T16, T17 passed, committed. It writes the test for T18 + T19 now, so that QA doesn't become the bottleneck again.
- 05:34 UTC · QA on build 7: T5 + T6 passed (the night bug 6 of 6 runs green), T14 passed (25/25). **All Musts are closed.** This round took QA 36 min.
- 05:34 UTC · build 8 OK (first try, no waiting): T12 fix round 1, order of the Memories list. Source as built: `refs/ms1/build8`. T10, T11, T14 committed.
- 05:47 UTC · QA on build 8: T12 35 of 37, one minor bug left, fix round 2 (the last) goes into build 9. T5, T6, T12, T13 committed. hud-world-1 tests T18 + T19.

## Watch
- Nothing at the moment.

## Ideas
- T4: all nomads get thirsty and hungry at exactly the same speed, so they collapse in the same second. A small personal difference would spread it out.
- Boredom: visual and audio feedback when a nomad drops an order (user: "eventually").

## Producer handover (updated 2026-12-23 05:51 UTC; delete a line once it is done)
**How builds and commits work in this run**
- Build: `bash Notes/producer/build.sh "<purpose>" "<Producer thread id>"`; log `nomads_v1/Saved/Logs/build-latest.txt`. Never look inside `Binaries/`.
- After each build, a snapshot of source, content and notes goes into `refs/ms1/buildN` through a temporary git index (build1 to build8 exist).
- One commit per target: check the index is empty, stage, `git commit -F -`. Whole files: `git restore --source=refs/ms1/buildN --staged -- <paths>`.
- **Lane A's code files (`AI/`, `RTS/`, `Survival/`, `Appearance/`, `Log/`) are shared by several targets, and HEAD already holds T4 with its fix round.** A whole
  file from build 2 to 5 would take that fix out again. Stage hunks with `Notes/producer/stage_hunks.py` (usage at its top), or commit the rest from build 7 at once.
  The regex skips a whole hunk, also when a wanted line stands right next to a skipped one (it dropped `NameWords` once).
  Never `git apply --unidiff-zero` with skipped hunks: it puts code in the wrong place without an error. Compare the index with the build afterwards.

**Where the run stands (05:51 UTC, build 8):** all Musts and T10 to T17 passed, T12 except for one minor bug. Open: T12 fix round 2 (behaviour-3 writes it), T18 + T19
(hud-world-1 tests them on build 8). Then build 9 → QA: T12 again and the full regression → review page. Codex, discovery-1 and QA are idle until a message.

**Commits still to make, in this order**
1. T12 fix round 2, once it has passed: `Log/`, `RTS/NomadsUnit.cpp` (without the memory lines, if T18 + T19 are still open).
2. When T18 + T19 have passed: everything left in the code (fog and memory lines in `RTS/` and `UI/`), `Discovery/`, `Memory/`, `Content/Python/NomadsDiscovery/`,
   the fog assets, `Notes/discovery-memory.md`, `Notes/ms1-discovery-tests/`.
3. Tests and notes: `Notes/timescale-tests/verify_timescale_headless.py`, `Notes/art-ms1-*.md`, `verify_batch3_headless.py`, `Notes/ms1-art-tests/`, other changed notes.

**Open test results**
- T12 on build 8: 35 of 37. A "Heading to Rock" line stays when the nomad stops there without gathering. behaviour-3 fixes it for build 9.
- T18, T19: script ready (`Notes/ms1-discovery-tests/`, 4-5 min), hud-world-1 runs it since the fog material exists (05:42 UTC, `M_FogOfWar`; discovery-1's own check 11/11).
- Full regression: prepared for build 9, `bash Notes/qa-harness/run_regression.sh` (about 38 min, plan in `Notes/qa.md`). Not covered: knowledge rates, Gen Tool session,
  looks, real mouse, F12.
- Not tested: "Getting dark" is logged again the next night for a nomad without a path to the light (QA can't strand one; the code reads right).

**For the review page**
- T14's flames are sprites animated by a material, not Niagara: keep or rebuild? · T17: pit, steep slope, stairs and paths kept their old look.
- Placeholder numbers to confirm: OtherBoredChance 5 %, search range 100 m (also into places nobody has seen), 2 units per rescue.
- Without orders, 12 of 12 nomads are alive after 2 days (QA, build 6; before the fix 1 of 12) · idea: nomads get thirsty at different speeds.
- T15 to T17: 7 pictures in `nomads_v1/Saved/QA/ms1-art/`, points for the user's eye in `Notes/hud-world.md`. Question: plain cylinders are left (4 in the pond, dark posts
  on some areas): should they get art? · Outside the firelight the night is completely black (`6_night_campfires.png`): right, or a little moonlight?
- T18 pictures: `nomads_v1/Saved/Discovery/fog.png`, `fog_remembered.png`, `fog_forgotten.png`. The Gym's floating area names ("Cold area"...) show through the black fog:
  fine for test labels, or hide them?
- T18: the soft 2 m rim of the fog can already be clicked while it looks nearly dark. Fine? · Right-click in the fog can't be tested by script: try it by hand.
- T8 pictures: `nomads_v1/Saved/MS1Anim/T8_down1.png`, `T8_saved.png`, `T8_down2.png`. Codex's optional idea: a wider arm reach, so the pose reads from every side.
- T12: a spell of gathering that ends before one unit is done now reads "No Rock yet after 19.7 s". That is about 1 line in 5 (QA: 20 to 23 %; 60 s per unit): keep, or leave out?
- Question (QA's Q7): a tired helper (20 % stamina) can run out on the way, rests 20 s and saves late (26 s instead of 4 s; the limit is 180 s). May tired
  nomads help at all, or only above about 40 %? For now they help.
- Still to try by the user: batch 3 playtest, the weather panel, and "Left for the user" in `Notes/qa.md`.

**To finish the run:** final build → full regression once → refresh `Notes/tuning-values.md` → `M1-review.html`, delivered with `dash.py deliver --kind playtest` →
open the Editor on that build for the user → stall check off → `Status: review` → tell the Agent Manager the time worked and what caused waiting
(QA was the bottleneck: T3/T4 about 55 min, T5/T6 about 100 min).
