# Producer board

Current state only. Keep under ~60 lines: history goes to `Notes/producer/log-*.md` (not read routinely).
Every session: read before editing, only edit files you own. Last updated: 2026-12-20 (Producer handoff, end of session 2).

**Roles (user, 2026-12-21): Claude Producer = lead, ChatGPT Producer = advisor (art/tech-art only). Rules: `Notes/producer/roles.md`. Only the Claude Producer edits this board.**

**Routing 2026-12-21 (late):** Claude Producer thread = `mcp:77468e49-8359-4338-9150-363deb69be00`. Advisor is now the fresh **Codex Advisor** (`mcp:a11d4ecf-064d-4683-accc-7ad661cfa7c0`, started by lead after handoff); old ChatGPT Producer `d2e52b3b-…` is retired, don't message it. Editor slot: FREE (look-dev-1 retest done). Outline width RESOLVED (user: "The 5cm outline is much better."); cheats eye-check + commits pending.

**Advisor launch rights (reported by Codex Advisor, 2026-12-21; CONFIRMED by user, scope in roles.md "Advisor autonomy"):** Advisors may start top-level Codex threads for specialist planning/research/art (GPT-6.2 Sol default; GPT-6.3 Astra for art asset creation). Details in `roles.md`.

**Editor slot 2026-12-21 (latest): FREE.** Dog Head re-imported (saved, uncommitted: `SK_Biped_Dog_Head`, `Notes/biped.md`); awaiting user eye-check. look-dev-2 (`mcp:1510b709-a70d-43d1-8d27-2b35401c3076`, Sonnet/med) started from `Notes/art-look-dev-implementation.md`: CP1 outline, CP2 Gym preset; must ask me for the slot before Editor use. cheats-fixes-2 done (committed).

**EDITOR QUEUE (2026-12-21, late):** holder rock-proof-1 (`mcp:98a1dafc-708a-42c7-843e-c344d9f23cfd`, temp rock swap in Lvl_Gym, unsaved) → look-dev-2 (`mcp:1510b709-…`, outline review captures for the Advisor, PIE only) → terrain-proof-1 (`mcp:9b7d0c54-0348-4e5a-807b-6f1250501b9d`, temp terrain transition proof, Lvl_Gym unsaved). Unbuilt code: none (full build done). Uncommitted: outline code/meshes/material, Gym look preset, notes.

**AWAY MODE ON (2026-12-21, user verbatim): "I'm away from pc right now. You can save what's there and continue with remaining tasks, I'll playtest everything together when I'm back."** Autonomous mode (Unreal) per CLAUDE.md. Plan: (1) rock-proof-1 saves Lvl_Gym with the rock swap + rebuilt navmesh → Producer commits all as a safe point; (2) terrain-proof-1 runs its temp proof, rolls back, saves nothing; (3) look-dev-2 closes Editor (discard), full build, relaunch, band prototype tests; commit its work; (4) end: one combined playtest checklist for the user. Assumptions/decisions logged below.
Away log: rock saved+committed (852e5b3); terrain proof done/rolled back, lip accent not needed, proof assets KEPT in /Game/Nomads/Terrain/Proof/ (A3: keep, they're small; user may delete); look-dev-2 now building the outline band (slot holder).
Away assumptions: A1 "save what's there" = save Lvl_Gym incl. rock swap (Res_Rock_2 uses SM_Rock_Medium) + rebuilt navmesh; commits make it undoable. A2 terrain proof is NOT saved (temporary by plan).

**cheats-fixes-2** (`mcp:31e9ad74-e75b-42e4-b969-a496d7222659`, Sonnet/med, started 2026-12-21): 4 user fixes to cheat buttons/panel text. Owns `UI/NomadsHudWidget.*`, `Status/NomadsStatusComponent.*`, `Notes/cheats-fixes.md`; holds Editor slot while compiling. cheats-fixes-1 retired.

**Handoff 2026-12-21: current threads, queue and Up next are in `Notes/producer/handoff-2026-12-21.md` (read it first).**

## Editor slot
- **UPDATE 2026-12-21: FREE.** biped-code-1 done with `NomadsUnit.*` + Editor (Editor open, `Lvl_Gym` unsaved). Next holder: cheats-fixes-1 after user approval. Older text below is history.
- **Held by (old):** biped-code-1 (art arrived 2026-12-21; checkpoint 1 rebuilt + script-verified (phase fix OK; numbers only, nothing seen by eye). Checkpoint 1 PASSED by eye. All 21 parts imported, 21/21 rows, proof config restored; script checks pass (numbers only). Playtest feedback relayed. Fix round: materials fixed (screenshot-checked), preview code written (not compiled). Waiting: user closes Editor (don't save `Lvl_Gym`) for one rebuild. 50-unit smoke test unanswered. cheats-fixes-1: plan written (`Notes/cheats-fixes.md`), waiting on user approval + biped-code-1 releasing `NomadsUnit.*`/Editor (no source edits yet). Temp config `DA_NomadGeneticsCatTest` in `BP_NomadsUnit` until join approved). Editor open on `Lvl_Gym`, latest full build. User closes it before full rebuilds.
- **Plan (2026-12-21):** biped-code-1 (Tools/ preview fix + camera + reset button; Dog colour = asset only) and cheats-fixes-1 (UI/, Status/, `NomadsUnit.*`; Freeze status = ALL bars incl. stamina, user-approved) both WRITE code now, neither compiles. Then ONE shared rebuild (biped-code-1 runs it, user closes Editor), then cheats-fixes-1 gets the Editor for its checks.
- **NOW (2026-12-21):** Editor slot → biped-code-1 (50-unit smoke test); look-dev-1 DONE (capture in `Saved/NomadsLook/20261221_181118_193567_standard/`, `M_NomadInk` created; user reviewing). cheats-fixes-1 DONE (scripted PIE passed; waits for user eye-check, then commit). **Editor queue (user order): look-dev-1 live capture → biped-code-1 50-unit smoke test → ChatGPT read-only PIE screenshots.** look-dev-1 (Sonnet/med) started: phase 1 offline review only; owns `Content/Python/NomadsLook/`, `Content/Nomads/LookDev/`, `Notes/look-dev.md`, `Notes/visual-pass.md`.
- **Queue:** Claude Producer confirmed slot busy despite FREE above. ChatGPT technical art follows rebuild and both Claude checks. Temporary PIE only, no saving Lvl_Gym.

## Sessions
ChatGPT technical art owns `nomads_v1/Content/Python/NomadsLook/`, `/Game/Nomads/LookDev/` and `Notes/visual-pass.md` for reversible visual prototype. No C++ or map edits.
ChatGPT Producer owns `Notes/visual-review.html` for comparing captures.

| Session | Feature | Owns | Status | Needs you? |
|---|---|---|---|---|
| biped-code-1 ([thread](t3-thread://v2/754b6b49-7cff-444b-973a-3ed86cd33d1e/mcp:0a9563c5-d56c-4a20-a71b-a2e4c8385758)) | Biped steps 2+3 code (Sonnet/med, top-level) | `Genetics/`, `Tools/`, `Content/Nomads/Tools/`, `DA_NomadGenetics`, `RTS/NomadsGameMode.*`, `RTS/NomadsUnit.*`, `BP_NomadsUnit`, `Lvl_Gym`, new `Appearance/` | Built OK, PIE script-checked (12 units, Manny torso, cylinder hidden, move/turn OK). STOPPED at checkpoint 1: needs ART. Open: `Lvl_Gym` navmesh was stale (RebuildNavigation fixed, level not saved) | Yes: eye-check tool + PIE; send art |
| [Modular nomad body parts](t3-thread://v2/754b6b49-7cff-444b-973a-3ed86cd33d1e/8bd66738-c1d5-4219-b347-4b9be7e5a993) | Technical art | `F:\3D Modelling\Projects\Nomads\Biped`, `Notes/biped-art-handoff.md` | 21 meshes, shared rig, stand/walk delivered. Blender round trip passed. Cat/Dog import underway in Unreal. | Awaiting animation checks including Rabbit toes |
| [Stylised creature art direction](t3-thread://v2/754b6b49-7cff-444b-973a-3ed86cd33d1e/118d0ac5-4fe7-471e-a7bf-421175e8eb28) | Art direction | Visual research, no asset claims | Exploring crisp silhouettes in a soft natural world. ChatGPT Producer maintains [art direction notes](../art-direction.md). | No decision needed yet |

2026-12-21 — [Adapt producer skill for ChatGPT](t3-thread://v2/754b6b49-7cff-444b-973a-3ed86cd33d1e/d2e52b3b-b82f-4c4e-b5f4-c294ada50b82) is ChatGPT Producer for art and technical art. Both reported here. Claude Producer retains Claude sessions including Unreal integration. Coordinate shared changes via this board.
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
- Art direction (2026-12-21) — Keep Niche’s cartoon shapes and pattern clarity. Seek a timeless finish. Plan for human-authored replacements for AI placeholders and artist-led shader development across characters and environments.
- `.claude/settings.json` has an uncommitted fix (made outside the Producer): its two `permissions` blocks are merged into one
  valid block. Left uncommitted for the user to review.
- Tuning doc gaps: `CarryCapacity` / `GatherSecondsPerUnit` have no Details category noted; cheat panel position and effect
  bar colours are code-only (could become UPROPERTYs at the next header batch).
- Terms: body parts are **Default parts / Extra parts**; slots inside a part are **default / extra slots**.

## Playtest batch (for the user's return; all committed up to 442df41, Editor open on Lvl_Gym, nothing unsaved)
1. Outline band (now default ON): width at gameplay zoom (`MI_NomadBand` WidthPx), no face rings/gaps, walk behind walls/rocks (depth reject not verified), touching nomads (`nomads.OutlineBandShared 0` = per-unit), crowd frame time. Revert: `nomads.OutlineBand=0` in DefaultEngine.ini = old hull.
2. Rock: `Res_Rock_2` (new mesh) vs `Res_Rock_4` (original): shape, colour, grounding, click/gather. Revert: re-point to Sphere + MI_Gym_Rock (`Notes/rock-proof.md`).
3. Terrain proof (optional): `apply('B')` per `Notes/terrain-proof.md`; ramp click/gather test; `restore()`.
4. Gym look preset (colours, sun/fill, LOOK_Grade): still provisional; also dog ears + cheats OK'd earlier.

## Shared changes (unrelayed)
2026-12-21 · cheats-fixes-1: `ANomadsUnit::AddStamina` has new default param `bIgnoreFreeze`; new `SetHeldStill/IsHeldStill` (unit), `SetFrozen/IsFrozen` (Status component); labels cheat defaults OFF · affects behaviour/HUD sessions (none active)
2026-12-21 · biped-code-1: `BagSummary` helper in `NomadsUnit.cpp` renamed `UnitBagSummary` (unity-build clash with `AI/NomadsUnitStateTreeNodes.cpp`); `ANomadsUnit` has new `Appearance` component (hides cylinder/nose); `BP_NomadsUnit` uses `DA_NomadGeneticsProof` + `DA_NomadBipedLookup` · affects behaviour/HUD sessions

## Rules from user (apply to all briefs)
Commit flow: wait for answers → make tweaks → user approves in a playtest → THEN commit. Never offer a commit before that.
Tuning doc: every feature note keeps a "Where to tune" table; Producer compiles `Notes/tuning-values.md` before each commit.
Questions and approvals go through the Producer. Put the plan in the feature note; end each report with the exact question.
The user closes the Editor before full rebuilds (a Save dialog stalls automated closes).
Question round before each brief. Tie-break: "If unsure, pick the simpler option and note it." Working proof then STOP
(no polish). Fewest changes, digestible for a human. Numbers are placeholders to tune. Never use extra usage.

## Usage
2026-12-20 ~16:00 UTC: 5-hour 40 %, weekly 9 % (resets 2026-12-27 03:00 UTC). Extra usage limit £0.
