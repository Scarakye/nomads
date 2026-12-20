# Producer board

Current state only. Keep under ~60 lines: history goes to `Notes/producer/log-*.md` (not read routinely).
Every session: read before editing, only edit files you own. Last updated: 2026-12-20 (Producer refresh).

## Editor slot
- **Held by:** nobody. Editor open on `Lvl_Gym`, PIE stopped, running the latest full build.
- **Queue:** —

## Sessions
| Session | Feature | Owns | Status | Needs you? |
|---|---|---|---|---|
| — | | | | |
All feature sessions archived 2026-12-20. Their decisions live in their feature notes (below).

## Feature notes (read first for related work)
`Notes/unit-state-system-plan.md` · `nomad-genetics.md` · `nomad-status.md` · `nomad-knowledge.md` · `hud-features.md` ·
`nomad-gen-tool.md` · `nomad-survival.md` · `environment-plan.md` · `unreal-mcp-lessons.md` (Editor use)

## Uncommitted work → suggested commits (on the user's "commit")
1. **HUD:** `Source/.../UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode`, `Knowledge/NomadsKnowledgeComponent.h` (order swap), `Notes/hud-features.md`
2. **Gen tool:** `Source/.../Tools/`, `Genetics/NomadGeneticsGenerator.*`, `Genetics/NomadGeneticsComponent.*`, `Content/Nomads/Tools/`, `Notes/nomad-gen-tool.md`
3. **Survival + shared:** `Survival/`, `AI/*`, `Resources/NomadsResourcePatch.*`, `RTS/NomadsRTSController.*`, `ST_Nomad`, `Lvl_Gym.umap`, `RTS/NomadsUnit.*`, `nomads_v1.Build.cs`, `Notes/nomad-survival.md`
4. **Producer:** `CLAUDE.md`, `.claude/skills/producer/`, `Notes/producer/`, `Notes/model-switching-evaluation.md`
`NomadsUnit.*` / `Build.cs` mix all three features; they go in commit 3.

## Playtest batch (waiting on the user, ~10 min)
HUD: 1) 'Nomads' button toggles the list; click a name → selected + camera glide; 2) right panel shows Knowledge then
Genetics for ONE nomad (last selected); 3) bottom-right status widget (portrait, name, task, status %, Hauling/Supply);
4) clicking UI doesn't box-select or order.
Survival: 5) deliver water + plants; 6) a ~50 % Thirsty/Hungry nomad drinks/eats; 7) RMB stockpile with nomads selected;
8) Water/Plants supply lines; 9) carrier uses supply on the spot; 10) 'asking…'/'giving…' between nomads.
Gen tool: 11) run `Content/Nomads/Tools/EUW_NomadGenTool`: layout, 3D preview, pick a trait, Randomise All, Save to asset.
Balance to feel (placeholders): Hungry/Thirsty knowledge hits 100 % in ~100 s; Wet 38→100 % in 5 s; nomads wander ~10 s
after a move order; 5–8 knowledge lines after 5 min.
Not tested by Claude: real mouse clicks, box-select, glide look, label overlap, 1080p panel, failure paths.

## Shared changes (unrelayed)
—

## Rules from user (apply to all briefs)
Question round before each brief. Tie-break: "If unsure, pick the simpler option and note it." Working proof then STOP
(no polish). Fewest changes, digestible for a human. Numbers are placeholders to tune. Never use extra usage.

## Usage
2026-12-20 ~16:00 UTC: 5-hour 40 %, weekly 9 % (resets 2026-12-27 03:00 UTC). Extra usage limit £0.
