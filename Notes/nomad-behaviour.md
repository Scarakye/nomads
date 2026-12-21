# Nomad behaviour (round 2)

**Batch 2 (session behaviour-1, 2026-12-21): gathering 60 s, haul slowdown, new stamina/rest rules, eat/drink at resources. See "Batch 2" at the end.**

Session nomad-behaviour, started 2026-12-20. Status: **plan approved 2026-12-20. built OK (full build 2026-12-20), ST_Nomad edited + saved, NOT playtested.**
Builds on `Notes/nomad-survival.md` (round 1: eat, drink, supplies, give / request). Numbers are placeholders.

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

## What was built (compiled OK)
- `Log/NomadsActivityLogComponent.*` (new): `AddEntry(Text)`, `GetLines()` (newest first), `OnStateChanged` (called by `ANomadsUnit::SetUnitState`:
  logs the ended state + seconds; Gathering logs units gained). Default component `ActivityLog` on every nomad (`Unit->GetActivityLog()`).
- Survival: `UrgentThreshold` 80, `IsUrgent()`, `MoveBagToSupply()` (called from `ANomadsUnit::AddCarried` on every gain),
  `ShouldPickUpSupplies` = always true (`PickUpChance` now unused, kept), `ChooseAction(..., bUrgentOnly)`.
  Log lines: need started, drank/ate, took from stockpile, moved bag->supply, asked, gave, received.
- Condition *Unit: Has Survival Need* got a parameter **Urgent Only** (uses `UrgentThreshold`).
- *Unit: Survive* no longer clears the gather job (only a player order does), so a nomad returns to work after eating.
- Task text: `GetActivityText()` adds " (urgent)" when a need is >= 80 %, so "drinking (urgent)" reaches `GetTaskText()` (HUD overhead bars).
- Log panel: Slate widget made by `ANomadsRTSController` (`CreateLogPanel / UpdateLogPanel`), centre-right, last selected nomad, click-through.

## ST_Nomad edit (DONE 2026-12-20, read back: compiled + saved)
On **Gathering** (the state holding Approach / Harvest / Deliver; if delivering is a separate top state, on it too):
add transition On Tick -> **Surviving**, condition *Unit: Has Survival Need* with **Urgent Only = on**, placed AFTER the Is Tired -> Resting one.
**Surviving** On Completed: currently -> Idle; change to: condition *Unit: Has Gather Job* -> Gathering, else -> Idle (copy Resting's).

## Test list (manual)
1. Gathering nomad hits 80 % Thirsty/Hungry with water/plants available: stops, label `drinking (urgent)`, then walks back and gathers again.
2. Nomad with an empty supply gathers Water/Plants: the bag stays empty, supply fills to 2/2, then the bag fills.
3. Visit the stockpile: supply fills to 2 each every time (if stock exists).
4. Select a nomad: log panel centre-right shows up to 20 lines, newest first; deselect hides it.
5. Ask / give between nomads adds lines to both logs.

---

# Fixes 1 (session "Behaviour fixes 1", started 2026-12-20)

Status: **built OK (full build 2026-12-20, batched with HUD fixes 1). `ST_Nomad` edited, compiled, saved and read back (Meeting state + root `Unit.Order.Meet` transition). NOT playtested.**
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
**Fix:** standing within `StandSpotTolerance` (30 cm, on `BP_NomadsUnit`) of its claimed spot counts as in reach
(`ANomadsUnit::IsInGatherReach`).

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

## What was built (not compiled)
- **Meet order:** RMB on an **unselected** nomad (same screen pick as a select click, `ClickSelectRadius` 30 px; a nomad
  wins over a resource, as with left-click) → `ANomadsRTSController::IssueMeetOrder(Target)` → `ANomadsUnit::MeetNomad`
  → event `Unit.Order.Meet`. Task *Unit: Meet Nomad* (`MeetReach` 120 cm, `RepathDistance` 150, `Timeout` 30 s) walks to
  the target, re-aims if it moves; on arrival `UNomadsSurvivalComponent::MeetWith(Other)`: for Water and Plants, a
  needy side (>= `ActThreshold` 50 %) gets 1 unit from the other if it can spare it (normal gift). Logs "Met Nomad 2:
  Nomad 2 gives Water" or "Met Nomad 2: nothing needed" on both. New tags `Unit.Order.Meet`, `Unit.State.Meeting`.
- **Travel log lines** (when a walk starts): "Ordered: move to target (12 m away)", "Heading to Water (ordered / own
  choice, 8 m)", "Heading to stockpile to deliver 10 (15 m)", "Heading to Nomad 2 (ordered, 6 m)", survival:
  "Thirsty 55%: heading to the stockpile".
- **Exact amounts:** "Gathered 3 Water in 4.2 s", "Delivered 3 Wood, 2 Rock", "Stockpile full: kept 4 in the bag".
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
4. Log shows "Gathered 3 Water", "Delivered …"; up to 40 lines.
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

## Proposed fix (needs approval, no code yet)
A full bag cannot gather, so an order can't just skip the delivery. Options for the carried load:
- **A (recommended, simplest):** an order **drops the load** (lost) and goes straight to the resource. Change: the order
  clears the bag in `ANomadsUnit::GatherResource` (C++ only, no ST_Nomad edit, Live Coding ok). Log: "Ordered: gather X, dropped 10 Rock".
- B: keep today's rule (deliver first) and only make it visible: log "Ordered: gather X (delivering 10 first)". No behaviour change.
- C: order = deliver first, then go (as today) but the delivery cannot be cancelled by another order (no change).
Tired nomads still rest first after an order (unchanged, logged).

## Fixes 2: decision B applied (user, via Producer) — ready for build, NOT compiled
- Target survives delivery: `FNomadsDropOffTask` never touches `GatherTarget`; ST_Nomad Deliver → Succeeded + Has Gather Job → Approach.
  It is lost only if Deliver *fails* (no stockpile room / no path / leftover load) or the resource is depleted: those log lines exist.
- `NomadsUnit.cpp` only (no header, no ST edit → **Live Coding ok**):
  1. `GatherResource`: "Ordered: gather Plants (23 m away), delivering 10 first" when the bag is full.
  2. Resting log: "Too tired to work (stamina 25%): resting first, then on to Plants (ordered)".
- Playtest: fill a nomad's bag, order it to a far resource → log shows "delivering 10 first", then "Delivered", then
  "Heading to X (ordered)". Order a tired nomad → "…then on to X (ordered)", walks on after resting.

## Fixes 2: log lines name the resource type (ready for build, NOT compiled; `.cpp`-only → Live Coding ok)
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
| Tired label (no behaviour) | "Unit\|Stamina" `TiredFraction` | share of max | **0.30** (batch 2; was 0.25) |
| Decides to rest at (not under a player order) | "Unit\|Stamina" `RestBelowFraction` (batch 2, new) | share of max | 0.10 |
| Queued order resumes at (after 0 %) | "Unit\|Stamina" `ResumeOrderFraction` (batch 2, new) | share of max | 0.25 |
| Rest speed | "Unit\|Stamina" `StaminaRegenPerSecond` | per s | **5** (batch 2; was 25) = 0→100 % in 20 s |
| Stop-resting threshold (no queued order) | "Unit\|Stamina" `RestUntilFraction` (kept 1 % above `RestBelowFraction` and `ResumeOrderFraction`) | share of max | 1.0 (full) |
| Gather time per unit | "Unit\|Gathering" `GatherSecondsPerUnit` | s | **60** (batch 2; was 1) |
| Walk speed with a full bag | "Unit\|Movement" `MinHaulSpeedFraction` (batch 2, new) | share of normal | 0.25 (straight line from 1.0 empty) |
| Normal walk speed (empty bag) | `BP_NomadsUnit` → Character Movement → `Max Walk Speed` | cm/s | 400 |
| Eat / drink straight from a Water / Plants resource within | Survival → "Survival\|Help" `ResourceSeekRadius` (batch 2, new) | cm | 1500 |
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

## Fixes 2: `RestUntilFraction` (ready for build, NOT compiled; header change → full rebuild + Editor restart)
- `RTS/NomadsUnit.h`: new `RestUntilFraction` (Unit|Stamina, default 1.0) + inline `GetRestUntilStamina()` (clamped above `TiredFraction`+0.01, else rest/tired would loop).
- `AI/NomadsUnitStateTreeNodes.cpp` Rest task ends at that stamina and logs "Rested to 80%". Default 1.0 = old behaviour.
- Playtest: set `RestUntilFraction` 0.6 on `BP_NomadsUnit`, make a nomad tired: log shows "Rested to 6x%" and it resumes work.

# Batch 2 (session behaviour-1, started 2026-12-21)

Spec: `Notes/batch2-spec.md` (Gathering, Stamina and resting, Survival). Batch mode: decide small things, log them.
Status: **built (Producer's batch build, 2026-12-21); ST_Nomad edited, compiled clean, saved; PIE-script verified (see "Test results"). Not committed (the Producer commits). Next: the user's eye-check.**

## What changes (plain words)
1. **Gathering:** 1 unit every **60 s**. Work done towards the next unit is **kept on the nomad** through rests and meals
   (lost only when its job changes), else a tired nomad could never finish a unit (see D1).
2. **Haul slowdown:** walk speed = normal speed × (1.0 at an empty bag → **0.25** at a full bag, straight line).
   Bag = hauled units / `CarryCapacity`; the personal supply doesn't count. Applied whenever the bag changes.
3. **Stamina:**
   - **Tired at 30 %**: label `(tired)` only, nothing else.
   - **Rest at 10 %**, unless it is carrying out a player order. Rests to 100 % (`RestUntilFraction`).
   - **0 % = exhausted:** stops whatever it does (orders too) and rests. The order it was carrying out is **queued**;
     orders given while exhausted replace it (latest wins). At **25 %** the queued order starts again. No queued order
     → rests to 100 %. Label `(exhausted)`; the Resting `next:` line shows the queued order.
   - **Rest speed 5/s** (0 → 100 in 20 s). Stamina scale is 0..`MaxStamina` (100), so 5 points/s.
4. **Survival:** a Thirsty / Hungry nomad can walk to a **Water / Plants resource** and drink / eat straight from it:
   1 unit per sip / bite (resource `Amount` −1, existing shrink / removal at 0), relief 25 %, 1 s each (as today).

## Decisions (tie-break: simpler option) — for review
- **D1** Gather progress lives on the nomad (`GetGatherProgress`). Why: gathering drains 5 stamina/s, so from full a
  nomad works 18–20 s, then rests; with progress reset on every rest it would never reach 60 s.
- **D2** "Carrying out a player order" = in the state of a move / meet / eat-at-stockpile order (Moving / Meeting /
  ordered Consuming), or holding an **ordered** gather job (incl. its delivery trips and the meals between).
  Own-choice jobs (wanderers) rest at 10 %.
- **D3** Exhausted lasts from 0 % until 25 %. Orders given then are queued; orders given after 25 % (even mid-rest)
  act at once, as before. Exhaustion with no order: rest to 100 %.
- **D4** One root StateTree transition **On Tick + *Unit: Should Rest* → Resting** covers the 10 % rest and the forced
  0 % rest from any state (orders too). *Should Rest* is false while already Resting, so it never re-fires. Idle / Wandering /
  Gathering keep their own copy (replacing *Is Tired*) so resting still comes before eating there. No new event tag.
- **D5** Eat / drink source order: own supply → the **nearer** of a stockpile or a Water / Plants resource (each within
  its range, both 15 m) → a nearby carrier. Work sites (POIs) never feed. No new player order (RMB a resource = gather, unchanged).
- **D6** Eating / drinking at a resource runs in `Unit.State.Consuming` (not Gathering): no gather knowledge, not "working".
- **D7** Labels: `(tired)` 30 %…, `(exhausted)` while out of stamina, Resting `next: <queued order> (at 25%)`. Log lines:
  "Exhausted …", "… queued until stamina is 25%", "Rested to 25%: resuming …", "Ate 1 Plants from a Plants resource".
- **D8** Rest end (`RestUntilFraction`) is clamped to ≥ 1 % above both `RestBelowFraction` and `ResumeOrderFraction`
  (else rest and wake-up could loop, or the resume tick could be lost).
- **D9** New C++-only hook for knowledge-1 (optional, they need none per K10): `GetWorkingResource()` = the resource the
  nomad is working at (Gathering + in reach), same definition as K3.

## Numbers to watch (placeholders, user tunes)
- Ordered gatherer: works 25 → 0 % (5 s), rests 0 → 25 % (5 s): first unit ≈ 100 s, later ≈ 120 s each.
  Own-choice gatherer: 10 ↔ 100 % (18 s work / 18 s rest) ≈ 120 s per unit.
- Full bag = 100 cm/s; walking drains 10/s: a full-bag delivery averages ~0.33 m/s with the rest stops.
- Exhausted ordered walker: 2.5-3 s walking / 5 s resting until it arrives (about 1/3 of its speed). Comes from walk drain 10/s, regen 5/s, resume 25 %.

## Files (one header batch)
`RTS/NomadsUnit.h/.cpp` · `AI/NomadsUnitStateTreeNodes.h/.cpp`
(condition *Unit: Should Rest*; Harvest uses the unit's progress; Survive gets the resource source + `Stand Gap`) ·
`Survival/NomadsSurvivalComponent.h/.cpp` (source `Resource`, `ResourceSeekRadius`). No UPROPERTY removed or renamed.
`BP_NomadsUnit` overrides none of the changed values (name search, 2026-12-21), so new defaults apply; re-checked by script.
Dropped: the Producer's extra item (footprint from the collision instead of the mesh bounds, `Resources/NomadsResource.*`) was written, then cancelled by the Producer (a live tree test needs no code: cylinder root + non-colliding tree child, see `Notes/env-import.md`). Reverted; `Resources/` is unchanged.

## ST_Nomad edit (after the build, Editor slot)
1. Root: transition **On Tick → Resting**, condition **Unit: Should Rest** (forced rest at 0 %; autonomous meals at 10 %).
2. Idle, Wandering, Gathering: in the On Tick → Resting transition, replace *Unit: Is Tired* with **Unit: Should Rest**.
   (*Is Tired* stays in C++ = the 30 % label level, unused by the tree.)

## For other sessions
- knowledge-1: `IsTired()` now means ≤ 30 % (was 25 %) → Status Tired exp starts earlier. Eating / drinking at a resource
  = `Consuming` state. Ordered gatherers alternate 5 s work / 5 s rest. Optional `GetWorkingResource()` (D9).
- HUD: `GetTaskText()` shows `(exhausted)` instead of `(tired)` while out of stamina. "Min Stamina" cheat = exhaust a nomad.
- New Blueprint-readable getters: `IsExhausted`, `WantsToRest`, `GetActiveOrder`, `GetQueuedOrder` (enum `ENomadsOrderKind`),
  `GetGatherProgress`, `GetWorkingResource`.

## Test plan (PIE script after the build; numbers, then the user's eye-check)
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
   Survival ResourceSeekRadius 1500). ST_Nomad: Root + Idle / Wandering / Gathering *On Tick → Resting* = **Unit: Should Rest**.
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
  gathering. Idle nomads act at 50 % (`ActThreshold`).
