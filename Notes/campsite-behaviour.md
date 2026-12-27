# Campsite behaviour (MS4: T12 without its panel, T13, T14, T16, T6, T7, T9, T10)

Status: **step 1 done 2026-12-27: headers written (build 1 is compiling), nothing run.** The plan below was read from the code of MS3 build 14. Targets: `Notes/milestones/M4-campsite.md`. Numbers marked * are to tune.

## Where it stands
- **Done:** headers with empty functions (every new answer is "no") · the `ST_Nomad` script `Notes/behaviour-tests/st_edit_ms4.py` · the T12 test `Notes/ms4-behaviour-tests/verify_t12.py`. Both scripts only parse, neither has been run.
- **Next, after "build 1 is ready":** run the `ST_Nomad` script in the real project (editor lock), then T12's code, T13, T8's packing, T6, T7. T9 and T10 only after all Musts.
- **Files open:** `RTS/NomadsUnit.h/.cpp`, `RTS/NomadsUnitSites.cpp`, `AI/NomadsSiteNodes.h/.cpp`, `AI/NomadsGameplayTags.h/.cpp`, `AI/NomadsUnitStateTreeNodes.h`. `Status/` needs no header change.

## What other lanes can use
- **States (tags `Unit.State.*`):** Building, Searching, AtFire, Sleeping. **Order kind** `Build`, event `Unit.Order.Build`.
- **`ANomadsUnit`:** `GetSite()`, `IsWorkingOnSite()`, `IsSiteJobFromPlayer()`, `GetSearch()`. Animation slots `BuildAnimation` (empty = gather animation) and `SleepAnimation` (empty = sitting).
- **Site and nomad (agreed by message to Search and sites, no answer yet):** the nomad's `GetSite()` is the truth. `ANomadsSite::AddNomad` checks, then calls `JoinSite`. `LeaveSite` calls the site's `RemoveNomad`, which must not call back.
  The site calls `ANomadsUnit::PickNomadsForSite(this)` about once a second. `GetMissing` leaves out what is on its way: the unit subtracts that itself.
- **`ST_Nomad` root checks, in order:** Should Rest, Rescue, Leave, Search, Build, Go To Fire, Return To Zone, Go To Light. Each must answer "no" while its own state runs, else that state restarts every tick.

## T12: how the job survives (from reading the order code, `RTS/NomadsUnit.cpp`)
- **Lasting:** kept on the nomad like `bLeaving`. `GetActiveOrder` answers `Build` when there is a site job and no other order: so tiredness (above 0 %) and the night don't interrupt it, with no new rule for either.
- **Kept through:** rest from 0 % (waits as a queued order, goes on at 50 %), urgent meal, rescue. `SuspendOrder` must skip it, as it skips a gather job: the job isn't gone, so there is nothing to resume.
- **Ends with:** any direct player order, boredom (also of gathering for the site), collapse, death, moving with the tribe, "hold still", site finished or removed.
- **Gathering for a site:** the existing Gathering state. It must stop as soon as the need is covered, not at a full bag, and must not go to the stockpile first ("Unit: Is Carry Full").
- **Claims:** each nomad notes what it is getting, so three nomads bring 1 rock and 2 wood, not three rocks.
- **Full bag, no stockpile:** the first campfire could never be built. The builder puts the units that are in the way on the ground as loose resources. World adds `ANomadsResource* UNomadsCampsite::DropLoose(Type, Count, Location)` in the next header build (not in build 1); it returns null until T15 is built. Until then, and on null, a nomad with a full bag isn't picked.

## Estimates (minutes)
| Target | Writing | Editor and build turns | QA | On the board |
|---|---|---|---|---|
| T12, with the site's own logic, my headers and the `ST_Nomad` edit | 18 | 24 | 8 | 42 |
| T13, with the fire's fuel and light | 6 | 10 | 8 | 16 |
| T8, my part: packing at several stockpiles | 2 | 4 | World's | 6 |
| T14 | 7 | 10 | 6 | 17 |
| T16, with correcting old checks | 6 | 16, plus 27 unattended | 5 | 22 |
| T6 | 5 | 10 | 8 | 15 |
| T7 | 4 | 7 | 5 | 11 |
| **Must** | **48** | **81** | **40** | **129** |
| T9 / T10 (Stretch) | 2 / 4 | 4 / 7 | 3 / 4 | 6 / 11 |
- **Basis:** MS3 lane A: 26 min of writing planned, all of it written 27 min after "go". T12 is about twice MS3's T3 (5 / 6) plus a state like T22's (5 / 8). The split per target is a guess.
- **Shared builds:** about 5 turns of 3 min = 15 more: **about 144 min of work for the Musts**. In MS3 the lane took about 1.7 times its plan on the clock, builds and waiting included (Claude's limit left out): **about 3 h 40, a guess.**
- **27 min unattended:** T16's 20 regions, one day each at 16x (75 s) plus loading. T13's 3 days take 4 min per run at 16x.
- **Not included:** fixes if T3 finds nomads stuck without a stockpile or a fire.

## Approach and files
Paths in `Source/nomads_v1/`. "Unit" = `RTS/NomadsUnit.*`, "Nodes" = `AI/NomadsUnitStateTreeNodes.*`. One header build at the start; new tags and states in one `ST_Nomad` script.
- **T12:** a build job on the nomad that lasts like `bLeaving`; new order kind `Build` (end of the enum), new state Building. Once a second each site picks builders up to its maximum, nearest first, the way `PickHelpers`
  picks rescuers; who drops out is replaced at the next pick. Steps: bring what is in the bag, else fetch from a stockpile, else gather (existing Gathering state), then work at the site.
  Files: a second code file for Unit, NomadsUnitSites (as the cheats have one), new `AI/NomadsSiteNodes.*`, `Campsite/NomadsSite.*`; Unit, Nodes, `AI/NomadsGameplayTags.*`, `ST_Nomad`. Not the controller: Build menu's right-click calls `AddNomad`.
- **T13:** `ChooseDropOffPatch` asks the sites first: a campfire that lacks what the bag holds comes before every stockpile, the rest goes on to the stockpile. A fire that lacks tomorrow's wood gives a build job for one nomad.
  Out = its lights invisible and its flames off: `ANomadsTimeWeather::ForEachLight` already skips invisible lights, so `NomadsTimeWeather.*` needs no change.
  Files: `NomadsSite.*`, `NomadsSiteNodes.*`, Unit, Nodes (Drop Off).
- **T8, my part:** the Leave task goes on to the next stockpile while there is room in the bag. File: Nodes.
- **T14:** "knows" = `UNomadsMemoryComponent::Remembers`; what a nomad sees is in there within 0.1 s. New component: `FindKnown(type, inside or outside the zone)` and `GetExploreGoal()`. The memory holds things, not ground,
  so each nomad gets its own grid of ground it has seen (4 m* cells). New state Searching: walk to the nearest unseen reachable cell until something turns up; nothing left or 300 s* over: stop, log line, try again after 120 s*.
  Files: new `Search/NomadsSearchComponent.*`, new `AI/NomadsSearchNodes.*`; one line in Unit; `ST_Nomad`.
- **T16:** `FindResourceWith` and `FindRescueSupply` skip what the nomad doesn't know. Need and no known source: Searching, inside the zone from 75 %, outside from 80 %. A rescue without a known source: the bringer searches.
  Files: `Survival/NomadsSurvivalComponent.*`, `Memory/NomadsMemoryComponent.*` (a "remember everything" call for tests), `NomadsSearchNodes.*`, 2 lines in Nodes (Rescue).
- **T6:** own choices ask "is it in the zone": `FindNearestResource`, `TryChooseWatchTarget`, `FindNearestPatch`, Wander, the spots to rest. Outside without an order: walk back, built like `ShouldGoToLight`. No zone: today's code runs unchanged.
  Files: Unit, Nodes, `Survival/` (sources inside the zone first), `ST_Nomad`.
- **T7:** in the zone at night, a free nomad claims a place in a ring around the nearest burning fire with room (8* places, 2.5 m* from it), sits and faces the fire. It replaces the stroll in the light; without a zone the stroll stays.
  Files: Unit (night part), Nodes (Rest, Wander).
- **T9:** Cold falls 3 times* faster within 4 m* of a burning fire; a cold free nomad walks there. Files: `Status/NomadsStatusComponent.*`, Unit.
- **T10:** a longer rest at T7's place, with its own pose, ended by morning, order, urgent need or rescue. **There is no sleeping clip yet:** I need one from Codex, else they sleep sitting. Files: Unit, Nodes (Rest).

## The split with "MS4 Search and sites" (accepted)
**It builds, in this order: the site's own logic (missing, delivered, work, fuel, fire on and off), T14's search, all of T16, and T6's part in `Survival/`.**
Its files: `Campsite/NomadsSite.*` (from Build menu after the first build), `Search/*`, `AI/NomadsSearchNodes.*` (both new), `Survival/*`, `Memory/*`. I keep Unit, Nodes, `NomadsSiteNodes.*`, tags, `ST_Nomad`.
I call the site's functions below, and `FindKnown`, `GetExploreGoal`, `ShouldSearch`. No shared file: its component line goes into my first headers, its states into my `ST_Nomad` script.
- **It takes over** 19 min of writing and 29 of Editor (48), plus the 27 min unattended run, which can then start early.
- **It saves** 43 min of work (5 go to agreeing): 144 becomes 101. Only two Editors may run at once, for all lanes and QA, so on the clock it is less certain: between 15 and 70 min, my guess 40.
- **It costs** one more session that reads in (about 5 min, not my time), a fifth tester for two Editor places, and one interface to hold still.
- **Not worth splitting:** T12 with T13, and T6 with T7. Both change the order and night code in Unit all over; two writers there would wait for each other.

## What I need from the other lanes
**World and zone:** `UNomadsCampsite` as in `Notes/campsite-zone.md` fits (`HasZone`, `IsInside`, `GetClosestPointInside`, `FindRandomPointInside`, `GetSites`). Two wishes:
- `IsActorInside(AActor*)`: any part of it counts, so a pond is inside when its shore is.
- `IsInside` without a NavMesh search: it is asked very often.

**Site class `ANomadsSite`: Build menu writes it, then this lane (or the second session) owns it.** All three lanes agree: T2 needs it first, and nearly everything that changes later is building and fuel. As in `Notes/build-menu.md`, plus, best in the first header already:
- `GetMissing(Type)` (also tomorrow's wood of a finished fire) · `Deliver(Type, Count)` returns what it took · `AddWork(Seconds)` · `IsBurning()` · `GetFuel()` / `SetFuel()` (World restores a fire that is out)
- `RemoveNomad(Unit)` · `GetNomads()` · `AddNomad(Unit, bByPlayer)`: by the player always joins an unfinished site, and raises the maximum by one if it is full.
- Maximum number of nomads: 3* per kind, in `DA_NomadsCamp`, where World wants all settings.

**Rule I ask both lanes to keep:** only designated sites make a zone and need wood. Campfires and stockpiles that stand in a level (the Gym) do neither. This keeps the old tests valid (next section).

## Old checks that turn red (from reading the scripts, not from running them)
- **T16, certain: 2.** `thirst_tier.py`: `goes_down_and_drinks_by_itself`, `the_water_came_from_that_pond` (nobody has seen that pond). New rule, so they get corrected.
- **T16, possible: 10,** depending on what the nomads saw before: `verify_t3_needs` `hungry_goes_to_the_nearest_plants`, `hungry_goes_back_to_its_ordered_job` · `verify_t2t3` `t3_no_stock_saved` · `qa_lane_a` `t3_no_stock_saved`,
  `t3_quick_grab_one_unit`, `t3_hunger_no_stock_saved`, `t3_hunger_one_caller_no_crowd` · `verify_ms1_t5_t6` `t5_thirsty_85_goes_into_the_dark_and_drinks`, `t5_after_drinking_it_is_back_in_the_light_within_300s` · `verify_ms1_t3_t4` `r1_soak_most_of_the_tribe_lives`.
  Fix for all: the harness lets every nomad remember the whole map at the start, as it already reveals the fog.
- **T6, T7, T13: 0 with the rule above.** Without it, the 9 scripts that let nomads act freely in the Gym would need work: `ms1_t5_t6`, `ms1_t3_t4`, `batch3`, `t2_gather`, `t6_fire`, `b2_stretch`, `t14t15`, `qa_lane_a`, `soak_t4`.
- **T12: 0 expected.**
- **For World and zone (T3):** without a generated stockpile, `verify_t22_pack`, the `t22_` part of `qa_lane_a` and `thirst_tier` stop at their setup.

## Risks
1. **T12 is the big one:** a build job has to survive rest, meals, rescue, boredom and a player's own order. MS3's last two bugs in this lane were of this kind (job or order lost). So it comes first and gets the most test time.
2. **T16 at night (worked out, not measured):** from 80 % thirst a nomad has about 250 s. By day it sees 30 m wide and could sweep the whole region (128 x 96 m) in about 100 s; at night it sees 8 m wide and needs about 380 s. A tribe that found no water by the first night can lose nomads.
   The 20-region run shows how often. Cheapest answer if it's too harsh: start searching earlier.
3. **T6:** swinging at the edge of the zone. Same cure as at the light: a pause before the next try, and work at the edge counts as inside.
4. **All lanes need the first header build.** If the site class is late, T12 stands still; I would then start with T6 and T7, against the zone's stand-in.

## Assumptions
- Everyone knows the tribe's sites, stockpiles and fires, also unseen. "Must discover" is about resources.
- A remembered thing that is gone is no goal. The nomad doesn't walk there to find out.
- Builders may work and search in the dark, because orders ignore the night. A search for food or water in the dark starts only at 80 %.
- Nobody is picked as a builder while on a direct order, resting from 0 %, at 80 % need, rescuing, or bored of that site (60 s, as today).
- In the evening nomads stop their own gathering and watching, also in the light. Bringing wood to a fire goes on.
- When all places at every burning fire are taken, the rest sits as close as it can.

- Picked nomads with nothing left to do leave the site quietly and are picked again for the work. One the player added stays and waits there.

## Decided by the user (2026-12-27)
Loose resources take 5 s per unit to pick up (a change in the Harvest task; the number is World's `PickUpSecondsPerUnit`) · campfires and stockpiles that stand in the Gym make no zone and need no wood · right-click on a finished stockpile still means deliver.
