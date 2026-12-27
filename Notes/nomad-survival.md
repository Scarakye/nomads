# Nomad survival (eat, drink, supplies, give / request)

Session nomad-survival, started 2026-12-20. Status: **built, wired into ST_Nomad and tested in PIE (2026-12-20, log below); MS1 and MS2 added to it (`Notes/nomad-behaviour.md`).**
Terms: "nomads" = player units, "resources" = gatherables, "stockpile" = `ANomadsResourcePatch` with its piles.
Normal mode (user present): ask before compile / Editor / PIE. Working proof, no polish. All numbers are placeholders.

## What the user asked (brief, 2026-12-20)
- Nomads choose, or are ordered, to drink water / eat plants from the stockpile (lowers Thirsty / Hungry).
- Nomads may take water / plants from the stockpile and carry them (random for now, conditions later).
- A carrier can drink / eat anywhere, give to a Thirsty / Hungry nomad, and a needy nomad can request from a nearby carrier.
Answers (2026-12-20; MS3 changed the first two numbers to 75 %, see Tuning): 25 % per unit; act at 50 %; right-click the stockpile = order (higher need wins); personal supply max 2 water + 2 plants,
separate from the hauling bag; pick-up chance per visit in ONE function; "nearby" 5 m; carrier gives 1 unit if it holds 2+ or isn't
needy for it itself. Display: inventory in the HUD status widget (hud-features owns it).
**Source order (user, 2026-12-20):** own supply first; else if a stockpile with that type is within range, go there; else ask a nearby carrier.
Since batch 2 the second step is the nearer of a stockpile or a Water / Plants resource (drink / eat straight from it): `ChooseSourceFor`.
At night (MS1 T5, from build 3) a nomad without an order uses only lit stockpiles / resources; at 80 %+ with none it goes into the dark.

## What exists (`Source/nomads_v1/Survival/`)
| Piece | What |
|---|---|
| `UNomadsSurvivalComponent` | Default component `Survival` on every nomad (`Unit->GetSurvival()`). Personal supply, tuning, source choice, give / request. |
| `ANomadsResourcePatch::Withdraw(Type, Count)` | Takes units out of piles (last pile first; empty pile destroyed, slot freed). |
| Task `Unit: Survive` | Orders: walk to the ordered stockpile, use the needier type. Own choice: own supply / walk to a stockpile or resource / wait for a gift. |
| Condition `Unit: Has Survival Need` | `ChooseAction()` succeeds (need >= threshold, a source exists, not on cooldown). Option *Urgent Only* uses `UrgentThreshold`. |
| Tags | `Unit.Order.Consume` (event), `Unit.State.Consuming` (state). |
| Controller | RMB on a stockpile (patch or pile) -> `IssueConsumeOrder` -> `Unit->ConsumeAtPatch`. |
| Unit | `Survival` component, `ConsumeAtPatch`, `GetHauledText / GetSupplyText / GetInventoryText`, label lines. |
| `DropOff` task | After dropping off, calls `TryPickUpSupplies(Patch)` (once per stockpile visit; plays the unit's Take animation when it took something, MS2). |

No Build.cs change: `Survival/...` includes work through the module's `nomads_v1` include path (like `Status/`).
No new Status API: `UNomadsStatusComponent::AddAmount(Effect, -25)` already lowers an effect.

## Tuning (on `BP_NomadsUnit` -> Survival; defaults in code)
`RestorePerUnit` 75, `ActThreshold` 75, `StopBelow` 30, `UseSeconds` 1, `MaxSupplyPerType` 2, `PickUpChance` 0.5,
`UrgentThreshold` 80, `StockpileSeekRadius` 10000 cm, `ResourceSeekRadius` 10000 cm, `HelpRadius` 500 cm, `GiveSeconds` 1, `GiveCheckInterval` 1, `RequestTimeout` 4,
`RetryCooldown` 5, `bLogEvents`. Collapse / rescue (MS1 T4, MS2): `CollapseThreshold` 100, `CollapseSecondsToDeath` 180, `RescueRange` 1500 cm (only without fog),
`CallRange` 4000 cm, `RescueSeconds` 10, `RescueWaitDistance` 200 cm. All "code default". `PickUpChance` is no longer used (see below).

## The one pick-up decision
`UNomadsSurvivalComponent::ShouldPickUpSupplies(Patch, Type)` (BlueprintNativeEvent). Now always true (user, round 2); `PickUpChance` is kept but unused.
Replace the body (or override in a Blueprint) with real conditions. Called per type at the end of a stockpile visit
(after a drop-off, or after eating / drinking there); takes as much as fits in the free room.

## ST_Nomad wiring (done 2026-12-20; MS2 did not edit ST_Nomad)
1. Root: transition **On Event `Unit.Order.Consume` -> Surviving**.
2. New top-level state **Surviving**: task *Unit: Set State* (`Unit.State.Consuming`) + task *Unit: Survive*.
   Transitions: On Completed -> Idle (failed and succeeded both go to Idle; a failure sets the cooldown).
3. **Idle** and **Wandering**: add On Tick transition **-> Surviving** with condition *Unit: Has Survival Need*.
   Put it AFTER the existing Is Tired -> Resting transition (tired first; its tick order decides) and before / instead of Wandering from Idle.
   (Player orders always win: the root event interrupts everything. Since behaviour round 2 (2026-12-20), Gathering and Delivering also go to Surviving at `UrgentThreshold`, via *Has Survival Need* with *Urgent Only*.)

## Behaviour rules (as built)
- MS1 T4: at 100 % Thirsty / Hungry a nomad collapses; it can neither give, ask nor be offered gifts. Others rescue it
  (`Notes/nomad-behaviour.md`, "MS1 T4").
- Autonomous: Thirsty / Hungry >= `ActThreshold` (75 %) AND a source exists. The needier of Water / Plants first, the other if the first has no source.
- Stops when the need < `StopBelow` or the supply / stockpile runs out. A run with nothing consumed starts a 5 s cooldown.
- Request: needy nomad asks the nearest eligible carrier within `HelpRadius`; the carrier accepts if it can spare a unit and is not
  already giving; the unit arrives after `GiveSeconds` (range re-checked, up to 1.5 x radius); the needy nomad waits up to `RequestTimeout`.
- Offer: any carrier looks around every `GiveCheckInterval` s for a needy nomad (>= threshold, holding none of that type) in range.
- Labels: state label shows `drinking` / `eating` / `walking to stockpile` / `asking Nomad 3 for Water` / `giving Water to Nomad 2`;
  the carry label also lists the personal supply (`Water 2/2`). `GetTaskText()` returns the activity while in Consuming.

## For other features
- HUD status widget: use `Unit->GetInventoryText()` (one line) or `GetHauledText()` / `GetSupplyText()` (multi-line) or the component's
  `GetSupply(Type)` / `GetMaxSupply()`. Component event: C++ `OnDisplayChanged` (the widget polls anyway).
- Knowledge: eating / drinking needs no new tag; Hungry / Thirsty knowledge already follows the status effects (see `Notes/nomad-knowledge.md`).
  A future "Consume" knowledge tag could be fed from the task (`AddExperienceTime`).
- Status: MS2 added `GetNeedSpeed(effect)` to the status component (`Notes/nomad-status.md`).

## Assumptions / decisions to review
- Needy-nomad source order as the user specified (own supply, stockpile in range, carrier). Range = `StockpileSeekRadius` 100 m (was 15 m; raised in MS1 T4 so nomads reach the lake).
- Pick-up takes up to the free room (max 2 each) when the roll passes, per type.
- Ordered use ignores the own supply (goes to the stockpile as ordered). Exception (MS1 T3, extended in MS2 T3): the meal after an ordered delivery tries the stockpile, then like any other need: own supply, nearest other stockpile or resource, a carrier (`ChooseMealAfterDelivery`; `Notes/nomad-behaviour.md`).
- A gift moves 1 unit; the giver keeps its own need rule (`CanSpare`).
- Ordinary needs (>= `ActThreshold`) start Surviving only from Idle and Wandering. Urgent ones (>= `UrgentThreshold`) also interrupt Gathering and Delivering.

## Test list (manual, after rebuild + ST_Nomad edit)
1. Thirsty nomad near the patch (patch must hold Water; deliver some first): within ~10 s of passing 75 % it walks, label `drinking`, Thirsty drops 75 % per unit.
2. Same with Plants / Hungry (`eating`).
3. Select nomad(s), right-click the patch or a pile: they walk there and use the needier type; the stockpile pile shrinks.
4. After a delivery or a meal the nomad sometimes shows `Water 2/2` under its name (50 % chance per visit).
5. A nomad with supply, far from the patch, drinks / eats on the spot when over 75 %.
6. Nomad A with 2 water near Thirsty nomad B (no supply): B shows `asking ... for Water` or A shows `giving Water to ...`; B's supply gets 1.
7. Edge: stockpile empty + no carrier = nothing happens (5 s retry); player orders still win.

## Test log (2026-12-20, PIE in Lvl_Gym, driven by Python; the old 25 % / 50 % numbers)
- Build: succeeded (one full rebuild; also compiled hud-features' `InventoryText`). ST_Nomad edited per the steps above, compiled, saved.
- Drink: Thirsty 80 -> 6 % in ~3 s (3 units from the stockpile). Eat: Hungry 80 -> 5 %. Labels `walking to stockpile` / `drinking` / `eating` shown. OK.
- Pick-up: after the visit that nomad held `Water 2/2 / Plants 2/2` (roll passed); stockpile stock dropped accordingly. OK.
- Order: `ConsumeAtPatch` (what RMB calls): Thirsty 60 nomad walked to the stockpile and drank to 0. OK. NOT tested: the real right-click on the patch / a pile (mouse hit path, `GetPatchUnderCursor`).
- Away from the stockpile (29 m): Hungry nomad with supply ate on the spot (70 -> 20, supply used). OK.
- Give / request: a Thirsty nomad with no supply, 2 m from a carrier, was served (`asking Nomad 1 for Water` -> got `Water 1/2` -> `drinking`); the carrier also showed `giving Water to Nomad 12` to another needy nomad. OK.
- Not tested: timeout / decline paths, cooldown, a human-eye look at label overlap, HUD inventory line (hud-features), nomads that cannot reach the stockpile.
- Observation: a tired nomad under a consume order still walks there (orders win), then rests after.
