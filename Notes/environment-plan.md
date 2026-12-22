# Test environment plan

Decided 2026-12-19. Status: blockout gym level in progress.

## Decisions
- **Unit count:** tens at a time. Use standard `Character` + `AIController` + Detour Crowd avoidance. No Mass AI.
- **Terrain:** modular static meshes on a grid, not Landscape. Low-poly, flat-shaded, cheap. Sharp cliffs and separate tiers.
- **Maps:** must allow partly procedural maps with authored set pieces and manual tuning (see below).
- **First step:** a blockout "gym" level, tested with the existing Top Down template character and camera.

## Metrics (single source of truth; change here first)
| Metric | Value | Why |
|---|---|---|
| Grid cell | 400 × 400 uu (4 m) | One tile = one generator cell. All pieces snap to it. |
| Tier height | 400 uu | Well above step height, so only ramps join tiers. About 2× unit height. |
| Ramp | 1 tier rise over 2 cells (800 uu) ≈ 26.6° | Under NavMesh/character max slope (~44.8°). |
| Ramp widths | 1 cell (narrow choke), 2 cells (wide) | Tests crowd steering at chokes. |
| Unit capsule | Radius 30, height 180 (see `unit-control-plan.md`) | Sets NavMesh agent: radius 32, height 180. |
| Tiers in gym | 0, 1, 2 | |

## Requirement → system
| Requirement | System |
|---|---|
| AI navigation + steering | NavMesh (Recast) + Detour Crowd |
| Point-and-click queries | Custom "Terrain" trace channel, simple box collision, snap click to NavMesh |
| Elevation | Separate tiers joined by ramps |
| POI readability | Placeholder resource actors with strong shape and colour; low-contrast terrain |
| Biome/weather | One master terrain material + Material Parameter Collection (global tint/wetness/snow) |

## Procedural support (partial PCG)
- **Grid of cells, each with a tier value (0..N).** A generator fills the grid; cliffs come from tier changes; ramps are placed by rule on tier edges.
- **Set pieces = Level Instances / Packed Level Actors** placed into reserved grid areas. Authored once, dropped in by the generator.
- **Manual tuning:** generate in the Editor, then edit by hand (the generator's output is ordinary actors). Runtime generation is optional later.
- **NavMesh:** static is fine for editor-generated maps. Runtime generation would need Dynamic NavMesh (affordable for small maps and tens of units).
- **Tool choice open:** Unreal's PCG framework plugin vs a small C++ generator. Needs approval before adding the plugin.
- **The gym uses the same tile kit** so the pieces are reusable by any generator.

## Gym layout
1. Flat field: baseline movement and camera.
2. Elevation block: tiers 0/1/2, wide ramp, narrow ramp, sheer cliff.
3. Choke and maze: crowd steering, stuck units.
4. POI row: placeholder resources on each tier, near cliffs, partly hidden.
5. Tall occluders: camera visibility of units.

## Built: `/Game/Maps/Lvl_Gym` (2026-12-19)
- 32 × 24 cells (12,800 × 9,600 uu), centred on origin. Actors labelled `GYM_*`, grouped under `Gym/` in the Outliner.
- Zones (cell x ranges): Field 0–10 (PlayerStart at cell 5,12) · Elevation 12–25 (north) · Maze 12–24 (south) · Occluders 26–32.
- POI materials: `/Game/Gym/Materials/MI_Gym_POI_Orange`, `MI_Gym_POI_Cyan` (instances of `M_FlatCol`).
- Game mode comes from the project default (`BP_TopDownGameMode`). Startup map is still `Lvl_TopDown`.
- NavMesh check (scripted path queries from PlayerStart): all 8 targets reachable — tier 1, tier 2, cliff base, U-trap, behind 150 uu gap, canyon, under overhang, behind tall wall. The 45° ramp is correctly excluded from the NavMesh.

### Terrain feature placeholders (added 2026-12-19, all in the Field zone)
| Feature | Cells (x, y) | Setup | Verified |
|---|---|---|---|
| Trees | 1–4, 1–4 | 10 cylinders Ø60, 500–800 tall, collision on | Trunks cut the NavMesh; units can weave between them |
| Grass | 7–11, 1–4 | 60 tufts 35–60 tall, `NoCollision` profile, `Can Ever Affect Navigation` off | Walkable; clicks pass through to the ground (fixed after playtest: tufts had kept `BlockAll`) |
| Water | 1–5, 15–18 | Basin floor −100, surface slab top −30, 4 discs; `NavModifierVolume` with `NavArea_Null`; `GYM_Water_PawnBlocker` (BlockingVolume, z −100..300: blocks Pawn, ignores Visibility + Camera, no nav effect) | Not on NavMesh; paths route around; clicks still hit the water surface (playtest: character walked on water via hold-to-move, which ignores the NavMesh → blocker added) |
| Pit | 6–11, 19–23 | Floor −400 (one tier), 2-cell ramp on its south edge, orange POI | Reachable by path from PlayerStart |

- Ground is now 7 merged slabs from −600 to 0 with holes for water and pit. NavMesh bounds now span z −700 to 1,600.
- New materials: `MI_Gym_Tree`, `MI_Gym_Grass`, `MI_Gym_Water`, `MI_Gym_WaterPOI` in `/Game/Gym/Materials`.
- **Two layers of blocking are needed** while the template's hold-to-move exists: NavMesh rules (for pathing) and physical collision (for direct steering).
- **Design hook — water walking as a unit ability (decided: not default):** later, add a custom collision object channel (e.g. `WaterBlocker`) for the blocker; water-walking units ignore it and use a nav query filter that allows a water nav area instead of `NavArea_Null`.
- **Performance hook:** grass/trees are one actor each. For real content use Instanced Static Meshes or the foliage tool.

### Findings to act on later
- **NavMesh islands on wall/pillar tops.** Clicking a wall top would give an unreachable target. Fix with the click → NavMesh snap rules or a null nav area on non-walkable tops.
- **POI markers cut holes in the NavMesh.** Orders onto a resource must target a point beside it, not its centre.

## Later
- Terrain trace channel + click-to-NavMesh (needs C++).
- Master terrain material + Material Parameter Collection biome switch.
- Replace LevelPrototyping blocks with a low-poly tile kit (Modeling Tools).

## Batch 3 (2026-12-22): environment as real game elements
Trees, grass (now 2x), rocks, water, stockpile and campfire are hoverable (soft white outline), LMB-selectable (outline sticks) and RMB-orderable (stockpile = force delivery). Details, Editor steps, tuning table and item-16 population needs: **`Notes/interact-env.md`**. Code on disk, UNBUILT.

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- Resource size always signals a gathering amount range (examples: small 10-20, medium 20-50, large 50-100; small grass 3, large grass 6). Examples only, no global rebalance.
- Designer allows collision footprint widths to differ to suit each asset size (grass, trees included); always verify clicking, gathering stance and movement around adjusted footprints.
- Art sources, exports and previews are organised per asset under F:/3D Modelling/Projects/Nomads; placement rules should suit generated maps with overrides for hand-placed set pieces.
- Out of first pass: separate stumps, regrowth, decorative variants, animated ripples, new storage meshes. Storage ideas: low bundle, loose stones, cut stalks, water container so the four piles read by form.
- Stockpile pile assumes a 100 cm sphere with only the upper half visible; native pile diameter 50-180 cm, cap 50. Patch art should read as walkable ground.
- New resource meshes: ground-centred pivot, simple convex collision matching the usable footprint; footprint uses render bounds, so a wide crown must not inflate gather stance.
- Pond: 1600x1200 hole x -6000..-4400, y 1200..2400 between GYM_Ground_00-03. GYM_Water_Surface (BP_Water, SW-corner pivot (-6000,1200,-100)) z -100..-30, height-only shrink to 0.2 (70 to 14 cm); GYM_Water_Floor z -600..-100.
- Pond blockers: GYM_Water_NavBlock (NavModifierVolume) centre (-5200,1800,0) ext 800x600x200; GYM_Water_PawnBlocker centre (-5200,1800,100) ext 800x600x200; four GYM_Water_POI_0..3 cylinders (120 dia x 30) sit on the surface. Gather footprint radius 800, stance from closest point on the box collision; any new shoreline needs its own collision plus matching nav cut and blocker.
- Free display areas on tier 0: A x -1800..-600, y -4600..600 (best); B x 1600..3400, y -1800..-200; C x 3400..4200, y -4600..1400. GYM_Ground_00 is one slab x -6400..6400, y -4800..1200, top z 0.
- Camera pawn defaults: pitch -55 (limits -85..-20), arm 2500 (min 800, max 6000, zoom step 300), 90 deg horizontal FOV, pan 2500/s, height offset -400..2000. Default frame width about 3600 near / 5000 focus / 8300 far; camera 2048 above and 1434 behind focus.
- Scale rulers: nomad capsule radius 30, half-height 90 (180x60); trees 2.5 / 3.3 / 4.2 nomad heights; pond about 27x20 nomad widths.
- Resource values 2026-12-21: Rock S/M/B amount 10/25/60, scale 1/1.6/2.6; Wood S/M/B 15/30/50, scale (.45,.45,4.5)/(.6,.6,6)/(.8,.8,7.5), trunk radius 22.5/30/40, shrink Z only; Water 1000; grass 3 (large 6).
- Stockpiles: Res_Patch_1 (-4400,-1170,2) and Res_Patch_2 (-4390,-210,2), instance Radius 310, Slot Count 6, Slot Gap 20 (BP default 200/4/20).
- Status areas (flat 4 cm, no collision): Poisoned x -4000..-3200 y 2000..2800; Burned x -4800..-4000 y -3200..-2400; Cold x -3350..-2650 y -1750..-1050; Hot x -3250..-2550 y -550..150; Hungry x -6150..-5450 y -1750..-1050; Thirsty x -6150..-5450 y -2650..-1950; Wet x -5650..-4750 y 2750..3650; Insane (pit floor) x -3000..-2200 y 3400..4200.
- Baseline vs new rock gather stance was equal (153 vs 149 cm from centre, 91-98 cm from edge); the saved NavMesh does not carve sphere rocks either, only the big Rock_3 (separate existing issue).
