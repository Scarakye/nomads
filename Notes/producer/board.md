# Producer board

Current state only. Keep under ~60 lines: history goes to `Notes/producer/log-*.md` (not read routinely).
Every session: read before editing, only edit files you own. Last updated: 2026-12-20 (Producer refresh).

## Editor slot
- **Held by:** nobody. Editor open on `Lvl_Gym`, fresh full build 2026-12-20 (gen tool rename + HUD fixes 2 + behaviour fixes 2). `DA_NomadGenetics` NOT re-saved yet (user to re-save).
- **Queue:** user: re-save `DA_NomadGenetics` + playtest (below). Then Producer refreshes `tuning-values.md` and commits.

## Sessions
| Session | Feature | Owns | Status | Needs you? |
|---|---|---|---|---|
| gen-tool-fixes-1 (local_669b6782) | Gen tool fixes 1 (Opus plan → Sonnet) | `Tools/`, `Genetics/`, `Content/Nomads/Tools/`, genetics data assets, `Config/DefaultEngine.ini` (redirects only) | Built (full rebuild passed), not committed. Waiting on playtest | Yes: playtest |
| behaviour-fixes-2 (local_644666fe) | Behaviour fixes 2 (Sonnet/med) | `Survival/`, `AI/`, `Resources/`, `Log/`, `Status/`, `RTS/NomadsRTSController.*`, `ST_Nomad`, hot: `RTS/NomadsUnit.*`, `Build.cs`, `Lvl_Gym`, `BP_NomadsUnit` | Built (full rebuild passed), not committed. Waiting on playtest | Yes: playtest |
| hud-fixes-2 (local_c6a8771f) | HUD fixes 2 (Sonnet/med) | `UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode` | Built (full rebuild passed), not committed. Waiting on playtest | Yes: playtest |
Round 2 + fixes 1 committed and their sessions archived 2026-12-20. `Knowledge/` unclaimed (ask Producer).

## Feature notes (read first for related work)
`Notes/unit-state-system-plan.md` · `nomad-genetics.md` · `nomad-status.md` · `nomad-knowledge.md` · `hud-features.md` ·
`nomad-gen-tool.md` · `nomad-survival.md` · `environment-plan.md` · `unreal-mcp-lessons.md` (Editor use)

## Uncommitted work → suggested commits (on the user's "commit")
1. **HUD:** `Source/.../UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode`, `Knowledge/NomadsKnowledgeComponent.h` (order swap), `Notes/hud-features.md`
2. **Gen tool:** `Source/.../Tools/`, `Genetics/NomadGeneticsGenerator.*`, `Genetics/NomadGeneticsComponent.*`, `Content/Nomads/Tools/`, `Notes/nomad-gen-tool.md`
3. **Survival + shared:** `Survival/`, `AI/*`, `Resources/NomadsResourcePatch.*`, `RTS/NomadsRTSController.*`, `ST_Nomad`, `Lvl_Gym.umap`, `RTS/NomadsUnit.*`, `nomads_v1.Build.cs`, `Notes/nomad-survival.md`
4. **Producer:** `CLAUDE.md`, `.claude/skills/producer/`, `Notes/producer/`, `Notes/model-switching-evaluation.md`
`NomadsUnit.*` / `Build.cs` mix all three features; they go in commit 3.

## Playtest batch: fixes 2b + rename (ready, ~15 min)
First: open `DA_NomadGenetics`, values present (Head 3 slots/1 default, 70/35 …) → Ctrl+S.
Gen tool: 1) Slot Chances: DEFAULT PARTS / EXTRA PARTS columns, `default` spin box per part, `[D]` tags; 2) PIE Genetics
panel groups still right.
HUD: 3) log wider (600), smaller font, lines don't overrun (if still narrow: old `LogWidth` 380 saved on `WBP_NomadsHud`);
4) confirm `BP_NomadsRTSController` exists (HUD's tuning table names it).
Behaviour: 5) bag with two types + gather order → "delivering 6 Water, 4 Plants first"; 6) tired line "…then on to gather
Wood (ordered)"; 7) set `RestUntilFraction` 0.6 on `BP_NomadsUnit`, tire a nomad → "Rested to 6x%", goes back to work.

## Shared changes (unrelayed)
2026-12-20 · Producer: activity-log PANEL moves to HUD (UMG); behaviour keeps log content + `GetActivityLog()`, adds cheat setters · hud-fixes-1, behaviour-fixes-1 · relayed in briefs
2026-12-20 · behaviour: `GetTaskText()` may now end "(urgent)" while eating/drinking at >= 80 %; new `Unit->GetActivityLog()` (`Log/`); `AddCarried` moves Water/Plants into the personal supply · affects HUD (task text, inventory line). · relayed

2026-12-20 · behaviour fixes 1: old Slate log panel removed from RTSController; log capacity 40; `GetActivityLog()->GetLines()` unchanged (newest first); new `ANomadsUnit::AddLogEntry`; new tags `Unit.Order.Meet` / `Unit.State.Meeting`; RMB on an unselected nomad = meet order (not built yet) · affects HUD fixes 1

## Rules from user (apply to all briefs)
Commit flow (user, 2026-12-20): wait for answers → make tweaks → user approves in a playtest → THEN commit. Never commit before that playtest OK.
Tuning doc: every feature note keeps a "Where to tune" table; Producer compiles `Notes/tuning-values.md` before each commit.
Questions and approvals go through the Producer. Put the plan in the feature note; end each report with the exact question.
Question round before each brief. Tie-break: "If unsure, pick the simpler option and note it." Working proof then STOP
(no polish). Fewest changes, digestible for a human. Numbers are placeholders to tune. Never use extra usage.

## Usage
2026-12-20 ~16:00 UTC: 5-hour 40 %, weekly 9 % (resets 2026-12-27 03:00 UTC). Extra usage limit £0.
