# Campsite behaviour (MS4: T12 without its panel, T13, T8's packing, T6, T7, T9, T10)

Status 2026-12-27 23:58 UTC. Targets: `Notes/milestones/M4-campsite.md`. Numbers marked * are to tune.

## Where it stands
| Target | Code | Compiled | Own test (`Notes/ms4-behaviour-tests/`) | QA |
|---|---|---|---|---|
| T12, 5 s pick-up | written | build 3, 6 | `verify_t12`: 30 of 30 (build 5) | build 6: 34 of 38, no game bug; a third run (boredom at the site, QA's setup) is queued |
| T6 (my part), T7 | written | build 4, 6 | `verify_t6_t7`: all 20 checks on T6 and T7 green (build 6) | in QA's queue, 2-day test included (Producer, 22:27 UTC) |
| Rescue search (T16) | written | build 7 | `verify_t16_rescue` 12/12 on build 7. Three night searches brought water in 178, 268, 165 game seconds, with death timer frozen. The second exceeded the live 180 s. Evidence and change to `GetExploreGoal`: `Notes/campsite-search.md` | awaits QA |
| T13 | Builders deliver spare material | build 8 | `carrier_b8.json` 19/20, `placed_b8.json` 7/7 including the remaining check. See T13 below. | awaits independent review and QA |
| T8's packing | written | build 3 | `verify_t8_pack`: Build menu runs it in the real project | no |
| T9 | daytime warming | build 9 | `verify_t9` 11/12 (log timing), `timing_b9` 12/12, `reach_b9` 6/6. See T9 below. | awaits independent review and QA |
| T10 | sleep at the campfire | builds 10, 11 | `Saved/handover/T10/verify_t10.py` 36/36 on build 11 | awaits independent review and QA |

- **In build 6** (22:05 UTC): `FireRingGap` 170 instead of 130 cm (`RTS/NomadsUnitSites.cpp`) · up to 3 new tries to reach the place at the fire · a builder the player added walks back to its site to wait, also after a search that found nothing (Search's bug) (`AI/NomadsSiteNodes.h/.cpp`).
- **T9 files:** `AI/NomadsSiteNodes.cpp`, `Campsite/NomadsCampSettings.h`, `RTS/NomadsUnitSites.cpp`, `Status/NomadsStatusComponent.cpp`, this note. `Notes/ms4-behaviour-tests/verify_t9.py` ran unchanged. The draft `t9.patch` is superseded. Do not reapply it.
- **Tests:** `verify_t16_why` succeeded with one helper on build 6 and did not reproduce the two-helper failure. QA has T12, T6 and T7. Build menu has `verify_t8_pack`.
- **Running a test:** in the PowerShell tool `& Notes/ms4-behaviour-tests/run.ps1 verify_t12`. It waits for the test copy, refreshes it, takes and releases the lock. Result: `nomads_v1/Saved/Logs/ms4b_t12.json` in the copy.
- **`ST_Nomad`** has the states Building, Searching, AtFire and 5 new root checks, saved in the real project (`Notes/behaviour-tests/st_edit_ms4.py`, runs again without harm). The state tags of these three are NOT in the asset, as with Rescuing: the script's "tag: True" is wrong. Their tasks set the state in code instead (`SetUnitState` in EnterState), so nothing is missing in the game.
- **Next:** independent QA for T13, T9, T10 and rescue search after T16 handback · QA's findings on T12, T6, T7 · any game bugs from `verify_t8_pack` · Behaviour binds `BuildAnimation` once T12 has passed and `SleepAnimation` once T10 has passed.
- **T13 files:** `RTS/NomadsUnit.h`, `RTS/NomadsUnitSites.cpp`, `AI/NomadsUnitStateTreeNodes.cpp`, this note. Build menu had already corrected two game-time limits in `Notes/ms4-behaviour-tests/verify_t13.py`.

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
- **A move order holds with many sites open** (`verify_t12_orders`, 6 of 6 on build 6). An order to ground nobody can walk on ends at once, without a log line, and the next site then picks the nomad: older than MS4, left as it is.
- **Picking:** nearest first; a nomad that carries what is missing counts as 20 m nearer; one that knows no source comes last, unless it is in stock. Never more nomads than things left to get. A finished fire gets one.
- **Next step at the site (`NextBuildStep`):** bring what the bag holds, or work → fetch from a stockpile → gather a known resource → search → wait (added by the player) or leave quietly (picked).
- **Claims:** what counts as on its way is the larger of claimed and carried, over the site's other nomads.
- **Gathering for a site** uses the Gathering state. It stops when the need is covered and doesn't go to the stockpile first.

## T13, T8 and loose resources (`AI/NomadsUnitStateTreeNodes.cpp`)
- **T13:** Drop Off goes to a site that needs something in the bag first, then takes the rest to the stockpile. A fire that lacks tomorrow's wood is a site job for one nomad ("Feeding the fire").
- **Build 8 fix:** a builder used to go back to gathering with the leftover wood. `DropOffAtSite` now remembers a partial handover. When that site job ends, `ShouldDeliverSiteRemainder` lets the existing delivery task take the spare load if it has somewhere to go. A player order clears that pending trip. No new order, tuning, StateTree asset or bindings.
- **Evidence in `nomads_v1/Saved/handover/T13/`:** `verify_t13_b7.json` 15/18. Burnout, relighting, stockpile fetch, independent fires and both three-day checks passed. Three failed checks involved getting wood or rock to the fire. `supp2_b7.json` 12/13 isolated the spare-load bug. Build 8 compiled in 64 s (`build8.txt`). Both folders synced at 23:41. Only focused checks on build 8, per the user's request.
- **For QA:** the Gym helper can force sites where Build refuses placement. In `carrier_b8.json` both forced positions were invalid. The bag-only assertion ran after the spare wood had already arrived at a Gym stockpile. With both spots checked by `can_place_site_at`, `placed_b8.json` passed 7/7 including those same wood and rock checks. For actual delivery use the separate builder and haul checks in `carrier_b8.py` which count every stockpile. Both recorded one wood to the fire and two to storage, no loss or duplication. The earlier `delivery_b8.json` checked only the newly placed stockpile. The approach around a waiting nomad passed. Build 7's original script did not record coordinates, so the precise cause of its missed approaches is uncertain. Low-fire readability still needs a playtest.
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

## T9: warming up (build 9)
- A burning, finished campsite fire prevents cold exposure and accelerates recovery even in a cold area. Nearby fires do not stack. No new Cold effects.
- A free nomad uses T7's existing seats by day until Cold reaches zero. Both the decision to go and the seat search use the same reach limit. Daytime seats must be within warming distance. If all are taken the existing 30 s retry applies. Night visits keep T7's wider choice. Player orders still win.
- **Evidence in `nomads_v1/Saved/handover/T9/`** from the synced headless Gym. `build9.txt` succeeded in 31 s. `verify_t9_b9.json` 11/12. Beside the fire Cold fell 29.7 points and away from it 9.9 in the same interval. In the cold area it fell from 80 to 50, then rose to 62 when the fire went out. The walk, seat, return to normal and order priority passed.
- **For QA** move the unchanged `t9_log_says_cold` check directly after `t9_cold_nomad_goes_to_the_fire`. The original script checks after leaving. Its own walk result records “Cold: going to the campfire (12 m)”. Sitting replaces that line by design (`NomadsActivityLogComponent.h`, one line per action).
- `timing_b9.json` 12/12 with that timing change in `Saved` only. The original script matches its backup. `reach_b9.json` 6/6. A fire nearly 70 m away qualified at night only. Eight nomads occupied the warm seats by day. The ninth did not walk to the distant fire or sit outside warming range. This check held Cold constant to keep the seats occupied.

### Where to tune
| Cold in `DA_NomadsCamp` | Default | Meaning |
|---|---|---|
| `WarmRadius` | 400 cm* | Distance from the fire that gives warmth |
| `WarmFactor` | 3* | Multiplier on normal Cold recovery |
| `WarmUpFrom` | 40%* | Minimum Cold to start a daytime trip |
| `WarmUpReach` | 3000 cm* | Maximum daytime trip to the fire, measured in a straight line on the ground |

## T10: sleep at the fire (build 11)
- At night a tired nomad falls asleep at its place by the burning campfire. A rested nomad sits awake. Sleep is autonomous survival. It keeps the same place, restores stamina at the usual rate and continues even at full stamina. The existing AtFire task sets `Unit.State.Sleeping` and logs the action.
- Morning wakes sleepers, including a cold nomad that stays for warmth. A fire going out ends the visit. Awake nomads eat at the ordinary threshold. A sleeper waits until its need is urgent, then wakes to eat, drink or search. A rescue also wakes it, even while tired.
- Orders wake sleepers. A rested nomad goes immediately. A tired one can still need rest before carrying out a move. At zero stamina the existing compulsory rest still wins.
- `SleepAnimation` plays once and holds the final pose. The slot is empty, so sleepers use the sitting animation. Check the transition to the existing stand-up after binding. No asset edits or new StateTree nodes.
- Changed `RTS/NomadsUnit.h`, `RTS/NomadsUnit.cpp`, `RTS/NomadsUnitSites.cpp`, `AI/NomadsSiteNodes.cpp`, `AI/NomadsUnitStateTreeNodes.cpp` and this note.
- Evidence in `nomads_v1/Saved/handover/T10/`. Build 10 compiled in 39 s. `verify_t10_b10.json` 29/31. At 20% stamina the sleeper woke and started drinking or eating, but each tick it tried to rest again. `thirst_need_met` and `hunger_need_met` failed. Build 11 compiled in 11 s. It keeps voluntary rest from interrupting urgent meals and searches.
- Build 11 headless Gym, `verify_t10_b11.json` 36/36. The actual torso played `A_Biped_SitDown`. Full stamina did not wake the sleeper. Dawn, orders, a cold dawn, an extinguished fire, exhaustion and a rescue from 20% stamina all passed. At 77% hunger or thirst the nomad slept. At 85% it woke, used one supply and the need fell to 10%. Without supply it started looking for water, then headed to a source. This last check covers the wake and start of the trip only.
- Test setup: finished fire placed by cheat, other nomads held, status frozen for controlled needs and stamina except during recovery and the queued move. The test raises stamina directly to check the queued order resumes. For a rerun, pass `verify_t10.py` to the copy's timed runner and set `QA_RESULT` to a fresh absolute JSON path in Saved.

### Where to tune
| Existing setting | Meaning |
|---|---|
| Unit → Stamina → Tired Fraction | At or below this fraction of stamina, a nomad by the fire sleeps at night. |
| Unit → Stamina → Stamina Regen Per Second | Same recovery as ordinary rest. |
| Survival → Urgent Threshold | How thirsty or hungry a sleeper must be to wake up. |
| Unit → Animation → Sleep Animation | Shared biped lie-down and held pose. Empty uses Resting Animation. |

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
- An awake nomad at the fire gets up to eat or drink at the same need as in its free time by day. A sleeper wakes at the urgent threshold.
- Picked nomads with nothing left to do leave the site quietly and are picked again for the work. One the player added stays and waits beside the site.
- In the evening nomads stop their own gathering and watching, also in the light. Bringing wood to a fire goes on.
- When all places at every burning fire are taken, the rest sits as close as it can.

## Decided by the user (2026-12-27)
Loose resources take 5 s per unit to pick up (a change in the Harvest task; the number is World's `PickUpSecondsPerUnit`) · campfires and stockpiles that stand in the Gym make no zone and need no wood · right-click on a finished stockpile still means deliver.
