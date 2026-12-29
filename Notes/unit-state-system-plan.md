# Unit state system

Carried out; current state: `Notes/nomad-behaviour.md`.
Agreed 2026-12-19. Status: built and in use. This is the first-version plan (its numbers are first-version too); the rules for needs, rest, orders and later states are in `Notes/nomad-behaviour.md`. Builds on `Notes/unit-control-plan.md`.

## Decisions (user)
- **Tech:** StateTree, authored in the StateTree editor. C++ only adds new building blocks (tasks/conditions).
- **First states (nomads):** Idle, Moving (ordered), Wandering, Resting.
- **Orders vs autonomy:** a player order takes priority over autonomous work, including site work. Rest and rescue hand-over can defer an order, and collapsed nomads ignore orders. See `Notes/nomad-behaviour.md`.
- **Reuse:** animals, enemies/raiders and caravans/pack beasts will use the same system with their own trees.

## Architecture
- `ANomadsUnitAIController` owns a `UStateTreeAIComponent` (schema "StateTree AI Component").
  On possess it runs the tree named by the unit's `UnitStateTree` property → **one tree per unit type**, set in that
  unit type's Blueprint (`BP_NomadsUnit` → `ST_Nomad`). No tree set = old behaviour (orders move directly).
- **Orders:** `ANomadsUnit::MoveToLocation(Goal)` stores the goal and sends the StateTree event `Unit.Order.Move`.
  The tree's root has "On Event Unit.Order.Move → Moving", so it interrupts any child state.
- **Current state:** each state runs the task *Unit: Set State* with a tag (`Unit.State.*`). Tasks for Building, Searching and AtFire set their own tags. The unit stores the current tag,
  can show it on a text label above its head (`bShowStateLabel`, unticked on `BP_NomadsUnit`: the HUD's overhead bars show the task instead) and fires the Blueprint hook `OnUnitStateChanged`.
- **Stamina:** drains while the unit walks (`StaminaDrainPerSecond`), refills only in Resting (`StaminaRegenPerSecond`).
  Tired = stamina ≤ `TiredFraction` × `MaxStamina`.
- Engine modules added: `StateTreeModule`, `GameplayStateTreeModule`, `GameplayTags` (approved 2026-12-19).

## Reusable building blocks (C++, `Source/nomads_v1/AI/`)
Work on any `ANomadsUnit` subclass, so every unit type can use them.
| Name in StateTree editor | Kind | Does |
|---|---|---|
| Unit: Set State | task | Sets the unit's state tag on enter; never finishes by itself |
| Unit: Move To Order | task | Walks to the last order goal; succeeds on arrival, fails if blocked |
| Unit: Wander | task | Picks a random reachable NavMesh point (Min..Max radius) and walks there |
| Unit: Rest | task | Refills stamina; succeeds when full |
| Unit: Is Tired | condition | Stamina at or below the tired level (Invert option). No longer used by `ST_Nomad` (replaced by Unit: Should Rest) |

Added since (see the feature notes): tasks Move To Resource, Harvest, Drop Off, Survive, Meet Nomad, Watch, Rescue; conditions Is Carry Full, Has Gather Job, Should Rest, Has Survival Need, Wants To Watch, Should Rescue, Should Go To Light.
Engine blocks also usable: Delay Task, Move To, Debug Text, gameplay-tag conditions.

## ST_Nomad (`/Game/Nomads/AI/ST_Nomad`)
First version (the tree now also has Gathering, Surviving, Meeting, Watching, Rescuing and more: `Notes/nomad-behaviour.md`; the Is Tired checks are now Should Rest):

Root — transition: On Event `Unit.Order.Move` → Moving
- **Idle** (first = start): Set State Idle + Delay 3 ± 1 s. On Succeeded → Wandering; On Tick if Is Tired → Resting
- **Wandering**: Set State Wandering + Wander 300–800 cm. On Completed → Idle; On Tick if Is Tired → Resting
- **Resting**: Set State Resting + Rest. On Completed → Idle
- **Moving**: Set State Moving + Move To Order. On Completed → Idle (no tired check: orders win; rests after arriving)

## Adding a new state / unit type later
- New state from existing blocks: add it in the StateTree editor, no code.
- New behaviour (gather, flee, attack): one new C++ task or condition, then a Live Coding/rebuild.
- New unit type: Blueprint child of `ANomadsUnit` (or a C++ subclass) + its own `ST_*` tree.
- Possible later: move stamina/needs into a component; order queue; linked sub-trees shared between unit types.

## Build notes (2026-12-19)
- `ST_Nomad` was built by Python script (StateTree editing API), not by hand. To rebuild/inspect it, see lessons in
  `Notes/unreal-mcp-lessons.md` section 3.
- Root transition: On Event `Unit.Order.Move` → Moving. Idle's Delay = 3 ± 1 s. Wander 300–800 cm.
- `BP_NomadsUnit` → Unit State Tree = `ST_Nomad`. Stamina defaults: max 100, drain 0.4/s, regen 1.25/s, tired at 25 %.
  ≈ 7.5 s of walking makes a unit tired; a full rest takes 20 s.

## Gathering (agreed 2026-12-19)
**Terms:** "nomads" = the player's units (`ANomadsUnit`). "Resource" = a gatherable object on the map (`ANomadsResource`).

Decisions (user):
- Resource types: Plants, Wood, Water, Rock. Amount tuneable per instance. Depleted → removed from the map.
- LMB click a resource = inspect (label shows its type; proof of concept). Clicking a resource deselects nomads.
- RMB a resource with nomads selected = gather order. RMB ground = move (cancels the gather job).
- Gathering: stand next to it, +1 unit every `GatherSecondsPerUnit`, drains stamina (`GatherStaminaDrainPerSecond`).
- Carrying: **several types at once**, count per type, shared limit `CarryCapacity` (3, see "Carry capacity and drop-off"). The HUD Character Panel shows "Hauling: ..." (the old label above the nomad is off with `bShowStateLabel`).
- Tired while gathering → Resting → **back to the same resource** if it still exists, else Idle.
- Wandering nomads can gather a nearby eligible resource, subject to zone and light rules. `ResourceSightRadius` (500 cm) is the fallback when there is no discovery actor.

ST_Nomad additions:
- Root: On Event `Unit.Order.Gather` → Gathering.
- **Gathering** (Set State Gathering; rest under the current Should Rest rules)
  - **Approach**: Unit: Move To Resource. Succeeded → Harvest; Failed → Idle.
  - **Harvest**: Unit: Harvest. Completed → Idle.
- Resting: On Completed + Has Gather Job → Gathering; else → Idle.
- Wandering: Unit: Wander has "Look For Resources"; on spotting one it sets the gather job and finishes →
  On Completed + Has Gather Job → Gathering; else → Idle.
- Gather job is cleared by a move order or when the resource is depleted.

New C++: `ANomadsResource` (+ `BP_NomadsResource`), tasks *Unit: Move To Resource*, *Unit: Harvest*, condition
*Unit: Has Gather Job*, tags `Unit.Order.Gather`, `Unit.State.Gathering`.
Level: 5 placeholder rocks (`Res_Rock_*`) near the spawn in `Lvl_Gym`.

Status (2026-12-19): built and compiled; `ST_Nomad` updated (read back, compiles); `BP_NomadsResource` created;
rocks `Res_Rock_1..5` placed (amounts 5/8/12/20/30, ~9–13 m from the PlayerStart), level saved. Not yet playtested.
Gathering defaults (code, before personal pace): 180 s per unit, 0.4 stamina/s, sight 500 cm, reach 60 cm (since MS2 T2 reach is the real gap to the resource's edge).

## Resource Blueprints (2026-12-19)
Children of `BP_NomadsResource`, in `/Game/Nomads/Blueprints/Resources`. Type, amount and size (actor scale) are tuneable per instance.
| Blueprint | Mesh / material | Default scale | Type | Amount | Blocks Movement |
|---|---|---|---|---|---|
| BP_Rock_Small / Medium / Big | Engine Sphere, type colour | 1×1×0.7 / 1.6×1.6×1 / 2.6×2.6×1.6 | Rock | 10 / 25 / 60 | on |
| BP_Grass | SM_Cylinder, MI_Gym_Grass | 0.35×0.35×0.5 | Plants | 3 | off (walk-through) |
| BP_Water | SM_Cube, MI_Gym_Water | 16×12×0.7 | Water | 1000 | on |
| BP_Wood_Small / Medium / Big | SM_Cylinder, MI_Gym_Tree | 0.45×0.45×4.5 / 0.6×0.6×6 / 0.8×0.8×7.5 | Wood | 15 / 30 / 50 | on |

Level swap: `GYM_Tree_00..09` → wood (3 small / 4 medium / 3 big, by old height), `GYM_Grass_000..059` → BP_Grass
(kept each one's height), `GYM_Water_Surface` → BP_Water, `Res_Rock_1..5` → 2 small / 2 medium / 1 big (folder Gym/Rocks).
Names and folders kept. Grass is type **Plants** (label shows "Plants: N").

C++ added: `ANomadsResource::GetClosestPointTo` (nomads stand at/measure to the real edge, e.g. the lake shore; since MS2 T2 measured at the height of the mesh's middle) and
`bBlocksMovement` (off = only the mouse-click channel hits it, NavMesh unaffected).
Note: emptying BP_Water removes the whole lake. `GYM_Water_POI_*` cylinders are untouched (not resources).

## Carry capacity and drop-off (agreed 2026-12-19)
Decisions (user):
- `CarryCapacity` per nomad: **one shared total** across all types (default 3).
- Full → walk to the **nearest resource patch**, drop everything, then **return to the same resource** if it still exists, else Idle.
- **Partial loads are kept** (only full bags are delivered).
- One patch in `Lvl_Gym`, beside the spawn. Code supports several (nearest wins).

Design:
- `ANomadsResourcePatch` (+ `BP_ResourcePatch`): flat walk-through disc, stores delivered units per type, spawns one
  `ANomadsResourcePile` per type in a ring around its centre.
- `ANomadsResourcePile` (+ `BP_ResourcePile`): first version a hemisphere (sphere sunk to its middle) coloured by type; it is still the fallback
  when no art is assigned (`PileMeshes`; MS2: water is a fixed barrel filled in bands). Floating text
  `Rock: 23`, grows with amount (min/max diameter, amount for max size). Walk-through.
- ST_Nomad Gathering children, in order: **Deliver** (enter condition Is Carry Full; Set State Delivering + Unit: Drop Off;
  Succeeded + Has Gather Job → Approach, else → Idle), **Approach** (Set State Gathering + Move To Resource),
  **Harvest** (Set State Gathering + Harvest; Completed + Is Carry Full → Deliver, else → Idle). Harvest stops when full.
- New blocks: task *Unit: Drop Off*, condition *Unit: Is Carry Full*; tag `Unit.State.Delivering`.
Stockpiles are also where nomads eat, drink and pick up supplies (`ANomadsResourcePatch::Withdraw`). Generated maps start with none.
Status (2026-12-19): built and compiled. `BP_ResourcePatch` (Pile Class = `BP_ResourcePile`) and `BP_ResourcePile` in
`/Game/Nomads/Blueprints/Resources`; `Res_Patch_1` placed at (-4400, -650) beside the spawn, folder Gym/Resources.
ST_Nomad Gathering restructured as above (read back, compiles); the Gathering parent no longer has its own Set State.
If no site needs the load and no stockpile can take it, nomads keep the load. See `Notes/campsite-behaviour.md` for site delivery and leftovers.

## Pile slots (agreed + built 2026-12-19)
Decisions (user): auto ring + draggable slots; a type takes the **first free slot**; piles are **capped** (overflow
starts a new pile in the next free slot); when no slot fits, the **nomad keeps the rest** and goes Idle.
- Patch: `SlotCount` (4), `SlotGap` (20 cm), `SlotOffsets` (diamond widgets, drag in viewport), **Rearrange Slots**
  button, `bPreviewFullPiles`, `SlotPreviewColor`. Ring radius = (pile max diameter + gap) / (2·sin(180°/N)); disc
  radius = ring + half a pile + gap. Changing Slot Count re-spreads; otherwise dragged positions are kept.
- Editor preview per slot: footprint ring at full pile size + slot number (editor-only, hidden in game).
- Pile: `AmountForMaxSize` shown as **Max Amount** (default 50) = cap and full-size amount.
- `Deposit` returns how many fit; `DropOffAll` keeps leftovers; Drop Off fails if anything is left (→ Idle);
  `FindNearestPatch` skips patches with no room for what the nomad carries; Wander doesn't take jobs with a full bag.
- Res_Patch_1 read back: slots at ±141 cm, disc radius 251 cm. Not yet playtested.

## Depletion shrink (built 2026-12-19)
`ANomadsResource` remembers its full size and amount at BeginPlay. Each `TakeUnits` rescales the mesh linearly:
full size at the start amount → `MinShrinkScale` (code default 0.4, was 0.2 until MS2) at 1 unit left; the bottom stays on the ground.
- `bShrinkWhenDepleted`, `ShrinkAxes` (1 = shrinks), `MinShrinkScale` under **Resource|Depletion**, per instance.
- Rocks (1,1,1) get smaller; grass, wood, water (0,0,1) get shorter / lower. Read back on BPs and placed instances.
- Future art thresholds: replace the one "Size" line in `UpdateDepletionLook` (e.g. step sizes or mesh swaps).
Not yet playtested.

## Crowded gathering + resting label (built 2026-12-19)
- A **tired** nomad can queue a gather order until it reaches the gather rest target. The Resting label shows `next: gather <Type>` / `next: deliver` / `next: idle`
  (same rule as the arrows out of Resting; refreshed every frame while resting).
- Fix: Move To Resource picks the **nearest free spot** from a ring around the resource (8–48 spots, ~2.5 unit widths
  apart, plus the spot straight towards the unit). Spots claimed (`ANomadsUnit::SetStandPoint`) or stood on by other
  nomads on the same resource are avoided. Blocked (walk ended short, or no progress for `StuckSeconds` = 1 s) →
  pick a new free spot, up to `MaxRetries` = 4. Current crowded-job rules can wait or watch instead of dropping the order. Drop Off frees the claimed spot.
Not yet playtested.
- Fix (Live Coding, 2026-12-19): "stuck" now means no progress toward the unit's **own claimed spot** (walking around
  a rock kept the distance to the rock the same, so circling nomads burned their retries). A nomad that arrives early
  (in reach partway along its walk) re-claims the spot it actually stands on, freeing its planned one.
- Root cause of "Idle next to the rock" (2026-12-19): the rock BPs used the engine Sphere scaled unevenly
  (e.g. 2.6×2.6×1.6). Sphere collision can't scale unevenly, so it used the smallest axis: the big rock's collision
  was an 80 cm-radius ball inside a 130 cm-wide visual → reach measured ~50 cm too far, and NavMesh formed on top.
  Fix: rocks are now **uniform-scale half-buried domes** (Small 1.0 @ z −10, Medium 1.6 @ −20, Big 2.6 @ −40;
  collision edge = visual edge). Solid resources set `bFillCollisionUnderneathForNavmesh` (no NavMesh on top).
  Stand spots are projected at foot height with 60 cm vertical tolerance. Give-ups log to `LogNomads`.
  Rule for future placeholder/final art: don't scale sphere/capsule-collision meshes unevenly.
- Rock material (2026-12-19): new `/Game/Gym/Materials/MI_Gym_Rock` (child of M_FlatCol, Base Color 0.16/0.15/0.14)
  on the 3 rock BPs and the 5 placed rocks; rocks' Color By Type off. The placed rocks had a saved `None` material
  override (left by the old type tint), which showed the engine DefaultMaterial.
