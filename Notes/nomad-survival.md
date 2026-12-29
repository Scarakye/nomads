# Nomad survival (eat, drink, supplies, give / request)

Status: **built through MS4.** `Notes/nomad-behaviour.md` covers orders and rescue. `Notes/campsite-search.md` covers exploration.

## What the user asked (brief, 2026-12-20)
- Nomads choose, or are ordered, to drink water / eat plants from the stockpile (lowers Thirsty / Hungry).
- Nomads may take water / plants from the stockpile and carry them (random for now, conditions later).
- A carrier can drink / eat anywhere, give to a Thirsty / Hungry nomad, and a needy nomad can request from a nearby carrier.
Answers (2026-12-20; MS3 changed the first two numbers to 75 %, see Tuning): 25 % per unit; act at 50 %; right-click the stockpile = order (higher need wins); personal supply max 2 water + 2 plants,
separate from the hauling bag; pick-up chance per visit in ONE function; "nearby" 5 m; carrier gives 1 unit if it holds 2+ or isn't
needy for it itself. Display: inventory in the HUD status widget (hud-features owns it).
**Source order (user, 2026-12-20):** own supply first; else if a stockpile with that type is within range, go there; else ask a nearby carrier.
Current source choice: own supply first, then the nearer eligible stockpile or remembered food/water source, then a nearby carrier.
Autonomous trips prefer lit sources at night and sources inside an active zone. At 80 %+ the nomad can try outside those limits if it couldn't find a source or carrier.
A resource must be remembered by that nomad, including for rescue. With no known source, it can search. A modest need can start a daytime search inside the zone at 75 %. An urgent one can search farther and in the dark.

## What exists (`Source/nomads_v1/Survival/`)
| Piece | What |
|---|---|
| `UNomadsSurvivalComponent` | Default component `Survival` on every nomad (`Unit->GetSurvival()`). Personal supply, tuning, source choice, give / request. |
| `ANomadsResourcePatch::Withdraw(Type, Count)` | Takes units out of piles (last pile first; empty pile destroyed, slot freed). |
| Task `Unit: Survive` | Orders: walk to the ordered stockpile, use the needier type. Own choice: own supply / walk to a stockpile or resource / wait for a gift. |
| Condition `Unit: Has Survival Need` | `ChooseAction()` succeeds (need >= threshold, a source exists, not on cooldown). Option *Urgent Only* uses `UrgentThreshold`. |
| Tags | `Unit.Order.Consume` (event), `Unit.State.Consuming` (state). |
| Controller | RMB on a stockpile (patch or pile) calls `IssueStockpileOrder`: deliver with a bag, otherwise eat or drink there through `ConsumeAtPatch`. |
| Unit | `Survival` component, `ConsumeAtPatch`, `GetHauledText / GetSupplyText / GetInventoryText`, label lines. |
| `DropOff` task | After dropping off, calls `TryPickUpSupplies(Patch)` (once per stockpile visit; plays the unit's Take animation when it took something, MS2). |

`UNomadsStatusComponent::AddAmount` lowers the need by `RestorePerUnit` after use.

## Tuning (on `BP_NomadsUnit` -> Survival; defaults in code)
`RestorePerUnit` 75, `ActThreshold` 75, `StopBelow` 30, `UseSeconds` 1, `MaxSupplyPerType` 2, `PickUpChance` 0.5,
`UrgentThreshold` 80, `StockpileSeekRadius` 10000 cm, `ResourceSeekRadius` 10000 cm, `HelpRadius` 500 cm, `GiveSeconds` 1, `GiveCheckInterval` 1, `RequestTimeout` 4,
`RetryCooldown` 5, `bLogEvents`. Collapse / rescue (MS1 T4, MS2): `CollapseThreshold` 100, `CollapseSecondsToDeath` 180, `RescueRange` 1500 cm (only without fog),
`CallRange` 4000 cm, `RescueSeconds` 10, `RescueWaitDistance` 200 cm. All "code default". `PickUpChance` is no longer used (see below).

## The one pick-up decision
`UNomadsSurvivalComponent::ShouldPickUpSupplies(Patch, Type)` (BlueprintNativeEvent). Now always true (user, round 2); `PickUpChance` is kept but unused.
Replace the body (or override in a Blueprint) with real conditions. Called per type at the end of a stockpile visit
(after a drop-off, or after eating / drinking there); takes as much as fits in the free room.

## ST_Nomad wiring
- `Unit.Order.Consume` starts ordered eating or drinking. *Unit: Survive* runs under `Unit.State.Consuming`.
- *Unit: Has Survival Need* checks for a usable source. Its *Urgent Only* option allows interruption of work and fire visits at the urgent threshold. Searching has its own task and condition.

## Behaviour rules (as built)
- MS1 T4: at 100 % Thirsty / Hungry a nomad collapses; it can neither give, ask nor be offered gifts. Others rescue it
  (`Notes/nomad-behaviour.md`, "Rescue sources and stockpile orders").
- Autonomous consumption requires Thirsty / Hungry >= `ActThreshold` (75 %) and an eligible source. The needier of Water / Plants first, the other if the first has no source.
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
- Pick-up takes up to the free room (max 2 each) per type, if `ShouldPickUpSupplies` allows it.
- Ordered use ignores the own supply (goes to the stockpile as ordered). Exception (MS1 T3, extended in MS2 T3): the meal after an ordered delivery tries the stockpile, then like any other need: own supply, nearest other stockpile or resource, a carrier (`ChooseMealAfterDelivery`; `Notes/nomad-behaviour.md`).
- A gift moves 1 unit; the giver keeps its own need rule (`CanSpare`).
- A seated awake nomad may eat or drink at the ordinary threshold. A sleeper wakes for an urgent need.

## QA
See `Notes/qa.md` for MS4 discovery and rescue coverage.
