# Producer board

Current state only. Keep under ~60 lines: history goes to `Notes/producer/log-*.md` (not read routinely).
Every session: read before editing, only edit files you own. Last updated: 2026-12-20 (Producer handoff, end of session 2).

**USER BACK + PLAYTESTING batch 3 (auto mode OFF, heartbeat paused, away.flag removed; no Editor/builds until the user says; no full package builds unless asked).**

**AGENT MANAGER (user, 2026-12-22): oversees all other agents and, with the user, writes and runs the project's processes; skill `agent-manager`. The lead Producer manages the actual project task work only: task scheduling, board, Editor slot, builds, commits, playtest feedback. Current thread ids for every agent: `Notes/agents/roster.md` (use it instead of ids written below).**

**Roles (user, 2026-12-21): Claude Producer = lead, ChatGPT Producer = advisor (art/tech-art only). Rules: `Notes/producer/roles.md`. Only the Claude Producer edits this board.**

**ROUTING 2026-12-22 (refresh 2, ~14:30Z): lead Claude Producer thread = `mcp:73fc9cd4-f607-4cad-8894-ae264605eaa0`** ("Lead Producer | Claude 2"; old `mcp:60ed29ae-…` and `mcp:77468e49-…` retired). behaviour-2, interact-2, hud-morph-2, Build Manager, Codex Advisor re-pointed; heartbeat re-bound; Advisor asked to re-point its 3 Codex workers (sit anim, time/weather, Gym vegetation). Handoff: `handoff-2026-12-22b.md`.
**2026-12-22:** Full build OK + committed (a2281c4, f597c8e incl. MaterialTest, kept: terrain runbook uses M_MT_Ground). F12 cheat toggle VERIFIED by user in PIE. Gen Tool tests PASS. Editor slot: Codex terrain proof. Next: package proof (Editor closed). Heartbeat task hourly.
**USER BACK 2026-12-22 (~12:00Z): auto mode OFF; user PLAYTESTING batch-2 now (Editor/exe theirs: no Editor/builds until they say). Heartbeat PAUSED. Standing rule (memory away-mode-preferences): when away, implement through; assume + log. DECISIONS (verbatim in Advisor message): night = properly dark, only lit near light sources; ears+horns combined sets, Bare selectable, winged rig future-flight-ready, DROP extra limb length, no inheritance rules (prove random combos of existing parts); quadruped A Compact first. Process fixes approved: Game-target compile check (Build Manager, disk), firewall allow rule (prepared, run after playtest), fresh Producer thread (after playtest feedback is routed). REMINDER RULE (user): send the Remote Control reminder only when the user says they are leaving, not before.
**BATCH 3 (2026-12-22 ~14:30Z, USER AWAY, away.flag ON, heartbeat ON): feedback = `batch3-feedback-2026-12-22.md`. Claude code sessions (disk only, UNBUILT; report to Producer): behaviour-2 `mcp:b210d076-93cc-4c3c-92ff-e2c911c51b41` (Opus; items 5,4,2,7; owns NomadsUnit/AI/Survival/Status/Knowledge), interact-2 `mcp:56434705-dfa9-42e0-a291-3a6f9dd241f9` (Sonnet; item 14 hover/select/RMB, grass 2x, RMB stockpile; owns Resources/, controller, HUD draw), hud-morph-2 `mcp:9808da13-6496-4e9d-aa65-715715338c3b` (Sonnet; items 9,11,12; owns UI/, Genetics/, Appearance/, GameMode). Codex Advisor `mcp:76945eb0-…` told: sit anim (3), time/weather FULL (19), grass 2x look + level population (14/16), then ears/horns + quadruped briefs. Build Manager `mcp:850b541e-…`: builds go to `F:\UnrealProjects\NomadsBuilds`; waits for my 'build now'. PLAN: all 3 report code-ready → ONE full build + Game-target check + smoke → Editor slot one at a time (PIE script verify) → Codex Editor steps (sit anim, level population, time/weather) → package build → commit safe points (Producer, never push) → batch-3 playtest HTML + return report (token cost = T3 % of allowance).
**AWAY PLAN 2026-12-22 (~10 h; user leaving after this; Autonomous mode (Unreal) per CLAUDE.md, batch mode):** (1) Gym specialist `mcp:e0e6cd20-…` PIE checks (holds lock) → (2) gentool-editor-module-1 `mcp:a2182e93-…` code ready → (3) Editor close, ONE rebuild + smoke, package proof re-run (Build Manager) → (4) timeweather-proof-1 `mcp:e03c5023-…` PIE proof → (5) commit safe points, tag batch-2, playtest HTML ready. Heartbeat hourly. Limit hit → resume after 5 h. Dialogs: resolve safest + log below. **USER LEFT ~01:05Z; AWAY MODE ON.** Away log + return-report spec (work/time/tokens/issues/assumptions in the HTML) = `Notes/producer/away-log-2026-12-22.md`. Sessions: report issues/assumptions to the Producer; log every dialog there.
**PACKAGE PROOF 2026-12-22: FAILED** (UHT: `Tools/NomadGenToolWidget.h` UEditorUtilityWidget not in Game target; Editor build hid it). Fix = Codex, Option A Editor-only module (`Notes/build-manager.md`), requested via Advisor. Then re-run `Tools/Build/Make-Build.ps1` (Editor closed). Editor PID 18812 open; slot → tree/grass specialist.
**ADVISOR REFRESH 2026-12-22 (per outgoing Advisor, "designer requested"): active Codex Advisor = `mcp:76945eb0-1edd-4ac1-8393-68e7aca971a5`** (old `mcp:a11d4ecf-…` outgoing, settling). Tree/grass specialist `mcp:e0e6cd20-c65a-4247-a11c-f26f73e2d253` = FIRST Editor slot after the package proof (runbook `Notes/art-env-followthrough-runbook.md`; Codex terrain proof DONE, no rollout).
**Routing 2026-12-21 (late, OLD):** Claude Producer thread = `mcp:77468e49-8359-4338-9150-363deb69be00`. Advisor is now the fresh **Codex Advisor** (`mcp:a11d4ecf-064d-4683-accc-7ad661cfa7c0`, started by lead after handoff); old ChatGPT Producer `d2e52b3b-…` is retired, don't message it. Editor slot: FREE (look-dev-1 retest done). Outline width RESOLVED (user: "The 5cm outline is much better."); cheats eye-check + commits pending.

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

## BATCH 2 (started 2026-12-21; spec `Notes/batch2-spec.md`; all Claude Opus 5.5 / max (user: no Fable credits), batch mode)
Order: (1) three sessions plan + write code on disk in parallel → (2) each reports "code ready, UNBUILT" → (3) Producer runs ONE full build + smoke check (Editor closed) → (4) sessions verify by PIE script, Editor slot one at a time (ST_Nomad/widget edits) → (5) Producer commits, tags batch-2, publishes `Notes/playtest-batch.html`.
- behaviour-1 `mcp:89a21e78-6733-4ad4-81a7-1664b4dfc374`: Gathering/haul, stamina/rest, survival. Owns `RTS/NomadsUnit.*`, `AI/`, `Survival/`, `Status/`, `ST_Nomad`, `BP_NomadsUnit`.
- knowledge-1 `mcp:ec68d6de-0b01-4ec6-a700-181c8d9b930a`: knowledge rates/watching/shared boost. Owns `Knowledge/`. Hook requests go via Producer to behaviour-1.
- portrait-1 `mcp:6803a1c2-c4d5-468c-8572-e840603e776d`: live 3D portrait. Owns `UI/`, `SidePanel/`, `Content/Nomads/UI/`, `Notes/portrait.md`.
- User answers: haul floor 25% speed; watchers = idle/wandering only; resume queued order at 25%; consume uses 1 unit; shared boost flat x1.1; portrait = live 3D of first selected. Assumption: existing exp sources unchanged (user ticked only "Status effects (as today)").
- Art batch (Advisor brief `Notes/art-environment-morph-batch.md`): env-preflight-1 done (`Notes/env-preflight.md`); env-import-1 `mcp:ee1dc1f6-0706-4dfd-a202-27322cdeecc8` (Editor holder: imports 11 FBXs, ENVDISPLAY_ copies + live grass 3/6 test cluster, framing helper); material-test-1 `mcp:d7ebf29a-4f7a-46aa-9d0a-384d98c22cf2` (prep; waits for slot; returns manifest for the Advisor's HTML).
- EDITOR ORDER: env-import-1 → Producer's ONE batch-2 full build (Editor closed; needs behaviour-1 + portrait-1 "UNBUILT" reports; knowledge-1 ready) → sessions' PIE verifies (one at a time) → material-test-1.
- Models: Opus only (no Fable credits).
- Build Manager (2026-12-22): skill `.claude/skills/build-manager/SKILL.md` + thread `mcp:850b541e-6ad7-4ad2-8444-4aff4c187d31` (Sonnet/med). Goal 1: packaging research + first proof, note `Notes/build-manager.md`. Asks me before closing the Editor. Open for the user: how the debug/cheat toggle works in a packaged build (options come in its note).
- morph-pilot-1 (started 2026-12-21, Opus max; `Notes/art-morph-implementation.md`, note `Notes/morph-pilot.md`; user-requested, designer via Advisor): morph VISUAL PILOT first. Editor queue now: knowledge-1 → portrait-1 → env-import-1 (basin) → material-test-1 → morph-pilot-1.
- QUEUED (plan only, not started; DEPENDENT: waits until the morph pilot is implemented AND verified; report pilot verification to the Advisor first): Gen Tool morph plan `Notes/art-morph-gen-tool-plan.md` (Randomise All, separate deterministic morph stream, Save to asset, Reset to saved + regression tests). Start only once the user briefs it / the visual pilot is approved.
- 2026-12-21 env-import-1 DONE + committed; Editor slot FREE (OK to close for the batch-2 build). Shared: new `Content/Python/NomadsLook/env_import.py` + `framing.py`. Open: Basin UCX collision re-export (Advisor); tree footprint from trunk → asked behaviour-1 (`Resources/`).
## STATUS 2026-12-21 (before batch 2): batch-1 (tag, 393b6e3) PLAYTESTED OK by user. All work committed; no active sessions except the Codex Advisor; Editor slot free (Editor open, nothing unsaved). Waiting for the user's batch briefs. look-dev-2, terrain-impl-1 settled.
## Playtest batch 1 (done, OK) (for the user's return; all committed up to 442df41, Editor open on Lvl_Gym, nothing unsaved)
1. Outline band (now default ON): width at gameplay zoom (`MI_NomadBand` WidthPx), no face rings/gaps, walk behind walls/rocks (depth reject not verified), touching nomads (`nomads.OutlineBandShared 0` = per-unit), crowd frame time. Revert: `nomads.OutlineBand=0` in DefaultEngine.ini = old hull.
2. Rock: `Res_Rock_2` (new mesh) vs `Res_Rock_4` (original): shape, colour, grounding, click/gather. Revert: re-point to Sphere + MI_Gym_Rock (`Notes/rock-proof.md`).
3. Terrain proof (optional): `apply('B')` per `Notes/terrain-proof.md`; ramp click/gather test; `restore()`.
4. Gym look preset (colours, sun/fill, LOOK_Grade): still provisional; also dog ears + cheats OK'd earlier.

## Shared changes (unrelayed)
2026-12-22 · hud-morph-2 (UNBUILT): new `NomadMorph::Roll` + component `RandomiseMorph/Seeded` + GameMode props `bRandomMorphsOnStart`/`MorphSeed`; time panel spin bar replaced by arrows bar (SpinBox props removed) · affects Gen Tool (`NomadGenSession::RollMorph` has its own copy, untouched); behaviour none. 2026-12-22 · behaviour-2 (UNBUILT): new `ANomadsUnit::OrderDeliverToStockpile(AActor*)` + tag `Unit.Order.Deliver`; TiredFraction 0.30→0.25, ResumeOrderFraction 0.25→0.5; Watching state `Unit.State.Watching`; `FNomadsPanelLine.Color` (widget must honour) · affects interact-2 (RMB stockpile), hud-morph-2 (widget colour + sit anim hook in `FNomadBipedRig::UpdateMotion`; relayed). 2026-12-22 · interact-2 (UNBUILT): new `NomadsHighlight.*`, `ANomadsEnvProp` (campfire, `IsLightSource`), `ANomadsResource/Patch` new UPROPERTYs (DisplayMesh…), controller selection clears on env select, grass 2x in `env_import.py`; Editor scripts `setup_highlight.py` + `env_live.py` untested · affects timeweather (campfire lights), vegetation worker (grass 2x), Build Manager. **BATCH-3 DONE 15:27Z: committed dc1645b, package OK, playtest page ready (Notes/playtest-batch.html), no queued work. Earlier: BUILD GREEN 14:55Z (Editor PID 20364). Editor order: behaviour-2 → interact-2 → hud-morph-2 → sit anim → timeweather → vegetation (Lvl_Gym save) → rebuild (timeweather .cpp IsLightSource) + package. Build Manager fixed NomadsGameMode.cpp:40 Sort lambda.** Batch-3 code status: ALL READY (behaviour-2, interact-2, hud-morph-2, timeweather) (owns `Source/nomads_v1/Environment/NomadsTimeWeather.*`, `Notes/art-global-time-weather-plan.md`); behaviour-2, interact-2 pending.
2026-12-22 ? Gen Tool (UNBUILT): `NomadGenToolWidget` moved to `nomads_v1Editor` with a class redirect for the existing utility widget ? affects Build Manager and Gen Tool users.
2026-12-21 · cheats-fixes-1: `ANomadsUnit::AddStamina` has new default param `bIgnoreFreeze`; new `SetHeldStill/IsHeldStill` (unit), `SetFrozen/IsFrozen` (Status component); labels cheat defaults OFF · affects behaviour/HUD sessions (none active)
2026-12-21 · biped-code-1: `BagSummary` helper in `NomadsUnit.cpp` renamed `UnitBagSummary` (unity-build clash with `AI/NomadsUnitStateTreeNodes.cpp`); `ANomadsUnit` has new `Appearance` component (hides cylinder/nose); `BP_NomadsUnit` uses `DA_NomadGeneticsProof` + `DA_NomadBipedLookup` · affects behaviour/HUD sessions
2026-12-21 · morph-pilot-1 (UNBUILT): `FNomadBipedRig::Apply` has new defaulted 3rd param (morph record; existing calls unchanged = Original look); rig keeps walk phase when the torso mesh swaps mid-walk; `UNomadBipedLookup` gains `MorphLibrary` (set in the Editor step); new cvars `nomads.Morph`, `nomads.Morph.Debug`, command `nomads.Morph.Set` · affects Gen Tool (`Tools/`), portrait-1 (`UI/NomadsPortraitStudio`)

## Rules from user (apply to all briefs)
Commit flow: wait for answers → make tweaks → user approves in a playtest → THEN commit. Never offer a commit before that.
Tuning doc: every feature note keeps a "Where to tune" table; Producer compiles `Notes/tuning-values.md` before each commit.
Questions and approvals go through the Producer. Put the plan in the feature note; end each report with the exact question.
The user closes the Editor before full rebuilds (a Save dialog stalls automated closes).
Question round before each brief. Tie-break: "If unsure, pick the simpler option and note it." Working proof then STOP
(no polish). Fewest changes, digestible for a human. Numbers are placeholders to tune. Never use extra usage.

## Usage
2026-12-20 ~16:00 UTC: 5-hour 40 %, weekly 9 % (resets 2026-12-27 03:00 UTC). Extra usage limit £0.


## Locks (2026-12-22)
Protocol: `Notes/producer/locks.md`. Editor slot truth = `Notes/producer/locks/editor.lock` (morph-pilot-1 holds now). Codex owns `Tools/` + `Genetics/` + `Content/Nomads/Tools/` for the Gen Tool morph work (code on disk only; builds/Editor via Producer).
