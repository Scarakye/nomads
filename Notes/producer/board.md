# Producer board

Current state only, ≤ ~60 lines. History lives in git. Only the Producer edits this file.
Every session: read before editing, only edit files you own. Last updated: 2026-12-24 08:36 UTC.

**Who does what:** `roles.md`. Current thread ids: `Notes/agents/roster.md`.

## State
- **MS1 and MS2 are closed** and in `main`. **MS3 is in review** since 2026-12-24 08:35 UTC, branch `milestone/M3-third-milestone`: the run is over, so autonomous and batch mode are off. Targets, lanes, estimates and progress: `Notes/milestones/M3-third-milestone.md`.
- **MS3 build 14** is the current build (2026-12-24 08:08 UTC: lane A's fixes after the final regression). The test copy has it too. The last one the user approved: MS2 build 3.
- **Batch 3 and the weather panel are approved** (user, 2026-12-23: "Count them as approved").
- **Editor slot and builds:** the lock files in `locks/` are the truth; rules: `locks.md` and `CLAUDE.md`.

- **The user is away from the PC, on the phone** (2026-12-24 00:11 UTC, "I can answer from my phone but I won't be at my PC"), until they say they are back. Every question fits a short reply in this chat ("1A 2B"), with a ★; pictures on Your Actions. For when they are back at the PC: Windows asks once to let the .exe through the firewall (`Tools/Build/Allow-Firewall.ps1`; the game works without it); may delete `F:/UnrealProjects/NomadsBuilds/002_*` (incomplete).

## Active claims
| Session | Owns | Status |
|---|---|---|
| MS3 D World maps | new `World/` code and `Lvl_World`, `DA_NomadsWorld`, `NomadsResource.*`, `NomadsGameMode.*`, `Notes/world-maps.md` | All targets tested by QA and committed. Idle |
| MS3 A Behaviour | `NomadsUnit.*`, `AI/NomadsUnitStateTreeNodes.*`, `AI/NomadsGameplayTags.*`, `Survival/`, `Status/`, `Log/`, new `RTS/NomadsPace.*` and `RTS/NomadsCheats.*`, `ST_Nomad`, `Notes/nomad-behaviour.md` | All tested and committed. Idle |
| MS3 B HUD, camera, flow | `UI/`, `SidePanel/`, `NomadsHUD.*`, `NomadsCameraPawn.*`, `Flow/`, `NomadsMemoryComponent.*`, `Lvl_Menu`, `DefaultEngine.ini` (start map), `Notes/hud-world.md` | All targets tested by lane A and committed. Idle. Review page `Notes/milestones/M3-review.html`: read and completed by the Producer, 30 checks, no T flags left. To do: fill in BUGS and TIME, deliver after the last .exe |
| Build Manager | `Tools/Build/`, `Notes/build-manager.md`, `Notes/build-tests/` | The last .exe is made from build 14, 5/5. Idle |
| Codex Advisor (lane C) | per target: table "Lane C" in the MS3 file, `Notes/art-*.md`, `Notes/look-dev.md` | All targets tested by QA and committed. Idle, except for an answer on T12. Also owns `NomadsDiscovery.*`, `NomadsTimeWeather.*` and the code files of T13, T16, T17 |
| QA (standing) | `Notes/qa.md`, `.claude/skills/qa/`, `Notes/qa-harness/`, every `Notes/*-tests/` folder except `ms1-art-tests` | Final regression done, idle. How to ask for a test: top of `Notes/qa.md` |

## Next steps
1. **MS3 review:** waits for the user's answers (`Notes/milestones/M3-review.html`, on Your Actions). Then:
   a. Feedback goes to fresh fix sessions on the same branch, word for word. T12's look is a question there too (and in the chat: 1A ★ keep / 1B shore lines back / 1C else); an answer goes to the Codex Advisor.
   b. Approved: `milestones.md`, section 3, step 4 (merge into `main`, empty the milestone file into the notes, delete it). Push only when asked.
   c. Tell the Agent Manager: 7 h 15 min for 27 targets, 84 min of it lost to Claude's limit. The final regression took 80 min, not 35, because old checks met new rules. 25 notes are marked as older than their code (`dash.py check`): for the "fresh team" step.
2. **QA's run** (2026-12-24, build 3; details: `Notes/qa.md`, "Regression"): nearly all green, no game bug. The night rescue was a wrong test, corrected and green. Open:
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
