# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-22 23:59 UTC.

**Who does what:** the Agent Manager oversees all agents and, with the user, writes and runs the processes. The Producer
manages the project's task work: scheduling, this board, Editor slot, builds, commits, playtest feedback. The Codex
Advisor covers art and tech art (`roles.md`). Current thread ids: `Notes/agents/roster.md`.

## State
- **MS1 is running** since 2026-12-22 23:58 UTC, on branch `milestone/M1-first-milestone`. The user is away: autonomous and batch mode ON.
  Everything about the run: `Notes/milestones/M1-first-milestone.md`. Stall check ON (every 15 min, Codex).
- **Build 2** when QA is done with build 1 and T4 is written; T10 and T11 are in it.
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
| behaviour-3 (lane A) | `Appearance/NomadBipedRig.*`, `Appearance/NomadBipedAppearanceComponent.*`, `Survival/`, `AI/`, `Status/`, `Log/`, `RTS/NomadsUnit.*`, `RTS/NomadsRTSController.*`, `RTS/NomadsGameMode.*`, `ST_Nomad`, `Notes/nomad-behaviour.md` | T3 with QA. Now T4 (build 2), then T5, T6, from `Notes/ms1-behaviour-plan.md` |
| hud-world-1 (lane B) | `UI/`, `SidePanel/`, `Environment/`, `Content/Nomads/UI/`, `Notes/hud-world.md` | T2, light question, T9, dead nomads leave the list. T10 and T11 written, not built |
| discovery-1 (lane B) | New `Discovery/`, `Memory/`, `Content/Nomads/Discovery/`, `Notes/discovery-memory.md` | T18, T19. Lists the lines it needs in others' files in its note |
| Codex Advisor (lane C) | New clips in `Biped/Animations/` · `BP_Campfire_*`, `Environment/Campfire` · `BP_Water`, `Environment/Resources/Water` · `BP_Rock_*` · LookDev terrain materials, `Nomads/Terrain` | T8, T7 imported, T7 with QA. T14 offline now; `Lvl_Gym` when it asks for T16/T17 |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, every `Notes/*-tests/` folder (weather panel's included) | Wakes on messages only. How to ask for a test: top of `Notes/qa.md` |

Idle until the MS1 review, no claims: weather-panel-1, behaviour-2, interact-2, hud-morph-2. Fix rounds start in new sessions.

## Next steps
0. **Open right now (2026-12-23 00:15 UTC):**
   - QA's queue: port of the batch 3 script (reports to the Producer), then T3 (behaviour-3), T2 + light + T9 (hud-world-1), T7 (Codex). Each requester gets
     the report. QA's last job was asked by thread `mcp:launch:ea085a26…` (the Producer before): its report may land there.
   - QA passed → commit that target from `refs/ms1/build1` (see the Timeline). T7: the two clips + `BP_NomadsUnit.uasset`.
   - Build 2 = T4 (behaviour-3) + T10, T11 (hud-world-1, written) + discovery-1 if ready: `bash Notes/producer/build.sh "<purpose>" "<thread id>"`.
     Not while QA is still testing build 1. After it: behaviour-3 runs its ST_Nomad script; both ask QA; Codex checks the T8 pose.
   - discovery-1 lists lines for `RTS/` and `UI/` files in its note: hand them to the owners before a build.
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
Format: date · what changed · who it affects. None: batch 3's are built, passed on and in the feature notes.

## The user's rules for every brief
- Order: answers → tweaks → the user approves in a playtest → then commit.
- Question round before a brief, unless the request is already clear. If unsure, pick the simpler option and note it.
- Working proof, then stop. Fewest changes. Numbers are placeholders to tune. Never use extra usage.
- Every feature note keeps a "Where to tune" table; the Producer refreshes `Notes/tuning-values.md` before a feature commit.
- Full package builds only when the user asks.
