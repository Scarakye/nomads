# Unit sizing and multi-unit control

Carried out; current state: `Notes/nomad-behaviour.md` (orders), `Notes/biped.md` (bodies), `Notes/world-maps.md` (maps, camera).
Agreed 2026-12-19. Status: built and in use; later features added to it (orders, HUD, biped bodies: see their notes).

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
C++ module `nomads_v1` (matches the existing `ActiveGameNameRedirects`). Engine modules added: `AIModule`, `NavigationSystem`, `EnhancedInput`. Code in `nomads_v1/Source/nomads_v1/RTS/`.

| Class | Role |
|---|---|
| `ANomadsUnit` (Character) | The nomad: biped body (`Notes/biped.md`; cylinder + nose only without one), selection ring, crowd movement. `MoveToLocation()` |
| `ANomadsUnitAIController` | Uses `UCrowdFollowingComponent` → Detour Crowd avoidance between units |
| `ANomadsRTSController` (PlayerController) | LMB click/drag select (Shift adds), LMB on a resource / stockpile / prop inspects it; RMB order (move, gather, stockpile, meet, rescue, join site). Active Build tools take mouse input first |
| `ANomadsCameraPawn` | Free RTS camera: WASD + screen-edge pan, wheel zoom, MMB-hold turn (left/right) and tilt (up/down, clamped −85°..−20°). MMB click (moved ≤ DragThreshold px) resets turn + tilt. Pan follows the turn |
| `ANomadsHUD` | Draws the drag box and creates the UMG HUD (`UNomadsHudWidget`) |
| `ANomadsGameMode` | Uses the classes above; `StartTribe()` spawns `NumTestUnits` units near the PlayerStart (`SpawnNomads`) and gives each a random coat morph. `Lvl_Gym` uses it in World Settings; `ANomadsWorldGameMode` (generated maps, `Notes/world-maps.md`) is its child and starts the tribe in the central clearing with no buildings |

- **Selection:** screen projection of each unit (no collision traces). Click = nearest unit within a pixel radius; drag = units inside the box.
- **Move order:** trace cursor to ground (Visibility) → snap to NavMesh → build formation slots → snap each slot to NavMesh → assign units to slots.
- **Formation (chosen):** square-ish grid, rows facing the move direction (group centre → target). Spacing = unit diameter + gap.
- **Slot assignment:** greedy nearest-slot, so paths cross less.
- **Input:** Enhanced Input (module added 2026-12-19). Assets in `/Game/Nomads/Input`: `IMC_RTS` + `IA_Select` (LMB), `IA_SelectAdd` (Shift), `IA_Command` (RMB), `IA_Pan` (WASD, Axis2D via Swizzle/Negate), `IA_Zoom` (wheel axis), `IA_CameraRotate` (MMB), `IA_CameraElevate` (E up / Q down via Negate). Rebind keys in `IMC_RTS`.
- Template's `BP_TopDown*` classes stay untouched; `Lvl_TopDown` keeps the template game mode.

## Blueprints and hooks (header pass, 2026-12-19)
C++ holds the systems; Blueprint children in `/Game/Nomads/Blueprints` hold values. Edit tuning there, not in code.
- `BP_NomadsGameMode` (used by `Lvl_Gym`) → pawn `BP_NomadsCameraPawn`, controller `BP_NomadsRTSController`, test units `BP_NomadsUnit`, HUD = `/Game/Nomads/UI/BP_NomadsHUD` (widget `WBP_NomadsHud`).
- **Unit hooks:** `OnSelectedChanged(bool)`, `OnMoveOrdered(Goal)`, `OnMoveFinished(bReachedGoal)`. Callable: `SetSelected`, `IsSelected`, `MoveToLocation`.
- **Controller hooks:** `OnSelectionChanged(Selected)`, `OnMoveOrderIssued(Target, Units)`. Callable: `GetSelectedUnits`, `SelectUnit`, `ClearSelection`, `IssueMoveOrderTo` (also handy for scripted tests).
- **Camera callable:** `Pan`, `Zoom`, `Rotate`, `ResetRotation`, `Elevate`, `GetHeightOffset`. E/Q move the camera straight up/down (keeps angle), within `MinHeightOffset`..`MaxHeightOffset` (−400..+2000 cm from start), speed `ElevateSpeed`.
- Former hard-coded values now editable: cursor/slot/spawn NavMesh snap extents, zoom ease speed. Unit placeholder meshes resize to the capsule (`bFitPlaceholderToCapsule`).
- Console variables for live tweaks: not added (user chose to skip for now).
- **Unit materials (set in `BP_NomadsUnit`):** body + nose = `/Engine/BasicShapes/BasicShapeMaterial` (lit, has `Color`), ring = `/Game/Nomads/Materials/M_Unlit_Color` (unlit, `Color` → emissive, so it matches the HUD box green in any light).
  Gotcha: the engine shape meshes default to `DefaultMaterial`, which has no `Color` parameter, so colour set from code silently did nothing.

## Build status (2026-12-19)
- Built with Visual Studio Community 2026 (MSVC 14.52, Windows SDK 10.0.26100). UBT warns 14.52 is "not a preferred version"; harmless so far.
- `Lvl_Gym` World Settings > GameMode Override = `NomadsGameMode` (saved).
- **Gotcha:** the level's `RecastNavMesh-Default` actor stores its own agent values, which override `DefaultEngine.ini`.
  They were 35 / 144; now set on the actor to 32 / 180. `AgentMaxHeight` has no per-actor setting (ini value 200 applies).
- **UE 5.9 API note:** `UNavigationSystemV1::GetCurrent(World)` is not a template (the template one is `FNavigationSystem::GetCurrent<T>`).
- Playtested since.

## Later
- Terrain trace channel; NavMesh-island handling for wall tops (see environment-plan findings).
- Water-walking ability via collision channel + nav query filter.
