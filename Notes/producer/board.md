# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-23 15:25 UTC.

**Who does what:** the Agent Manager oversees all agents and, with the user, writes and runs the processes. The Producer
manages the project's task work: scheduling, this board, Editor slot, builds, commits, playtest feedback. The Codex
Advisor covers art and tech art (`roles.md`). Current thread ids: `Notes/agents/roster.md`.

## State
- **MS1 is closed** and merged into `main` (2026-12-23, not pushed). Autonomous and batch mode OFF, stall check OFF.
- **MS2 is a draft**, `Notes/milestones/M2-second-milestone.md`: the list is final (user, 2026-12-23). No work and no branch yet.
- **Build 9** is the current build (2026-12-23 06:00 UTC, snapshot `refs/ms1/build9`): build 8 plus T12 fix round 2. All Musts passed.
- **Open playtests** (batch 3, weather panel) are `Notes/playtest-batch.html` and `Notes/weather-panel-check.html`. They cleared Your Actions (2026-12-22); that approved neither batch 3
  nor the weather panel.
- Batch 3 is built, script-checked and committed (`dc1645b`, tag `batch-3`). Playtest page: `Notes/playtest-batch.html`;
  the user's notes for it: `batch3-feedback-2026-12-22.md`; log: `away-log-2026-12-22.md`. Playtest feedback postponed.
- **Editor slot:** the lock file `locks/editor.lock` is the truth (rules: `locks.md`).
- **Builds and headless Editor:** allowed without asking, locks first; how many at once: `locks.md`. Ask before opening or closing the
  user's own Editor window (`CLAUDE.md`, Unreal Editor rules).

## Active claims
| Session | Owns | Status |
|---|---|---|
| Codex Advisor (MS2 lane C) | Files and assets per target: the claims table in the MS2 file. `Appearance/` only after lane A hands it over | Read its brief, waits for "go" |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, every `Notes/*-tests/` folder except `ms1-art-tests` | Wakes on messages only. How to ask for a test: top of `Notes/qa.md` |

No feature sessions are open. MS2 lanes A and B start fresh ones at "go"; their files are in the MS2 file, "Lanes".

## Next steps
0. **The user:** says "go" for MS2. Nothing starts before it.
1. **Go check done 2026-12-23 15:23 UTC, all ✅:** team fresh, usage OK, build OK, one headless test OK (random morphs, 13 passed + the 1 known skip). Windows updates aren't paused; restarts are possible 18:00 to 24:00 (told the user).
   At "go": commit the list below, create the branch, start the lanes, turn on the stall check, send Codex lane C. QA requests use `freshContext`.
   - Planning numbers from MS1: an Editor ran for 288 of 393 minutes.
   - A full regression with two Editors (`run_regression.sh all 2`) takes 9 min.
   - Next commit, at "go", before any MS2 work: everything changed in `CLAUDE.md`, `.claude/`, `.agents/` and `Notes/`, without lock files.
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
- Hidden traits: not before traits do something (user, 2026-12-23). Bars above nomads, ears and horns, wings, four-legged test: MS2 T18 to T21.
- Later: floating icons for nomad actions (user, 2026-12-23).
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
