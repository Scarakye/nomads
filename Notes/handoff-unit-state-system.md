# Handoff: unit state system (next feature)

Written 2026-12-19 at the end of the unit-control session. Read this first, then `Notes/unit-control-plan.md`
(what exists) and `Notes/unreal-mcp-lessons.md` (required before any Editor tool use; section 5 = restart rules).

## Goal
A state system for nomad units. It will grow to **many states** and be reused by **other unit types**, so design for
extension from the start. Plan it and get the user's OK before large changes (CLAUDE.md).

## What exists now (commit after 433addb)
- C++ module `nomads_v1`, code in `nomads_v1/Source/nomads_v1/RTS/`:
  `ANomadsUnit` (Character), `ANomadsUnitAIController` (Detour Crowd), `ANomadsRTSController` (select + move orders,
  Enhanced Input), `ANomadsCameraPawn`, `ANomadsHUD`, `ANomadsGameMode` (spawns 12 test units).
- Blueprint children in `/Game/Nomads/Blueprints` hold all values; `Lvl_Gym` uses `BP_NomadsGameMode`.
- Unit Blueprint hooks already there: `OnSelectedChanged`, `OnMoveOrdered`, `OnMoveFinished(bReachedGoal)`.
  Units currently have no state: a move order calls `AAIController::MoveToLocation` directly.
- Input assets in `/Game/Nomads/Input` (`IMC_RTS` + `IA_*`).

## Open design questions (ask the user; they're the designer)
- First states to build (e.g. Idle, Moving, maybe Gathering/Working, Fleeing)? What triggers each change?
- Player orders vs autonomous behaviour: which wins, and can an order be queued?
- Which other unit types are planned (animals, enemies, caravans)? What should they share?
- Should designers author states/transitions in the Editor (data/graph), or is C++ enough?
- Does state need to show to the player (icon, colour, animation)?

## Options to evaluate
1. **StateTree** (Unreal's hierarchical state machine). The `GameplayStateTree` plugin is **already enabled** in
   the `.uproject`; the module `StateTreeModule`/`GameplayStateTreeModule` would need adding to `Build.cs`
   (engine module: ask before adding). Editor-authored, reusable per unit type, good for "many states".
2. **Behaviour Tree + Blackboard** (AIModule, already a dependency). Mature, but better for decisions than explicit states.
3. **Small custom C++ state machine** (enum or state objects on the unit/AI controller). Simplest, but less reusable.
Recommendation to check: StateTree on the AI controller, with unit-type-specific trees, if it fits the user's answers.

## Working rules carried over
- User is a designer who doesn't write code: explain plans in a few lines, teach briefly, no walls of text.
- After writing code, give a plain-language summary per file with links (no jargon) — confirmed level of detail.
- Header changes need Editor close + build + relaunch: **batch them** (design headers/hooks up front), then use
  Live Coding for `.cpp`-only changes. Ask before compiling, closing/opening the Editor, or PIE.
- Build command: `Engine\Build\BatchFiles\Build.bat nomads_v1Editor Win64 Development -Project=<repo>\nomads_v1\nomads_v1.uproject -WaitMutex`
  (VS 2026, MSVC 14.52; "not a preferred version" warning is harmless). Wait ~20 s after closing before relaunching.
- Tuning goes in `UPROPERTY(EditAnywhere)` on the Blueprint children; add `BlueprintImplementableEvent` hooks.
- Verify Editor changes by reading values back; never edit `.uasset`/`.umap` on disk; commit only when asked.
- `CLAUDE.md`, `Notes/unreal-mcp-lessons.md` and `.claude/` had uncommitted changes from another session at handoff
  time: leave them out of commits unless the user says otherwise.

## Done looks like
An agreed state-system plan saved to `Notes/`, then a first version where nomad units switch between a few states in
`Lvl_Gym`, with the user's manual test steps.
