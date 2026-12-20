# Producer board

Current state only. Keep under ~60 lines: history goes to `Notes/producer/log-*.md` (not read routinely).
Every session: read before editing, only edit files you own. Last updated: 2026-12-20 (Producer refresh).

## Editor slot
- **Held by:** nobody (behaviour-fixes-1 released 2026-12-20). Editor open on `Lvl_Gym`, PIE stopped, running the batched build (HUD fixes 1 + behaviour fixes 1). `ST_Nomad` has the Meeting state, saved.
- **Queue:** batched full rebuild hud-fixes-1 + behaviour-fixes-1 (behaviour-fixes-1 runs it, then edits ST_Nomad). Needs the user's OK. Gen-tool window check any time the Editor is up.

## Sessions
| Session | Feature | Owns | Status | Needs you? |
|---|---|---|---|---|
| gen-tool (local_8931b95a) | Nomad generation tool | `Tools/`, `Genetics/NomadGeneticsGenerator.*`, `Genetics/NomadGeneticsComponent.*`, `Content/Nomads/Tools/` | Round 2 built, Python test 18/18. Waiting on window check | Yes: check window (~3 min) |
| behaviour (local_35382b50) | Nomad behaviour r2 | — (claims moved to behaviour-fixes-1) | Built, playtested. Idle | Archive? (needs commit + user OK) |
| behaviour-fixes-1 (local_8343f0ca) | Behaviour fixes 1 (Opus → Sonnet) | `Survival/`, `AI/`, `Resources/`, `Log/`, `Status/`, `RTS/NomadsRTSController.*`, `ST_Nomad`, hot: `RTS/NomadsUnit.*`, `Build.cs`, `Lvl_Gym`, `BP_NomadsUnit` | Code written, not compiled (6 headers). Far-resource bug not pinned: new log lines show cause next playtest. After build: ST_Nomad Meeting state | Yes: OK batched rebuild |
| hud (local_23f208d1) | HUD r2 | — (claims moved to hud-fixes-1) | Built, playtested. Idle | Archive? (needs commit + user OK) |
| hud-fixes-1 (local_8dfb37cf) | HUD fixes 1 (Sonnet/med) | `UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode` | Code written, not compiled (`UI/NomadsHudWidget.h`, `UI/NomadsBarsWidget.h`). Ready for batched rebuild | No |
Started 2026-12-20. `Knowledge/` unclaimed (ask Producer). Earlier sessions archived; decisions in feature notes.

## Feature notes (read first for related work)
`Notes/unit-state-system-plan.md` · `nomad-genetics.md` · `nomad-status.md` · `nomad-knowledge.md` · `hud-features.md` ·
`nomad-gen-tool.md` · `nomad-survival.md` · `environment-plan.md` · `unreal-mcp-lessons.md` (Editor use)

## Uncommitted work → suggested commits (on the user's "commit")
1. **HUD:** `Source/.../UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode`, `Knowledge/NomadsKnowledgeComponent.h` (order swap), `Notes/hud-features.md`
2. **Gen tool:** `Source/.../Tools/`, `Genetics/NomadGeneticsGenerator.*`, `Genetics/NomadGeneticsComponent.*`, `Content/Nomads/Tools/`, `Notes/nomad-gen-tool.md`
3. **Survival + shared:** `Survival/`, `AI/*`, `Resources/NomadsResourcePatch.*`, `RTS/NomadsRTSController.*`, `ST_Nomad`, `Lvl_Gym.umap`, `RTS/NomadsUnit.*`, `nomads_v1.Build.cs`, `Notes/nomad-survival.md`
4. **Producer:** `CLAUDE.md`, `.claude/skills/producer/`, `Notes/producer/`, `Notes/model-switching-evaluation.md`
`NomadsUnit.*` / `Build.cs` mix all three features; they go in commit 3.

## Playtest batch
Round 2 done 2026-12-20; feedback went to hud-fixes-1 / behaviour-fixes-1. Next: gen-tool window check after its rebuild.

## Shared changes (unrelayed)
2026-12-20 · Producer: activity-log PANEL moves to HUD (UMG); behaviour keeps log content + `GetActivityLog()`, adds cheat setters · hud-fixes-1, behaviour-fixes-1 · relayed in briefs
2026-12-20 · behaviour: `GetTaskText()` may now end "(urgent)" while eating/drinking at >= 80 %; new `Unit->GetActivityLog()` (`Log/`); `AddCarried` moves Water/Plants into the personal supply · affects HUD (task text, inventory line). · relayed

2026-12-20 · behaviour fixes 1: old Slate log panel removed from RTSController; log capacity 40; `GetActivityLog()->GetLines()` unchanged (newest first); new `ANomadsUnit::AddLogEntry`; new tags `Unit.Order.Meet` / `Unit.State.Meeting`; RMB on an unselected nomad = meet order (not built yet) · affects HUD fixes 1

## Rules from user (apply to all briefs)
Questions and approvals go through the Producer. Put the plan in the feature note; end each report with the exact question.
Question round before each brief. Tie-break: "If unsure, pick the simpler option and note it." Working proof then STOP
(no polish). Fewest changes, digestible for a human. Numbers are placeholders to tune. Never use extra usage.

## Usage
2026-12-20 ~16:00 UTC: 5-hour 40 %, weekly 9 % (resets 2026-12-27 03:00 UTC). Extra usage limit £0.
