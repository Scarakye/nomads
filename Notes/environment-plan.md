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
