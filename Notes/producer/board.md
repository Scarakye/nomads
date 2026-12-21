# Producer board

Current state only. Keep under ~60 lines: history goes to `Notes/producer/log-*.md` (not read routinely).
Every session: read before editing, only edit files you own. Last updated: 2026-12-20 (Producer handoff, end of session 2).

## Editor slot
- **Held by:** nobody (biped-code-1 idle at checkpoint 1, waiting for art). Editor open on `Lvl_Gym`, latest full build. User closes it before full rebuilds.
- **Queue:** —

## Sessions
| Session | Feature | Owns | Status | Needs you? |
|---|---|---|---|---|
| biped-code-1 ([thread](t3-thread://v2/754b6b49-7cff-444b-973a-3ed86cd33d1e/mcp:0a9563c5-d56c-4a20-a71b-a2e4c8385758)) | Biped steps 2+3 code (Sonnet/med, top-level) | `Genetics/`, `Tools/`, `Content/Nomads/Tools/`, `DA_NomadGenetics`, `RTS/NomadsGameMode.*`, `RTS/NomadsUnit.*`, `BP_NomadsUnit`, `Lvl_Gym`, new `Appearance/` | Built OK, PIE script-checked (12 units, Manny torso, cylinder hidden, move/turn OK). STOPPED at checkpoint 1: needs ART. Open: `Lvl_Gym` navmesh was stale (RebuildNavigation fixed, level not saved) | Yes: eye-check tool + PIE; send art |
| biped-art (not started) | Skeleton, 21 pieces, walk cycle | art files, outside Unreal sources | Separate session by the user | Send art to Producer when ready |
All other feature sessions archived. Everything committed up to `cfb3a52`. Note: `Notes/biped.md` + `biped-implementation-plan.md` are new/uncommitted.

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
