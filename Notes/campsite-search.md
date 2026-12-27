# Campsite search and sites (MS4: site logic of T12/T13, T14, T16, T6 in `Survival/`)

Status: **step 1: headers ready, not compiled. Every function is an empty stub.** Plan shared with Behaviour: `Notes/campsite-behaviour.md`.
Paths are under `nomads_v1/Source/nomads_v1/`.

## Progress
- **Done:** `Search/NomadsSearchComponent.*`, `AI/NomadsSearchNodes.*` (stubs) · `Notes/ms4-search-tests/` (T16 20-region script and runner; syntax checked only, never run).
- **Next, after "build 1 is ready":** site logic in `Campsite/NomadsSite.*` · T14 · T16 · T6 in `Survival/`.
- **Files open:** none.

## Interface for Behaviour
`UNomadsSearchComponent` (add as default component `Search` on the nomad; find it with `FindComponentByClass`).
| Call | Meaning |
|---|---|
| `FindKnown(Type, Area = Anywhere/InsideZone/OutsideZone)` | nearest resource the nomad remembers, or null |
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

## For step 2 (not started)
- **Retry per type:** a search given up for rock must not block one for water (`RetryAt` becomes one time per resource type).
- **Art slots (Producer, 2026-12-27):** fire low on wood, fire out, 2-3 building stages; slots in World's `DA_NomadsCamp`. The site switches by fuel and progress; an empty slot keeps the placeholder.
- **Test hook:** `RememberEverything()` on the memory component, so QA's harness can give old checks the whole map (T16 turns red `thirst_tier.py`, up to 10 more).
- **Seen ground** is cleared on a map change from `UNomadsMemoryComponent::TakeMemories` (my file, no other lane needed).
- Then write site and T14 test scripts.

## Assumptions
- No new "when to search" settings: inside the zone from the act threshold (75 %), outside from the urgent one (80 %), both read from `Survival`.
- Tuning on the component: cell 4 m, give up after 300 s, retry after 120 s.
- T16 run: one fresh journey per region; "in time" = nobody collapses or dies in the first day.
