# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-23 06:34 UTC.

**Who does what:** the Agent Manager oversees all agents and, with the user, writes and runs the processes. The Producer
manages the project's task work: scheduling, this board, Editor slot, builds, commits, playtest feedback. The Codex
Advisor covers art and tech art (`roles.md`). Current thread ids: `Notes/agents/roster.md`.

## State
- **MS1 is closed** and merged into `main` (2026-12-23, not pushed). Autonomous and batch mode OFF, stall check OFF.
- **MS2 is a draft**, `Notes/milestones/M2-second-milestone.md`: the list is being agreed with the user. No work and no branch yet.
- **Build 9** is the current build (2026-12-23 06:00 UTC, snapshot `refs/ms1/build9`): build 8 plus T12 fix round 2. All Musts passed.
- **Open playtests** (batch 3, weather panel) are linked from the MS1 review page. They cleared Your Actions (2026-12-22); that approved neither batch 3
  nor the weather panel.
- Batch 3 is built, script-checked and committed (`dc1645b`, tag `batch-3`). Playtest page: `Notes/playtest-batch.html`;
  the user's notes for it: `batch3-feedback-2026-12-22.md`; log: `away-log-2026-12-22.md`. Playtest feedback postponed.
- **Editor slot:** the lock file `locks/editor.lock` is the truth (rules: `locks.md`).
- **Builds and headless Editor:** allowed without asking, one at a time, locks first. Ask before opening or closing the
  user's own Editor window (`CLAUDE.md`, Unreal Editor rules).

## Active claims
| Session | Owns | Status |
|---|---|---|
| behaviour-3 (lane A) | `Appearance/NomadBipedRig.*`, `Appearance/NomadBipedAppearanceComponent.*`, `Survival/`, `AI/`, `Status/`, `Log/`, `RTS/NomadsUnit.*`, `RTS/NomadsRTSController.*`, `RTS/NomadsGameMode.*`, `ST_Nomad`, `Notes/nomad-behaviour.md` | Finished: all its targets passed and are committed. Idle. One minor bug open (`Notes/qa.md`), for the fix round after the review |
| hud-world-1 (lane B) | `UI/`, `SidePanel/`, `Environment/`, `Content/Nomads/UI/`, `Notes/hud-world.md` | Finished: all its targets and tests passed. Idle; owns `Notes/ms1-art-tests/` and `Notes/ms1-discovery-tests/` |
| discovery-1 (lane B) | New `Discovery/`, `Memory/`, `Content/Nomads/Discovery/`, `Notes/discovery-memory.md` | Finished: T18, T19 passed and committed (`0378ebc`). Idle |
| Codex Advisor (lane C) | New clips in `Biped/Animations/` · `BP_Campfire_*`, `Environment/Campfire` · `BP_Water`, `Environment/Resources/Water` · `BP_Rock_*` · LookDev terrain materials, `Nomads/Terrain` | T8, T14 to T17 passed and are committed. Idle until a tester finds something |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, every `Notes/*-tests/` folder except `ms1-art-tests` | Wakes on messages only. How to ask for a test: top of `Notes/qa.md` |

Idle until the MS1 review, no claims: weather-panel-1, behaviour-2, interact-2, hud-morph-2. Fix rounds start in new sessions.

## Next steps
0. **The user:** agree on the MS2 list. No session starts before their "go".
1. Before "go": the Designer adds the rescue exception to the bible (MS2 T4). Then lanes and the go check. If the weather panel needs fixes: weather-panel-1's brief names an old Producer id.
2. Between features: QA ports the 2 "Needs porting" scripts left (knowledge rates, Gen Tool session).
   - After the fixes: each session updates its notes that are older than the code (`dash.py check`); send the Agent Manager the list of notes without a live session.
3. MS1 leftovers: move the lasting parts of `M1-first-milestone.md` into the feature notes, then delete it; delete `refs/ms1/*`.

## Areas (hand out as claims)
- **HUD:** `UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode`
- **Behaviour:** `Survival/`, `AI/`, `Resources/`, `Log/`, `Status/`, `Knowledge/`, `RTS/NomadsRTSController.*`, `ST_Nomad`
- **Gen Tool / genetics / looks:** `Tools/`, `Genetics/`, `Appearance/`, `Content/Nomads/Tools/`, `DA_NomadGenetics`,
  `Config/DefaultEngine.ini` ([CoreRedirects] only)
- **Environment:** `Environment/`, `Content/Python/NomadsEnv/`
- **Look-dev (Codex):** `Content/Python/NomadsLook/`, `/Game/Nomads/LookDev/`
- **Hot, one owner at a time:** `RTS/NomadsUnit.*`, `RTS/NomadsGameMode.*`, `nomads_v1.Build.cs`, `Lvl_Gym`, `BP_NomadsUnit`

## Planned, not started (only when the user briefs it)
- Hidden traits: open question in the MS2 draft. Bars above nomads, ears and horns, wings, four-legged test: MS2 T18 to T21.
- Their own milestone, planned first: nicer terrain materials, and a modular water system (MS2 draft, "Not in MS2").

## Open items
- `CarryCapacity` and `GatherSecondsPerUnit` have no Details category in the tuning doc; cheat panel position and effect bar
  colours are code-only.
- Terms: body parts are **Default parts / Extra parts**; slots inside a part are **default / extra slots**.

## Shared changes (not yet passed on)
Format: date · what changed · who it affects. Batch 3's are built, passed on and in the feature notes.
- none

## The user's rules for every brief
- Order: answers → tweaks → the user approves in a playtest → then commit.
- Question round before a brief, unless the request is already clear. If unsure, pick the simpler option and note it.
- Working proof, then stop. Fewest changes. Numbers are placeholders to tune. Never use extra usage.
- Every feature note keeps a "Where to tune" table; the Producer refreshes `Notes/tuning-values.md` before a feature commit.
- Full package builds only when the user asks.
