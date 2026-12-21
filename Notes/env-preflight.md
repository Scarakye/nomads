# Environment preflight (Lvl_Gym live readback, 2026-12-21)

Owner: env-preflight-1. For: Codex Advisor art batch (`art-environment-morph-batch.md`). **Read-only**: nothing changed or saved.
Source: editor world `/Game/Maps/Lvl_Gym` (159 actors), read by script. PIE was already running (not started by me, left running), so nomad/camera facts come from the PIE world. Raw dump: `nomads_v1/Saved/envpreflight_raw.json`.
All units cm. Ground (tier 0) top = z 0. Camera yaw 0 looks along +X, so screen-right = +Y.

## 1. Resources (placed in the editor world)

**Shared (all resources):** `Color By Type` = false · `Label Offset` = 40 (label z = mesh bounds top + 40) · `Min Shrink Scale` = 0.2 · shrink keeps the bottom fixed · actor scale is on the root mesh (no child offset).

| Source | Placed | Amount | Mesh · material (slot 0) | Size W×D×H | Ground line (bottom / top z) | Collision | Footprint radius | Shrink axes |
|---|---|---|---|---|---|---|---|---|
| BP_Rock_Small | 2 (`Res_Rock_1` (-3621,450), `Res_Rock_5` (-3731,-602) yaw 160) | 10 | `Sphere` · `MI_Gym_Rock` | 100×100×100 (scale 1) | −60 / 40 (actor z −10, centred pivot) | BlockAll, sphere r 50 ×scale | 50 (64 at yaw 160) | 1,1,1 |
| BP_Rock_Medium (baseline) | 1 (`Res_Rock_4` (-4929,-1188) yaw 120) | 25 | `Sphere` · `MI_Gym_Rock` | 160 dia (scale 1.6) | −100 / 60 (actor z −20) | BlockAll, sphere r 50 → 80 | 109 | 1,1,1 |
| BP_Rock_Medium (new mesh) | 1 (`Res_Rock_2` (-4670,1062) yaw 40) | 25 | `SM_Rock_Medium` · `M_Env_VertexColor` (override cleared) | 160 box (scale 1.6) | **−20 / 140 (actor z +60)** ⚠ | BlockAll, hand-set sphere r 50 → 80 | 113 | 1,1,1 |
| BP_Rock_Big | 1 (`Res_Rock_3` (-5295,94) yaw 80) | 60 | `Sphere` · `MI_Gym_Rock` | 260 dia (scale 2.6) | −170 / 90 (actor z −40) | BlockAll, sphere r 50 → 130 | 151 | 1,1,1 |
| BP_Wood_Small | 3 (`GYM_Tree_01/03/04`) | 15 | `SM_Cylinder` · `MI_Gym_Tree` | 45 dia × 450 (scale .45,.45,4.5) | 0 / 450 (base pivot) | BlockAll, 1 convex (cylinder) | 22.5 | 0,0,1 |
| BP_Wood_Medium | 4 (`GYM_Tree_02/06/08/09`) | 30 | same | 60 × 600 (.6,.6,6) | 0 / 600 | same | 30 | 0,0,1 |
| BP_Wood_Big | 3 (`GYM_Tree_00/05/07`) | 50 | same | 80 × 750 (.8,.8,7.5) | 0 / 750 | same | 40 | 0,0,1 |
| BP_Grass | 60 (`GYM_Grass_000…`) | **3 (all 60)** | `SM_Cylinder` · `MI_Gym_Grass` | 35 dia × 35–59 | 0 / 35–59 (base pivot) | Custom profile (walk-through, clickable), 1 convex | 17.5 | 0,0,1 |
| BP_Water | 1 (`GYM_Water_Surface`) | 1000 | `SM_Cube` (corner pivot) · `MI_Gym_Water` | 1600×1200×70 (16,12,0.7) | −100 / −30 | BlockAll, 1 convex (box) | 800 | 0,0,1 |
| BP_PointOfInterest | 15 (see below) | 1 (type Rock), work site on, wanderers off | `Cylinder` · `DefaultMaterial` (no override) | 150 dia × 150 (scale 1.5) | centred, sits on its tier | BlockAll, 1 convex | 75 | shrink **off** |

Wood locations: Small (-5911,-3416) (-5462,-4188) (-5908,-4123) · Medium (-5832,-3906) (-5109,-3714) (-5019,-3390) (-5369,-3380) · Big (-5322,-3890) (-4982,-4225) (-5692,-4225). One wood grove ≈ x −5900…−4980, y −4230…−3380.

⚠ `Res_Rock_2` now sits 80 cm higher than `rock-proof.md` records (centre z −20 there, +60 now): only 20 cm buried, top at 140. Changed after the proof; not by this session.

**Grass: there are NOT two grass sizes.** All 60 are one class, one Amount (3), one width (35). Only height varies, continuously: 35–39 cm ×12, 40–44 ×8, 45–49 ×14, 50–54 ×16, 55–59 ×10 (median 48). Field ≈ x −3520…−2060, y −4355…−3222. Two distinct grass tiers with different amounts would be new work (new Blueprint or per-instance Amount).

**Stockpile:**
| Item | Placed | Values | Mesh / size | Collision |
|---|---|---|---|---|
| BP_ResourcePatch | 2: `Res_Patch_1` (-4400,-1170,2), `Res_Patch_2` (-4390,-210,2) | instance: Radius 310, Slot Count 6, Slot Gap 20 (BP default: 200 / 4 / 20), Preview Full Piles off | `Cylinder` disc 620 dia × 2 (z 2…4), basic-shape MID; 7 mesh components (disc + slot previews) | Custom (walk-through) |
| BP_ResourcePile | 0 placed (spawned per delivery) | BP default: Min/Max Diameter 50/180, full at 50, Height Ratio 0.5, Label Offset 30, Color By Type on | half-buried sphere (100 cm mesh, upper half visible) | (runtime) |

**POIs (BP_PointOfInterest, x/y/z):** Pit_POI_A (-2600,3800,−400) · A_Field_1 (-4400,-2800,0) · A_Field_2 (-3600,2400,0) · B_Field (-5200,3200,0) · A_Tier1 (0,3200,400) · B_Tier1 (200,1800,400) · A_Tier2 (2000,3600,800) · A_CliffBase_West (-1000,4000,0) · A_CliffBase_South (2800,600,0) · A_Maze_InUTrap (2600,-2800,0) · A_Maze_BehindTightGap (1800,-4400,0) · A_BehindTallWall (5200,-600,0) · A_UnderOverhang (5200,1400,0) · A_InCanyon (5200,3600,0) · B_NearPillars (5200,-4500,0).

**Status areas (flat 4 cm, no collision; avoid for display):** Poisoned x −4000…−3200 y 2000…2800 · Burned x −4800…−4000 y −3200…−2400 · Cold x −3350…−2650 y −1750…−1050 · Hot x −3250…−2550 y −550…150 · Hungry x −6150…−5450 y −1750…−1050 · Thirsty x −6150…−5450 y −2650…−1950 · Wet x −5650…−4750 y 2750…3650 · Insane (pit floor) x −3000…−2200 y 3400…4200.

## 2. Pond / water

| Part | Actor | Box (x / y / z) | Notes |
|---|---|---|---|
| Hole in ground | gap between `GYM_Ground_00/01/02/03` | x −6000…−4400, y 1200…2400 | **Rectangle 1600 × 1200**, straight vertical banks, ground top z 0 all round |
| Water surface (gatherable) | `GYM_Water_Surface` (BP_Water) | same rectangle, z −100…−30 | Top is 30 cm below the bank. Pivot at the SW corner (-6000,1200,−100). Height-only shrink to 0.2 (70 → 14 cm), removed at 0 |
| Pond floor | `GYM_Water_Floor` (StaticMeshActor, `SM_Cube`, `MI_Look_Water_Floor`) | same rectangle, z −600…−100 | BlockAll |
| Nav cut | `GYM_Water_NavBlock` (NavModifierVolume) | centre (-5200,1800,0), ext 800×600×200 | covers the whole pond |
| Pawn blocker | `GYM_Water_PawnBlocker` (BlockingVolume) | centre (-5200,1800,100), ext 800×600×200 | z −100…300 |
| Water POI markers | `GYM_Water_POI_0..3` (StaticMeshActor `SM_Cylinder`, `MI_Gym_WaterPOI`) | 120 dia × 30, z −30…0, at (-5600,1600) (-4960,1480) (-4720,2080) (-5440,2200) | sit ON the water surface, inside the blocked area (not BP_PointOfInterest) |

**Gather footprint:** footprint radius 800 (= half the longest side). Stand points come from the closest point on the water's box collision, i.e. the straight rectangle edge, so nomads stand on the bank ring just outside x −6000…−4400 / y 1200…2400. The west bank is only 400 wide (map edge x −6400). Exact stance gap at the water not measured (PIE belonged to someone else; no reach run). Rock reference from `rock-proof.md`: stance ≈ 90–100 from the collision edge.
**For a free-shoreline water approach:** today the shoreline, nav cut, pawn blocker and collision are all the same axis-aligned rectangle. Any new shape needs its own collision (closest-point stance) and a matching nav cut / blocker.

## 3. Display space (tier 0, clear by ≥ 200 of every mesh, resource, POI, status area, volume and the spawn)

| # | Area (x / y) | Size | Centre | Neighbours | Use |
|---|---|---|---|---|---|
| A (best) | x −1800…−600, y −4600…600 | 1200 × 5200 | (−1200, −2000) | Wall_A (x −400) east, Tier1 plateau (y 800) north, Cold/Hot areas (x ≤ −2450) west | Row of 3 campfires + 3 trees + 2 grass + dirt patch along +Y: reads left-to-right at default yaw; 5200 ≈ frame width at arm 2500 |
| B | x 1600…3400, y −1800…−200 | 1800 × 1600 | (2500, −1000) | Narrow ramp (1600…2000, 0…800) north-west, Wall_B_3, U-trap south | Squarer: test water shapes (needs a dug basin or a raised rim; ground here is one flat slab) |
| C | x 3400…4200, y −4600…1400 | 800 × 6000 | (3800, −1600) | U-trap, TooSteep ramp, Pillars, TallWall test features | Backup strip; close to nav test features |
(Also free: x 0…1000, y −4600…600 between Wall_A and Wall_B, but it is the maze test lane; avoid.)
Ground here = `GYM_Ground_00` (one slab, x −6400…6400, y −4800…1200, top z 0, `MI_Look_Ground`). A real hole for water would need a slab edit; a raised-rim or overlay water shape does not.

## 4. Rulers and camera

| Fact | Value |
|---|---|
| Nomad capsule (`BP_NomadsUnit`, PIE) | radius 30, half-height 90 → **180 tall, 60 wide**; actor pivot at capsule centre (z ≈ 90 on flat ground) |
| Nomads in PIE now | 24 `BP_NomadsUnit` (PlayerStart (-4344,0,100); spawn crowd kept clear above) |
| Camera pawn | `BP_NomadsCameraPawn` (values = C++ defaults) |
| Pitch | −55° default (limits −85…−20) |
| Arm | default 2500 (min 800, max 6000, zoom step 300); PIE arm currently 3400 |
| FOV / projection | 90° horizontal, perspective |
| Pan speed / height offset | 2500 /s · −400…2000 |
| Frame at default (16:9, flat ground, derived) | camera 2048 above and 1434 behind focus; ground visible from ~1230 before to ~2840 beyond the focus; width ≈ 3600 (near edge) / 5000 (at focus) / 8300 (far edge) |
| Scale vs nomad | grass 0.2–0.33 × nomad height · small rock top 40 · trees 2.5 / 3.3 / 4.2 × nomad height · pond 1600 × 1200 ≈ 27 × 20 nomad widths |

## Not done / open
- No reach or stance runs (PIE was in use by someone else). No screenshots.
- `Res_Rock_2` height change: confirm with the Producer whether intended.
