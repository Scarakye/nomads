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

### T2 · Day length · Must | testing
Done when: at 1x a full 24 h takes 1200 s; the weather panel's Day length and Reset show the same. Don't: change how fast needs rise.

### T3 · Stockpile: deliver, then eat or drink · Must | testing
Done when: RMB with a loaded bag → the bag is empty first, then it eats or drinks if a need is at 50 % or more (set), then goes back to its job.
Empty bag: as today. Don't: change eating from a plant.

### T4 · Collapse and rescue · Must | working (Q3, Q4, Q5)
Brief (draft): need at 100 % is dangerous, and nomads look after each other. At 100 % Hungry or Thirsty the nomad drops whatever it does, orders
too, and can't be ordered. A helper brings the missing thing (own supply → its bag → stockpile) and gives 1 unit: the nomad gets up. Nobody comes in
time: it dies for good, and its body stays on the map. It must not become a chore: nomads help without being told.
Done when: 100 % → collapsed at once; 1 unit → up again with the need below 100 %; no help → dead after the set time (180 s at 1x); a dead nomad is gone
from the list, selection and orders but its body stays, with no errors in the log; rescue works by itself and by RMB.
Don't: change what happens below 100 %.

### T5 · Night light · Must | open (Q1, Q2)
Done when: after dark, every nomad without an order goes to the nearest light and rests, wanders and chooses work only inside it; at dawn it is free
again; a move or gather order into the dark is carried out. No light on the map: as today.
Your eye: does the camp at night look natural?

### T6 · Boredom and personal space · Must | open (Q6)
Brief (draft): nomads should feel like someone, not like machines. Only three things for now: walk 5–10 m (set) away from others before resting ·
stop gathering before the bag is full and wander off · deliver a partly filled bag. Every nomad gets its own hidden level of patience and need for
space, so that they differ. The log says why ("Got bored of gathering Wood"). An order to
gather can get boring too, unless it directly addresses a need (gathering water while thirsty, plants while hungry). Orders to eat, drink, rescue,
meet, move or deliver never do.
Done when: over many tries each of the three happens about as often as its setting says, and differs between nomads; at 0 % none happens.
An order that addresses a need is never dropped.
Your eye: natural, or annoying? Don't: hide it when an order is dropped; the log says so.

### T7 · Gather animation · Must | testing (Q12)
Done when: a gathering nomad plays a looping grab with its hands on every body family and for all four resource types, not while walking there,
and stops cleanly when it stops for any reason (full bag, new order, resource gone).
Don't: exact hand contact with each object; that is for later.
Your eye: does it read as grabbing from the normal camera height?

### T8 · Collapse pose · Must | working (Q7)
Done when: a collapsed nomad plays the pose, and stands or walks normally once saved, also after a second collapse; no pose gets stuck. T4 starts with the sit pose as a placeholder.
Your eye: do you see at a glance that it needs help?

### T9 · Resource in the character panel · Must | testing
Done when: selecting a resource or work site shows its live portrait, type, amount left (it counts down) and the knowledge it gives with its rate
("Gathering Wood: 1 % per minute"). Selecting a nomad brings the nomad back.

### T10 · Compact time panel · Stretch | working
Done when: only ◀, the current speed, ▶, the session time and the in-game clock show; both arrows work and grey out at the ends; the clock
matches the weather panel's hour.

### T11 · Tabs: Memories, Knowledge, Personality, Genetics · Stretch | working
Done when: one tab shows at a time; Knowledge and Genetics have the same content as now; Personality says "Nothing here yet"; the open tab stays open
when another nomad is selected.

### T12 · Combined log entries · Stretch | open
Done when: one line "Rested to 100% by resting for X s"; the same for other pairs that describe one action. No pair of lines for one action is left.

### T13 · Nomad names · Stretch | open (Q8)
Done when: 12 different nature words (Reed, Ember) as names at every start, the same name in the list, panel, label and log.

### T14 · Campfire effects · Stretch | working
Done when: moving flames, sparks and glow on all three sizes; the light flickers and keeps its radius.

### T15 · Water · Stretch | open
Done when: the pond has a moving water surface that fits the cartoony style, and can still be selected and gathered from.

### T16 · Rocks · Stretch | open
Done when: no placeholder sphere is left; every rock is selectable, shrinks as before, and matches the approved medium rock.

### T17 · Terrain types · Stretch | open (Q10, Q11)
Brief (draft): the ground tells the player what it does before any text does. First the explored palette on all ground, then desert, wetland, bog and
snow, each with its own look and its status effect. Not a map generator, and the effects do nothing new.
Done when: standing in each terrain builds up its effect; paths and stairs work as before; the agreed Gym surfaces have the approved materials, and
there is a walkable piece of each new terrain.

### T18 · Discovery · Stretch | working (Q9)
Brief (draft): the player discovers the world as the nomads do. Everything starts covered. Each nomad uncovers a circle around it: 15 m by day, 4 m at
night outside light, 15 m inside light (all set). A place goes fully dark again
when no nomad is there, unless a living nomad remembers it (T19): then it stays visible but dimmed, as last seen. Hidden things can't be hovered, selected or ordered; you
can send nomads into the unknown. A cheat button shows everything. Not included: hidden traits, clouds or rain changing vision.
Done when: a resource outside every circle can't be seen or clicked until a nomad gets near, and is hidden again when it leaves; the night radius changes; the cheat works both ways.

### T19 · Memory · Stretch | working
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
- T14: `BP_Campfire_Small/Medium/Large`, new Niagara and materials in `Environment/Campfire`. Light position and radius stay as lane B's code has them.
- T15: `BP_Water` and a new material in `Environment/Resources/Water`. Shape, collision and gathering stay.
- T16: `BP_Rock_*`, new sizes next to `SM_Rock_Medium`; `Lvl_Gym` for the placed ones.
- T17: `Lvl_Gym`, terrain materials (Gym, LookDev), new assets in `Nomads/Terrain`. Uses the existing effect areas; rates belong to lane A.

## Assumptions
- T17: each terrain is told apart by colour and by surface details, so it still reads in dim light (Codex).
- Memory and Discovery are Stretch targets, after the ones above them in the list.
- T7: one grab animation for all four resource types.
- T9: stockpile and campfire keep showing nothing in the panel.
- T10: clicking the speed number pauses and resumes (approved).
- T6: an order dropped out of boredom is gone; the nomad doesn't come back to it by itself. Boredom only touches gathering.
- T18: the circle that stays dimmed around a remembered place is 5 m (set).
- T11: Knowledge is the tab that is open at the start.
- T14: the wood and stones under the flames stay a mesh. T15: the pond keeps its shape ("Water is good", batch 3).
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

## Watch
- T4 balance: nomads look for food only within 15 m, so deaths could be frequent. QA counts them over 2 days at 16x; report the number to the user.

## Ideas
- Boredom: visual and audio feedback when a nomad drops an order (user: "eventually").
