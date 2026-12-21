# Cheats fixes (session cheats-fixes-1)

Started 2026-12-21. Status: **plan APPROVED 2026-12-21 (user: Freeze status freezes ALL bars incl. stamina). BUILT OK, script-tested in PIE (numbers only, see below); user eye-check pending.** (Headers changed: `NomadsUnit.h`, `NomadsStatusComponent.h`, `NomadsHudWidget.h`; full rebuild, Editor closed).

## Fix round 2 (cheats-fixes-2, 2026-12-21; user eye-check pending)
User feedback and what changed (all `.cpp`, no header change, Live Coding compile OK):
1. **Captions** now follow "Bar labels" format: `Hold still: ON/OFF`, `Freeze status: ON/OFF`, `Bar labels: ON/OFF` (the "(toggle)" suffix is gone).
2. **Colours**: ON = green, OFF = red, on all three buttons (button background tint; hover/press still tint it a bit).
3. **Character panel text**: `[cheat]` (square brackets) appended when Hold still OR Freeze status is ON for that nomad. Held nomad shows `Held [cheat]` (was `Held (cheat)`); frozen shows `Idle [cheat]`. Interpretation: "[cheat]" is a marker for either toggle, simplest reading.
4. `(frozen)` text removed. `(tired)` stays.
- Hold/Freeze buttons show the state of the nomad shown in the panel (last selected); refreshed on click and on the HUD refresh tick. No nomad selected = OFF.
- Overhead bars use the same `GetTaskText()`, so they show `[cheat]` too.
- Checked in PIE by script (Lvl_Gym, level not saved, PIE stopped): task text `Held [cheat]`, `Idle [cheat]` (frozen), `Held [cheat]` (both). Button colours/captions NOT checked (not readable from Python): eye-check needed.

## Where to tune
- Toggle colours: `ToggleOnColor` / `ToggleOffColor` at top of `UI/NomadsHudWidget.cpp` (code, not Details).
- Marker text: `GetTaskText()` in `RTS/NomadsUnit.cpp` (" [cheat]").
- Labels default: `bOverheadLabels` in `NomadsHudWidget.h`.

## What exists (plain language, per file)
- `UI/NomadsHudWidget.h/.cpp`: overhead bar labels now START OFF (`bOverheadLabels = false`, button caption follows it). Two new cheat buttons, "Hold still (toggle)" and "Freeze status (toggle)": each flips the setting for all selected nomads (new value = opposite of the last-selected nomad's). Min/Max Stamina cheat passes `bIgnoreFreeze = true` so it still works while frozen.
- `RTS/NomadsUnit.h/.cpp`: `SetHeldStill(bool)` / `IsHeldStill()`. Holding stops the nomad's StateTree and its walk, sets state Idle, logs "Cheat: held still". `ReleaseHold()` (restarts the tree, logs "Hold released") is the first line of `MoveToLocation`, `GatherResource`, `MeetNomad`, `ConsumeAtPatch`. `GetTaskText()`: "Held (cheat)" when held, " (frozen)" appended when status is frozen. `AddStamina(Amount, bIgnoreFreeze=false)` does nothing while frozen.
- `Status/NomadsStatusComponent.h/.cpp`: `SetFrozen(bool)` / `IsFrozen()`. While frozen `TickComponent` returns early: nothing rises, builds, rolls or decays. `SetAmount` (Min/Max cheats) still works; eating/drinking (`AddAmount`) still changes the bar (assumption: only passive change is frozen).
- Together: `Unit->IsHeldStill()` and `Unit->GetStatus()->IsFrozen()`; both Blueprint-readable.

## Build + Editor checks (2026-12-21)
- Shared rebuild OK (0 errors, 0 warnings). Python readback: `NomadsUnit.set_held_still / is_held_still / add_stamina` and `NomadsStatusComponent.set_frozen / is_frozen` exist in the loaded Editor. PIE not running; log has no Nomads/StateTree errors. HUD buttons are built at runtime, so they can only be checked in PIE.
- **Scripted PIE run 2026-12-21 (Lvl_Gym, 12 units; numbers only, NOT seen by eye; level not saved, PIE stopped):**
  - Hold: unit held 8 s moved 0.0 cm, task text "Held (cheat)", Thirsty still rose 2.60 → 3.24. Move order released it (`is_held_still` false) and it walked 494 cm. A second unit: held 4 s, 0.0 cm.
  - Freeze: frozen unit walked 790 cm for 5 s; Hungry 3.787, Thirsty 6.059, stamina 51.667 identical before/after; task text "Idle (frozen)". `set_amount(Thirsty, 50)` worked while frozen; `add_stamina(-30, true)` worked (100 → 70). After unfreeze, stamina dropped 51.7 → 30.1 while walking, Thirsty rises again.
  - Not run: gather / meet / eat-drink orders releasing a hold, labels-OFF default and the button captions (UI, needs eyes), multi-select toggle.
  - Note: the Editor had `Lvl_TopDown` open, PIE started there (0 units); I loaded `/Game/Maps/Lvl_Gym` first. The first walk test failed (NavMesh stale); `RebuildNavigation` fixed it (as in the board notes).
  - Editor slot released.
- Scripted PIE plan (after OK): start PIE on `Lvl_Gym` → `execute_python` with `await asyncio.sleep`: pick unit A, `set_held_still(True)`, record position, sleep 8 s, assert moved < 5 cm, `get_task_text()` == "Held (cheat)", `get_status().get_amount(Thirsty)` rose; `move_to_location(point)`, sleep 3 s, assert `is_held_still()` False and it moved. Unit B: `get_status().set_frozen(True)`, record Hungry/Thirsty/stamina, order a walk, sleep 5 s, assert all unchanged; `set_amount(Thirsty, 100)` still works. Stop PIE.

## To verify after the build (user, by eye)
1. Labels hidden at start; "Bar labels: OFF" button turns them on.
2. Select a nomad > "Hold still (toggle)": it stops, text "Held (cheat)", needs still creep up, no wandering/eating. Any order releases it.
3. "Freeze status (toggle)": every bar incl. stamina stops, text gets " (frozen)"; Min/Max cheats still work.

## (older) To verify after the build
Held nomad really stops (tree restart behaves, no log spam); orders release it and work (move/gather/meet/eat); stamina frozen while walking; labels start hidden. Fallback if restart misbehaves: swap Stop/StartLogic for PauseLogic/ResumeLogic in `SetHeldStill` / `ReleaseHold`.

## Plan (as approved; "Freeze status does not freeze stamina" below is SUPERSEDED: it now does)
Terms: "nomads" = player units.

## User brief (2026-12-21)
1. Overhead bar **labels** ("Stamina", "Hungry"...) start **OFF** at game start. Same existing toggle, only the default changes. Bars stay.
2. New cheat **Hold still** for the **selected nomad(s)**: ignores auto-moves (eat, drink, wander, auto-gather). Needs and other status effects still change. **Any player order releases it.** Indicator: task text "Held (cheat)".
3. New separate cheat **Freeze status**: also freezes status effects (needs included).
4. Both are per-unit flags with a getter, so they combine.

## Findings (code read)
- Cheat panel = `UNomadsHudWidget::BuildCheatPanel` (`UI/NomadsHudWidget.cpp`). Pattern: `MakeCheatButton` + one `UFUNCTION` handler each + a `...ForSelected` helper looping `Controller->GetSelectedUnits()`.
- Labels toggle: `bOverheadLabels = true` (header, line 247) and caption "Bar labels: ON" (cpp line 281). New bars read `bOverheadLabels` when created.
- ALL autonomous movement comes from the `ST_Nomad` StateTree (Idle/Wandering/Surviving/Gathering). Player orders reach it only through 4 unit functions that send an event: `MoveToLocation`, `GatherResource`, `MeetNomad`, `ConsumeAtPatch` (all in `RTS/NomadsUnit.cpp`; the controller calls them at `NomadsRTSController.cpp` 371/392/427/563).
- Hungry/Thirsty/other effects tick in `UNomadsStatusComponent::TickComponent` (no state dependency except task exposures).
- Engine check (5.9 `StateTreeComponent.cpp`): `StopLogic` sets `IsRunning()` false; `StartLogic` is synchronous and sets it true again. Unit's `GetRunningBrain()` returns null when not running, so release MUST restart the tree BEFORE the order sends its event.

## Plan

### Design: stop the brain, don't touch ST_Nomad
Holding = `StopLogic` on the nomad's StateTree + stop current walk. No state-tree asset edit, no Editor work. Release = `StartLogic` (tree restarts at Idle) then the order's normal event. This makes "no auto-moves" cover everything the tree does with one switch.
Fallback if a restart misbehaves in test: `PauseLogic` / `ResumeLogic` (same flag, different two calls).

### Files and changes (one header batch, ONE full rebuild)
| File | Owner | Change |
|---|---|---|
| `UI/NomadsHudWidget.h` | mine | `bOverheadLabels = false`; new: `SetHeldForSelected`, `SetFrozenForSelected` helpers + `HandleHoldToggle`, `HandleFreezeToggle` UFUNCTIONs |
| `UI/NomadsHudWidget.cpp` | mine | caption "Bar labels: OFF"; two new buttons "Hold still" and "Freeze status" in `BuildCheatPanel`; handlers. Each button TOGGLES: new value = opposite of the last-selected nomad's current value, applied to all selected |
| `Status/NomadsStatusComponent.h/.cpp` | mine | `bFrozen` + `SetFrozen(bool)` / `IsFrozen()` (BlueprintPure getter). `TickComponent`: if frozen, drop pending reports and return (no passive rise, exposure, build or decay). Cheat Min/Max buttons still work (they call `SetAmount`) |
| `RTS/NomadsUnit.h/.cpp` | **hot, queued** | see below (kept minimal) |
No other files. No ST_Nomad edit. No new `UPROPERTY` (nothing to preserve); no tags.

### `NomadsUnit.*` change (minimal, header + cpp)
- Header: `bool bHeldStill`, `SetHeldStill(bool)`, `IsHeldStill() const` (BlueprintPure getter), private `ReleaseHold()`.
- `SetHeldStill(true)`: `StopLogic`, `StopMovement` on the AI controller, `SetUnitState(Idle)`, log line "Cheat: held still".
- `ReleaseHold()`: if held, clear flag, `StartLogic`, log "Hold released by order".
- One line `ReleaseHold();` at the top of `MoveToLocation`, `GatherResource`, `MeetNomad`, `ConsumeAtPatch` (after their validity checks, before `GetRunningBrain()`).
- `GetTaskText()`: if held, text = "Held (cheat)" (keeps "(tired)" suffix); if status frozen, append " (frozen)". The frozen suffix is my small extra so the toggle isn't blind; easy to drop.
- Per-unit flags: hold on the unit, freeze on its Status component; both readable as `Unit->IsHeldStill()` and `Unit->GetStatus()->IsFrozen()`.

## Assumptions / decisions (tie-break: simpler option)
- Hold applies when the nomad is selected at click time; stays held after deselect.
- Held nomad stays where it is, state shows Idle internally; needs go urgent and nothing happens (as asked).
- **Freeze status does not freeze stamina** (Tired is stamina, not a status effect; it only drains while walking, and a held nomad doesn't walk). Say if stamina should freeze too: +1 condition in `ANomadsUnit::Tick`.
- Hold is not remembered across restarts (runtime flag only).

## Test list (manual, for the user, after build)
1. Start game: bars show, labels hidden; "Bar labels: OFF" button turns them on.
2. Select a nomad, "Hold still": it stops, task text "Held (cheat)", does not wander. Make it Thirsty 100 % (cheat): no drinking, Thirsty stays.
3. Right-click move: releases, walks, text back to normal. Repeat with gather, meet, eat/drink order.
4. "Hold still" again with it selected = release without an order (toggle).
5. "Freeze status" on a nomad: Hungry/Thirsty stop rising; unfreeze: they rise again. Combine with hold.

## Where to tune
Nothing numeric. Labels default: `bOverheadLabels` in `NomadsHudWidget.h` (code, not a Details property). Cheat buttons: `BuildCheatPanel` in `UI/NomadsHudWidget.cpp`.
