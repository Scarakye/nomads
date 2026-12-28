# Campsite search and sites (MS4: site logic of T12/T13, T14, T16, T6 in `Survival/`)

Status: **2026-12-27 23:30 UTC. T16 ready for Claude review and QA. Build 7 passed in the real project and both DLL hashes matched. Short checks 70/70 plus 14/14 supplementary. In 19/20 regions nobody collapsed or died in two days.**
Paths are under `nomads_v1/Source/nomads_v1/`.

## Progress
- **Done (code ready):** site logic · search (`Search/*`, `AI/NomadsSearchNodes.*`) · food and water only from discovered sources, zone sources first (`Survival/*`) · `RememberEverything()` and ground forgotten on a map change (`Memory/*`).
- **Build 5:** `AI/NomadsSearchNodes.cpp` sets `Unit.State.Searching` itself (`ST_Nomad` holds no such tag). `t12_t14_site_search` 20/20 (real project).
- **Build 6:** `t14_build_search.py` (Gym, real project): all 5 cases green (explore, remembered, zone first, stockpile first, nothing to find). `NOMADS_CASES=a,b` runs some only.
- **Build 7:** `Search/NomadsSearchComponent.cpp` and `.h` continue through all unseen cells in score order. Build 6 stopped near the first ring with potential goals or after eight failed paths. Eight is now a per-call budget, and a failed path is skipped for this search only. A projected destination in a seen cell is skipped to avoid choosing it forever. Paths may still cross seen ground. No hidden resource data, need rates or search timers changed.
- **Evidence in `nomads_v1/Saved/handover/T16/`:** `build7.txt`, `verify_t16_rescue_b7.json` 12/12, three rescues from 74/72/72 m at night in 178/268/165 game seconds. The fixture freezes status, including death. The second run took longer than a live nomad has (180 s). This checks discovery and delivery, not guaranteed survival.
- **Build 7, same folder:** `t14_gives_up_b7.json` 5/5 (four fresh regions at night, water found after 225/44/86/90 s). `t12_t14_site_search_b7.json` 20/20 (water 79.6 m away, searched before drinking). `t14_build_search_b7.json` 33/33 (all five cases, including nothing left with a temporary 30 s limit, gave up at 30.1 s, logged, returned to the zone and waited).
- **Extra check with fog:** `food_and_memory_b7.json` 14/14. Searched for unseen food, went straight to remembered food and water, each need fell from 90% to 15%. **For Behaviour:** in the dark with distant lights the urgent plant search was interrupted by the light rule every 5 s, restarting immediately. It still ate after 31 s. `food_and_memory_b7.log` lines 2698–2711, `ANomadsUnit::ShouldGoToLight` skips rescue and consumption but not Searching. No change to that file in this handover.
- **Handover:** interrupted changes saved under `nomads_v1/Saved/handover/T16.diff` and `T16/`. Build 6: 3/3 rescue misses, later 3/3 successes in a separate diagnostic with one helper. The traces alone do not identify which early exit each rescue took.
- **Minor, mine, left as is:** once all ground is seen, a waiting builder logs "Searching / Found no" every 2 min.
- **Assumption:** "a remembered place" means the builder's own memory, not another nomad's.
- **Old checks:** `thirst_tier.py` calls `remember_everything()`.

## T16 run (`Notes/ms4-search-tests/t16_twenty.py`)
- **Build 7, 22:59–23:30 UTC:** 20/20 measured, no orders, fresh tribes with six nomads each. Seeds 201–210 (real project) 10/10 in time, 211–220 (copy) 9/10. 119/120 nomads survived. One collapse and death on day one, none on day two. Both Editors exited, both locks released.
- **Seed 217:** the tribe had a first drink at 676 s. Oak individually still knew no water, searched for about 209 s before collapsing from thirst at 755 s and died 180 s later. No early give-up or helper in the log. Keep the failure in the result. The user decides whether that survival risk feels fair.
- **All 20 tribes drank and ate.** First detected drink 432–791 s (median 530), meal 676–1221 s (median 843). Detected from a drop >20 points in a need, sample interval about 4.1–4.2 game seconds. Each region ran 2400–2404 game seconds in 150–151 real seconds.
- **Receipts:** `nomads_v1/Saved/handover/T16/t16_twenty_b7_half1.json`, `t16_twenty_b7_half2.json`, `t16_twenty_b7_summary.json`. Logs alongside, especially `t16_twenty_b7_half2.log` lines 7015–7067. Tests unchanged, `run.ps1` in that folder uses the headless harness with the requested map, time limit and Saved output path.
- 20 regions x **2 game days** at 16x: about 55 min, `-TimeoutSec 4500`. Two, because a new tribe starts at 0-40 % need (own rates): after one day only the worst off could fail. Halves: see the script top (`-Tag`, about 28 min).
- Partial result after every region: `Saved/SearchTests/t16_twenty_partial.json`.
- Check each result: `game_s_per_sample` about 4 = full speed (two Editors may slow it).
- Covers only the "20 regions" clause. Need search for water: `t12_t14_site_search`. Rescue: Behaviour's `verify_t16_rescue.py`.
- **Files open:** none.

## Interface for Behaviour
`UNomadsSearchComponent` (add as default component `Search` on the nomad; find it with `FindComponentByClass`).
| Call | Meaning |
|---|---|
| `FindKnown(Type, Area = Anywhere/InsideZone/OutsideZone, Except = null)` | nearest resource the nomad remembers (not depleted, not a work site), or null |
| `SetJobWant(Type)` / `ClearJobWant()` | a build or fire job lacks a type nobody here knows; clear it when the job ends or is dropped |
| `ShouldSearch()` · `GetWanted(OutType)` | should explore now; a need comes before the job |
| `GetExploreGoal(OutGoal)` | used by my task |

`ST_Nomad` (Behaviour's script): new state **Searching** = *Unit: Set State* (`Unit.State.Searching`, Behaviour's tag) + *Unit: Search*; On Completed -> Idle.
Root On Tick -> Searching with condition *Unit: Should Search*, ranked below Rest, Rescue and Survive.

## How `NomadsSite` must work with Behaviour's nomad code (theirs, 2026-12-27; agreed)
- The nomad's `GetSite()` is the truth. `AddNomad(Unit, bByPlayer)`: check (something to do, maximum), then `Unit->JoinSite(this, bByPlayer)`; list it only if that returns true.
- `RemoveNomad` only takes it off the list, never calls `LeaveSite` (endless loop). Finished, nothing needed or removed: call `LeaveSite()` on a copy of the list.
- `Tick`, about once a second while there is work: `ANomadsUnit::PickNomadsForSite(this)`.
- `GetMissing(Type)` = still to deliver, ignoring what is on its way. `AddWork` does nothing while material is missing.
- A finished fire lacking tomorrow's wood accepts one nomad.

## Site logic as built (`Campsite/NomadsSite.cpp`)
- Fuel = days of burning left, drained by the game-day counter. A finished fire starts with 1; it takes wood while it holds under 2 days. `SetFuel(0)` = out.
- Builders are released when the site is finished; a finished fire then takes one nomad. A removed site releases everyone (`Destroyed`).
- Stages: `DA_NomadsCamp` stage meshes by progress, from the first delivery or work. Fire: low below 0.5 day (flame 0.5x, light radius 0.6x), out = flame, embers and light hidden.
- **Assumptions:** low-fire numbers are constants in the .cpp (not in `DA_NomadsCamp`); "smaller light" = smaller radius; a new fire immediately asks for tomorrow's wood.

## Search as built
- Seen ground: a grid (cell, give-up and retry times in `DA_NomadsCamp`), ticked off within the fog-of-war sight radius. Next goal: unseen reachable cell, ahead preferred.
- Need search: Thirsty / Hungry >= 75 % and no known source. Below 80 %: not on an order (build order is fine), not in the dark, only inside the zone. A give-up is per type; one inside the zone doesn't block an urgent search.
- **Rescue:** a rescuer that knows no source explores inside Behaviour's Rescuing task, using `SetJobWant` and `GetExploreGoal` (`ShouldSearch` stays "no").
- **Old checks:** `thirst_tier.py` now calls `remember_everything()` (2 certain). The 10 possible ones: run first, then fix only the red ones (not run by me).

## Assumptions
- No new "when to search" settings: inside the zone from the act threshold (75 %), outside from the urgent one (80 %), both read from `Survival`.
- Cell 4 m, give up after 300 s, retry after 120 s (`DA_NomadsCamp`).
- T16 run: one fresh journey per region; "in time" = nobody collapses or dies in 2 game days (first-day failures are listed separately).
