# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-27 21:28 UTC.

**Who does what:** `roles.md`. Current thread ids: `Notes/agents/roster.md`.

## State
- **MS1 and MS2 are closed** and in `main`. **MS3 is in review** since 2026-12-24 08:35 UTC, branch `milestone/M3-third-milestone`: the run is over, its feedback is on hold. **MS4 is running: autonomous and batch mode are on** until its review page is delivered or the user says stop. Targets, lanes, estimates and progress: `Notes/milestones/M3-third-milestone.md`.
- **MS3 build 14** is the current build (2026-12-24 08:08 UTC: lane A's fixes after the final regression). The test copy has it too. The last one the user approved: MS2 build 3.
- **Batch 3 and the weather panel are approved** (user, 2026-12-23: "Count them as approved").
- **Editor slot and builds:** the lock files in `locks/` are the truth; rules: `locks.md` and `CLAUDE.md`.
- **The user** was away from the PC, on the phone, since 2026-12-24 00:11 UTC. They have played the MS3 build since, but have not said they are back. Every question fits a short reply in this chat ("1A 2B"), with a ★. At the PC: Windows asks once to let the .exe through the firewall (`Tools/Build/Allow-Firewall.ps1`; the game works without it); may delete `F:/UnrealProjects/NomadsBuilds/002_*` (incomplete).

## Active claims
| Session | Owns | Status |
|---|---|---|
| MS4 World and zone | the MS4 file, "Lanes" | T4, T3, T15, T8 |
| MS4 Build menu | the MS4 file, "Lanes" | site class first, then T1, T2, T5, T12's panel |
| MS4 Behaviour | the MS4 file, "Lanes" | T12, T13, T8's packing, T6, T7, T9, T10 |
| MS4 Search and sites | the MS4 file, "Lanes" | site logic, T14, T16, T6 in `Survival/` |
| Build Manager | `Tools/Build/`, `Notes/build-manager.md`, `Notes/build-tests/` | The last .exe is made from build 14, 5/5. Idle |
| Codex Advisor | T11's new assets (list: the MS4 file, "Estimates"), `Notes/art-*.md`, `Notes/look-dev.md`, `NomadsDiscovery.*`, `NomadsTimeWeather.*` | T11 |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, `Notes/qa-harness/`, every `Notes/*-tests/` folder except `ms1-art-tests` | Final regression done, idle. How to ask for a test: top of `Notes/qa.md` |

## Next steps
0. **MS4 is running** since 2026-12-27 20:59 UTC, on the user's "Then go". Everything about it: `Notes/milestones/M4-campsite.md`. The user's Editor stays closed. Every lane's message carries: "Run `dash.py start` when you begin a target and `dash.py done` when it is finished, in the same turn." At every build point: one message to the Dashboard Keeper for a full update.
   - **Who tests where (from build 2 on):** World, then Search, in the test copy; Build menu in the real project (saves nothing). T16's 20 regions (27 min) run only when nobody else waits for the copy.
   - **Behaviour (340k) gets a fresh session** now that T12 is "code ready": T13 is written too; the new one takes QA's findings, T6, T7 and the rescue search (partly written outside `Source/`), then T9, T10.
   - **Build 3 is ready (21:27), the test copy still holds build 2** until somebody syncs it. Now: Search edits `AddNomad` (right-click on a nomad already picked) · Behaviour and Search test T12 and T13 · Codex starts the zone's edge when T4 has passed QA · slot owners bind Codex's art after QA (list: `Notes/art-ms4.md`).
1. **MS3 review:** on hold: "Forget the MS3 feedback for now" (user, 2026-12-27; they have a lot of it). Later it waits for their answers (`Notes/milestones/M3-review.html`, on Your Actions). Then:
   a. Feedback goes to fresh fix sessions on the same branch, word for word, by the normal split (`roles.md`, "Work split"): game code to Claude, art to Codex. Work Codex has already started, Codex finishes. T12's look is a question there too (and in the chat: 1A ★ keep / 1B shore lines back / 1C else); an answer goes to the Codex Advisor.
   b. Approved: `milestones.md`, section 3, step 4 (merge into `main`, empty the milestone file into the notes, delete it). Push only when asked.
2. **QA's run** (2026-12-24, build 3; details: `Notes/qa.md`, "Regression"): nearly all green, no game bug. The night rescue was a wrong test, corrected and green. Open:
   - Intermittent: `exit_move_order`, `t6_deliver_order_is_dropped_partway`. Lane A looks at them when it works on orders (T2).
   - Moving the game DLL aside was refused by the permission check on 2026-12-23: only with the user's OK.
3. MS1 and MS2 leftovers: move the lasting parts of `M1-first-milestone.md` and `M2-second-milestone.md` (its "Review round 1" is quoted by MS3) into the feature notes, then delete them; delete `refs/ms1/*`. Also `Notes/playtest-batch.html`, then `Notes/art-gym-vegetation-batch3.md` (finished, but `dash.py delete` refuses: the Producer skill names the first as the page for future batches, and that page mentions the second).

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
