# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-28, during the MS4 review.

**Who does what:** `roles.md`. Current thread ids: `Notes/agents/roster.md`.

## State
- **MS4 is in review** since 2026-12-28, branch `milestone/M4-campsite`, build 14: all 16 targets closed, page `Notes/milestones/M4-review.html`. Not merged. Targets, assumptions, timeline: `Notes/milestones/M4-campsite.md`.
- **MS1 and MS2 are closed** and in `main`. **MS3 is in review**, branch `milestone/M3-third-milestone`, feedback on hold: `Notes/milestones/M3-third-milestone.md`. Last build the user approved: MS2 build 3.
- **Batch 3 and the weather panel are approved** (user, 2026-12-23: "Count them as approved").
- **Editor slot and builds:** the lock files in `locks/` are the truth; rules: `locks.md` and `CLAUDE.md`.
- **The user** follows on the board and in this chat. Every question fits a short reply ("1A 2B"), with a ★. At the PC: Windows asks once to let the .exe through the firewall (`Tools/Build/Allow-Firewall.ps1`); may delete `F:/UnrealProjects/NomadsBuilds/002_*` (incomplete).

## Active claims
| Session | Owns | Status |
|---|---|---|
| MS4 lanes: World, Build menu, Behaviour, Search | nothing now | settled |
| Build Manager | `Tools/Build/`, `Notes/build-manager.md`, `Notes/build-tests/` | The last .exe is made from build 14, 5/5. Idle |
| Codex Advisor | game code, MS4 test scripts (the MS4 file, "The split"), `A_Biped_Dead` and `A_Biped_Sleep` (reimport only), `Notes/art-*.md`, `Notes/look-dev.md`, `NomadsDiscovery.*`, `NomadsTimeWeather.*` | Idle, waits for the review |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, `Notes/qa-harness/`, every `Notes/*-tests/` folder except `ms1-art-tests` | Idle. How to ask for a test: top of `Notes/qa.md` |

## Next steps
0. **MS4 review:** waits for the user's answers. Then feedback goes word for word to fresh fix sessions, with the three small points and the order that is sometimes not followed (the MS4 file, end of the Timeline). Approved: `milestones.md`, section 3, step 4. MS4 stands on MS3's branch, and MS3 isn't approved: ask about both before a merge.
   - Ask in one line when the answers come, change nothing before: T3 says the tribe starts in the middle "the same in every region". In the code only the first region does; after a trip they arrive at the opposite edge (MS3 T22, `NomadsJourneySubsystem.cpp:691`). Did "the same" mean "nothing built"?
   - **Two jobs start together with the review fixes, not before** (user, 2026-12-29: "yes to all four, and ensure 1. is a regular check before each milestone run"):
     A. Clean the old checks: one Codex helper, test copy. How: `milestones.md`, "Fresh team", point 3. Start list: "Red on purpose" and "Intermittent" in `Notes/qa.md`, the reds of `regression-2/` on build 14, and QA's queued "20 m space check". Same helper: the setup code MS4's tests repeat (place a site legally, hold the tribe) becomes shared helpers in `Notes/qa-harness/`. QA compares the changed checks with the user's words.
     B. The move order that is logged but never walked ("Ordered: move to target", then Idle or a site job). Evidence: `Notes/qa.md`, MS4 final regression, "Intermittent, not proven a bug" (three scripts, only with two Editors running). Reproduce it first, find the cause, then the smallest fix. Load or a low frame rate is only a guess. Done before MS5.
   - `Saved/MS3Pond/review.html` stays: the pond's look (T12, below) is still an open question.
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
