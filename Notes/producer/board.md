# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-23 23:50 UTC.

**Who does what:** `roles.md`. Current thread ids: `Notes/agents/roster.md`.

## State
- **MS1 and MS2 are closed**, approved, merged into `main` and pushed (2026-12-23). **MS3: the target list is final**, `Notes/milestones/M3-third-milestone.md`. It waits for "Next steps" 1, then the user's "go".
- **MS2 build 3** is the current build (2026-12-23 19:46 UTC, smoke check 19/19), plus the assets of T19 to T21 and T1's outline fix. Approved by the user 2026-12-23.
- **Batch 3 and the weather panel are approved** (user, 2026-12-23: "Count them as approved").
- **Editor slot and builds:** the lock files in `locks/` are the truth; rules: `locks.md` and `CLAUDE.md`.

- **The user is away from the PC, on the phone** (2026-12-24 00:11 UTC, "I can answer from my phone but I won't be at my PC"), until they say they are back. Every question fits a short reply in this chat ("1A 2B"), with a ★; pictures on Your Actions. Not a "go" for MS3. For when they are back at the PC: nothing yet.

## Active claims
No code or asset files are claimed: nobody writes game code before the "go". The MS3 claims come from the lanes' plans.
| Session | Owns | Status |
|---|---|---|
| MS3 D World maps | `Notes/world-maps.md` | Planned T20 to T23; waits for the "go" |
| MS3 A Behaviour | `Notes/nomad-behaviour.md` | Planned T1 to T6, T14, T15, packing (T22); waits for the "go" |
| MS3 B HUD, camera, flow | `Notes/hud-world.md` | Planned T24, T25, T7, T8, the panel of T6, the map screen of T22; waits for the "go" |
| Codex Advisor (lane C) | `Notes/ms3-sight-looks.html`, `Notes/art-*.md` | Looks delivered; waits for the pick and the "go" |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, `Notes/qa-harness/`, every `Notes/*-tests/` folder except `ms1-art-tests` | Running the MS1 and `ms2` regression. How to ask for a test: top of `Notes/qa.md` |

## Next steps
1. **Before "go"** (fresh team, plans, estimates and the user's answers: done):
   - **T9:** the looks A ★, B, C are on Your Actions since 2026-12-24 00:14 UTC. The user answers A, B or C in the Producer's chat. Write it under T9 and "Briefs", and tell Codex.
   - **Go check, 2026-12-24 00:16 UTC:** team fresh ✅ · usage: Claude OK, Codex 11 % ✅ · every lane has its first targets ✅ · no open question except T9's look · PC: no sleep, no restart pending (Agent Manager, 00:11) ✅ · the user's Editor is closed ✅ · **running:** a build in the real project (waited 0 s) while lane B's test runs in the test copy. The result goes to the Agent Manager.
   - All green and the look picked: tell the user "ready for go". They said they'll answer with "go" from the phone. Only that starts the run.
   - At "go": lanes A and D start with a fresh memory (`freshContext`, or a new session), reading their notes; details in the MS3 file, "Estimates and claims". The Producer (223k of 250k) refreshes at the first build point.
2. **QA's run** (2026-12-24, build 3; details: `Notes/qa.md`, "Regression"): nearly all green, no confirmed game bug. Open:
   - Night rescue (`t4_rescue_at_night`): test or game not settled. The corrected script is ready; when the test copy is free, ask QA for `QA_CASE=rescue`, 1 Editor, 3 min. A game bug goes into T3 (lane A).
   - Intermittent: `exit_move_order`, `t6_deliver_order_is_dropped_partway`. Lane A looks at them when it works on orders (T2).
   - Moving the game DLL aside was refused by the permission check on 2026-12-23: only with the user's OK.
3. **MS3 planning:** Codex's work took about a third of its lowest estimate. Plan by Editor and QA time.
4. MS1 and MS2 leftovers: move the lasting parts of `M1-first-milestone.md` and `M2-second-milestone.md` (its "Review round 1" is quoted by MS3) into the feature notes, then delete them; delete `refs/ms1/*`. Also `Notes/playtest-batch.html`, then `Notes/art-gym-vegetation-batch3.md` (finished, but `dash.py delete` refuses: the Producer skill names the first as the page for future batches, and that page mentions the second).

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
- **After MS3** (user, 2026-12-23, all my ★; `Notes/design-briefs.md`, "Left out of MS3"): try painted shapes on the ground on a generated map · rivers and water in any shape, as their own milestone · better ground for snow, desert, bog and wetland, together with biomes.
- **Left alone until the user brings it up:** shading on nomads (present look stays until an artist works on the style) · longer limbs (off) · the four-legged cat (decided when the user plans body types).

## Open items
- `CarryCapacity` and `GatherSecondsPerUnit` have no Details category in the tuning doc; cheat panel position and effect bar
  colours are code-only.
- Terms: body parts are **Default parts / Extra parts**; slots inside a part are **default / extra slots**.

## Shared changes (not yet passed on)
Format: date · what changed · who it affects. Nothing waiting: the changes up to MS2 are in the feature notes.

## The user's rules for every brief
- Order: answers → tweaks → the user approves in a playtest → then commit.
- Question round before a brief, unless the request is already clear. If unsure, pick the simpler option and note it.
- Working proof, then stop. Fewest changes. Numbers are placeholders to tune. Never use extra usage.
- Every feature note keeps a "Where to tune" table; the Producer refreshes `Notes/tuning-values.md` before a feature commit.
- Full package builds only when the user asks.
- A new asset that fits an existing kind of thing (a resource, a campfire) gets all its behaviours: hover, select, character panel, gather (user, 2026-12-23).
