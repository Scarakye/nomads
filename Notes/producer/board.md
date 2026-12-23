# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-23 22:00 UTC.

**Who does what:** the Agent Manager oversees all agents and, with the user, writes and runs the processes. The Producer
manages the project's task work: scheduling, this board, Editor slot, builds, commits, playtest feedback. The Codex
Advisor covers art and tech art (`roles.md`). Current thread ids: `Notes/agents/roster.md`.

## State
- **MS1 is closed** and merged into `main` (2026-12-23, not pushed).
- **MS2 is closed**, approved and merged into `main` (2026-12-23, not pushed). **MS3 is a draft:** `Notes/milestones/M3-third-milestone.md`; the user has more to add.
- **MS2 build 3** is the current build (2026-12-23 19:46 UTC, smoke check 19/19), plus the assets of T19 to T21 and T1's outline fix. Approved by the user 2026-12-23.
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
| Codex Advisor (lane C) | The claims table in the MS2 file: clips, `BP_NomadsUnit`, `Discovery/` (fog drawing only), `Resources/NomadsResourcePile.*`, `Lvl_Gym`, campfire, water and stockpile assets. `Appearance/`, `Genetics/`, Gen Tool, T19: `Data/DA_NomadBipedLookup`, `Biped/Morph/DA_NomadMorphs`, new `Biped/HeadSets/` (`DA_NomadGenetics` stays unchanged); T20: `MS2/Wings/` with its own copy of the lookup; T21: `MS2/Quadruped/`, and one hunk (portrait fingerprint) in `UI/NomadsPortraitStudio.cpp` (T19 to T21, writing only after build 2; T19 draft in `nomads_v1/Saved/MS2Anatomy/T19/Draft/`: reviewed and fixed; review the source again once copied in) | All its targets are closed. Fixes after the review only |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, every `Notes/*-tests/` folder except `ms1-art-tests` | Wakes on messages only. How to ask for a test: top of `Notes/qa.md` |

Lanes A and B are closed: their files are free. Knowledge: `Notes/nomad-behaviour.md` (A), `Notes/hud-world.md` (B). A fix gets a fresh session.

## Next steps
1. **Review round 1 is in** (2026-12-23): words, causes, questions and assumptions in the MS2 file, "Review round 1". Answered. The changes are the draft of MS3 (`Notes/milestones/M3-third-milestone.md`). Waits for the user: more targets, then "list final". The user's Editor is closed. **Hold: no build, Editor or QA run until the Agent Manager says "tests over"** (PC restart and sleep test with the user; the test copy trial passed, all code rebuilt 23:18 UTC).
2. **Then,** MS3: estimates from the lanes, T9's pictures from Codex (needs the Editor), "list final" to the Agent Manager, go check.
3. **QA waits for a "go":** 4 corrected MS1 tests and the new `ms2` group in `run_regression.sh` are written, not run yet. Send it after "tests over", as a new request (`freshContext: true`).
   - Moving the game DLL aside was refused by the permission check on 2026-12-23: only with the user's OK.
   - **MS3 planning:** Codex's work took about a third of its lowest estimate. Plan by Editor and QA time, and estimate every Claude target before the start.
4. MS1 and MS2 leftovers: move the lasting parts of `M1-first-milestone.md` and `M2-second-milestone.md` (its "Review round 1" is quoted by MS3) into the feature notes, then delete them; delete `refs/ms1/*`.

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
- Later: a large rebalance of the economy. The real game starts with far fewer resources than the Gym (user, 2026-12-23).
- Their own milestone, planned first: nicer terrain materials, and a modular water system (MS2 draft, "Not in MS2").

## Open items
- `CarryCapacity` and `GatherSecondsPerUnit` have no Details category in the tuning doc; cheat panel position and effect bar
  colours are code-only.
- Terms: body parts are **Default parts / Extra parts**; slots inside a part are **default / extra slots**.

## Shared changes (not yet passed on)
Format: date · what changed · who it affects. Batch 3's are built, passed on and in the feature notes.
- 2026-12-23 · `NomadBipedAnimInstance` does all pose fading; no `SetAnimationMode` or `PlayAnimation` on the Torso · passed on to Codex · lane B (`Notes/hud-features.md` corrected)
- 2026-12-23 · build 2: exposure held day and night (`Notes/hud-world.md`, "Exposure") · passed on to Codex
- 2026-12-23 · build 2: campfire lights are dimmer by day, `GetCampfireExposureScale()` (1 at night) · passed on · tests that read their intensity; `IsLit` unchanged
- 2026-12-23 · build 2: remembered things are called "Tree" and "Grass", not "Wood" and "Plants" (`UNomadsMemoryComponent::GetPointName`), also in the "Remembers ..." log line · passed on · lane A T9, QA

## The user's rules for every brief
- Order: answers → tweaks → the user approves in a playtest → then commit.
- Question round before a brief, unless the request is already clear. If unsure, pick the simpler option and note it.
- Working proof, then stop. Fewest changes. Numbers are placeholders to tune. Never use extra usage.
- Every feature note keeps a "Where to tune" table; the Producer refreshes `Notes/tuning-values.md` before a feature commit.
- Full package builds only when the user asks.
- A new asset that fits an existing kind of thing (a resource, a campfire) gets all its behaviours: hover, select, character panel, gather (user, 2026-12-23).
