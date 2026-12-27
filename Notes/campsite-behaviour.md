# Campsite behaviour (MS4: T12 without its panel, T13, T8's packing, T6, T7, T9, T10)

Status 2026-12-27 22:00 UTC. Targets: `Notes/milestones/M4-campsite.md`. Numbers marked * are to tune.

## Where it stands
| Target | Code | Compiled | Own test (`Notes/ms4-behaviour-tests/`) | QA |
|---|---|---|---|---|
| T12, 5 s pick-up | written | build 3 | `verify_t12`: 30 of 30 (build 5) | runs on build 6 (go given 22:04 UTC) |
| T6 (my part), T7, rescue search (T16) | written | build 4 | `verify_t6_t7`: 23 of 24 (build 5): at a crowded fire some stop 1 m short of their place, fixed for build 6 | no |
| T13, T8's packing | written | build 3 | `verify_t13`, `verify_t8_pack`: Build menu runs them in the real project | no |
| T9, T10 | not written: `WantsToSleep` answers "no", `Status/` untouched | | | |

- **Code ready for build 6** (not compiled): `FireRingGap` 170 instead of 130 cm (`RTS/NomadsUnitSites.cpp`) · up to 3 new tries to reach the place at the fire · a builder the player added walks back to its site to wait, also after a search that found nothing (Search's bug) (`AI/NomadsSiteNodes.h/.cpp`).
- **All code is in `Source/`**, none lies outside it. Briefs that speak of build 3 or 4 are old messages from the queue: this section is newer.
- **Tests running:** none of mine. QA has T12; Build menu has `verify_t13` and `verify_t8_pack`.
- **Running a test:** in the PowerShell tool `& Notes/ms4-behaviour-tests/run.ps1 verify_t12`. It waits for the test copy, refreshes it, takes and releases the lock. Result: `nomads_v1/Saved/Logs/ms4b_t12.json` in the copy.
- **`ST_Nomad`** has the states Building, Searching, AtFire and 5 new root checks, saved in the real project (`Notes/behaviour-tests/st_edit_ms4.py`, runs again without harm). The state tags of these three are NOT in the asset, as with Rescuing: the script's "tag: True" is wrong. Their tasks set the state in code instead (`SetUnitState` in EnterState), so nothing is missing in the game.
- **Next, in this order:** QA's findings on T12 · after build 6 `verify_t6_t7` again, then ask QA for T6, T7 and the rescue search · game bugs from `verify_t13` and `verify_t8_pack`, then ask QA for those · a soak of 2 game days for T6 · T9 and T10, only after all Musts.
- **Files open:** none. **Agent board:** "T12 nomads build the sites" is running; `done` once QA has passed it.

## What other lanes can use
- **States (tags `Unit.State.*`):** Building, Searching, AtFire, Sleeping. **Order kind** `Build`, event `Unit.Order.Build`.
- **`ANomadsUnit`:** `GetSite()`, `IsWorkingOnSite()`, `IsSiteJobFromPlayer()`, `GetSearch()`, `JoinSite(Site, bByPlayer)`, `LeaveSite()`, `PickNomadsForSite(Site)`, `ChooseDropOffTarget()` (a site or a stockpile). Animation slots `BuildAnimation` (empty = gather animation) and `SleepAnimation` (empty = sitting).
- **Site and nomad:** the nomad's `GetSite()` is the truth. `ANomadsSite::AddNomad` checks, then calls `JoinSite`. `LeaveSite` calls the site's `RemoveNomad`, which must not call back. The site calls `PickNomadsForSite(this)` about once a second.
- **Right-click on a nomad already at that site:** `AddNomad` calls `JoinSite(this, true)`, so the job becomes the player's (Search, build 4).
- **`ST_Nomad` root checks, in order:** Should Rest, Rescue, Leave, Search, Build, Go To Fire, Return To Zone, Go To Light. Each must answer "no" while its own state runs, else that state restarts every tick. Return To Zone and Go To Light both lead to Wandering.

## T12: how it works (`RTS/NomadsUnitSites.cpp`, `AI/NomadsSiteNodes.cpp`)
- **Lasting:** the job is kept on the nomad. `GetActiveOrder` answers `Build` when there is a site job, no other order and nothing queued. So tiredness above 0 % and the night don't interrupt it, with no rule of their own.
- **Kept through:** rest from 0 %, an urgent meal, a rescue. `SuspendOrder` skips it unless it was waiting: the job isn't gone, so there is nothing to resume.
- **Ends with:** any player order, boredom, collapse, death, moving with the tribe, "hold still", site finished or removed.
- **Picking:** nearest first; a nomad that carries what is missing counts as 20 m nearer; one that knows no source comes last, unless it is in stock. Never more nomads than things left to get. A finished fire gets one.
- **Next step at the site (`NextBuildStep`):** bring what the bag holds, or work → fetch from a stockpile → gather a known resource → search → wait (added by the player) or leave quietly (picked).
- **Claims:** what counts as on its way is the larger of claimed and carried, over the site's other nomads.
- **Gathering for a site** uses the Gathering state. It stops when the need is covered and doesn't go to the stockpile first.

## T13, T8 and loose resources (`AI/NomadsUnitStateTreeNodes.cpp`)
- **T13:** Drop Off goes to a site that needs something in the bag first, then takes the rest to the stockpile. A fire that lacks tomorrow's wood is a site job for one nomad ("Feeding the fire").
- **T8:** Leave goes from stockpile to stockpile while there is room in the bag and stock left: those with water or plants first, then the nearest. The bag is put down only at the first one.
- **Loose resources** take `PickUpSecondsPerUnit` per unit, are logged as "Picked up" and don't count as gathered.

## T6: living in the zone (`RTS/NomadsUnitSites.cpp`, Wander task)
- **`MustStayInZone`:** a zone exists, and the nomad has no order, no site job and isn't leaving. No zone: everything runs as in MS3.
- **Own choices** (resource, stockpile, whom to watch, where to rest, where to stroll) ask `MayChooseTarget`. `CanDoGatherJob` does too; a job outside the zone is dropped when the nomad next strolls.
- **Walk back (`ShouldReturnToZone`):** aims 2 m* past the nearest edge, else at any point inside it can reach. After a failed try it waits the usual retry pause. While gathering, delivering or watching only the target decides, so a nomad doesn't swing at the edge.
- **May be outside:** eating or drinking, a rescue, a search, a rest once begun, any order. Tired outside: first back in, then rest.
- **At night** the light rule decides instead of the zone rule, and a burning campfire comes before both.

## T7: evenings (`ClaimFirePlace`, `FNomadsSitByFireTask`)
- In the dark every free nomad goes to a burning campfire of the campsite, also one that is resting by its own choice, gathering or watching.
- Places: a ring of `PlacesPerFire` (8*) at `PlaceDistance` (250 cm*), nearest fire with room first. All full: rings further out, 170 cm* apart, up to 4.
- It sits, faces the fire and recovers stamina until morning or until the fire is out. No place or no way: it tries again after 30 s*.
- `IsSittingToRest()` is now also true at the fire. Without a zone the stroll in the light stays.

## Rescue search (T16; `PickHelpers`, Rescue task phase `RescueSearching`)
- Nobody has the missing thing or knows a source: the collapsed nomad picks one to search. Nearest first; the caller, or who already gets the other thing, only when there is no one else. Not one on a player's order, or with an urgent need.
- It searches inside the Rescuing state, so the rescue can't get lost. It stops when it finds a source, when someone else can bring it, or when it gives up; then it waits beside the target and nobody sends it searching for `SearchRetrySeconds` (120 s*).

## Design for what is left
- **T9:** Cold falls `WarmFactor` (3*) times faster within `WarmRadius` (400 cm*) of a burning fire; a cold free nomad walks there: `ShouldGoToFire` and Sit By Fire only know the night today. Files: `Status/NomadsStatusComponent.*`, Unit.
- **T10:** a longer rest at T7's place, ended by morning, an order, an urgent need or a rescue. Without a clip in `SleepAnimation` they sleep sitting.

## The split with "MS4 Search and sites" (accepted)
**It builds, in this order: the site's own logic (missing, delivered, work, fuel, fire on and off), T14's search, all of T16, and T6's part in `Survival/`.**
Its files: `Campsite/NomadsSite.*` (from Build menu after the first build), `Search/*`, `AI/NomadsSearchNodes.*` (both new), `Survival/*`, `Memory/*`. I keep Unit, Nodes, `NomadsSiteNodes.*`, tags, `ST_Nomad`.
I call the site's functions below, and `FindKnown`, `GetExploreGoal`, `ShouldSearch`. No shared file: its component line goes into my first headers, its states into my `ST_Nomad` script.
- **It takes over** 19 min of writing and 29 of Editor (48), plus the 27 min unattended run, which can then start early.
- **It saves** 43 min of work (5 go to agreeing): 144 becomes 101. Only two Editors may run at once, for all lanes and QA, so on the clock it is less certain: between 15 and 70 min, my guess 40.
- **It costs** one more session that reads in (about 5 min, not my time), a fifth tester for two Editor places, and one interface to hold still.
- **Not worth splitting:** T12 with T13, and T6 with T7. Both change the order and night code in Unit all over; two writers there would wait for each other.

## Old checks that turn red (from reading the scripts, not from running them)
- **T16, certain: 2.** `thirst_tier.py`: `goes_down_and_drinks_by_itself`, `the_water_came_from_that_pond` (nobody has seen that pond). New rule, so they get corrected.
- **T16, possible: 10,** depending on what the nomads saw before: `verify_t3_needs` `hungry_goes_to_the_nearest_plants`, `hungry_goes_back_to_its_ordered_job` · `verify_t2t3` `t3_no_stock_saved` · `qa_lane_a` `t3_no_stock_saved`,
  `t3_quick_grab_one_unit`, `t3_hunger_no_stock_saved`, `t3_hunger_one_caller_no_crowd` · `verify_ms1_t5_t6` `t5_thirsty_85_goes_into_the_dark_and_drinks`, `t5_after_drinking_it_is_back_in_the_light_within_300s` · `verify_ms1_t3_t4` `r1_soak_most_of_the_tribe_lives`.
  Fix for all: the harness lets every nomad remember the whole map at the start, as it already reveals the fog.
- **T6, T7, T13: 0 with the rule above.** Without it, the 9 scripts that let nomads act freely in the Gym would need work: `ms1_t5_t6`, `ms1_t3_t4`, `batch3`, `t2_gather`, `t6_fire`, `b2_stretch`, `t14t15`, `qa_lane_a`, `soak_t4`.
- **T12: 0 expected.**
- **For World and zone (T3):** without a generated stockpile, `verify_t22_pack`, the `t22_` part of `qa_lane_a` and `thirst_tier` stop at their setup.

## Risks
1. **T12:** a job has to survive rest, meals, rescue, boredom and a player's own order. MS3's last two bugs in this lane were of this kind (job or order lost).
2. **T16 at night (worked out, not measured):** from 80 % thirst a nomad has about 250 s. By day it sees 30 m wide and could sweep the region (128 x 96 m) in about 100 s; at night it sees 8 m wide and needs about 380 s. A tribe that found no water by the first night can lose nomads. The 20-region run shows how often. Cheapest answer: start searching earlier.
3. **T6:** swinging at the edge of the zone. Cure: the pause before the next try, and work at the edge counts as inside.

## Assumptions (for the review)
- Everyone knows the tribe's sites, stockpiles and fires, also unseen. "Must discover" is about resources.
- A remembered thing that is gone is no goal. The nomad doesn't walk there to find out.
- Builders work and search in the dark, because orders ignore the night. A search for food or water in the dark starts only at 80 %.
- Not picked as a builder: a nomad on a player's order, held still, tired (25 % or less) or resting from 0 %, with an urgent need, rescuing, bored (60 s, any site), after a failed walk (30 s) or after a search it gave up (120 s).
- Building tires like gathering. Boredom at the site is rolled each time the work starts; who gets bored leaves the site, and another one is picked.
- A rescue the player orders also ends the site job. A delivery the player orders always goes to the stockpile.
- A full bag goes to a stockpile with room first; without one, just enough is put on the ground (`DropLoose`).
- Fetching from a stockpile comes before gathering.
- A nomad that is alone with a collapsed one and knows no source goes searching instead of calling.
- A nomad at the fire gets up to eat or drink at the same need as in its free time by day.
- Picked nomads with nothing left to do leave the site quietly and are picked again for the work. One the player added stays and waits beside the site.
- In the evening nomads stop their own gathering and watching, also in the light. Bringing wood to a fire goes on.
- When all places at every burning fire are taken, the rest sits as close as it can.

## Decided by the user (2026-12-27)
Loose resources take 5 s per unit to pick up (a change in the Harvest task; the number is World's `PickUpSecondsPerUnit`) · campfires and stockpiles that stand in the Gym make no zone and need no wood · right-click on a finished stockpile still means deliver.
