# Campsite search and sites (MS4: site logic of T12/T13, T14, T16, T6 in `Survival/`)

Status: **site logic and T14 (water case) green on build 5, with QA. T16 and T6 not run.**
Paths are under `nomads_v1/Source/nomads_v1/`.

## Progress
- **Done (code ready):** site logic · search (`Search/*`, `AI/NomadsSearchNodes.*`) · food and water only from discovered sources, zone sources first (`Survival/*`) · `RememberEverything()` and ground forgotten on a map change (`Memory/*`).
- **Old checks:** the 2 certain ones are corrected (`thirst_tier.py`).
- **Now (21:26 UTC):** `t12_t14_site_search` queued in the background; it starts when the test copy's lock is free (art captures, up to 15 min).
- **Next:** fix what it finds, then `t16_twenty` (-TimeoutSec 2400, only when the copy is free and no build is announced), then QA.
- **For build 4, not compiled (asked by Behaviour):** `NomadsSite.cpp` `AddNomad`: a right-click on a nomad the site picked itself now makes it the player's.
- **For build 4, not compiled (Behaviour's wish):** a search with a job want set, or during a rescue, may leave the zone (`GetExploreGoal`).- **Build 4 run (21:41):** site logic green. Search bug: `ST_Nomad` holds no `Unit.State.Searching` tag, so the walk back to the zone interrupted the search every 5 s.
- **Build 5:** `AI/NomadsSearchNodes.cpp` sets the tag itself. `t12_t14_site_search` 20/20 (real project, 21:43); it starts the nomad far from water and checks `it_searched_first`.
- **Now:** QA asked for T14 and the site logic.
- **Next:** QA's report; `t16_twenty` only when the Producer says so.
- **`t14_build_search.py`** (Gym, real project), first run 25/31: the undiscovered is never gone for; zone first, stockpile first and "nothing to find" green. explore/remembered were a setup fault (no rock far enough), corrected; re-run queued behind QA.
- **Bug sent to Behaviour:** a player-added builder that gives up searching waits where it is, outside the zone (`NomadsSiteNodes.cpp`, step 3).
- **Minor, mine, left as is:** once all ground is seen, a waiting builder logs "Searching / Found no" every 2 min.
- **Assumption:** "a remembered place" means the builder's own memory, not another nomad's.
- **T16:** `t16_twenty.py` is ready, waits for the Producer's go.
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
- **Old checks:** `thirst_tier.py` now calls `remember_everything()` (2 certain). The 10 possible ones: run first, then fix only the red ones.

## Assumptions
- No new "when to search" settings: inside the zone from the act threshold (75 %), outside from the urgent one (80 %), both read from `Survival`.
- Cell 4 m, give up after 300 s, retry after 120 s (`DA_NomadsCamp`).
- T16 run: one fresh journey per region; "in time" = nobody collapses or dies in the first day.
