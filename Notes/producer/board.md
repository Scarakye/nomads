# Producer board

Current state only. Keep under ~60 lines: history goes to `Notes/producer/log-*.md` (not read routinely).
Every session: read before editing, only edit files you own. Last updated: 2026-12-20 (Producer handoff, end of session 2).

## Editor slot
- **Held by:** nobody. Editor open on `Lvl_Gym`, latest full build (all committed work). `DA_NomadGenetics` re-saved with new names.
- **Queue:** —

## Sessions
| Session | Feature | Owns | Status | Needs you? |
|---|---|---|---|---|
| — | | | | |
All feature sessions archived 2026-12-20. Everything is committed up to `cfb3a52`.

## Claims to hand out with the next sessions (last owners)
- **HUD:** `UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode`
- **Behaviour:** `Survival/`, `AI/`, `Resources/`, `Log/`, `Status/`, `RTS/NomadsRTSController.*`, `ST_Nomad`;
  hot: `RTS/NomadsUnit.*`, `nomads_v1.Build.cs`, `Lvl_Gym`, `BP_NomadsUnit`
- **Gen tool / genetics:** `Tools/`, `Genetics/`, `Content/Nomads/Tools/`, `DA_NomadGenetics`, `Config/DefaultEngine.ini` ([CoreRedirects] only)
- Unclaimed: `Knowledge/`.

## Feature notes (read first for related work)
`hud-features.md` · `nomad-behaviour.md` · `nomad-gen-tool.md` · `nomad-genetics.md` · `nomad-survival.md` ·
`nomad-status.md` · `nomad-knowledge.md` · `unit-state-system-plan.md` · `environment-plan.md` · `unreal-mcp-lessons.md` (Editor use)
**Tuning:** `Notes/tuning-values.md` (Producer refreshes it before each commit).

## Open items (not started)
- `.claude/settings.json` has an uncommitted fix (made outside the Producer): its two `permissions` blocks are merged into one
  valid block. Left uncommitted for the user to review.
- Tuning doc gaps: `CarryCapacity` / `GatherSecondsPerUnit` have no Details category noted; cheat panel position and effect
  bar colours are code-only (could become UPROPERTYs at the next header batch).
- Terms: body parts are **Default parts / Extra parts**; slots inside a part are **default / extra slots**.

## Playtest batch
— (last one passed 2026-12-20)

## Shared changes (unrelayed)
—

## Rules from user (apply to all briefs)
Commit flow: wait for answers → make tweaks → user approves in a playtest → THEN commit. Never offer a commit before that.
Tuning doc: every feature note keeps a "Where to tune" table; Producer compiles `Notes/tuning-values.md` before each commit.
Questions and approvals go through the Producer. Put the plan in the feature note; end each report with the exact question.
The user closes the Editor before full rebuilds (a Save dialog stalls automated closes).
Question round before each brief. Tie-break: "If unsure, pick the simpler option and note it." Working proof then STOP
(no polish). Fewest changes, digestible for a human. Numbers are placeholders to tune. Never use extra usage.

## Usage
2026-12-20 ~16:00 UTC: 5-hour 40 %, weekly 9 % (resets 2026-12-27 03:00 UTC). Extra usage limit £0.
