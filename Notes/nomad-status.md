# Nomad status effects

Owner: away-b session. Started 2026-12-20. Status: built, compiled, self-tested in PIE (see "Status" at the bottom) and committed.
**Since then:** Hungry and Thirsty drive behaviour (eating, drinking, collapse at 100 %, death: `Notes/nomad-behaviour.md`); the HUD shows effects as bars (`Notes/hud-features.md`; the debug text above the head is off on `BP_NomadsUnit`); a cheat can freeze all effects and stamina (`SetFrozen` / `IsFrozen` on the component).
Terms: "nomads" = player units (`ANomadsUnit`); "resources" = gatherables (`ANomadsResource`).

## What the user asked for
Each nomad can have Hungry, Thirsty, Cold, Hot, Wet, Poisoned, Burned, Insane (Tired already exists as stamina). Each is 0-100 %,
shown in the debug text above the head. Labels and numbers only (no behaviour change yet). (The first request; see "Since then" above.)
- Applied when a nomad spends enough time in an area or on a task.
- "Chance" = odds the effect STARTS when the time threshold is reached; then the amount builds while the nomad stays exposed.
- Decay is optional per effect (flag on the effect's data, tunable rate). Hungry/Thirsty also rise slowly on their own.
- Areas = box volumes in `Lvl_Gym`, one per effect. Points of interest (the yellow cylinders) inside them can add (a) bonus %
  chance and (b) a time multiplier while a nomad works at them. POIs are selectable and workable via the Gathering state.

## Architecture (`Source/nomads_v1/Status/`)
| File | What |
|---|---|
| `NomadsStatusTypes.h` | `ENomadsStatusEffect`, `FNomadsStatusEffectConfig` (per-effect tuning), `FNomadsStatusEffectState` (live values), `FNomadsStatusModifier` (boost on a resource/POI), `FNomadsStatusTaskExposure` (unit state -> effect) |
| `NomadsStatusComponent.*` | `UNomadsStatusComponent` on every `ANomadsUnit` (property `Status`, getter `GetStatus()`). Does all the maths. |
| `NomadsStatusArea.*` | `ANomadsStatusArea`: box volume that exposes nomads inside to one effect. Coloured floor slab + name label (placeholders). |

Hooks in shared files (all small): `RTS/NomadsUnit.*` (creates the component, appends status lines above the state line in
`UpdateStateLabel`, moves the carry label up for taller text, `LabelLineHeight`), `Resources/NomadsResource.*`
(`bWorkSite`, `WorkSiteName`, `bWanderersWork`, `StatusModifiers`, label text), `AI/NomadsUnitStateTreeNodes.cpp`
(Harvest: work sites drain stamina, take nothing, never end by themselves), `RTS/NomadsUnit.cpp FindNearestResource`
(wanderers skip work sites unless `bWanderersWork`).

## How an effect works (per nomad, per effect, every tick)
1. **Exposure this frame** = sum of: areas the nomad stands in; task exposures (unit state tag -> effect);
   modifiers of the resource/POI the nomad is working at (Gathering state AND within gather reach); `ReportExposure()` calls.
   Several sources: time multipliers multiply, bonus chances add.
   A modifier boosts an effect the nomad is ALREADY exposed to (e.g. standing in the Wet area). If `bExposesOnItsOwn`
   it exposes by itself even outside any area.
2. **Not yet active, exposed:** exposure timer += dt * multiplier. At `ExposureSecondsToTrigger` the timer resets and the game
   rolls `BaseStartChance + bonus` (0..1). Win = effect starts at `StartAmount` %. Miss = try again after another threshold.
3. **Active, exposed:** amount += `BuildPerSecond` * multiplier * dt (max 100).
4. **Not exposed:** exposure timer drains (`ExposureCooldownPerSecond`). If active and `bDecays`: amount -= `DecayPerSecond` * dt;
   at 0 the effect ends. If not `bDecays` it stays until cured (`AddAmount`).
5. **Passive** (`PassiveRisePerSecond` > 0, Hungry/Thirsty): amount rises all the time, no roll. The rate is times the nomad's own `GetNeedSpeed(effect)`:
   each nomad has its own hunger and thirst speed from its pace (`ANomadsUnit::GetRate`, MS3 T5: 1 plus or minus `Pace.Variation`, 0.2, on
   `BP_NomadsUnit` -> Unit|Pace; `NeedSpeedVariation` is unused). Each nomad also starts with Hungry / Thirsty up to `Pace.StartNeedMax` (40 %). Other effects: always 1.

## Tuning (everything is data)
- Per effect: `UNomadsStatusComponent::EffectConfigs` (edit on `BP_NomadsUnit` -> Status). Defaults are dummy values set in code.
- Task exposures: `TaskExposures` array on the same component (empty by default).
- Area: `Effect`, `TimeMultiplier`, `BonusChance`, box size, colour (per instance).
- POI / resource: `Resource|Point of Interest` (`bWorkSite`, `WorkSiteName`, `bWanderersWork`) and `Resource|Status` (`StatusModifiers`).
- Debug: `bLogEvents` on the component logs rolls/starts/ends to `LogNomads`.

## Events (for away-c knowledge and anything else)
On `UNomadsStatusComponent` (get it with `Unit->GetStatus()`), all Blueprint-assignable:
- `OnStatusStarted(Effect, Amount)`: effect goes from off to on (a roll was won, or a passive effect passed 0).
- `OnStatusChanged(Effect, NewAmount, OldAmount)`: whole-percent steps (at most once per percent).
- `OnStatusEnded(Effect)`: back to 0.
- C++ only: `FSimpleMulticastDelegate OnDisplayChanged` (the unit's label refresh).
Reading: `GetAmount(Effect)`, `HasEffect(Effect)`, `GetStatusText()`, `GetEffectName(Effect)`, `GetNeedSpeed(Effect)` (the one place where traits or knowledge can later change how fast a nomad gets hungry / thirsty).
Writing (cures, items): `AddAmount`, `SetAmount`. Other systems that expose nomads: `ReportExposure(Effect, TimeMult, BonusChance)` every frame.
Suggested knowledge hook: bind `OnStatusStarted` in the knowledge component's BeginPlay (`Unit->GetStatus()->OnStatusStarted.AddDynamic(...)`).

## Level setup (`Lvl_Gym`)
- 8 `ANomadsStatusArea` actors, folder `Gym/StatusAreas`, one per effect, all near the spawn side of the field (Wet by the lake, Burned by the trees, Poisoned NE, Insane in the pit, Cold/Hot/Hungry/Thirsty near the spawn). Since MS1 T17 the Hot, Wet, Poisoned and Cold areas have their own ground (desert, wetlands, bog, snow); effect rates unchanged.
- The 15 orange/cyan cylinders (`GYM_A_*`, `GYM_B_*`, `GYM_Pit_POI_A`) are now `BP_PointOfInterest` (`/Game/Nomads/Blueprints/Resources`, child of `ANomadsResource`, `bWorkSite` on). Same name, place, scale, material. LMB inspects, RMB orders nomads to work there (existing Gathering state). `GYM_Water_POI_*` discs were left alone (not the yellow cylinders).
- POI boosts: B_Field Wet +40 % x2, A_Field_1 Burned +30 % x3, A_Field_2 Poisoned +30 % x2.5, Pit_POI_A Insane +30 % x3, B_NearPillars Poisoned +20 % x2 with "exposes on its own" (works outside any area). Other POIs have no boost.

## Status (2026-12-20)
Built and compiled; tested in PIE with 12 nomads sent to each area and POI:
- Area exposure starts effects after the threshold and the roll (rolls logged: hits and misses seen); amount builds while inside.
- Working at a boosted POI inside its area reached 100 % much faster than standing in the area (Wet 100 % vs 57 %).
- Decay works (Hot dropped back to 0 after leaving; Wet decays; Poisoned/Burned/Insane stay).
- B_NearPillars (own exposure, no area) gave Poisoned.
- Pit POI initially unreachable (spot search used the unit's height): fixed in `Move To Resource` (falls back to the resource's own height). After the fix Insane reached 100 %.
- Debug text above the head shows e.g. `Hungry 2% | Thirsty 3% | Insane 100% | Resting`; the carry label moves up with taller text.
Not tested: `TaskExposures` (code only, empty by default), `ReportExposure`, tiers other than the pit, a human-eye look at the label overlap.

## Assumptions and decisions to review
- Effect data = a struct map on the component (not data assets): simpler; can become assets later.
- POI = `ANomadsResource` with `bWorkSite` (reuses select/order/Gathering). Wanderers do not pick work sites unless `bWanderersWork`. Nomads ordered to work stay until tired, rest, and return (existing loop).
- "Working at" = Gathering state AND within reach. A boost applies only to an effect already active from an area/task, unless `bExposesOnItsOwn`.
- All numbers are dummy placeholders (short times so effects are easy to see). Hungry/Thirsty rise 0.05 / 0.08 %/s (code default, times each nomad's own speed, +-20 %); a Hungry/Thirsty area speeds them 3 %/s.
- Labels only in this first version (Hungry / Thirsty now drive behaviour, see the top). Tired is not one of these effects (it is stamina).
