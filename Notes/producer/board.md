# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-23 00:12 UTC.

**Who does what:** the Agent Manager oversees all agents and, with the user, writes and runs the processes. The Producer
manages the project's task work: scheduling, this board, Editor slot, builds, commits, playtest feedback. The Codex
Advisor covers art and tech art (`roles.md`). Current thread ids: `Notes/agents/roster.md`.

## State
- **MS1 is running** since 2026-12-22 23:58 UTC, on branch `milestone/M1-first-milestone`. The user is away: autonomous and batch mode ON.
  Everything about the run: `Notes/milestones/M1-first-milestone.md`. Stall check ON (every 15 min, Codex).
- **Build 5** is the current build (2026-12-23 00:51 UTC): all code targets, T6 with the new boredom rule.
- **Playtesting is postponed by the user** until MS1's review. They cleared Your Actions (2026-12-22); that approved neither batch 3
  nor the weather panel.
- Batch 3 is built, script-checked and committed (`dc1645b`, tag `batch-3`). Playtest page: `Notes/playtest-batch.html`;
  the user's notes for it: `batch3-feedback-2026-12-22.md`; log: `away-log-2026-12-22.md`. Playtest feedback postponed.
- **Editor slot:** the lock file `locks/editor.lock` is the truth (rules: `locks.md`). Now free.
- **Builds and headless Editor:** allowed without asking, one at a time, locks first. Ask before opening or closing the
  user's own Editor window (`CLAUDE.md`, Unreal Editor rules).

## Active claims
| Session | Owns | Status |
|---|---|---|
| behaviour-3 (lane A) | `Appearance/NomadBipedRig.*`, `Appearance/NomadBipedAppearanceComponent.*`, `Survival/`, `AI/`, `Status/`, `Log/`, `RTS/NomadsUnit.*`, `RTS/NomadsRTSController.*`, `RTS/NomadsGameMode.*`, `ST_Nomad`, `Notes/nomad-behaviour.md` | T3, T4, T5, T6, T12, T13 with QA. Plan: `Notes/ms1-behaviour-plan.md` |
| hud-world-1 (lane B) | `UI/`, `SidePanel/`, `Environment/`, `Content/Nomads/UI/`, `Notes/hud-world.md` | T2, light question, T9, dead nomads leave the list. all with QA |
| discovery-1 (lane B) | New `Discovery/`, `Memory/`, `Content/Nomads/Discovery/`, `Notes/discovery-memory.md` | T18, T19 in build 2. Waits for the Editor slot |
| Codex Advisor (lane C) | New clips in `Biped/Animations/` · `BP_Campfire_*`, `Environment/Campfire` · `BP_Water`, `Environment/Resources/Water` · `BP_Rock_*` · LookDev terrain materials, `Nomads/Terrain` | T8, T7 imported, T7 with QA. T14, T15 ready offline, T16 offline now; `Lvl_Gym` when it asks for T16/T17 |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, every `Notes/*-tests/` folder (weather panel's included) | Wakes on messages only. How to ask for a test: top of `Notes/qa.md` |

Idle until the MS1 review, no claims: weather-panel-1, behaviour-2, interact-2, hud-morph-2. Fix rounds start in new sessions.

## Next steps
0. **Open right now (2026-12-23 00:41 UTC):**
   - **Editor order:** QA on build 5: T5 (running), T13 + T12, T6, T14 -> build 6 -> QA: T4 again, "(bored)" ->
     discovery-1's fog material (`setup_fog.py`), then QA for T18, T19 -> Codex's Gym turn: T16 + T17 + hide `ENVDISPLAY_Water_Basin` (it covers the new water by 2 cm), then QA for T15-T17.
     I message Codex and discovery-1 when it is their turn. Codex can go earlier in a gap between two QA tests.
   - Gym turn: holder = T17 terrain specialist. It copies the map after T16 to `nomads_v1/Saved/MS1Rocks/Lvl_Gym_T16.umap`, so rocks and terrain get separate commits.
   - **Commits, in this order** (the later ones need the earlier code): T2, T14 flicker, T3, T7 + T8 clip, T9 are done. Then T4, T10 + T11 (passed), T18, T19 (`refs/ms1/build2`), T5, T14 radius (`refs/ms1/build3`), T12, T13 (`refs/ms1/build4`), T6 (`refs/ms1/build5`). T14 and T15 assets after their QA.
   - **Build 6** = T4 fix round 1 (behaviour-3 writes it: 2 bugs, slow rescue, starving tribe) + "(bored)" (written). Codex checks the T8 pose once T4 passed. Dead nomads leave the HUD: passed.
   - Between features: QA ports the other 4 "Needs porting" scripts; `verify_timescale.py` must follow the new time panel (T10).
1. MS1: see its Timeline and Lanes. If the weather panel needs fixes after the review: weather-panel-1's brief names an old Producer id.

## Areas (hand out as claims)
- **HUD:** `UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode`
- **Behaviour:** `Survival/`, `AI/`, `Resources/`, `Log/`, `Status/`, `Knowledge/`, `RTS/NomadsRTSController.*`, `ST_Nomad`
- **Gen Tool / genetics / looks:** `Tools/`, `Genetics/`, `Appearance/`, `Content/Nomads/Tools/`, `DA_NomadGenetics`,
  `Config/DefaultEngine.ini` ([CoreRedirects] only)
- **Environment:** `Environment/`, `Content/Python/NomadsEnv/`
- **Look-dev (Codex):** `Content/Python/NomadsLook/`, `/Game/Nomads/LookDev/`
- **Hot, one owner at a time:** `RTS/NomadsUnit.*`, `RTS/NomadsGameMode.*`, `nomads_v1.Build.cs`, `Lvl_Gym`, `BP_NomadsUnit`

## Planned, not started (only when the user briefs it)
- Decided by the user, not in MS1 (`Notes/design-briefs.md`): hidden traits · bars above nomads only when selected, hovered or urgent
  (later) · ears/horns as their own body part.
- Ears/horns and wings: `Notes/art-extra-bones-plan.md`. User's decisions: ears + horns are combined sets, Bare selectable,
  winged rig ready for future flight, extra limb length dropped, no inheritance rules (prove random combinations of
  existing parts).
- Quadruped: `Notes/art-quadruped-anatomy-plan.md`. User's decision: A · Compact first.

## Open items
- `CarryCapacity` and `GatherSecondsPerUnit` have no Details category in the tuning doc; cheat panel position and effect bar
  colours are code-only.
- Terms: body parts are **Default parts / Extra parts**; slots inside a part are **default / extra slots**.

## Shared changes (not yet passed on)
Format: date · what changed · who it affects. Batch 3's are built, passed on and in the feature notes.

## The user's rules for every brief
- Order: answers → tweaks → the user approves in a playtest → then commit.
- Question round before a brief, unless the request is already clear. If unsure, pick the simpler option and note it.
- Working proof, then stop. Fewest changes. Numbers are placeholders to tune. Never use extra usage.
- Every feature note keeps a "Where to tune" table; the Producer refreshes `Notes/tuning-values.md` before a feature commit.
- Full package builds only when the user asks.
