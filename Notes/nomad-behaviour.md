# Nomad behaviour (round 2)

**Batch 2 (session behaviour-1, 2026-12-21): gathering 60 s, haul slowdown, new stamina/rest rules, eat/drink at resources. See "Batch 2" at the end.**

Session nomad-behaviour, started 2026-12-20. Status: **built, committed and part of MS1 (closed 2026-12-23).** Later sections replace earlier ones; the present state is in "MS2 lane A" at the bottom, the next step in "MS3 state".
Builds on `Notes/nomad-survival.md` (round 1: eat, drink, supplies, give / request). Numbers are placeholders.

# MS3 state (read this first)
**Done:** build 1 and build 2 (01:37 UTC): T1 to T6 and all headers. `ST_Nomad` has the state Leaving (compiled, saved 2026-12-24 01:39).
**Built (build 8, 2026-12-24 04:04 UTC, reviewed, no findings):** T22 packing ("T22 as built") · two review fixes: a new job's roll clears an old boredom timer (T2); a rescue source a helper couldn't reach is only used when there is no other (T3, `MarkRescueSourceFailed`) · a crowded stockpile walk no longer gives up after 4 s.
**Checked:** `BP_NomadsUnit` overrides no T4 default (name search in the asset). No urgent meal interrupts `Rescuing`, so a helper doesn't flip.
**Also built:** T14, T15 ("T14, T15 as built").
**Soak (build 9, 2026-12-24):** `soak_t4.py` 4/4: 12 nomads, 2.01 days, 0 deaths, 0 collapses, 3 food/water units used each. Stored at the end: water 8, plants 0, wood 18, rock 18. One "Couldn't reach the stockpile" (Wren), delivered on the retry 1.4 s later. Script fixed for 12 nomads (job list repeats; to commit).
**Build 14 (2026-12-24 08:08 UTC), fixes from the final regression:** a stockpile click while a nomad is still unloading · no "gave up" for a full resource ("T14, T15 as built", "T3 as built").
**Next:** nothing of mine is running.
**Files open:** none (no source or test file is mid-edit).

## QA requests (the Producer sends them; format at the top of `qa.md`)
Common: note `Notes/nomad-behaviour.md` · build 8 (2026-12-24 04:04 UTC) · user's words: the targets in `Notes/milestones/M3-third-milestone.md`.
| Feature | What changed | Files (in `Source/nomads_v1/`) | Script |
|---|---|---|---|
| T2, T3 | An order given while bored is not dropped; one helper per missing thing in a rescue, also from plants and water | `RTS/NomadsUnit.*`, `AI/NomadsUnitStateTreeNodes.*`, `Survival/` | `verify_t2t3.py` |
| T4 | New stamina, work and food defaults; a 2 day soak | `RTS/NomadsUnit.*`, `Survival/` | `soak_t4.py` |
| T22 packing, T14, T15 | State Leaving: fair share, walk to the edge; crowded jobs are kept; rest near one who sits | `RTS/NomadsUnit.*`, `AI/NomadsUnitStateTreeNodes.*` | `verify_t22_pack.py`, `verify_t14t15.py` |

## T22 as built (build 8)
- `bLeaving` on the unit is the lasting order. `ShouldLeave` sends the nomad to the state Leaving whenever nothing comes first: meals, a rest from 0 %, rescues, single player orders. A tired-only rest is cut off.
- While leaving: tired doesn't stop it, it walks in the dark, no boredom.
- Task "Unit: Leave": bag down on the stockpile, takes a fair share (stored / nomads still unpacked), supply first, then bag (water, plants, wood, rock), walks to its spot, waits. `PackMode` SupplyOnly takes only the supply.
- **Assumption:** a single gather order given while leaving runs like any order, so the tribe waits until that job ends or the player cancels.
- Ready = packed and waiting at its spot. Walking (D's 60 s stuck limit) = packed, in Leaving, not there yet.
- Walk to the stockpile: ending short is tried again after 2 s; no 1 m closer for 60 s gives up. It then leaves without packing there, with a log line.
- A nomad counts as packed once it has taken its share (before the take movement ends).
- **Assumption:** an empty stockpile and no bag to put down: straight to the edge. Stock that others put down later is shared among those still unpacked.

## T14, T15 as built (build 8)
- T14: every spot taken, or the walk fails while another nomad is within reach of the resource (so it can be reached). Ordered job: one weighted choice (wait 1*, watch 2*, own choice 1*); waiting and watching keep the job and look again every 5 s*.
- Own choice (rolled, or a job it picked itself): it leaves that resource out of its own picks for 30 s* (`NoRoomAvoidSeconds`, `NoteNoRoom`). Orders are not affected.
- "Couldn't reach ..." is logged only when nobody else is at the resource. **Not covered:** "No room left beside the ..." (a shrinking rock, `FNomadsHarvestTask`) still drops the job.
- **Assumptions:** a watcher faces the worker but has no pose of its own and its label stays "Gathering". With 6 nomads "every spot taken" is rare; the common case is the failed tries.
- T15: `PickRestCompanion` takes a sitting nomad before a nearer standing one. The 30 %* chance to sit near someone is unchanged.

## T3 as built (build 2)
- The collapsed nomad picks once a second (`PickHelpers`): one bringer per missing thing (`GetRescueBringer(type)`), at most one caller (`GetRescueCaller()`). Who has it in hand beats who must fetch; a helper already on its way is kept.
- Candidates: see it, hear the caller (40 m), already there (also by player order), or the tribe is leaving. Not: down, held, out of stamina, rescuing someone else. A helper that drops out is replaced at the next pick.
- Fetching: stockpile, or a quick grab of 1 unit from a plant / water (Take movement), whichever way is shorter.
- A player order to rescue: it goes and waits even if not picked. The time to die stands still while someone hands over.
- A stockpile click while a gatherer is still putting its load down there (a full bag unloads by itself) counts as "deliver": meal if due, then back to the job (`ConsumeAtPatch`). An empty-bag click at any other time still drops the job.
- `IsHelpComing` is removed. No `ST_Nomad` change.
- **To test:** 6 nomads around one, empty hands, with and without a stockpile; a fetcher that drops out mid-way (held / exhausted); both needs at 100 %.

## For other features (build 1)
| Use | What it gives |
|---|---|
| `DoCheat(ENomadsCheat)` (`RTS/NomadsCheats.h`) | the 16 buttons; false = not possible now |
| `GetRate(ENomadsRate)`, `SetPaceVariation(v)` | each nomad's own pace; 0 = all equal, full and fed |
| `SetHeldStill(bHeld, bLog)` | `bLog` false = no log line |
| `IsExhausted()` | now ends above 5 % stamina (`ExhaustedUntilFraction`), the rest goes on |

## Where to tune (MS3, BP_NomadsUnit)
| What | Setting | Default |
|---|---|---|
| Exhausted turns into tired | Unit\|Stamina `ExhaustedUntilFraction` | 0.05 |
| How much nomads differ; start values | Unit\|Pace `Pace` | ±0.2; stamina from 0.6, needs up to 40 |
| Drain walking / working; rest | `StaminaDrainPerSecond`, `GatherStaminaDrainPerSecond`, `StaminaRegenPerSecond` | 0.4, 0.4, 1.25 |
| Work per unit; bag | `GatherSecondsPerUnit`, `CarryCapacity` | 180 s, 3 |
| Food and water | Survival `RestorePerUnit`, `ActThreshold`, `StopBelow` | 75, 75, 30 |

## Assumptions (MS3, for review)
- While resting for an order, a new order waits too, also above 5 %.
- T3: the caller is only appointed when something has to be fetched or nobody can bring anything; once there it stays until the rescue is over.
- T3: "do whatever helps the rescue": nothing else can help today, so unpicked nomads just go on with their work.
- T3: a nomad urgently hungry or thirsty is never the caller, but may still bring or fetch.
- A rest begun exhausted finishes before the walk to the light; ordinary tired rests still leave for it, as before.
- A rescue can now call away a nomad resting above 5 %; an order it was waiting on goes back to waiting.
- Take cheat: 1 unit changes hands at once, wherever the stockpile is. Eat / Drink: from the own supply, it replaces a move order, and it does nothing while exhausted.
- Bored cheat drops everything, the ordered job too. Call with a collapsed nomad = the rescue order (it helps if it can).

# MS3 plan (lane A, session "MS3 A | Behaviour"; running since 2026-12-24)
Minutes: own writing / own scripts in a headless Editor. Not included: builds (5 to 8 each, shared), QA, waiting. Numbers marked * are to tune. Order as below.
| Target | Cause or approach (read in the code; nothing run) | Steps | Min | Biggest risk |
|---|---|---|---|---|
| T1 | **Cause confirmed:** `EndExhaustion()` clears the flag only at the rest target | `AddStamina` clears it above `ExhaustedUntilFraction` 0.05*; a waiting order still starts at its rest target | 1 / 1 | An order paused by a rescue would start at 6 %: `ResumeSuspendedOrder` must also wait for the rest |
| T2 | **Cause in the MS3 file is not it:** `IsBoredPause` is read only while strolling. A new order rolls the boredom dice again. User's log, 22:44:22: bored Sparrow gets a move order, 0.9 s later "Got bored of walking there" | An order given while bored rolls nothing. "(bored)" stays until its 60 s are over (today an order removes it) | 1 / 2 | Tired nomads still rest before the order (design bible), which can look like ignoring it |
| T3 | **Cause confirmed:** `FindRescueSupply` never looks at plants or water, and each nomad decides alone, so all come | See "T3" | 5 / 6 | Hand-over between helpers when one drops out (exhausted, urgent need, order) |
| T4 | New defaults, see "T4" | Defaults, soak of 2 days | 2 / 10 | The soak shows collapses: needs now get only one meal a day |
| T5 | One list of personal rates, see "T5" | `NomadsPace.h`, six places read it | 3 / 3 | Older tests expect equal nomads: the test harness sets the variation to 0 |
| T6 | One function, see "T6" | `DoCheat` in its own .cpp | 4 / 4 | Call and Help need a collapsed nomad |
| T22 | One new state in ST_Nomad, see "T22" | Tag, order, task, tree edit by script, packing | 5 / 8 | One nomad that never gets ready |
| T14 (Stretch) | An ordered job is dropped after 4 tries (5 times in the user's log) | Every place taken: weights wait 1*, watch 2*, own choice 1*. The ordered job is kept while it waits or watches | 4 / 5 | Swinging between waiting and walking |
| T15 (Stretch) | **Cause:** `PickRestCompanion` takes the *nearest* nomad, which is nearly always the one working beside it | Nomads already sitting come first, anywhere in sight | 1 / 3 | None |
| **Total** | Must 21 / 34, Stretch 5 / 8 | | **26 / 42** | |

## T3: one place decides
- Once a second the **collapsed nomad's side** picks its helpers from everyone who sees it or hears a call: `ChooseRescuer(Type)`, one per missing thing. Fastest first: who has it walks over; nobody has it: shortest way via a plant, water or stockpile.
- Quick grab: 1 unit from a plant or water, with the Take movement. Source gone on arrival: choose again. Everyone not picked keeps working. A rescue order from the player counts as noticing.
- At most one calls (Q1). `UpdateCollapse` stops the 180 s while someone is in the `Helping` stage. While the tribe is leaving a map, everybody notices.

## T4: the arithmetic (worked out, not measured)
- **It adds up, with 0.40/s instead of 0.42/s.** At 0.42 the nomad is tired after 178.6 s, just before its unit is done (180 s). At 0.40: 187.5 s of work, rest 75 % / 1.25 = 60 s. A day with about 47 s of delivery walks: 5.0 units on the first day (it starts full), about 4.8 later.
- **An ordered nomad is different:** tired never stops an order, so it works 250 s down to 0 % and rests 80 s. Same share of work, same units per day (Q2).
- Need per day: hunger 60 %, thirst 96 % = 2.1 units at 75 % each. Fits.
- **`StopBelow` 10 must become 30*:** above 85 % a nomad would eat a second unit and waste most of it. 75 % is close to urgent (80 %), so many meals will interrupt work.
- Water and plants fill the own supply first (2 of each), so a nomad's first delivery of them comes only after 5 units, about a day.
- At night a nomad without an order works only in the light: "5 a day" is tested with an order.
- Defaults change on: `StaminaDrainPerSecond` and `GatherStaminaDrainPerSecond` 0.4, `StaminaRegenPerSecond` 1.25, `GatherSecondsPerUnit` 180, `CarryCapacity` 3, `RestorePerUnit` 75, `ActThreshold` 75, `StopBelow` 30. `BP_NomadsUnit` contains none of these names, so it overrides none; checked again by readback.

## T5: one structure for T4 and T5
- **Base values stay the existing `UPROPERTY`s** (nothing renamed or removed). New on the unit: `FNomadsPaceSettings Pace` { `Variation` 0.2*, `StartStaminaMin` 0.6*, `StartNeedMax` 40 %* }.
- Each nomad rolls a factor per `ENomadsRate` { Walk, Gather, StaminaDrain, Rest, Hunger, Thirst }. **`GetRate(Rate)` is the one place** traits, knowledge and personality plug into later; every getter returns base x rate.
- `SetPaceVariation(0)`: all factors 1, stamina full, needs 0. `NeedSpeedVariation` stays, unused; `GetNeedSpeed` reads the new list.

## T6: for lane B, complete in build 1
`bool ANomadsUnit::DoCheat(ENomadsCheat Cheat)`: false = not possible now. `ENomadsCheat` (`RTS/NomadsCheats.h`, display names = button texts): Kill, Collapse, Exhausted, Tired, Bored, Eat, Drink, Call, Help, Give, Take, DropOff, Rest, WalkLoaded, WalkTired, GetUp.
- They run the real action and first give what it needs (Eat: hungry and 1 plant; Drop off: 1 wood). Kill goes through `Die`, cause "Killed (cheat)".
- False: Help without a collapsed nomad, Give with nobody within 5 m, Take and Drop off without a stockpile (Take: an empty one too), Get up when not down or sitting, everything on a dead nomad. Call without a collapsed nomad only shows the movement.

## T22: with lane D (`Notes/world-maps.md`)
- **I fill in** `BeginJourney()`, `IsReadyToLeave()`, `EndJourney(bArrived)`. `BeginJourney` sets a lasting order `Leave`; the new state Leaving packs, walks to `GetLeaveSpot` and waits there. Urgent meals, rests at 0 %, rescues and single player orders come first, then it goes on. It never bores.
- **Packing:** put the bag down, supply (2 water, 2 plants), then the bag with water and plants, then the rest. Each takes at most a fair share: stored / nomads still to pack.
- **I need from D:** `GetStockpile`, `GetLeaveSpot`, `IsAtLeaveEdge`, the value of `PackMode`. **Its 60 s limit for a stuck nomad must not count while it rests (80 s from 0 %), eats, packs or helps.**
- A full bag walks at 30 % speed (existing rule): about 1 min from the middle of the map to the edge.

## Headers and files (one early build)
- **New:** `RTS/NomadsPace.h`, `RTS/NomadsCheats.h`, `RTS/NomadsUnitCheats.cpp`. **Changed headers:** `RTS/NomadsUnit.h`, `AI/NomadsUnitStateTreeNodes.h`, `AI/NomadsGameplayTags.h`, `Survival/NomadsSurvivalComponent.h`, `Status/NomadsStatusComponent.h`. T14's and T15's settings go in too.
- **Shared with D:** `NomadsUnit.*` and `NomadsUnitStateTreeNodes.cpp`. Proposal: I write D's 3 stand-ins and its `NotifyDied` / `NotifyGathered` lines in my batch, so only one session edits them. `NomadsResource.*`: I change nothing. `NomadsGameMode.*`: nothing.
- Asset: `ST_Nomad`, one script after build 1 (state Leaving and its check at the root).

## Older tests that turn red on purpose
- `verify_ms1_t3_t4`: need after a rescue 75 (now 25), meal edge 49 / 50 (now 74 / 75), three helpers go (now one). `verify_t4_rescue`: waits and calls with empty hands, the hearing cases. `verify_t3_needs`: starts at 70 % (now below the edge).
- `verify_batch3_headless`: `haul_bands` (bag of 10), rest and exhaustion waits (4 x longer rest, 25 x slower drain by walking). `verify_ms1_t5_t6`: rolls and full bag of 10, thirst 60 as a need. `verify_b2_stretch`: `t12_all_within_15_percent`.
- All that compare nomads or times: variation 0 in `start_pie(calm=True)`.

## Questions (★ = recommended, used if there is no answer)
- **Q1** One nomad fetches: does another stay beside the collapsed one and call? ★ Yes, one: a carrier who hears it may be faster, and the call stays visible · no, call only when nobody can fetch anything.
- **Q2** An ordered nomad works 4 min and rests 80 s, because tired never stops an order. ★ Keep it, the daily amount is the same · ordered gathering also stops when tired: exactly 3 min and 1 min.

## What the user asked (question round, 2026-12-20)
- Round 1 playtest (steps 5–10): user says they've playtested it; no problems reported.
- **Needs interrupt work** at **80 %** Hungry / Thirsty.
- **Supply pick-up:** always fill the supply if possible (max 2 water + 2 plants). No coin flip.
- **Haul → supply:** nomads can move water / plants from their hauling bag into their personal supply.
- **Done =** head label shows the current state (incl. the new behaviour) in PIE, plus a **per-nomad activity log**:
  last 20 events ("gathered 3 Water in 4 s", "walked 6 s", "asked Nomad 2 for Water"...). Shown while the nomad is
  selected, at the **centre-right edge** of the screen.

## Plan (proposed)
1. **Interrupt at 80 %** — new condition *Unit: Has Urgent Need* (same check as *Has Survival Need*, threshold
   `UrgentThreshold` 80). ST_Nomad: Gathering and Delivering get On Tick → Surviving (after the tired check).
   Surviving On Completed: Has Gather Job → Gathering, else Idle (same "come back to work" pattern as Resting).
   Idle / Wandering keep acting at 50 %. Player orders still win.
2. **Always fill supply** — `ShouldPickUpSupplies` returns true (keeps the one function for future rules).
3. **Haul → supply** — automatic: whenever a nomad has free supply room and its bag holds that type, it moves it
   across at once (so gathered water fills the supply first, then the bag). Simpler than a separate decision.
4. **Activity log** — new `Log/` folder: `UNomadsActivityLogComponent` on every nomad (ring of 20 lines, one
   `AddEntry(Text)` call). Entries written when an activity ENDS (state exit) with its duration and count, plus
   one-off events (asked / gave / picked up / moved haul to supply / interrupted by need).
   Display: small C++ widget `UNomadsActivityLogWidget` created by `NomadsRTSController` (mine), so no HUD files change.
   Shows the last selected nomad's log, centre-right.
5. **Head label** — state label already shows the state; add the urgent case (e.g. `drinking (urgent)`).

## Files touched (all mine except where noted)
`Survival/` · `AI/NomadsUnitStateTreeNodes.*` · `RTS/NomadsUnit.*` (adds the log component) · `RTS/NomadsRTSController.*`
· new `Log/` (needs claiming on the board) · `ST_Nomad` (Editor). One header batch → one Editor restart.

## Assumptions (tie-break: simpler option)
- Moving / Resting are not interrupted by needs (orders win; resting is short).
- Log widget may overlap the right-edge info panels; position is a placeholder.

## What was built (round 2; the log and panel parts were changed later, see Fixes 1 and MS1 T12)
- `Log/NomadsActivityLogComponent.*` (new): `AddEntry(Text)`, `GetLines()` (newest first), `OnStateChanged` (called by `ANomadsUnit::SetUnitState`:
  logs the ended state + seconds; Gathering logs units gained). Default component `ActivityLog` on every nomad (`Unit->GetActivityLog()`).
- Survival: `UrgentThreshold` 80, `IsUrgent()`, `MoveBagToSupply()` (called from `ANomadsUnit::AddCarried` on every gain),
  `ShouldPickUpSupplies` = always true (`PickUpChance` now unused, kept), `ChooseAction(..., bUrgentOnly)`.
  Log lines: need started, drank/ate, took from stockpile, moved bag->supply, asked, gave, received.
- Condition *Unit: Has Survival Need* got a parameter **Urgent Only** (uses `UrgentThreshold`).
- *Unit: Survive* no longer clears the gather job (only a player order does), so a nomad returns to work after eating.
- Task text: `GetActivityText()` adds " (urgent)" when a need is >= 80 %, so "drinking (urgent)" reaches `GetTaskText()` (HUD overhead bars).
- Log panel: the HUD shows the log (the first Slate panel in `ANomadsRTSController` is removed, see Fixes 1).

## ST_Nomad edit (DONE 2026-12-20, read back: compiled + saved)
On **Gathering** (the state holding Approach / Harvest / Deliver; if delivering is a separate top state, on it too):
add transition On Tick -> **Surviving**, condition *Unit: Has Survival Need* with **Urgent Only = on**, placed AFTER the Is Tired -> Resting one.
**Surviving** On Completed: currently -> Idle; change to: condition *Unit: Has Gather Job* -> Gathering, else -> Idle (copy Resting's).

## Test list (manual, round 2; the log is now in the HUD and holds 40 lines)
1. Gathering nomad hits 80 % Thirsty/Hungry with water/plants available: stops, label `drinking (urgent)`, then walks back and gathers again.
2. Nomad with an empty supply gathers Water/Plants: the bag stays empty, supply fills to 2/2, then the bag fills.
3. Visit the stockpile: supply fills to 2 each every time (if stock exists).
4. Select a nomad: log panel centre-right shows up to 20 lines, newest first; deselect hides it.
5. Ask / give between nomads adds lines to both logs.

---

# Fixes 1 (session "Behaviour fixes 1", started 2026-12-20)

Status: **built and committed. `ST_Nomad` has the Meeting state + root `Unit.Order.Meet` transition.**
Cheat setters: **dropped** by the Producer (HUD calls `AddStamina` / `UNomadsStatusComponent::SetAmount` directly).
Idle/wander urgent rule: kept as is (user); only the log wording changed.

## Log getter (HUD fixes 1 reads it)
`Unit->GetActivityLog()->GetLines()` unchanged: `TArray<FString>`, **newest FIRST**, each `"[m:ss] text"`; iterate in
reverse for newest-at-bottom. `GetVersion()` bumps per new line. Capacity now **40** (`MaxEntries`).
The old Slate panel (`CreateLogPanel / UpdateLogPanel`, `EndPlay`) is removed from `ANomadsRTSController`.
New for anyone: `ANomadsUnit::AddLogEntry(Text)` = one log line + the same line in `LogNomads` (Output Log).

## Bug A: nomad stops next to the Medium rock (found in `Saved/Logs/nomads_v1.log`)
~250 lines `BP_NomadsUnit_C_9 gave up on BP_Rock_Medium_C_0 after 4 tries: still 80 cm from the edge` (66–131 cm;
reach is 60). The NavMesh stops ~32 cm (agent radius) + up to a 19 cm cell from the rock, so the nearest standable
spot can be >60 cm from the edge. Nomad reached its spot, "not in reach", 4 instant retries, dropped the job, Idle.
**Fix (since MS2 T2):** the gap is measured to the rock's widest outline instead of its top (`ANomadsResource::GetClosestPointTo`). The first
fix, "standing on its claimed spot counts as in reach", is gone: it made nomads gather in empty space.

## Bug B: user's bug, "far grass/tree, occasionally stands still, never starts walking"
Not pinned. Evidence: the log has **no** give-up line for any tree/grass, so the nomad never failed inside
*Move To Resource* (every failure there is logged, and it can't stand still >~5 s there without one).
So it went from the order into a state that stands still without logging. Suspects, most likely first:
1. **Tired**: `TiredFraction` 0.25 → below 25 % stamina the bar still shows some stamina, but Gathering's On Tick
   *Is Tired* sends it to Resting at once (stands until full). Far walks drain stamina, so it fits "far, occasionally".
2. **Bag full + no stockpile with room**: a full bag goes to Deliver first; no patch with room → Failed → Idle at once.
3. **Click missed the resource** (e.g. grass/canopy without Visibility collision) → a move order instead, or nothing.
4. **Urgent need** at the same moment → Surviving (already logged: "Thirsty 85% (urgent, stopped work)").
**Done:** every silent exit now writes a log line, so the next playtest shows the cause in the nomad's log:
"Ordered: gather Wood (34 m away)" / "Ordered: move to target" (proves which order the click made) ·
"Too tired to work (stamina 22%): resting first" · "Couldn't deliver: no stockpile has room" ·
"Couldn't deliver: no path to the stockpile" · "Couldn't reach the stockpile" · "Couldn't reach Wood: no spot to stand on" ·
"Couldn't reach Wood after 4 tries" · "Not close enough to Wood to gather". All also go to the Output Log (`LogNomads`).

## What was built
- **Meet order:** RMB on an **unselected** nomad (same screen pick as a select click, `ClickSelectRadius` 30 px; a nomad
  wins over a resource, as with left-click) → `ANomadsRTSController::IssueMeetOrder(Target)` → `ANomadsUnit::MeetNomad`
  → event `Unit.Order.Meet`. Task *Unit: Meet Nomad* (`MeetReach` 120 cm, `RepathDistance` 150, `Timeout` 30 s) walks to
  the target, re-aims if it moves; on arrival `UNomadsSurvivalComponent::MeetWith(Other)`: for Water and Plants, a
  needy side (>= `ActThreshold` 50 %) gets 1 unit from the other if it can spare it (normal gift). Logs "Met Nomad 2:
  Nomad 2 gives Water" or "Met Nomad 2: nothing needed" on both. New tags `Unit.Order.Meet`, `Unit.State.Meeting`.
- **Travel log lines** (when a walk starts): "Ordered: move to target (12 m away)", "Heading to Water (ordered / own
  choice, 8 m)", "Heading to stockpile to deliver 10 (15 m)", "Heading to Nomad 2 (ordered, 6 m)", survival:
  "Thirsty 55%: heading to the stockpile".
- **Exact amounts:** "Gathered 1 Water (60 s of work)" per unit (MS2 T9), "Delivered 3 Wood, 2 Rock in 6.0 s". One line per action since MS1 T12 (bottom).
- Urgent wording: "(urgent, stopped work)" only when a gather job was interrupted, else "(urgent)".

## Headers changed (one batch)
`RTS/NomadsRTSController.h`, `RTS/NomadsUnit.h`, `AI/NomadsUnitStateTreeNodes.h`, `AI/NomadsGameplayTags.h`,
`Survival/NomadsSurvivalComponent.h`, `Log/NomadsActivityLogComponent.h`. New UPROPERTY `StandSpotTolerance` only (no
removed/renamed UPROPERTYs). New USTRUCT task → needs a full build + Editor restart (not Live Coding).

## ST_Nomad edit (after the build, in the Editor)
1. Root: transition **On Event `Unit.Order.Meet` → Meeting** (next to the other order events).
2. New top-level state **Meeting**: task *Unit: Set State* (`Unit.State.Meeting`) + task *Unit: Meet Nomad*.
   Transition On Completed → Idle.

## Test list (manual, PIE on Lvl_Gym)
1. Order a nomad to the Medium rock: it walks there and gathers (no "gave up" in the log).
2. Select a nomad, RMB another: it walks over; both logs show "Met …". Make one Thirsty first (HUD cheat) with Water in
   the other's supply: a gift follows ("Gave 1 Water" / "Received 1 Water").
3. Orders and walks show in the log: move, gather (ordered / own choice), stockpile delivery, meeting.
4. Log shows "Gathered 1 Water (60 s of work)", "Delivered …"; up to 40 lines.
5. Repeat far tree/grass orders; if a nomad stands still, read its log: the line says why (send it to Claude).
6. Old centre-right log panel is gone.

## Assumptions (tie-break: simpler option)
- Meeting walks straight at the target; the crowd spreads several senders around it (no stand-spot ring).
- RMB on one of your own selected nomads is not a meet (so clicking beside your group still gathers / moves).
- Meeting uses the normal 50 % need threshold, max one unit per type each way; orders win (needs don't interrupt it).

# Fixes 2 (session "Behaviour fixes 2", started 2026-12-20)

## Item 9: does a delivering nomad finish delivery before obeying a gather order?
**Finding: partly yes, but not for the reason suspected.** The order is NOT ignored; it is accepted at once, then the bag rule wins.
- Log (`nomads_v1.log` 3492-3494, 3496-3498, 3605-3606): "Ordered: gather Plants (23 m)" and in the same ms
  "Heading to stockpile to deliver 10 (20 m)". Nomad 8 even gets two orders, both followed by a delivery walk.
- Cause (by design, plan line 113): ST_Nomad *Gathering* has child **Deliver** first (enter condition *Is Carry Full*).
  A gather order enters Gathering, the bag is full (10), so it delivers first, then walks to the ordered resource.
  Nomads are full most of the time (many "Heading to stockpile to deliver 10"), so it looks like "ignores my order".
- Delivery is not interrupted by a new order mid-walk either: re-entering Gathering restarts at Deliver again.
- Likely real cause of the earlier far-resource "freeze": after the delivery (or instead of it) *Too tired (stamina 25%)*
  sends the nomad to Resting. 100+ such lines in the log; far walks drain stamina. Not a bug, but looks like a freeze.
- Not verified in `ST_Nomad` itself (no Editor slot taken); based on the plan note + log.

## Options that were considered (B was chosen and built, see below)
A full bag cannot gather, so an order can't just skip the delivery. Options for the carried load:
- **A (recommended, simplest):** an order **drops the load** (lost) and goes straight to the resource. Change: the order
  clears the bag in `ANomadsUnit::GatherResource` (C++ only, no ST_Nomad edit, Live Coding ok). Log: "Ordered: gather X, dropped 10 Rock".
- B: keep today's rule (deliver first) and only make it visible: log "Ordered: gather X (delivering 10 first)". No behaviour change.
- C: order = deliver first, then go (as today) but the delivery cannot be cancelled by another order (no change).
Tired nomads still rest first after an order (unchanged, logged).

## Fixes 2: decision B applied (user, via Producer) — built
- Target survives delivery: `FNomadsDropOffTask` never touches `GatherTarget`; ST_Nomad Deliver → Succeeded + Has Gather Job → Approach.
  It is lost only if Deliver *fails* (no stockpile room / no path / leftover load) or the resource is depleted: those log lines exist.
- `NomadsUnit.cpp` only (no header, no ST edit → **Live Coding ok**):
  1. `GatherResource`: "Ordered: gather Plants (23 m away), delivering 10 first" when the bag is full.
  2. Resting log: "Too tired to work (stamina 25%): resting first, then on to Plants (ordered)".
- Playtest: fill a nomad's bag, order it to a far resource → log shows "delivering 10 first", then "Delivered", then
  "Heading to X (ordered)". Order a tired nomad → "…then on to X (ordered)", walks on after resting.

## Fixes 2: log lines name the resource type (built)
- New file-local helper `BagSummary(Unit)` ("6 Water, 4 Plants") in `NomadsUnit.cpp` and `NomadsUnitStateTreeNodes.cpp`.
- Now typed: "Ordered: gather X (…), delivering 6 Water, 4 Plants first" · "Heading to stockpile to deliver 6 Water, 4 Plants (11 m)" ·
  "Stockpile full: kept 4 Rock in the bag" · tired line "…resting first, then on to gather Wood (ordered)".
- Checked all other lines with an amount: Delivered / Gathered / Took / Moved / Gave / Received / Drank / Ate already name the type;
  Thirsty/Hungry % lines name the need. No more untyped amounts.

## Where to tune (user reminder). Defaults are in code; any value set in `BP_NomadsUnit` overrides them (not checked in the Editor)
Open `BP_NomadsUnit` → Class Defaults (Unit) or select a component → Details panel.
| What | Where (Details category) | Value | Current |
|---|---|---|---|
| Stamina max | Unit → "Unit\|Stamina" `MaxStamina` | | 100 |
| Stamina drain, walking | "Unit\|Stamina" `StaminaDrainPerSecond` | per s | 10 |
| Stamina drain, gathering | "Unit\|Gathering" `GatherStaminaDrainPerSecond` | per s | 5 |
| Tired (an autonomous nomad then rests; an order is never interrupted) | "Unit\|Stamina" `TiredFraction` | share of max | 0.25 |
| Waiting order starts at | "Unit\|Stamina" `ResumeOrderFraction` (move-type) / `ResumeGatherOrderFraction` (gather) | share of max | 0.5 / 1.0 |
| Rest speed | "Unit\|Stamina" `StaminaRegenPerSecond` | per s | **5** (batch 2; was 25) = 0→100 % in 20 s |
| Stop-resting threshold (no queued order) | "Unit\|Stamina" `RestUntilFraction` (autonomous nomads) | share of max | 1.0 (full) |
| Gather time per unit | "Unit\|Gathering" `GatherSecondsPerUnit` | s | **60** (batch 2; was 1) |
| Walk speed by how full the bag is | "Unit\|Movement" `HaulSpeedBands` | share of normal | see "Batch 3", Where to tune |
| Normal walk speed (empty bag) | `BP_NomadsUnit` → Character Movement → `Max Walk Speed` | cm/s | 400 |
| Eat / drink straight from a Water / Plants resource within | Survival → "Survival\|Help" `ResourceSeekRadius` (batch 2, new) | cm | 10000 |
| Thirsty/Hungry build-up (passive) | Status component → "Status" `EffectConfigs` → Hungry / Thirsty → `PassiveRisePerSecond` | %/s | Hungry 0.05, Thirsty 0.08 |
| Hungry/Thirsty in a status area | same entry, `BuildPerSecond` (× area `TimeMultiplier`) | %/s | 3 |
| Hungry/Thirsty act-on-own threshold | Survival component → "Survival" `ActThreshold` | % | 50 |
| Urgent threshold (interrupts work) | "Survival" `UrgentThreshold` | % | 80 |
| Stop eating/drinking below | "Survival" `StopBelow` | % | 10 |
| Relief per unit eaten/drunk | "Survival" `RestorePerUnit` | % | 25 (`UseSeconds` 1 s) |
| Hungry/Thirsty decay | none (they only fall by eating/drinking) | | — |
| Cold / Hot / Wet / Poisoned / Burned / Insane | Status component `EffectConfigs` → effect → fields below | | see next table |
Other: Survival supply `MaxSupplyPerType` 2, `RetryCooldown` 5 s; Unit `CarryCapacity` 10 ("Unit\|Gathering").
ST_Nomad → Surviving → task *Unit: Survive* → `Stand Gap` 15 cm (batch 2, new: gap to a resource's edge when walking there to eat / drink).

`EffectConfigs` per effect (columns = field names; times in s, amounts in %; there is no separate "need threshold" for these):
`ExposureSecondsToTrigger` = exposure time before the first roll · `BaseStartChance` = roll chance · `StartAmount` = % on start · `BuildPerSecond` · `DecayPerSecond` (only if `bDecays`).
| Effect | Decays | DecayPerSecond | ExposureSecondsToTrigger | BaseStartChance | StartAmount | BuildPerSecond |
|---|---|---|---|---|---|---|
| Cold | yes | 2 | 4 | 0.5 | 5 | 6 |
| Hot | yes | 2 | 4 | 0.5 | 5 | 6 |
| Wet | yes | 3 | 2 | 0.9 | 8 | 10 |
| Poisoned | no | – | 4 | 0.4 | 5 | 4 |
| Burned | no | – | 2 | 0.6 | 8 | 8 |
| Insane | no | – | 6 | 0.3 | 3 | 3 |
Also per effect: `ExposureCooldownPerSecond` 2 (exposure timer drain). Per status area actor (`ANomadsStatusArea`, "Status Area"):
`TimeMultiplier` (default 1), `BonusChance` (0). All are placeholders (short times on purpose).

## Fixes 2: `RestUntilFraction` (built)
- `RTS/NomadsUnit.h`: new `RestUntilFraction` (Unit|Stamina, default 1.0) + inline `GetRestUntilStamina()` (clamped above `TiredFraction`+0.01, else rest/tired would loop).
- `AI/NomadsUnitStateTreeNodes.cpp` Rest task ends at that stamina and logs "Rested to 80%". Default 1.0 = old behaviour.
- Playtest: set `RestUntilFraction` 0.6 on `BP_NomadsUnit`, make a nomad tired: log shows "Rested to 6x%" and it resumes work.

# Batch 2 (session behaviour-1, started 2026-12-21)

Batch 2 spec: Gathering, Stamina and resting, Survival. Batch mode: decide small things, log them.
Status: **built, PIE-script verified (see "Test results") and committed. Rest and haul numbers were changed by Batch 3.**

## What changes (plain words)
1. **Gathering:** 1 unit every **60 s**. Work done towards the next unit is **kept on the nomad** through rests and meals
   (lost only when its job changes), else a tired nomad could never finish a unit (see D1).
2. **Haul slowdown:** in bands, see "Batch 3", Item 2.
   Bag = hauled units / `CarryCapacity`; the personal supply doesn't count. Applied whenever the bag changes.
3. **Stamina:**
   - **When it rests, and until when:** see "Batch 3", Item 4.
   - **0 % = exhausted:** stops whatever it does (orders too) and rests. The order it was carrying out is **queued**;
     orders given while exhausted replace it (latest wins), and it starts again at the level in "Batch 3", Item 4. No queued order
     → rests to 100 %. Label `(exhausted)`; the Resting `next:` line shows the queued order.
   - **Rest speed 5/s** (0 → 100 in 20 s). Stamina scale is 0..`MaxStamina` (100), so 5 points/s.
4. **Survival:** a Thirsty / Hungry nomad can walk to a **Water / Plants resource** and drink / eat straight from it:
   1 unit per sip / bite (resource `Amount` −1, existing shrink / removal at 0), relief 25 %, 1 s each (as today).

## Decisions (tie-break: simpler option) — for review
- **D1** Gather progress lives on the nomad (`GetGatherProgress`). Why: gathering drains 5 stamina/s, so from full a
  nomad works 18–20 s, then rests; with progress reset on every rest it would never reach 60 s.
- **D2** "Carrying out a player order" = in the state of a move / meet / eat-at-stockpile order (Moving / Meeting /
  ordered Consuming), or holding an **ordered** gather job (incl. its delivery trips and the meals between).
  Own-choice jobs (wanderers) rest when tired ("Batch 3", Item 4).
- **D3** Exhausted starts at 0 %. Orders given then are queued until the level in "Batch 3", Item 4. Exhaustion with no
  order: rest to 100 %.
- **D4** One root StateTree transition **On Tick + *Unit: Should Rest* → Resting** covers the autonomous rest (at
  `TiredFraction` 25 %) and the forced 0 % rest from any state (orders too). *Should Rest* is false while already Resting, so it never re-fires. Idle / Wandering /
  Gathering keep their own copy (replacing *Is Tired*) so resting still comes before eating there. No new event tag.
- **D5** Eat / drink source order: own supply → the **nearer** of a stockpile or a Water / Plants resource (each within
  its range, both 100 m) → a nearby carrier. Work sites (POIs) never feed. No new player order (RMB a resource = gather, unchanged).
- **D6** Eating / drinking at a resource runs in `Unit.State.Consuming` (not Gathering): no gather knowledge, not "working".
- **D7** Labels: `(tired)`, `(exhausted)` while out of stamina, Resting `next: <queued order> (at <level>)`. Log lines:
  "Exhausted …", "Rested to …: resuming …", "Ate 1 Plants from a Plants resource".
- **D8** An autonomous rest's end (`RestUntilFraction`) is clamped to ≥ 1 % above `TiredFraction` (else rest and tired
  would loop). The after-order targets are only clamped to 1–100 %.
- **D9** New C++-only hook for knowledge-1 (optional, they need none per K10): `GetWorkingResource()` = the resource the
  nomad is working at (Gathering + in reach), same definition as K3.

## Numbers to watch (placeholders, user tunes)
- Ordered gatherer: works 100 → 0 % (20 s), rests 0 → 100 % (20 s): ≈ 120 s per unit.
  Own-choice gatherer: 25 ↔ 100 % (15 s work / 15 s rest) ≈ 120 s per unit.
- Full bag = 120 cm/s (haul bands, "Batch 3"); walking drains 10/s.
- Exhausted ordered walker: about 5 s walking / 10 s resting until it arrives. Comes from walk drain 10/s, regen 5/s, resume 50 %.

## Files (one header batch)
`RTS/NomadsUnit.h/.cpp` · `AI/NomadsUnitStateTreeNodes.h/.cpp`
(condition *Unit: Should Rest*; Harvest uses the unit's progress; Survive gets the resource source + `Stand Gap`) ·
`Survival/NomadsSurvivalComponent.h/.cpp` (source `Resource`, `ResourceSeekRadius`). No UPROPERTY removed or renamed.
`BP_NomadsUnit` overrides none of the changed values (name search, 2026-12-21), so new defaults apply; re-checked by script.
Dropped: the Producer's extra item (footprint from the collision instead of the mesh bounds, `Resources/NomadsResource.*`) was written, then cancelled by the Producer (a live tree test needs no code: cylinder root + non-colliding tree child, see `Notes/env-import.md`). Reverted; `Resources/` is unchanged.

## ST_Nomad edit (after the build, Editor slot)
1. Root: transition **On Tick → Resting**, condition **Unit: Should Rest** (forced rest at 0 %; autonomous meals at 10 %).
2. Idle, Wandering, Gathering: in the On Tick → Resting transition, replace *Unit: Is Tired* with **Unit: Should Rest**.
   (*Is Tired* stays in C++ = the 25 % label level, unused by the tree.)

## For other sessions
- knowledge-1: `IsTired()` means ≤ 25 % (`TiredFraction`). Eating / drinking at a resource
  = `Consuming` state. Ordered gatherers alternate 20 s work / 20 s rest. Optional `GetWorkingResource()` (D9).
- HUD: `GetTaskText()` shows `(exhausted)` instead of `(tired)` while out of stamina. "Min Stamina" cheat = exhaust a nomad.
- New Blueprint-readable getters: `IsExhausted`, `WantsToRest`, `GetActiveOrder`, `GetQueuedOrder` (enum `ENomadsOrderKind`),
  `GetGatherProgress`, `GetWorkingResource`.

## Test plan (Batch 2 numbers; rest and haul values were since replaced by Batch 3)
1. Readback on a PIE nomad: the batch-2 values in "Where to tune".
2. Haul: `add_carried` 5 / 10 → `MaxWalkSpeed` 250 / 100; bag emptied → 400.
3. Gather (stamina frozen): 1 unit after 60 s game time; interrupt at ~30 s (Min Stamina), let it resume → unit after ~30 s more work.
4. Tired: stamina 29 % → label `(tired)`, state not Resting. Idle nomad at 9 % → Resting → 100 % → Idle.
5. Ordered mover at 9 % keeps walking. At 0 % → Resting, log "Exhausted". New move order while exhausted → label
   `next: move (at 25%)`; ~5 s later it walks to the NEW goal.
6. Ordered gatherer exhausted → resumes the gather at 25 %.
7. Thirsty 60 % nomad near the lake (no supply, stockpile further) → walks, drinks: lake `Amount` −1 and Thirsty −25 per sip.
   Hungry nomad by grass → eats; grass with 1 left is removed.

## Test results (PIE script on Lvl_Gym, 4x time dilation, 2026-12-21)
1. Readback ✅ `BP_NomadsUnit` = new defaults (0.30 / 0.10 / 0.25 / 5 per s / 60 s / 0.25 / CarryCapacity 10 / walk 400;
   Survival ResourceSeekRadius 10000). ST_Nomad: Root + Idle / Wandering / Gathering *On Tick → Resting* = **Unit: Should Rest**.
2. Haul ✅ bag 5 → 250, bag 10 → 100, delivered → 400 cm/s.
3. Gather ✅ stamina frozen: 1 unit every 60.0 s (60.3 s, 120.3 s). Ordered gatherer: 5 s work / 5 s rest (exhausted),
   work kept through every rest (1.6 → 1.7 ... 21.8 → 21.9 s).
4. Tired ✅ 29 %: "(tired)", keeps working, `WantsToRest` false. 9 %: Resting at once, 9 → 100 % in 18.6 s.
   Own-choice gatherers cycle ~18 s work / 18 s rest.
5. Exhausted order ✅ walker at 9 % hits 0 % in < 1 s → Resting. A new move order while exhausted is queued (not started);
   at 25 % (~5 s) it walks to the NEW goal. Rests normally (10 % rule) once it arrives.
6. ✅ covered by 3: the ordered gatherer restarts the same gather at 25 %, work kept.
7. Eat / drink at resources ✅ thirsty 60 % next to the lake (no gather job): 3 sips, −25 each, lake 1000 → 997,
   log "Drank 1 Water from a Water resource". Hungry 60 % by grass: 3 bites from the nearest grass ("Ate 1 Plants from a
   Plants resource"). A resource's last unit removes it (existing depletion, seen in the run).
- Log: no errors from our code. CharacterMovement "max iterations" warnings = the 4x time dilation (test only).
- Editor: was not running when the slot was handed over (log ends 23:02:33 during a Python call, no crash report);
  relaunched 23:04, MCP fine.

## Observations for the user (no change made)
- A nomad with its own gather job eats / drinks only once the need is urgent (≥ `UrgentThreshold` 80 %): Resting → Gathering
  skips Idle, and Gathering's *Has Survival Need* is Urgent Only. Not new, but now visible: nomads at thirst 60-76 % kept
  gathering. Idle nomads act at 50 % (`ActThreshold`). Exceptions: after an ordered delivery (MS1 T3), and at night from
  lit sources (MS1 T5).

# Batch 3 (session behaviour-2, started 2026-12-22)
Feedback items 5 (bug), 4 (rest rules), 2 (haul bands + deliver order), 7 (watching). Status: **built, PIE-script verified 2026-12-22 (see 'Batch 3 test results') and committed. Eye-check: knowledge panel colours.**

## Published hook for interact-2 (RMB on stockpile)
```cpp
// RTS/NomadsUnit.h (public)
/** Player order: carry the hauling bag to this stockpile (patch or a pile's patch) and drop it off. Empty bag = no-op (logged). */
UFUNCTION(BlueprintCallable, Category = "Unit|Orders")
void OrderDeliverToStockpile(AActor* Stockpile);
```
`Stockpile` may be an `ANomadsResourcePatch` or one of its `ANomadsResourcePile`s (the unit resolves the pile's patch).
Null / not a stockpile → falls back to the nearest patch with room. Suggested controller rule: selected nomad with a
non-empty bag (`GetCarriedTotal() > 0`) + RMB on a stockpile → `OrderDeliverToStockpile`; empty bag → today's eat/drink
order (`ConsumeAtPatch`). interact-2 decides the controller side.

## Item 5 (bug): own-choice plant gatherer ignores a "gather water" order — ROOT CAUSE + FIX
- Cause: the nomad's **stand spot** (the place it claimed next to the plant) was kept when the order switched its job to
  the water. `IsInGatherReach(target)` then also said "in reach" on the claimed spot (gone since MS2 T2),
  and it only checked that the target is the current job, not that the spot belongs to it. So right after the order:
  root `Unit.Order.Gather` → Gathering re-selects its children (engine: the active parent is kept, children re-picked) →
  *Approach* sees "in reach" at once → *Harvest* starts "gathering" the lake from beside the plant. On screen: stands
  still, label Gathering, no unit for 60 s (progress was reset) = "neither gathers nor moves".
- Fix (`NomadsUnit.cpp`): `GatherResource` and `SetGatherTarget` drop the stand spot whenever the job changes to a
  different resource. Same job (e.g. resumed after a rest) keeps its spot and its progress.
- Test: nomad gathering a plant on its own → order it to the lake → log "Ordered: gather Water", "Heading to Water
  (ordered, N m)", it walks there and gathers.

## Item 4: rest rules (built on Batch 2's exhaustion/queue code)
| Situation | Rests until | Tunable (BP_NomadsUnit → Unit\|Stamina) |
|---|---|---|
| Acting on its own and tired (≤ 25 %) or exhausted (0 %) | 100 % | `Rest Until (Autonomous)` = `RestUntilFraction` 1.0 |
| Order given while tired/exhausted and acting on its own: MOVE-type (move, meet, eat/drink order, deliver) | 50 % then does the order | `Rest Until After Order: Move` = `ResumeOrderFraction` **0.5** (was 0.25) |
| Same, GATHER order | 100 % then gathers | `Rest Until After Order: Gather` = `ResumeGatherOrderFraction` 1.0 (new) |
| Carrying out an order and hits 0 % (exhausted) | move-type 50 % / gather 100 %, then carries on | same two values |
| Carrying out an order and tired (≤ 25 %) | no rest (tired never interrupts an order) | `TiredFraction` **0.25** (was 0.30) |
- One function decides every target: `ANomadsUnit::GetRestTargetFraction(ENomadsOrderKind)` (BlueprintPure). A per-nomad
  modifier (personality / age) goes there later; nothing else needs to change.
- `RestBelowFraction` (old 10 % rule) is UNUSED now (category Unit|Unused; kept so no saved value is lost).
- Orders that wait log "Tired: move waits until stamina is 50%" / "Exhausted: gather Wood waits until stamina is 100%";
  the Resting label shows `next: <order> (at 50%)`. Latest order wins. An order whose target is already reached runs at once.

## Item 2: haul slowdown in bands + deliver order
- `HaulSpeedBands` (Unit\|Movement, list, read in order; first band whose `Up To Fullness` covers the bag wins):
  ≤ 20 % → 1.0 · ≤ 50 % → 0.85 · ≤ 80 % → 0.6 · ≤ 100 % → 0.3. Bag = carried / `CarryCapacity` (10), supply not counted.
  So with 10 slots: 0-2 units full speed, 3-5 = 340 cm/s, 6-8 = 240, 9-10 = 120 (base 400). `MinHaulSpeedFraction` UNUSED.
- `OrderDeliverToStockpile(AActor*)` (signature above): sets a one-trip delivery flag + the stockpile, sends
  `Unit.Order.Deliver`. *Unit: Is Carry Full* passes while the flag is on, so the existing **Deliver** state runs with a
  part load; *Drop Off* goes to the ordered stockpile (`ChooseDropOffPatch`: ordered one if it can take something, else
  nearest with room) and clears the flag on exit. The gather job is KEPT: Deliver → Succeeded + Has Gather Job → Approach.
  Empty bag: log "Ordered: deliver, but the bag is empty", nothing else. New `ENomadsOrderKind::Deliver` (exhaustion queue works for it).

## Item 7: Watching
- New state `Unit.State.Watching`, condition *Unit: Wants To Watch*, task *Unit: Watch*.
- Decision: Idle / Wandering, every `WatchDecisionInterval` (5 s) roll `WatchChance` (0.3) if a nomad that is working
  (Gathering + in reach) is within `WatchStartRange` (500 cm); nearest worker is chosen.
- Watch: stops, faces the worker, log "Watching Nomad 3 gather Plants". No stamina use. Ends after a random
  `WatchMinSeconds`..`WatchMaxSeconds` (60..180 s) → "Finished watching …" → Idle (re-decides). Ends early when the worker
  gives up its gather job or is > 1.5 × `WatchStartRange` away (worker resting/delivering between bouts does NOT end it).
  Player orders (root events), needing rest (root *Should Rest*) and urgent needs (transition below) break it.
- Knowledge (my `Knowledge/` edit): learning by watching now ONLY in the Watching state, from the chosen worker, while it
  works within `WatchRange` 500 (20 % of its rate, incl. its x1.1 shared boost). Idle/wandering bystanders no longer learn.
- Knowledge panel: an entry growing right now is green with a tag: `[Doing]`, `[Doing] (Bonus: Shared)`, `[Watching]`,
  `[Affected]` (status effects incl. Tired). Colour `ActiveLineColor` on the Knowledge component. Uses the existing
  `FNomadsPanelLine.Color` (no HUD edit; if hud-morph-2's widget ignores Color, the text tags still show).

## Item 3 hook (sit animation, request from the Producer)
The unit provides: `RestingAnimation` (TSoftObjectPtr<UAnimSequence>, Unit\|Animation,
empty = stand), `GetRestingAnimation()` (null if unset/missing; soft ref so the build never depends on the asset),
`IsSittingToRest()` (Resting + standing still). The rig side is built: `FNomadBipedRig::UpdateMotion` plays it once at 1x,
holds the last frame and goes back to Stand on exit. How poses change now: "MS2 lane A", T23 to T25.

## ST_Nomad edit (Editor slot, after the build)
1. Root: transition **On Event `Unit.Order.Deliver` → Deliver** (the child state of Gathering), next to the other order events.
2. New top-level state **Watching**: tasks *Unit: Set State* (`Unit.State.Watching`) + *Unit: Watch*.
   Transitions: On Tick + *Unit: Has Survival Need* (Urgent Only = on) → Surviving; On Completed → Idle.
   (Resting is covered by the root *Should Rest* transition.)
3. **Idle** and **Wandering**: add On Tick + *Unit: Wants To Watch* → Watching, placed AFTER the Should Rest and
   Has Survival Need transitions (rest and needs come first) and before Idle → Wandering.
4. Set `RestingAnimation` on `BP_NomadsUnit` once Codex's `A_Biped_SitDown` exists (optional; empty = stand).

## Headers changed (one batch → full build + Editor restart)
`RTS/NomadsUnit.h` (enum value Deliver, USTRUCT `FNomadsHaulSpeedBand`, new UPROPERTYs, new functions; none removed or renamed;
default changes `TiredFraction` 0.30→0.25, `ResumeOrderFraction` 0.25→0.5), `AI/NomadsGameplayTags.h` (2 tags),
`AI/NomadsUnitStateTreeNodes.h` (1 condition, 1 task), `Knowledge/NomadsKnowledgeComponent.h` (`ActiveLineColor`, private fields).
Batch 2 confirmed `BP_NomadsUnit` overrides none of the changed defaults; re-check by readback in PIE.

## Decisions / assumptions (batch 3, for review)
- B1 Rest targets follow the order TYPE (move-type 50 %, gather 100 %) for both "order given while tired/exhausted" and
  "exhausted during an order" (Producer clarification). Meet, eat/drink order and deliver count as move-type.
- B2 Tired (25 %) replaces the old 10 % "decide to rest" level for autonomous nomads (user: "a tired nomad acting by itself rests until 100 %").
- B3 "Acting on its own" = no player order being carried out at the moment the new order arrives (`GetActiveOrder() == None`).
- B4 Watch chance 30 % per 5 s decision (user gave no number); placeholder.
- B5 Watching ends early if the worker gives up its job or walks > 750 cm away; it keeps watching through the worker's rests.
- B6 Watching transitions out: only urgent needs (as in Gathering); non-urgent needs wait until the watch ends.
- B7 Status effects get `[Affected]` in the panel (user's examples covered only tasks and watching).
- B8 Bystanders (idle, not in Watching) no longer learn by proximity — watching is now a choice, per the new rule.
- B9 Deliver order keeps the gather job and returns to it afterwards; a part-full bag is allowed (that's the point of the order).
- B10 Haul band edges: exactly 20 % full counts as the first band (≤).

## Where to tune (batch 3 additions; all on BP_NomadsUnit → Class Defaults unless noted)
| What | Where | Default |
|---|---|---|
| Tired level (label + autonomous rest) | Unit\|Stamina `TiredFraction` | 0.25 |
| Rest target, autonomous | Unit\|Stamina `Rest Until (Autonomous)` | 1.0 |
| Rest target before a move-type order | Unit\|Stamina `Rest Until After Order: Move` | 0.5 |
| Rest target before a gather order | Unit\|Stamina `Rest Until After Order: Gather` | 1.0 |
| Haul slowdown bands | Unit\|Movement `HaulSpeedBands` (Up To Fullness / Speed Multiplier) | 0.2/1.0, 0.5/0.85, 0.8/0.6, 1.0/0.3 |
| Watch start range | Unit\|Watching `WatchStartRange` | 500 cm |
| Watch chance per decision | Unit\|Watching `WatchChance` | 0.3 |
| Time between watch decisions | Unit\|Watching `WatchDecisionInterval` | 5 s |
| Watch length (random) | Unit\|Watching `WatchMinSeconds` / `WatchMaxSeconds` | 60 / 180 s |
| Sit animation while resting | Unit\|Animation `RestingAnimation` | empty (stand) |
| Watch learning range / share | Knowledge component `Watch Range` / `Watch Exp Fraction` | 500 cm / 0.2 |
| Green colour in the knowledge panel | Knowledge component `Active Line Color` | (110, 230, 110) |

## Test plan (PIE script after the build + ST edit)
1. Readback: values in the table above; ST_Nomad has the Deliver event, Watching state and Idle/Wandering → Watching.
2. Item 5: SetGatherTarget(grass) (own choice), wait until Harvest; GatherResource(lake) → stand point cleared, walks (distance to lake falls), gathers.
3. Haul: add_carried 2/3/6/9 → MaxWalkSpeed 400/340/240/120.
4. Deliver: bag 3, gather job set, OrderDeliverToStockpile(pile) → state Delivering, bag 0 at the stockpile, back to Gathering on the same job.
5. Rest: idle at 24 % → Resting → 100 %. Ordered walker at 24 % keeps walking; at 0 % → rests to 50 % → walks on. Ordered gatherer at 0 % → rests to 100 %.
   Tired idle nomad gets a gather order → log "Tired: gather … waits until 100%"; move order → "…50%".
6. Watching: WatchChance 1, interval 0.2 (test only), idle nomad 3 m from a gatherer → Watching, log line, stamina constant,
   knowledge "[Watching]" on the worker's tag, worker shows "[Doing]"; second worker on the same resource → "[Doing] (Bonus: Shared)";
   WatchMin/Max 5 s → back to Idle; move order mid-watch → Moving.

## Batch 3 test results (PIE scripts on Lvl_Gym, 2026-12-22; nothing saved except ST_Nomad)
Scripts: `Notes/behaviour-tests/st_edit_batch3.py` (ST edit, re-runnable), `verify_batch3.py` (2 calls, 4x time), `verify_batch3_focus.py`, plus 1x probes.
ST_Nomad read back: root `Unit.Order.Deliver` → Deliver (5th event); Watching = Set State `Unit.State.Watching` + Watch, Tick + Has Survival
Need (Urgent Only) → Surviving, Completed → Idle; Idle and Wandering: Tick + Wants To Watch → Watching (last). Compiles clean.
- ✅ Readback: tired 0.25, move 0.5, gather 1.0, autonomous 1.0, bands 0.2/1.0 0.5/0.85 0.8/0.6 1.0/0.3, watch 500 / 0.3 / 5 s / 60-180 s.
- ✅ Haul bands: bag 2 → 400, 3/5 → 340, 6/8 → 240, 9/10 → 120, empty → 400 cm/s.
- ✅ Item 5: gathering a plant, ordered to the lake 52 m away: not "working" the lake at once, walks ("Heading to Water (ordered, 52 m)") and gathers it (87 cm from the shore).
- ✅ Deliver order: 3 Wood + rock job → Delivering → "Delivered 3 Wood" → back to Gathering the same rock. Empty bag → log only.
- ✅ Tired ordered walker (24 %) keeps walking; tired idle nomad rests to 100 %.
- ✅ Tired on its own + gather order → "Tired: gather Rock waits until stamina is 100%"; + move order → "…50%"; both start at their target (log "Rested to 50%", "Resuming order").
- ✅ Exhausted ordered walker (1x probe): 0 % → Resting (queued MOVE) → at 50 % Moving again → arrives → tired → rests to 100 % on its own.
- ✅ Ordered gatherer: exhausted at 0 % → rests to 100 % → gathers again (log cycle).
- ✅ Watching (1x probe): Idle 4 m from a worker → Watching in 1 s, target = that worker, log "Watching Nomad 11 gather Rock", knowledge
  `WatchedWorker` = worker and its Rock entry grows (0.742 → 0.772 at 4x over 2 s), stamina flat while watching, "Finished watching Nomad 11 (6 s)",
  then decides again; move order → Moving at once, watch target cleared. Shared boost: worker rate 0.01833 = 1/60 × 1.1 with 2 on one rock.
- Not checkable by script: the green colour + tags in the knowledge panel (GetSidePanelLines isn't Blueprint-exposed) → playtest eye-check.
- First-run FAILs were test faults (4x speed let tired nomads rest above 25 % before the order; goals too close / watcher already had its own job); fixed tests above.

## Observation for the user (no change made)
- A wanderer within `ResourceSightRadius` (5 m) of a resource usually TAKES a job there instead of watching (the Wander task grabs
  resources on entry, before Watching's roll). Watching therefore shows up mostly for idle nomads 5+ m from the resource, or
  near work the wanderer can't take. If you want more watching, raise `WatchChance` or lower `ResourceSightRadius`.

# MS1 T3 (session behaviour-3, started 2026-12-22)
**Done:** code for T3 and the animation hooks, built, QA tested, committed (`6487b05`); closed with MS1.
**Files:** `RTS/NomadsUnit.h/.cpp`, `AI/NomadsUnitStateTreeNodes.h/.cpp`, `Survival/NomadsSurvivalComponent.h/.cpp`,
`Appearance/NomadBipedRig.h/.cpp`, `Appearance/NomadBipedAppearanceComponent.cpp`.
No ST_Nomad change (the existing Consume event and Surviving state are reused).

## Stockpile: deliver, then eat or drink
- RMB with a loaded bag → delivery as in Batch 3 → *Unit: Drop Off* calls `StartMealAfterDelivery(Patch)` → a need at or
  above `ActThreshold` → event `Unit.Order.Consume` → Surviving → back to the gather job (kept), else Idle.
- Meal source: the stockpile, else the personal supply, else (MS2 T3) the nearest other stockpile, plant or water within 100 m, or a carrier. Only the needier of Water / Plants (same as the empty-bag order).
- Counts as part of the order: tired doesn't interrupt it; if exhausted it rests and resumes, job still kept.
- Only an ORDERED delivery does this; a full-bag trip of the nomad's own and the empty-bag order are unchanged.
- Fixed on the way: RMB on a stockpile while already in Deliver lost the order's flag (state re-entered).

## Hooks for other lanes (`ANomadsUnit`)
- `GatherAnimation`, `CollapsedAnimation` (BP_NomadsUnit → Unit|Animation; empty in code, set on the Blueprint) + `GetGatherAnimation()`,
  `GetCollapsedAnimation()`, `IsGatheringInPlace()`.
- `IsCollapsed()`, `IsDead()`: live since T4.
- `GatherAnimation` loops on the biped while standing in reach of a resource (not a work site, not walking there, not
  delivering). Which animation goes with what: `GetPoseAnimation`, see "MS2 lane A". `CollapsedAnimation` loops while collapsed
  (empty = the resting animation, held).

## Where to tune (MS1 T3)
| What | Where | Default |
|---|---|---|
| Need level that makes it eat / drink after a delivery | BP_NomadsUnit → Survival `ActThreshold` | 50 % |
| Gather animation (looped, 1x) | BP_NomadsUnit → Unit\|Animation `GatherAnimation` | `A_Biped_Gather` |
| Collapse pose | Unit\|Animation `CollapsedAnimation` | `A_Biped_Collapse` |

## Assumptions (for review)
- One need per delivery (the higher one), even if both are 50 %+.
- Work sites (POIs) don't play the grab: the target is about the four resource types.
- A partly accepted delivery (stockpile full) can still be followed by a meal; the leftover stays in the bag.

## Test for QA
1. Loaded nomad (gather job), Thirsty 60, stockpile with Water: RMB order → bag empty, then `drinking` to < 10, then back to the job.
2. Same, needs under 50 → delivers, no meal, back to the job. Empty bag → eats / drinks as before (job dropped).
3. Stockpile without Water, supply has Water → drinks from supply after delivering.
4. Order given while standing on the stockpile, and while already delivering a full bag: same result.
5. Set `GatherAnimation` to any biped clip on a PIE nomad: loops only while gathering in reach; stops on full bag, new
   order, resource gone, rest.

# MS1 T4 (session behaviour-3, started 2026-12-23): collapse and rescue
Plan: `Notes/ms1-behaviour-plan.md`. **Done:** built, ST_Nomad edited, compiled and saved (`Notes/behaviour-tests/st_edit_ms1.py`),
committed (`594c6eb`); closed with MS1.
**QA:** round 1 passed on build 6: both bugs fixed, free helpers walk within 1.4 s, 2-day soak with no orders 12/12 alive (build 5: 11 dead).
A tired helper (20 % stamina) can run out on the way, rest 20 s and then finish (target up after 26 s). The user's answer at the MS1
review (2026-12-23): "Yes, late is better than never" = stays as it is. Also in: discovery-1's lines 1-3 (`Notes/discovery-memory.md`).
**Files:** `AI/NomadsGameplayTags.*`, `AI/NomadsUnitStateTreeNodes.*`, `RTS/NomadsUnit.*`, `RTS/NomadsRTSController.*`,
`Survival/NomadsSurvivalComponent.*`, `Appearance/NomadBipedAppearanceComponent.cpp`, `Content/Nomads/AI/ST_Nomad.uasset`.

## What happens
- Hungry or Thirsty at 100 % → **collapses** from any state (orders, "held" too). Job, orders and gift dropped; bag and supply stay.
  It can be selected but ignores orders. The tree is stopped; `GetUp` restarts it.
- Who helps, the 10 s hand-over, waiting and calling: replaced by MS2 T4, see "MS2 lane A" at the end.
- It takes 1 unit from its supply or bag, else fetches from a stockpile, and hands it over. Need −25 %. Both needs at 100 % → two trips.
- No help in 180 s → **dies**. Body stays: no selection, orders, collision, brain or ticks (except the pose).
- RMB on a collapsed nomad = rescue order for all selected, any distance; the gather job is kept and resumed.
- A finished delivery / meal / rescue order now falls back to the ordered gather job (before, it counted as the nomad's own choice).

## For other features
- `IsDead()` / `IsCollapsed()` are live: the HUD list and panel filter on `IsDead()` (lane B). `IsDown()` = either (C++).
- New: `ENomadsOrderKind::Rescue` (last), tags `Unit.State.Collapsed / Dead / Rescuing`, `Unit.Order.Rescue`,
  `ANomadsRTSController::DropFromSelection`.
- QA hooks: `status.set_amount`, `status.set_frozen` (also stops the death timer), `survival.add_supply`,
  `set_editor_property('collapse_seconds_to_death', n)`, `rescue_nomad`, `get_seconds_until_death`, `is_collapsed`, `is_dead`.

## Where to tune (T4; BP_NomadsUnit → Survival unless noted)
| What | Setting | Default |
|---|---|---|
| Need level that collapses | Survival\|Collapse `CollapseThreshold` | 100 % |
| Time to die | Survival\|Collapse `CollapseSecondsToDeath` | 180 s |
| Who notices, time to hand over | see "MS2 lane A" | |
| Wait after a failed rescue | Survival `RetryCooldown` | 5 s |
| Relief from the one unit | Survival `RestorePerUnit` | 25 % |
| Collapse pose | Unit\|Animation `CollapsedAnimation` (empty = resting animation) | `A_Biped_Collapse` |
| Close enough to hand over | ST_Nomad → Rescuing → Unit: Rescue `GiveReach` | 120 cm |

## Assumptions (for review; where to change)
- A1 Helpers bring only supply, bag or stockpile units, not from a lake or plant, so a nomad can die beside a lake · `FindRescueSupply`.
- A2 Its own supply doesn't save a collapsed nomad · `Collapse`.
- A3 The dropped order doesn't come back after a rescue · `Collapse`.
- A4 Each unit restarts the 180 s · `GiveRescueUnit`.
- A5 A helper gives its last unit, even when needy · `FindRescueSupply`.
- A6 A tired helper rests after the rescue · `WantsToRest`.
- A27 A rescue from the stockpile takes 2 units, gives 1, the helper keeps 1 (QA Q2; Producer: fine) · `FNomadsRescueTask`.
- A28 The "Set State" task in ST_Nomad "Rescuing" has an empty tag (the edit script's write did not take). The code sets the state instead, so
  no asset edit is needed; fill the tag when the tree is next edited · `FNomadsRescueTask::EnterState`.
- A7 Bag and supply of the dead are lost · `Die`.

## Test for QA (build 2)
1. 100 % in Idle, Moving, Gathering, Resting, Watching, Held → collapsed within 0.2 s, no order left, moves < 5 cm in 5 s, all orders
   ignored. 99 % → nothing.
2. Rested helper 10 m away with 1 Water → target up within 25 s, Thirsty 75 ± 1, helper supply 0. Again with the Water only in its bag,
   and only in a nearby stockpile.
3. (Replaced by MS2 T4: every nomad that notices goes.)
4. All others held → dead at 180 ± 1 s, again with the setting at 5. Both needs 100 % → up only after the second unit. A second
   collapse behaves the same; pose plays each time, no stuck pose after getting up.
5. Dead: not selectable, `issue_meet_order` does nothing, controller gone, body moved < 5 cm, a nomad ordered across passes over it. Log clean.
6. Ordered gatherer: RMB on a collapsed nomad → rescues → back to the same job, still counted as ordered.
7. Soak: 12 nomads, 2 days at 16x, no orders: most of the tribe lives (round 1 goal); report collapses, rescues, deaths.
8. Round 1 (build 6): a free helper that gathers, wanders, watches, or rests tired (not exhausted) → `get_unit_state` Rescuing and walking
   within 2 s. After an ordered rescue the order ends (`get_active_order` NONE, or GATHER with its old job). At night the helper keeps going.

## Why the tribe starved (round 1)
Nomads only looked 15 m for water and food. Lvl_Gym has one lake, 8–15 m from the spawn and up to 60 m from the plants where they end up,
and both stockpiles start empty, so they never drank. Both ranges are now 100 m. Needs rise at the same speed for everyone, and there is no
setting for a random start or rate, so they still get thirsty in the same second.

# MS1 T5 (session behaviour-3, started 2026-12-23): night light
**Done:** code (`.cpp` only: `RTS/NomadsUnit.cpp`, `AI/NomadsUnitStateTreeNodes.cpp`, `Survival/NomadsSurvivalComponent.cpp`). Built, committed, closed with MS1.
**QA:** T5 41/41 plus one intermittent stall. **Fix round 1** passed QA on build 7 (2026-12-23). No ST_Nomad change.

## What happens
- Dark, and the map has a light: a nomad without an order walks to the nearest one ("Getting dark: heading to the light (12 m)"),
  also when tired. Exhausted (0 % stamina) rests where it stands first.
- Inside it strolls, rests, watches and takes only lit work. Its own job in the dark is **paused, not dropped**, and goes on in the morning;
  same for a full bag with the stockpile in the dark. Lit = the resource's or stockpile's nearest point to the light.
- Need 50–79 %: lit sources, own supply or a carrier close by. 80 %+ and none of those: goes into the dark, then comes back.
- No walkable path to the light: the "heading to the light" line is written once that night; it keeps retrying quietly.
- Fixed (round 1): a nomad just past the lit edge could freeze there. Wandering took a nearby resource the moment it started, which ended the
  step before it could walk. Outside the light at night it no longer takes work until it is inside · `MayPickUpWork`.
- Ordered nomads ignore the night. Rescues go into the dark. No light on the map: as by day.
- Hooks: `must_stay_in_light`, `should_go_to_light` (and the sky's `set_hour`, `hold_clock`, `is_lit`).

## Where to tune (T5)
| What | Where | Default |
|---|---|---|
| How much of the lit circle it strolls in | BP_NomadsUnit → Unit\|Night `LightRoamFraction` | 0.8 |
| Need that sends it into the dark | Survival `UrgentThreshold` | 80 % |
| Wait after a failed walk to the light | Survival `RetryCooldown` | 5 s |
| How dark counts as night / light size | the sky actor's `DarkDaylight` / campfire settings (`Notes/weather-panel.md`) | |

## Assumptions (for review; where to change)
- A8 A nomad sent into the dark walks back once it has arrived · `ShouldGoToLight`.
- A9 Own jobs in the dark are paused, not dropped · `CanDoGatherJob`.
- Left as it is (user via Producer, 2026-12-23): at dawn a nomad may choose a new job instead of the paused one.
- While a job is paused it takes no other job, not even a lit one · `MayPickUpWork`.
- A job that goes dark is left at once, also from inside the light (the plan only moved nomads standing outside) · `ShouldGoToLight`.
- A nomad doesn't walk into the dark to watch a worker · `TryChooseWatchTarget`.

## Test for QA (build 3)
1. Hour 0, 12 orderless nomads, empty bags, within 40 m → all lit within 90 s, then for 180 s. Allowed outside: eating at 80 %+, rescuing,
   working at a lit resource.
2. Move order 20 m into the dark → arrives within 1 m, then returns. Ordered gatherer in the dark → same job after 120 s.
3. Own job in the dark, hour 12 → 0: job kept, not worked on; hour 8 → working on it within 60 s. Same with a full bag and a dark stockpile.
4. Thirsty 60, only dark water → stays. 85 → goes, drinks, lit again within 90 s. Tired 20 % in the dark → light first, then rest. 0 % → rests in place.
5. `CampfireIntensity` 0 + `apply_campfire_settings` → `must_stay_in_light` false for all. No nomad changes state more than 10 times in 60 s.
6. Round 1 (build 7): thirsty 85 with only dark water, several runs → always lit again (QA_CASE=needs). A nomad with no path to the light
   writes "heading to the light" once per night.

# MS1 T6 (session behaviour-3, started 2026-12-23): action tags, boredom and personal space
**Done and passed QA** on build 7 (2026-12-23): tags, boredom, "(bored)" label, personal space. No asset change.

## Action tags (user's rule; words in `design-briefs.md`, "Action tags and boredom")
Every action has two tags, worked out from the current state when asked (never stored):
`get_action_source()` = Autonomous / Ordered · `get_action_kind()` = Survival / Enrichment / Forced (`ENomadsActionSource`, `ENomadsActionKind`).
One function decides both: `ANomadsUnit::GetActionTags`. A new action gets its tags there.
- **Ordered** only while doing the very thing asked (a meal, rest or delivery on the way is Autonomous).
- **Survival:** resting, eating, drinking, rescuing, going to the light; gathering Water while Thirsty or Plants while Hungry (50 %+);
  an ordered delivery while needy (a meal follows); meeting someone who can spare what it needs.
- An ordered gather reads Ordered / Forced while gathering (fixed in round 1, build 7).
- **Forced:** otherwise, while an order is active or waiting. **Enrichment:** otherwise.

## Boredom (only Enrichment and Forced; checked at the moment it would strike)
- **Gathering** (one hidden roll per job): about 3 in 4 nothing; else after a random number of units it **wanders off** or **delivers the part load**.
- **Move / meet / deliver orders, watching, work sites** (one hidden roll per action, 5 %): at a random moment it drops it and wanders off, bag kept.
- The job or order is gone ("Got bored of gathering Wood: wandering off (dropped your order)", "Got bored of walking there: ..."). For 60 s it
  picks up no job by itself; orders work as always.
- Before resting by its own choice, with a nomad within 5 m: sometimes walks 5–10 m to a freer spot first ("Wants some space").
- **Label:** the task text gets " (bored)", like " (tired)" ("Wandering (tired, bored)"), from the moment it is bored until `BoredPauseSeconds`
  is over (a bored delivery: at least until it arrives) or it gets a new order. Both texts are built in `NomadsUnit.cpp`: `GetTaskText`
  (floating header above each nomad, character panel "Task:") and `UpdateStateLabel` (3D debug label). The nomad list shows names only.
- Each nomad has two hidden factors (patience, space), visible only in the Details panel during play.

## Where to tune (T6; BP_NomadsUnit → Unit\|Boredom)
| What | Setting | Default |
|---|---|---|
| Chance per gather job: wander off / deliver part | `WanderOffChance` / `DeliverPartChance` | 0.125 / 0.125 |
| Chance per move, meet, deliver order, watching spell or work-site job | `OtherBoredChance` | 0.05 |
| Work sites: bored within this much work | `OtherBoredSeconds` | 30 s |
| Chance to move away before resting | `SpaceBeforeRestChance` | 0.25 |
| No own job after getting bored | `BoredPauseSeconds` | 60 s |
| "Too close" / furthest spot | `SpaceMinDistance` / `SpaceMaxDistance` | 500 / 1000 cm |
| How much nomads differ (0 = all the same) | `PersonalityVariation` | 0.5 |

## Assumptions (for review; where to change)
- Decided by the user (2026-12-23): rescuing is Survival; a need counts as Survival from 50 % (`ActThreshold`) · `GetActionTags`.
- A10 Resting, eating and drinking count as Survival even when ordered without a need (they never bore either way).
- A11 1 in 4 split evenly; space also 1 in 4; own jobs bore too · settings above.
- A23 The moment for orders and watching = 10–90 % of the expected time (straight-line walk, or watching time) · `RollActionBoredom`.
  Work sites have no end, so `OtherBoredSeconds` caps it.
- A24 A delivery the nomad makes before an order (tagged Forced) has no roll of its own; only the gather job's deliver-part roll.
- A25 "Meets or wanders by own choice": wandering and idling have nothing to drop; nomads do not meet by themselves.
- A26 A refused order (deliver with an empty bag) leaves "(bored)" on; an order ends the word but not the no-own-job pause · `ReleaseHold`.
- A chance set to 0 is never and set to 1 is always, whatever the nomad's factor · `PersonalChance`.
- A part delivery that gets interrupted (night, order) is not retried; the load stays in the bag · Drop Off `ExitState`.
- The walk for space gives no rest (stamina refills once it stops) · `FNomadsRestTask::Tick`.

## Test for QA (build 5; step 7 needs build 6)
Tests of other features: set `other_bored_chance` 0, or an order is sometimes dropped at random.

1. `roll_boredom` 400× per nomad (empty bag, 30+ resource) → share 0.25 × its factor ± 0.07; factors differ. All three chances 0 → never bored by anything.
2. `wander_off_chance` 1 → bag never fills, job gone, log line, no own job for 60 s. Only `deliver_part_chance` 1 → part load reaches the
   stockpile. Ordered: "dropped your order".
3. Chance 1, Thirsty 60 + Water order → never bored, 10 units. Hungry + Plants the same. Thirsty + Wood → bored.
4. `other_bored_chance` 1: long move order, meet order, deliver order, watching, work-site job → each dropped partway, log line, bag unchanged, then
   wanders. Deliver order while Thirsty 60 → delivered, never bored. Move order given at Tired 0 → still bored after the rest, not during it.
5. Tags (`get_action_source`, `get_action_kind`): own Water gather not thirsty = Autonomous/Enrichment, thirsty = Autonomous/Survival;
   ordered Wood gather = Ordered/Forced, its rest = Autonomous/Survival; ordered drink while thirsty = Ordered/Survival; watching = Autonomous/Enrichment.
6. `pick_space_spot` 400×, neighbour 2 m away → 0.25 × factor ± 0.07, 5–10 m. Neighbour at 20 m or chance 0 → never. Real rest with
   chance 1 → walks, then rests to 100 %.
7. `get_task_text` ends in "(bored)" after a drop, also during a bored delivery; gone after 60 s, or at once on a new order (the pause still
   holds after a move order). Tired and bored → "(tired, bored)".

# MS1 T13 (session behaviour-3, started 2026-12-23): nomad names
**Done:** code (`RTS/NomadsUnit.h/.cpp`), built, passed QA, committed, closed with MS1.
- At level start each nomad gets a random nature word, no two alike (Reed, Ember, Ash...). A name set by hand stays.
  List, panel, bars and log all read `GetNomadName()`, so no other file changed. `NomadNumber` still sorts the list.

| What | Where | Default |
|---|---|---|
| The words to pick from (empty list = "Nomad N") | BP_NomadsUnit → Unit\|Identity `NameWords` | 38 words |

## Test for QA
12 nomads → 12 different words from the list, different on a second start; same name in the list row, info panel, bars and log lines.

# MS1 T12 (session behaviour-3, started 2026-12-23): one log line per action
**Done:** code (`Log/NomadsActivityLogComponent.*`, `RTS/NomadsUnit.*`, `AI/NomadsUnitStateTreeNodes.cpp`,
`Survival/NomadsSurvivalComponent.*`). **Passed QA on build 9** after fix round 2 (37/37, 2026-12-23), committed (`5a9cfd7`), closed with MS1.
A "Heading to …" line of an action still under way is not a leftover (lists are newest first).
The line reads "Heading to Rock" until gathering **ends**, also after arrival. A test should count it as a bug only if the nomad has left that state.

## How it works
A line appears when an action starts, is **rewritten** with the result, and gets the time added when the action ends. So there is no
separate "Resting for 12 s" line. `LogAction(State, Text, Tail)` on the nomad does this; `AddLogEntry` is for stand-alone lines.

| Action | Before | Now |
|---|---|---|
| Rest | "Rested to 100%" + "Resting for 12.0 s" | "Rested to 100% by resting for 12.0 s" |
| Gather | "Heading to Rock…" + "Gathered 3 Rock in 20.0 s" | "Gathered 1 Rock (60 s of work)", one line per unit (MS2 T9) |
| Deliver | "Heading to stockpile…" + "Delivered 3 Wood" + "Delivering for 8.0 s" | "Delivered 3 Wood in 8.0 s" |
| Eat / drink | "Thirsty 60%: heading…" + "Drank 1 Water" ×3 + "Consuming for 6.0 s" | "Thirsty 60%: drank 3 Water from the stockpile in 6.0 s" |
| Move order | "Ordered: move to target…" + "Moving for 3.0 s" | "Ordered: move to target (5 m away), took 3.0 s" |
| Meet | "Heading to Reed" + "Met Reed: …" + "Meeting for 5.0 s" | "Met Reed: …, took 5.0 s" |
| Watch | "Watching Reed…" + "Finished watching" + "Watching for 12.0 s" | "Finished watching Reed (12 s)" |
| Rescue | "Going to help Reed" + "Rescued…" + "Rescuing for 14.0 s" | "Rescued Reed with 1 Water after 14.0 s" |
| Gather, no unit finished | "Heading to Rock… for 19.7 s", "Gathering for 15.0 s" | "Heading to Rock…" stays, nothing is added (work site: "Worked for 19.7 s") |
| Deliver, not finished | "Heading to stockpile… for 7.6 s" | "Stopped on the way to the stockpile after 7.6 s" |
| Meet or meal, not finished | "Heading to Reed… , took 5.0 s" | "Stopped on the way to Reed… after 5.0 s" (same for a meal) |
| Rest, interrupted | "Resting for 17.2 s" | "Rest cut short after 17.2 s" |
| New eat/drink order during a meal walk | old "Thirsty 60%: heading to a Water resource" stays | replaced by the order's line |
| Collapse end | "Saved by Ash" + "Back on its feet" + "Collapsed for 20.0 s" | "Saved by Ash (1 Water): back on its feet after 20.0 s" |

## Assumptions (for review; where to change)
- A "pair" is two lines that record the same thing. Lines that say **why** stay: exhausted / too tired / waits until, got bored,
  the collapse warning, orders that wait for a rest.
- A finished line replaces the order or "Heading to…" text, so "ordered / own choice" is not repeated after the result.
- A nomad re-ordered while already gathering gets the order line and separate "Gathered" lines · `FNomadsHarvestTask`.
- A delivery that takes no time still says "in 0.0 s".
- A new order of the same kind removes the old "Heading to …" line · `LogAction`.
- Discovery's "Remembers …" lines are unchanged.
- The Output Log (`LogNomads`) still prints every step.

## Test for QA
Each row of the table: the "Now" line appears and no "<State> for X s" line with it. "Heading to …" is expected while that action runs. "Idle for X s" and "Wandering for X s" stay (one line).
Old test text still present while its action runs: "Watching X gather Rock", "Finished watching", "waits until stamina is".

# MS2 lane A (session behaviour-4, started 2026-12-23)

**Done:** T2, T3, T4, T6, T9 (log lines, boredom roll), T11, T12, T23, T24, T25, and the code of T5 and T22. In build 3 (2026-12-23 19:46 UTC),
committed (`0a77518`), not pushed. Open: the user's playtest ("By eye" at the end).
**QA:** T2 on build 3, 3 runs, all green. T3 6/6 on build 1. On build 2: T4 22/22, T6 15/15, T5 + T22 123/123, T9 to T25 28/28 for a cat, a dog and
a rabbit, bored clip and 100 % roll 6/6.
**Not mine:** clips and their assignment on `BP_NomadsUnit` (Codex), the resource name in the panel (lane B).

## For other features
| Use | What it gives |
|---|---|
| `GetRescueStage()`, `IsCallingForHelp()` | Helping, waiting or calling: for HUD and icons |
| `IsPlayingAction()`, `AreFeetHeld()` | a one-time movement plays; it can't walk until that ends |
| `GetPoseAnimation`, `GetWalkAnimation` | the clip a nomad wants now, for the appearance code |
| `PlayTake`, `PlayGive`, `FaceTowards` (C++) | show a pick-up or hand-over, turn at once |
| `UNomadsStatusComponent::GetNeedSpeed(effect)` | this nomad's own hunger or thirst speed (1 = normal) |
| `ANomadsResourcePatch::GetPileLocation(type)` | where a type's pile or barrel stands |
| `ANomadsUnit::PickRestCompanion` | rolls the chance; who to sit next to, and the spot |
| `ANomadsEnvProp` *Is Light Source* | nobody walks or rests inside it |

StateTree: no new tags, states or transitions in MS2; `ST_Nomad` was not edited. The tasks *Unit: Rescue*, *Rest*, *Harvest*, *Drop Off* and *Survive* and the
condition *Unit: Should Rescue* do more than in MS1. An order still enters through its `Unit.Order.*` event.

## T4: rescue
- Once per second every nomad checks: do I **see** a collapsed one (same sight as the fog: 15 m, 4 m in the dark), or **hear** someone call
  for one (40 m)? Then it goes, whatever it does: gathering, eating, tired, resting, ordered. Everyone who notices goes.
  Not: down, held, out of stamina, already helping, or urgently hungry / thirsty itself (80 %+) with nothing to give.
- **Has something** (supply, bag; a stockpile only if nobody else is bringing something): helps for 10 s, the target gets 1 unit.
- **Has nothing:** waits about 2 m away, faces the target and calls. It stops calling while help is on the way, and helps as soon as it can.
- **Afterwards** a player order goes on where it was ("Order paused to help"), a gather job too. Its own strolling or watching starts afresh.
- A new order during a rescue: starts after the hand-over ("Helping first, then: ..."); while it only waits, it obeys at once.
- Code: `FindRescueTarget` (who notices), `SuspendOrder` / `ResumeSuspendedOrder`, task *Unit: Rescue*.

## T3: needs with nothing at hand
After an ordered delivery: stockpile → own supply → nearest other stockpile, plant or water (100 m) → carrier → back to the job. `ChooseMealAfterDelivery`.

## T5: collapsed and dead (code part)
`CollapsedAnimation` loops, `DeadAnimation` plays once and is held. For the HUD: `IsDead()`, `GetNomadName()`, `GetActorLocation()`,
`GetTaskText()` = "Dead". The body stays in the level.

## T6: fires
`ANomadsEnvProp` with *Is Light Source* gets a blocker as wide as its mesh when the game starts: no walking through, and a hole in the NavMesh,
so paths and resting spots stay outside. An order onto a fire ends beside it. The player's click is snapped to walkable ground first
(`CursorNavSnapExtent`, 2 m); `MoveToLocation` called directly with a point inside a fire fails at once, so scripts must use `issue_move_order_to`.

## Animation settings (`BP_NomadsUnit` → Unit\|Animation; empty = as before)
`GetPoseAnimation(bOutLoop)` is the one place that picks the pose, `GetWalkAnimation()` the walk.
All are assigned.
| Setting | Plays |
|---|---|
| `DeadAnimation` | dead, held |
| `CollapsedAnimation` | collapsed, loops |
| `RescueAnimation` | during the 10 s, loops |
| `CallForHelpAnimation` | while calling, loops |
| `ConsumeAnimation` | eating or drinking, loops |
| `BoredAnimation` | bored and idle, loops |
| `LoadedWalkAnimation` | walking with a bag from half full |
| `TiredWalkAnimation` | walking tired |
| `DropOffAnimation`, `TakeAnimation`, `GiveAnimation`, `GetUpAnimation`, `StandUpAnimation` | once, see T23 to T25 |

## T2: why nomads gathered in empty space (proven, build 9)
Only rocks shrink sideways while they are gathered. A nomad on its claimed spot counted as "in reach" for ever, so the rock shrank away from it:
338 of 470 samples too far, up to 92 cm (own choice: 2317 of 3167, up to 102 cm). Wood, plants and water: always within 60 cm.
Test: `Notes/ms2-behaviour-tests/verify_t2_gather.py`.

**Fix:** only the real gap to the edge counts (`IsInGatherReach`); nomads walk up to the edge instead of stopping at 60 cm; when a rock shrinks
away they step closer and stop working meanwhile (`FNomadsHarvestTask`, up to 4 tries, then the job is dropped with a log line).

**Facing:** a nomad turns to its resource all through its work, not only on arrival (`FNomadsHarvestTask::Tick`). Reason: once, in 1 of 2 QA runs on
build 2, samples showed gathering with the back to a rock (40 of 889, about 2 s if it was one nomad). **Cause not found:** 3 probe runs with 776 arrivals
never showed it again. Not seen in 3 runs on build 3, which doesn't prove it gone. If it returns, `verify_t2_gather.py` writes who, where and what (`away_log`).
**Open:** "gave up on ..." after 4 tries, 1 to 11 times per T2 run, mostly at crowded small rocks and grass; ordered jobs are dropped too. The 4 tries
can be used up within 0.2 s, so it never waits for a free place. Cause not proven; not changed (`FNomadsMoveToResourceTask`).

## T12: personal hunger and thirst
Each nomad rolls two fixed speeds at the start, one for hunger and one for thirst, within ±15 %. `UNomadsStatusComponent::GetNeedSpeed` is the
one place to plug in traits, knowledge and personality later. Only the slow rise over time is scaled, not a Hungry or Thirsty area.

## T11: resting near someone
Resting by its own choice, a nomad first asks: is there someone in sight that I can still reach on my stamina? 30 %: it sits down 1.8 m from
them, facing them ("Resting near Ash (5 m away)"). Otherwise the old question: own space or here. `PickRestCompanion`.

## T9: log lines when gathering
One line per unit: "Gathered 1 Rock (60 s of work)". The time is the work for that unit, rests and walks left out. No "No Rock yet" lines and no
sum at the end. The "Heading to Rock" line is replaced by the first unit.

## T23 to T25: movements shown once
- `PlayAction(clip, hold feet)` on the nomad plays a clip once and `IsPlayingAction()` says how long to wait. The length is the clip's own.
- **Drop-off, take:** goods change hands first, then the nomad faces the pile and plays the clip. Walking off or a change of state (order, rescue,
  need, collapse) cuts it. Take also plays when it fills up after a meal at the stockpile, and when it fetches something for a rescue.
- **Give:** the giver stops for it and faces the other one. Not while sitting, helping in a rescue, or busy with another movement.
- **Getting up, standing up, giving hold the feet:** walk speed is 0 until the clip ends (`AreFeetHeld`). The brain runs on, so an order is taken
  at once and the walk starts right after.
- **No snaps:** `UNomadBipedAnimInstance` keeps the last pose shown and fades every new animation in from it (0.2 s), also halfway through a
  movement. Never call `SetAnimationMode` or `PlayAnimation` on the Torso: that puts the engine's player back, which can't fade.

## Where to tune (MS2)
| What | Where | Default |
|---|---|---|
| Hand-over time | BP_NomadsUnit → Survival\|Collapse `RescueSeconds` | 10 s |
| How far a call is heard | `CallRange` | 4000 cm |
| Gap while waiting | `RescueWaitDistance` | 200 cm |
| Sight | the fog's `VisionRadius`, `NightVisionRadius` (`Discovery/`) | 1500, 400 cm |
| When a load counts as heavy | Unit\|Animation `LoadedWalkFullness` | 0.5 |
| Size of a rock with 1 unit left | resource Blueprints `MinShrinkScale` | 0.4 (was 0.2) |
| How close a nomad must be to gather | Unit\|Gathering `GatherReach` | 60 cm |
| Extra room around a fire | campfire Blueprints `BlockerMargin` | 0 cm |
| How much nomads differ in hunger and thirst | Status `NeedSpeedVariation` | 0.15 |
| Chance to rest near someone | Unit\|Boredom `RestNearChance` | 0.3 |
| How far from them it sits | Unit\|Boredom `RestNearDistance` | 180 cm |
| Fade between animations | Appearance `PoseBlendSeconds` | 0.2 s |

## MS2 assumptions (what · why · where to change it)
- M1 Everyone who notices comes, also with nothing to give · "drops everything" · `FindRescueTarget`.
- M2 Only one nomad fetches from a stockpile, but all who carry something help · else the whole tribe walks to the stockpile · `CanBringHelp`.
- M3 Nothing to give and 80 %+ hungry or thirsty itself: it leaves to eat first · else one collapse pulls the tribe down · `FindRescueTarget`.
- M4 Someone who waits doesn't fetch from a lake or plant · your rule says wait and call (MS1 A1 stays) · `FindRescueSupply`.
- M5 The 180 s keep running during the hand-over, so help can come too late · fewest changes · `UpdateCollapse`.
- M6 A new order never cuts a hand-over, but does end the waiting · a life first, yet you stay in control · `QueueIfMustRest`.
- M7 An out-of-stamina helper rests to the end, then helps · as in MS1 · `WantsToRest`.
- M8 Rocks end at 40 % of their size instead of 20 % · the last units vanished between the nomads · `MinShrinkScale`.
- M9 A nomad that finds no room beside a small rock drops the job, ordered or not · it can't stand in reach · `StayBeside`.
- M10 With no fog of war on a map, sight is `RescueRange` (now 1500 cm) · fallback only.
- M11 Also fixed: a boredom chance of 100 % is now always (the random number can be exactly 1) · T9 · `RollBoredom`.
- M12 Hunger and thirst have separate speeds per nomad · more variety · `GetNeedSpeed`.
- M13 T11's 30 % counts only when someone is in sight and can be reached on the stamina left · else it would sit down halfway · `PickRestCompanion`.
- M14 T11 picks the nearest nomad standing or sitting still, someone walking only if there is nobody else · they'd be gone · `PickRestCompanion`.
- M15 "Work time" is 60 s for every unit today, as all nomads work equally fast · it will differ once that does · `FNomadsHarvestTask`.
- M16 A gather spell without a finished unit writes no result line · you asked for lines only when something is gathered · `OnStateChanged`.
- M17 Handing over stops the giver for 1 s, also during an order · else the clip can't be seen · `PlayGive`.
- M18 Eating at a stockpile shows the eating clip; Take is only for supplies it carries away · `TryPickUpSupplies`.
- M19 A rescuer that fetches something also plays Take (1.5 s) · "once per pick-up" · `FetchAndCarry`.
- M20 Everything fades over 0.2 s now, walking and stopping too · one rule, no list of exceptions · `UpdateMotion`.
- M21 Also fixed: a meal cut short on the way to a stockpile no longer takes supplies from a distance · found while adding Take · `FinishSurvive`.

## Tests (`Notes/ms2-behaviour-tests/`, headless; results in `nomads_v1/Saved/QA/ms2-behaviour/`)
| Target | Script | Checks |
|---|---|---|
| T4 | `verify_t4_rescue.py` | ordered gatherer, move order, tired, 20 m unseen, wait and call, heard, too far to hear, new orders, dark |
| T2 | `verify_t2_gather.py` | gap and facing of every gathering nomad, ordered and free, resources run out |
| T3 | `verify_t3_needs.py` | thirsty and hungry with empty stockpile and supply |
| T6 | `verify_t6_fire.py` | walks across each size, order onto the fire, one free night |
| T12, T11, T9, T23, T24, T25 | `verify_b2_stretch.py` (`QA_PICK=Cat`, `Dog` or `Rabbit`) | speeds, rate and facing, lines, clips once, cuts, walk rate, snaps (bone speed) |
| T24 bored clip, T9 100 % roll | `verify_b2_gaps.py` | clip while bored and idle, 1000 rolls per nomad |
| T5, T22 | `Notes/ms2-anim-tests/verify_t5_t22_anim.py` | distress, held dead pose, 10 s hand-over, call |
Places in tests: `find_place()` + `place()` in `ms2_common.py`, never a fixed offset (off the floor a nomad falls and is removed). *Freeze status* also
stops the death timer and stamina coming back.
Old checks that no longer fit, on purpose: `Notes/behaviour-tests/verify_ms1_t3_t4.py` ("only one goes", ordered and eating nomads stay, refusal with
nothing to bring, 1 s hand-over); `verify_ms1_t12_t13.py:204` ("Gathered N Rock in X s"); tests that count on where a nomad rests set `rest_near_chance` to 0.
**By eye (user):** the poses, and the last units of a rock.
