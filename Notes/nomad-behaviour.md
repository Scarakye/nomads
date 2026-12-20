# Nomad behaviour (round 2)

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
