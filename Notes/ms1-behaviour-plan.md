# MS1 behaviour plan: T4 collapse and rescue · T5 night light · T6 boredom

Transient: delete once T4–T6 are closed. Written 2026-12-23 from reading code only; nothing here is built or tested. On top of T3's uncompiled code.
**Builder:** read this, then "Batch 3" and "MS1 T3" in `Notes/nomad-behaviour.md` (record results there). The user's words in
`Notes/milestones/M1-first-milestone.md` win. Find places by function name.
## Shared facts
- **Orderless** = `GetActiveOrder() == None && QueuedOrderKind == None`. All three features use it.
- StateTree checks transitions from the active child up to the root; the first of the highest priority wins. At equal priority a child's On Tick beats an
  order event in the same tick: the event is lost, `ActiveOrderKind` stays set, and the nomad counts as "ordered" for good. So order events get priority **High**.
- **Fix in `SetUnitState`** (build 1): a finished order sets `ActiveOrderKind` to `Gather` if `bGatherJobOrdered && HasGatherTarget()`, else None. Today an ordered
  gather job counts as the nomad's own choice after a delivery order, T3's meal or a rescue.
## Builds, in this order (QA and one commit after each)
1. **All headers of T4, T5 and T6** + T4 code + T5/T6 bodies as stubs (`return false` / empty). Then the ST_Nomad script, once, for all three.
2. T5, `.cpp` only. 3. T6, `.cpp` only. (2 and 3 can be one build if time is short.) Build 1 doesn't need lane B's code.
## ST_Nomad script (after build 1; style of `st_edit_batch3.py`, re-runnable)
1. Run `st_dump.py`, keep the output. Expected root: 5 order events, then On Tick *Should Rest* → Resting.
2. New top-level state **Rescuing**: *Unit: Set State* (`Unit.State.Rescuing`) + `NomadsRescueTask`. Completed + *Has Gather Job* → Gathering; Completed → Idle.
3. Root: On Event `Unit.Order.Rescue` → Rescuing, next to the other events. All 6 events: `root.set_transition_priority(guid, unreal.StateTreeTransitionPriority.HIGH)`.
4. Root, after *Should Rest*: On Tick + `NomadsShouldRescueCondition` → Rescuing; then On Tick + `NomadsShouldGoToLightCondition` → Wandering.
5. Compile, save, dump. Final root order: 6 events (High) · Should Rest · Should Rescue · Should Go To Light.
Collapsed and Dead need no tree state: the tree is stopped, as `SetHeldStill` does. T6 needs no tree change.
# T4 · Collapse and rescue
## What the nomad does
1. Hungry or Thirsty at 100 % → **collapses at once** from any state, orders and "held still" included. Job, order, queued order and gift are dropped; bag and
   supply stay. It can be selected, but ignores orders (log line).
2. Once per second every orderless nomad within 30 m checks if it is the **fastest** possible helper; only that one goes. Not able: down, held, tired, exhausted,
   resting, eating, already rescuing, nothing to bring.
3. Helper: own supply → bag → stockpile (picks up supplies) → walks over → 1 s → gives 1 unit (need −25 %).
4. No need at 100 % any more → gets up, Idle, looks after itself. The other need still at 100 % → the helper makes a second trip.
5. 180 s without help → dies. The body stays, but is no longer a unit in any other way.

**What interrupts what:** collapse > player order > rest at 0 % stamina > rescue > going to the light > the rest. A child state's own On Tick checks (rest when
tired, eat at 50 %) come before a rescue. Tired doesn't stop a rescue under way; 0 % does (own choice: the next helper takes over; ordered: resumes at 50 %).
RMB on a collapsed nomad = rescue order for all selected, any distance. The gather job is kept and resumed.
## Changes
**`AI/NomadsGameplayTags.*`**: `Unit_Order_Rescue`, `Unit_State_Collapsed`, `Unit_State_Dead`, `Unit_State_Rescuing`.

**`Survival/NomadsSurvivalComponent.*`** · EditAnywhere, `Survival|Collapse`: `float CollapseThreshold = 100` · `float CollapseSecondsToDeath = 180` ·
`float RescueRange = 3000` (cm). Add getters where needed, also for `GiveSeconds`.
- `bool IsAtCollapse() const`: Water or Plants need ≥ `CollapseThreshold`.
- `bool FindRescueSupply(const ANomadsUnit* Target, ENomadsResourceType& OutType, ANomadsResourcePatch*& OutPatch) const`: for each need of the target at the
  threshold, Water first: in this nomad's supply or bag → `OutPatch` null; else `FindStockpileWith(Type, very large radius, Gap)`.
- `bool GiveRescueUnit(ANomadsUnit* Target, ENomadsResourceType Type)`: supply −1, target `ApplyRestore`, `Target->ResetCollapseTimer()`, log on both
  ("Rescued Nomad 3 with 1 Water" / "Saved by Nomad 2 (1 Water)").
- `IsNeedy`: to the `.cpp`, public, false if the owner `IsDown()`. `CanSpare`: false if the owner is down or Rescuing. This covers every give, ask and meet path.
- `TickComponent`: owner down → clear `GiveTarget` and the activity text, return.

**`RTS/NomadsUnit.*`**
- `ENomadsOrderKind::Rescue`, **last in the list**; handle it in `StateForOrder`, `ResumeOrder` (only if the target is still collapsed), `DescribeOrder`.
- Private: `bool bCollapsed, bDead` · `float CollapsedSeconds, NextRescueCheckTime, RescueRetryTime` · `TWeakObjectPtr<ANomadsUnit> RescueTarget` ·
  `UpdateCollapse(float)`, `Collapse()`, `GetUp()`, `Die()`. Public: `IsCollapsed()` (lying but alive) and `IsDead()` replace the stubs; `bool IsDown() const` = either.
- `UpdateCollapse`, first in `Tick`: at 100 % → `Collapse`; collapsed and below → `GetUp`; else add time (not while the status is frozen), then `Die` at the limit.
- `Collapse()`: `StopLogic` (tasks clean up in ExitState), `StopMove`, clear `bHeldStill`, gather job, meet, delivery, watch, both order kinds and
  `Survival->SetOrderedPatch(nullptr)`; flag, state Collapsed, log "Collapsed: Thirsty 100%. Needs help within 180 s". `GetUp()`: state Idle, `StartLogic` as in `ReleaseHold`, log.
- `Die()`, in this order: flags · state Dead · log "Died of thirst" / "Died of hunger" · controller `DropFromSelection` · hide both labels ·
  `GetCharacterMovement()->DisableMovement()` · `SetActorEnableCollision(false)` · `DetachFromControllerPendingDestroy()` (removes it from the crowd, so others walk
  through) · tick off for Status, Survival, Knowledge and the actor, **not Appearance** (pose). Nobody left alive → log "The tribe has died out".
- `BlueprintCallable void RescueNomad(ANomadsUnit* Target)`: shape of `MeetNomad`, but keeps the gather job. Nothing to bring → log "Can't rescue Nomad 3: no Water or
  Plants to bring", change nothing. `MeetNomad`: target dead → return; collapsed → `RescueNomad`, so the controller's RMB code needs no new branch.
- First line of all six order functions: down → log "Order ignored: collapsed" (silent when dead), return. `SetHeldStill`: return when down.
- `bool IsRescuing(const ANomadsUnit* Target) const`: state Rescuing and `RescueTarget` matches. **This is the claim**; it ends whenever the helper leaves the state.
  Don't clear `RescueTarget` in ExitState: a repeated order would lose it.
- `float GetRescueSeconds(const ANomadsUnit* Target) const`: −1 if not able (step 2, or before `RescueRetryTime`), else route length (via the stockpile) / `MaxWalkSpeed`.
- `bool TryChooseRescueTarget()`: once per second, like `TryChooseWatchTarget`; skip targets someone `IsRescuing` or someone else reaches sooner.
- `WantsToRest`: the "tired" part doesn't count in state Rescuing. `BlueprintPure float GetSecondsUntilDeath() const` (−1 = not collapsed).
- `GetCollapsedAnimation()`: falls back to `GetRestingAnimation()` (the agreed placeholder until T8).

**`AI/NomadsUnitStateTreeNodes.*`**
- Conditions `FNomadsShouldRescueCondition` → `TryChooseRescueTarget()`, `FNomadsShouldGoToLightCondition` → `ShouldGoToLight()` (T5).
- `FNomadsRescueTask`, after the Meet section (reuses `StartMoveToPatch`, `MeetGap`, `StopIfStillMoving`). Data: Parameter `float GiveReach = 120`; phase, type, patch, move id, timer, retries.
  - Trip: `ClearStandPoint`, `FindRescueSupply`, `MoveBagToSupply`; from a stockpile: walk there, `TryPickUpSupplies`; walk to the target; wait `GiveSeconds`;
    `GiveRescueUnit`; target still `IsAtCollapse` → next trip, else Succeeded. Activity text "bringing Water to Nomad 3".
  - Checked first every tick: target dead → log "Nomad 3 died before help came", Succeeded; target up → log "Nomad 3 is already up", Succeeded.
  - Walk ended short → restart it, at most 3 times. Failed → `RescueRetryTime` = now + `RetryCooldown` (5 s), else the root check loops.
- `FNomadsMeetNomadTask`: a dead target counts as invalid (Enter and Tick).

**`RTS/NomadsRTSController.*`**: `void DropFromSelection(ANomadsUnit*)`, then broadcast. Skip dead units in `SelectInScreenRect`, `GetUnitNearCursor`, `AddToSelection`.
**`Appearance/NomadBipedAppearanceComponent.cpp`**: `RestAnim` = `GetCollapsedAnimation()` when `IsDown()`. Lane B needs no event: the HUD filters on `IsDead()`.
## Edge cases
- Everyone collapsed: nobody helps, each dies at its own 180 s, the last one logs the tribe line.
- Helper collapses or gets an order: its claim ends, the next fastest starts within 1 s. Target dies on the way: helper returns to its job or Idle.
- Two helpers: never by themselves. By order all walk; the first saves, the rest stop. Both needs at 100 %: 2 units; each one restarts the 180 s.
- Selected nomad dies: selection and panel drop it at once. Dead as watch target: impossible (needs a worker in Gathering).
- 16x: all timers use game time; death after about 11 real seconds.
## Checks for QA
Hooks: `status.set_amount`, `status.set_frozen`, `survival.add_supply`, setting `collapse_seconds_to_death`, `rescue_nomad`, `get_seconds_until_death`. Held nomads never help.
1. 100 % in Idle, Moving, Gathering, Resting, Watching, Held → collapsed within 0.2 s, no order left, moves < 5 cm in 5 s, all six orders ignored. 99 % → nothing.
2. Rested helper 10 m away with 1 Water → target up within 15 s, Thirsty 75 ± 1, helper supply 0. Repeat with Water only in the bag, only in the stockpile (near).
3. Three free helpers → never more than one Rescuing (sample every 0.1 s); order it away → another starts within 2 s.
4. All others held → dead at 180 ± 1 s, again with the setting at 5. Both needs 100 % → up only after the second unit. Collapse a second time → same results.
5. Dead: not selected, `issue_meet_order` does nothing, controller gone, body moved < 5 cm; a nomad ordered straight across passes within 30 cm of its centre. Log clean.
6. **Soak:** 12 nomads, 2 days at 16x, no orders: report collapses, rescues and deaths. Balance numbers, not pass/fail.
# T5 · Night light
## What the nomad does
1. `IsDark()` and the map has a light: an orderless nomad outside the light walks to the nearest one, also when tired. At 0 % stamina it rests on the spot first.
2. Inside it idles, strolls, rests, watches, and takes only lit work. Its own job in the dark is **paused, not dropped**, and goes on in the morning; same for a full
   bag with the stockpile in the dark.
3. Need 50–79 %: only lit sources, own supply or a carrier within 5 m. **80 %+ and none of those:** goes into the dark, then comes back.
4. Ordered nomads ignore the night. When the order ends, the light rule applies at once. Rescues go into the dark. No light on the map: as today.
## Changes (bodies in build 2)
**`RTS/NomadsUnit.*`** · EditAnywhere, `Unit|Night`: `float LightRoamFraction = 0.8` (share of the lit radius it strolls in). Private:
`mutable TWeakObjectPtr<ANomadsTimeWeather> TimeWeather` (actor iterator when empty), `bool bGoingToLight`, `float LightRetryTime`.
- `BlueprintPure bool MustStayInLight() const`: orderless, `IsDark()`, `FindNearestLight` true.
- `bool IsTargetLit(const AActor* Target) const`: take the light nearest to the target, then `IsLit` at the target's point closest to it (resource:
  `GetClosestPointTo`; stockpile: centre moved towards the light by at most its radius). So a lake is lit where its shore is.
- `bool CanDoGatherJob() const`: `HasGatherTarget()`, and while `MustStayInLight()`: bag full → drop-off stockpile lit, else resource lit.
- `BlueprintPure bool ShouldGoToLight() const`: `MustStayInLight()` and not `IsLit(here)`. False when exhausted, before `LightRetryTime`, `bGoingToLight`, in
  Consuming or Rescuing, in Gathering with `CanDoGatherJob()`, in Delivering to a lit stockpile.
- `WantsToRest`: the "tired" part also needs `!bGoingToLight && !ShouldGoToLight()`. `FindNearestResource`: skip unlit ones while `MustStayInLight()`.
- `BeginLightWalk()` sets `bGoingToLight`. `EndLightWalk()` does nothing if it isn't set; else clears it, and if still unlit `LightRetryTime` = now + 5 s (no loop).

**`AI/NomadsUnitStateTreeNodes.cpp`**
- *Wander* Enter, while `MustStayInLight()`: point from `GetRandomPointInNavigableRadius(light, radius × LightRoamFraction)`. Outside the light: `BeginLightWalk`, no
  `MinRadius`, log "Getting dark: heading to the light (12 m)". ExitState → `EndLightWalk`.
- *Has Gather Job*: `CanDoGatherJob()` instead of `HasGatherTarget()`. This one line pauses and resumes jobs everywhere in the tree.

**`Survival/NomadsSurvivalComponent.*`**: `FindStockpileWith`, `FindResourceWith`: new `bool bLitOnly = false`. `ChooseSourceFor` passes `MustStayInLight()`; after the
carrier step, if lit-only and need ≥ `UrgentThreshold`, search again with `false`.
## Edge cases
- Night falls during a gather order: keeps working. During its own job: leaves at once, back in the morning.
- Light unreachable: retries every few seconds, rests where it stands. Light goes out: next nearest, or as today if it was the last.
- Standing just outside while working at a lit resource is allowed, else it swings back and forth at the edge. 16x: a night is about 27 real seconds; everything scales.
## Checks for QA
Hooks: `set_hour`, `hold_clock`, `is_lit`, `must_stay_in_light`, `should_go_to_light`.
1. Hour 0, 12 orderless nomads, empty bags, within 40 m → all lit within 90 s, then for 180 s. Allowed outside: Consuming at 80 %+, Rescuing, Gathering at a lit resource.
2. Move order 20 m into the dark → arrives within 1 m, then returns. Ordered gatherer in the dark → same job after 120 s.
3. Own job in the dark, hour 12 → 0: job kept, not worked on; hour 8 → working on it within 60 s. Same with a full bag and a dark stockpile.
4. Thirsty 60, only dark water → stays. 85 → goes, drinks, lit again within 90 s. Tired 20 % in the dark → light first, then rest. 0 % → rests in place.
5. `CampfireIntensity` 0 + `apply_campfire_settings` → `must_stay_in_light` false for all. No nomad changes state more than 10 times in 60 s (catches loops).
# T6 · Boredom and personal space
## What the nomad does
- **Gathering:** each job (new target, new order, or new bag after a delivery) gets one hidden roll: not bored (about 3 in 4), or bored after a random number of
  units, before the bag is full. Then it wanders off, or delivers the part load. The job is gone, ordered or not. For 60 s it takes no job by itself.
- **Before resting** (own choice, not exhausted, a living nomad within 5 m): sometimes walks 5–10 m to a freer spot first.
- **Never bored** when the job feeds its own need (Water while Thirsty, Plants while Hungry, 50 %+) at the start or when boredom would strike. Other orders and work sites never bore.
## Changes (bodies in build 3)
**`RTS/NomadsUnit.*`** · EditAnywhere, `Unit|Boredom`: `float WanderOffChance = 0.125` and `DeliverPartChance = 0.125` (per job, together 1 in 4) ·
`SpaceBeforeRestChance = 0.25` · `BoredPauseSeconds = 60` · `SpaceMinDistance = 500`, `SpaceMaxDistance = 1000` (cm) · `PersonalityVariation = 0.5`.
VisibleInstanceOnly, rolled in `BeginPlay` as 1 ± variation, not shown in the game UI: `float BoredomFactor, SpaceFactor`.
Private: `int32 UnitsUntilBored` (0 = not) with a BlueprintPure getter · `bool bBoredDelivers, bBoredDelivery, bJobForNeed` · `float BoredUntil`.
- Chance rule (one helper): setting ≤ 0 → never, ≥ 1 → always, else setting × factor, kept in 0..1.
- `BlueprintCallable void RollBoredom()`: remaining = min(free bag space, resource amount). `bJobForNeed`, work site or remaining < 2 → 0. Else one random number:
  below the first chance = wander off, below the sum = deliver; `UnitsUntilBored` = random 1..remaining − 1. Called from `GatherResource` (not while `bResumingOrder`),
  `SetGatherTarget` (target changed), end of `DropOffAll` (job remains). The first two set `bJobForNeed = IsNeedy(type)` before it. `ClearGatherTarget` resets both.
- `bool GetsBoredNow()`: counts down 1 unit; at 0: need rule applies → false. Else set `BoredUntil`, `bBoredDelivery` (if it delivers and the bag isn't empty),
  `ClearGatherTarget()`, true. Log "Got bored of gathering Wood: wandering off" / ": delivering 4 Wood", for an order + " (dropped your order)".
- `ClearDeliveryOrder()` also clears `bBoredDelivery`. Don't reuse `bDeliveryOrdered`: it would start T3's meal.
- `BlueprintCallable bool PickSpaceSpot(FVector& OutSpot)`: someone within `SpaceMinDistance`, chance roll, then up to 12 random reachable points between the two
  distances (lit ones at night); takes the one furthest from its nearest neighbour if that beats standing here, else false.

**`AI/NomadsUnitStateTreeNodes.*`**
- *Harvest*, after each unit that wasn't the resource's last: `GetsBoredNow()` → return Succeeded without writing the progress back. Existing arrows do the rest.
- *Is Carry Full*: also true while `bBoredDelivery`. *Wander*: no looking for resources before `BoredUntil` (Enter and Tick), else it takes the same tree again.
- *Rest*: data gets `FAIRequestID MoveId`, new `ExitState` (both build 1). Enter: orderless, not exhausted, `PickSpaceSpot` → walk, log "Wants some space: walking 7 m
  before resting". Tick: no stamina gain while walking; arrived or exhausted → stop and rest as now.
## Edge cases
- No stockpile has room: existing "Couldn't deliver" line, Idle, bag kept. Bored in the dark: goes to the light; a part delivery only runs to a lit stockpile.
- A resource that runs out first: no boredom, so slightly less often than the setting. Runs out of stamina on the way to its spot: rests there.
## Checks for QA
Hooks: the settings, `roll_boredom`, `get_units_until_bored`, `pick_space_spot`, both factors, `gather_seconds_per_unit` 0.2.
1. `roll_boredom` 400× per nomad (empty bag, 30+ resource) → share 0.25 × its factor ± 0.07; factors differ. Both chances 0 → never.
2. `WanderOffChance` 1 → bag never fills, job gone, log line, no own job for 60 s. Only `DeliverPartChance` 1 → part load reaches the stockpile. Ordered: "dropped your order".
3. Chance 1, Thirsty 60 + Water order → never bored, 10 units. Hungry + Plants the same. Thirsty + Wood → bored.
4. `pick_space_spot` 400×, neighbour 2 m away → 0.25 × factor ± 0.07, 5–10 m. Neighbour at 20 m or chance 0 → never. Real rest with chance 1 → walks, then rests to 100 %.
# Conflicts between the three
- Rescue ↔ night: rescue wins. Tired ↔ light: light first; only 0 % rests in the dark. Full bag ↔ night: waits for morning unless the stockpile is lit.
- Personal space ↔ light: lit spots only. A campfire's lit circle is about 6.6 m, so at night a nomad will rarely move away.
- Boredom ↔ order ↔ night: boredom ends the order, then the light rule applies. An ordered gatherer doesn't rescue by itself; RMB works and it returns to its job.
# Assumptions (what · why · where to change it)
- A1 Helpers bring only supply, bag or stockpile units, **not from a lake or plant**, so a nomad can die beside a lake · approved draft · `FindRescueSupply`.
- A2 Its own supply doesn't save a collapsed nomad · "Another nomad can save it" · `Collapse`. A3 The dropped order doesn't come back after a rescue · "drops whatever it does" · `Collapse`.
- A4 Each unit restarts the 180 s · two needs at once would be nearly hopeless · `GiveRescueUnit`. A5 A helper gives its last unit, even when needy · a life first · `FindRescueSupply`.
- A6 Resting and eating nomads finish first (about 20 s) · no back and forth · `GetRescueSeconds`. A7 Bag and supply of the dead are lost · simplest · `Die`.
- A8 A nomad sent into the dark walks back once it has arrived · "nomads without an order stay near light" · `ShouldGoToLight`.
- A9 Own jobs in the dark are paused, not dropped · else nomads get stuck with a full bag · `CanDoGatherJob`.
- A10 "Addresses a need" = its own need at 50 %+, the level it acts on · Survival `ActThreshold`. A11 1 in 4 is split evenly; space also 1 in 4, own jobs too · no number given · `Unit|Boredom`.
