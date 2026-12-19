# Unit sizing and multi-unit control

Agreed 2026-12-19. Status: first playable version being built.

## Unit size (approved)
| Setting | Value | Why |
|---|---|---|
| Capsule radius | 30 (60 wide) | Two units just pass side by side in the 150 uu maze gap; ~6 × 6 units fit a 400 cell |
| Capsule height | 180 (half-height 90) | Tier height 400 ≈ 2× unit height |
| NavMesh `AgentRadius` | 32 | ≥ capsule radius, small margin so paths don't scrape walls |
| NavMesh `AgentHeight` | 180 | = unit height: no routes under lower ceilings |
| NavMesh `AgentMaxHeight` | 200 | |

150 gap − 2 × 32 = 86 uu of walkable strip, so the gap stays on the NavMesh.
Re-check after the change: the "under overhang" target in the gym (needs ≥ 180 clearance now).

## Control design (approved)
C++ module `nomads_v1` (matches the existing `ActiveGameNameRedirects`). Engine modules added: `AIModule`, `NavigationSystem`. Code in `nomads_v1/Source/nomads_v1/RTS/`.

| Class | Role |
|---|---|
| `ANomadsUnit` (Character) | Placeholder cylinder + nose, selection ring, crowd movement. `MoveToLocation()` |
| `ANomadsUnitAIController` | Uses `UCrowdFollowingComponent` → Detour Crowd avoidance between units |
| `ANomadsRTSController` (PlayerController) | LMB click/drag select (Shift adds), RMB move order |
| `ANomadsCameraPawn` | Free RTS camera: WASD + screen-edge pan, wheel zoom, MMB-hold turn (left/right) and tilt (up/down, clamped −85°..−20°). MMB click (moved ≤ DragThreshold px) resets turn + tilt. Pan follows the turn |
| `ANomadsHUD` | Draws the drag box |
| `ANomadsGameMode` | Uses the classes above; spawns `NumTestUnits` units near the PlayerStart. Set only in `Lvl_Gym` World Settings |

- **Selection:** screen projection of each unit (no collision traces). Click = nearest unit within a pixel radius; drag = units inside the box.
- **Move order:** trace cursor to ground (Visibility) → snap to NavMesh → build formation slots → snap each slot to NavMesh → assign units to slots.
- **Formation (chosen):** square-ish grid, rows facing the move direction (group centre → target). Spacing = unit diameter + gap.
- **Slot assignment:** greedy nearest-slot, so paths cross less.
- **Input:** keys read directly in `PlayerTick` for this first version (no Enhanced Input yet, so no extra module). Move to Input Action assets later so bindings are editable.
- Template's `BP_TopDown*` classes stay untouched; `Lvl_TopDown` keeps the template game mode.

## Build status (2026-12-19)
- Built with Visual Studio Community 2026 (MSVC 14.52, Windows SDK 10.0.26100). UBT warns 14.52 is "not a preferred version"; harmless so far.
- `Lvl_Gym` World Settings > GameMode Override = `NomadsGameMode` (saved).
- **Gotcha:** the level's `RecastNavMesh-Default` actor stores its own agent values, which override `DefaultEngine.ini`.
  They were 35 / 144; now set on the actor to 32 / 180. `AgentMaxHeight` has no per-actor setting (ini value 200 applies).
- **UE 5.9 API note:** `UNavigationSystemV1::GetCurrent(World)` is not a template (the template one is `FNavigationSystem::GetCurrent<T>`).
- Not yet playtested.

## Later
- Input Action assets so bindings are editable.
- Terrain trace channel; NavMesh-island handling for wall tops (see environment-plan findings).
- Order targets on POIs: point beside the resource, not its centre.
- Water-walking ability via collision channel + nav query filter.
