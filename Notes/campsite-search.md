# Campsite search and sites (MS4: site logic of T12/T13, T14, T16, T6 in `Survival/`)

Status: **built and through MS4 QA on build 14.** Evidence: `Notes/qa.md`, MS4 final regression.
Paths are under `nomads_v1/Source/nomads_v1/`.

## How it works
- The earlier 20-region survival check found food and water in every region, with one death from thirst on day one (seed 217). See the 23:30 entry in `Notes/milestones/M4-campsite.md` for the receipt and build.
- Build and fuel jobs use stockpile contents first, then a source the builder remembers in the zone, then one outside. Searching uses the builder's own memory.
- A search scores unseen navigation cells by distance and facing. It checks at most eight paths per call and continues on later calls. Failed candidates are skipped for that search. A point projected into a seen cell is skipped too.
- Urgent need searches can continue in darkness without being pulled back by the light rule.
- `RememberEverything()` seeds resource memory for test fixtures. `ForgetGround()` clears search cells and give-up times on a map change.

## Interface for Behaviour
`UNomadsSearchComponent` (default component `Search` on the nomad; use `GetSearch()`).
| Call | Meaning |
|---|---|
| `FindKnown(Type, Area = Anywhere/InsideZone/OutsideZone, Except = null)` | nearest resource the nomad remembers (not depleted, not a work site), or null |
| `SetJobWant(Type)` / `ClearJobWant()` | a build or fire job lacks a type nobody here knows; clear it when the job ends or is dropped |
| `ShouldSearch()` · `GetWanted(OutType)` | should explore now; a need comes before the job |
| `GetExploreGoal(OutGoal)` | next reachable unseen goal for the search or rescue task |

`ST_Nomad` enters Searching through *Unit: Should Search*. *Unit: Search* sets `Unit.State.Searching` in C++ and returns to Idle on completion. Rest, rescue, consumption and leaving take precedence.

## Site and nomad interface
- The nomad's `GetSite()` is the truth. `AddNomad(Unit, bByPlayer)`: checks that work remains and applies the recruitment limit to automatic picks, then `Unit->JoinSite(this, bByPlayer)`; list it only if that returns true.
- `RemoveNomad` only takes it off the list, never calls `LeaveSite` (endless loop). Finished, nothing needed or removed: call `LeaveSite()` on a copy of the list.
- `Tick`, about once a second while there is work: `ANomadsUnit::PickNomadsForSite(this)`.
- `GetMissing(Type)` = still to deliver, ignoring what is on its way. `AddWork` does nothing while material is missing.
- Automatic recruitment for a finished fire is limited to one nomad. Manual assignment can raise the site maximum.

## Site logic as built (`Campsite/NomadsSite.cpp`)
- Fuel = days of burning left, drained by the game-day counter. A finished fire starts with 1; it takes whole wood units only if they fit within its two-day capacity. `SetFuel(0)` = out.
- Builders are released when the site is finished; automatic recruitment for fuel then uses one nomad. A removed site releases everyone (`Destroyed`).
- Stages: `DA_NomadsCamp` stage meshes by progress, from the first delivery or work. Fire: low below 0.5 day (flame 0.5x, light radius 0.6x), out = flame, embers and light hidden.
- **Assumptions:** low-fire numbers are constants in the .cpp (not in `DA_NomadsCamp`); "smaller light" = smaller radius; a new fire immediately asks for tomorrow's wood.

## Search as built
- Seen ground: a grid (cell, give-up and retry times in `DA_NomadsCamp`), ticked off within the fog-of-war sight radius. Next goal: unseen reachable cell, ahead preferred.
- Need search: Thirsty / Hungry >= 75 % and no known source. Below 80 %: not on an order (build order is fine), not in the dark, inside the zone for ordinary need searches without a job material request. A give-up is per type; one inside the zone doesn't block an urgent search.
- **Rescue:** a rescuer that knows no source explores inside Behaviour's Rescuing task, using `SetJobWant` and `GetExploreGoal` (`ShouldSearch` stays "no").
## Defaults
- No new "when to search" settings: inside the zone from the act threshold (75 %), outside from the urgent one (80 %), both read from `Survival`.
- Cell 4 m, give up after 300 s, retry after 120 s (`DA_NomadsCamp`).
