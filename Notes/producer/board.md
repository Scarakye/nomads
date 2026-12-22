# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-22 20:56 UTC.

**Who does what:** the Agent Manager oversees all agents and, with the user, writes and runs the processes. The Producer
manages the project's task work: scheduling, this board, Editor slot, builds, commits, playtest feedback. The Codex
Advisor covers art and tech art (`roles.md`). Current thread ids: `Notes/agents/roster.md`.

## State
- The user is present: autonomous and batch mode OFF.
- **Milestones** are switched on (`milestones.md`). None yet: the user gives the first target list themselves; start no milestone
  work before that.
- **Playtesting is postponed by the user (2026-12-22)** while they sort out project management. Both items (batch 3 playtest,
  weather panel check `Notes/weather-panel-check.html`) are on the agent board under Your Actions. Don't chase them.
- Batch 3 is built, script-checked and committed (`dc1645b`, tag `batch-3`). Playtest page: `Notes/playtest-batch.html`;
  the user's notes for it: `batch3-feedback-2026-12-22.md`; log: `away-log-2026-12-22.md`. Playtest feedback postponed.
- **Editor slot:** the lock file `locks/editor.lock` is the truth (rules: `locks.md`). Now free.
- **Builds and headless Editor:** allowed without asking, one at a time, locks first. Ask before opening or closing the
  user's own Editor window (`CLAUDE.md`, Unreal Editor rules).

## Active claims
| Session | Owns | Status |
|---|---|---|
| weather-panel-1 (Sonnet 5.5) | `UI/NomadsHudWidget.*`, `Environment/NomadsTimeWeather.*`, `Notes/weather-panel.md`, `Notes/weather-panel-tests/` | In the user's Editor, uncommitted. Headless test 30/31; the one bug (panel cuts off a normal weather blend) is fixed on disk, needs a rebuild + re-run. Postponed by the user: eye-check, then OK to close the Editor |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, every `Notes/*-tests/` folder no session has claimed | Wakes on messages only. How to ask for a test: top of `Notes/qa.md` |

Idle until the batch 3 feedback, no claims: behaviour-2, interact-2, hud-morph-2. Fix rounds start in new sessions.

## Next steps
1. Weather panel, when the user picks it up again (their Editor was closed at 20:56 UTC, so it no longer blocks the rebuild): after the rebuild, tell weather-panel-1 to have **QA** do the re-test (it started before QA existed) and to
   report to the Producer id in the roster (its brief names an old one).
2. Start of the first milestone: send QA the job "port the 5 old test scripts marked 'Needs porting' in `Notes/qa.md` to headless".
3. Before the first milestone's "go": the user decides on the uncommitted weather panel (approve it, or make it a target).

## Areas (hand out as claims)
- **HUD:** `UI/`, `Content/Nomads/UI/`, `RTS/NomadsHUD.*`, `RTS/NomadsCameraPawn.*`, `SidePanel/`, `BP_NomadsGameMode`
- **Behaviour:** `Survival/`, `AI/`, `Resources/`, `Log/`, `Status/`, `Knowledge/`, `RTS/NomadsRTSController.*`, `ST_Nomad`
- **Gen Tool / genetics / looks:** `Tools/`, `Genetics/`, `Appearance/`, `Content/Nomads/Tools/`, `DA_NomadGenetics`,
  `Config/DefaultEngine.ini` ([CoreRedirects] only)
- **Environment:** `Environment/`, `Content/Python/NomadsEnv/`
- **Look-dev (Codex):** `Content/Python/NomadsLook/`, `/Game/Nomads/LookDev/`
- **Hot, one owner at a time:** `RTS/NomadsUnit.*`, `RTS/NomadsGameMode.*`, `nomads_v1.Build.cs`, `Lvl_Gym`, `BP_NomadsUnit`

## Planned, not started (only when the user briefs it)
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
