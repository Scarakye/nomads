# Environment import + Gym comparison (env-import-1, 2026-12-21)

Owner: env-import-1 (batch mode). Step 2 of the environment, materials and morphs batch. Gym measurements: [environment-plan.md](environment-plan.md), end of note.
**State:** imported, placed, script-checked; committed by the Producer in `4611529`. Basin collision fix saved after that (uncommitted: `SM_Water_Basin.uasset`, this note, `env_import.py`). Live Gym resources untouched at that point. Nothing judged by eye.
**Since then (current state):** the meshes are used live through `DisplayMesh` / `DiscDisplayMesh` (`NomadsEnv/env_live.py`, `Notes/interact-env.md`); the `ENVDISPLAY_Campfire_*` copies became `B3_Campfire_*` Blueprints (`Notes/art-gym-vegetation-batch3.md`); a live campfire (`ANomadsEnvProp`, Is Light Source) now blocks nomads and cuts the NavMesh (MS2 T6, `Blocker` capsule in `NomadsEnvProp.cpp`). Sections 2 to 8 describe the first import test.

## 1. Assets (`/Game/Nomads/Environment/`)
| Folder | Meshes | Size W×D×H cm (= Roundtrip.csv) | Simple collision (read back) |
|---|---|---|---|
| `Campfire/` | `SM_Campfire_Small/Medium/Large` | 112×112×94 · 182×182×166 · 266×266×263 | none (as authored; a live campfire gets its blocker from `ANomadsEnvProp`, not from the mesh) |
| `Resources/Tree/` | `SM_Tree_Small/Medium/Large` | 198×166×450 · 308×237×600 · 428×347×750 | 1 hull each, **trunk only**: radius 22.5 / 30 / 40 (= today's cylinders) |
| `Resources/Grass/` | `SM_Grass_Small/Large` | 35×35×35 · 35×35×59 | 1 hull each, radius 17.5 (= today) |
| `Resources/Water/` | `SM_Water_Basin`, `SM_Water_Bend` | 1600×1200×70 · 1600×1048×70 | Basin: 1 convex box ±800 / ±600 / 0–70 (fixed, see below) · Bend: 3 hulls, 800×524 half-size |
| `Stockpile/` | `SM_Stockpile_Dirt` | 620×620×2 | 1 hull, radius 310 |

- Import (script, legacy FBX importer like `biped_import.py`; `Interchange.FeatureFlags.Import.FBX` set to 0 for the call, then restored to 1): scale 1, import normals, vertex colours Replace, combine meshes, no auto collision, no material/texture import, no lightmap UVs, Nanite off. 1 LOD, 1 slot each, slot 0 = `M_Env_VertexColor` (existing, `/Game/Nomads/Environment/Resources/`).
- Pivots: all bottom-centre (bounds min z 0, centre x/y 0).
- **Basin collision: FIXED (2026-12-21, after the batch-2 build).** The first import dropped the FBX's `UBX_SM_Water_Basin_00` (no shape, no warning). The Advisor re-exported it as `UCX_SM_Water_Basin_00` (render payload unchanged). Re-imported over the asset with `m.reimport_basin(confirm=True)` (same settings, auto collision off, one hull per UCX). Read back: exactly 1 convex, 0 box/sphere/capsule. Probe extents ±800 X, ±600 Y, top 70, bottom 0. Render unchanged (332 verts / 460 tris in Unreal, same bounds), 1 slot = `M_Env_VertexColor`. `ENVDISPLAY_Water_Basin` unchanged ((−5200, 1800, −98), NoCollision, no nav). `GYM_Water_Surface` untouched (SM_Cube, (−6000, 1200, −100), 16×12×0.7, BlockAll). `m.nav_compare()`: 0/279 points changed, 3 paths identical. Interchange flag restored. Mesh SAVED. Shoreline/ripple colours: vertex colours aren't readable by script, so I checked that the render mesh is unchanged instead (eye-check item 5).
- Side effect: the temporary probe actor (spawn + delete) leaves `Lvl_Gym` marked unsaved with **no content change**. Not re-saved (it was already committed in `4611529`). Discard on close.
- Advisor's own import guide: `F:/3D Modelling/Projects/Nomads/Environment/Import.md` (+ `Previews.html`). It says "scene unit conversion on"; I imported with it off (as `biped_import.py`) and sizes came in exact, so the result is the same; the re-import keeps the same settings.
- Vertex colours: not read back by script (no API); eye-check below.

## 2. Placed in Lvl_Gym (outliner folders `ENVDISPLAY`, `ENVLIVE`)
Script: `nomads_v1/Content/Python/NomadsLook/env_import.py`: `place(confirm=True)` (re-runnable), `check()`, `collision_probe()`, `revert(confirm=True)`.

**Display copies** (StaticMeshActor, profile `NoCollision`, can't affect nav). Area A, yaw 0. Front row x −1450 (low items), back row x −900 (tall). "Old" = same mesh, material and scale as the live resource.
| Actor (`ENVDISPLAY_…`) | x, y, z | Note |
|---|---|---|
| `Campfire_Small/Medium/Large` | (−1450, −4300 / −3900 / −3450, 0) | visual only |
| `Stockpile_Disc_Old` / `Stockpile_Dirt_New` | (−1450, −2700, 3) / (−1450, −1900, 2) | old disc = engine Cylinder 6.2×6.2×0.02; its tint was a runtime MID, so the copy shows the plain base material (white-grey) |
| `Tree_Small_Old/New` | (−900, −4300 / −4050, 0) | |
| `Tree_Medium_Old/New` | (−900, −3650 / −3350, 0) | |
| `Tree_Large_Old/New` | (−900, −2850 / −2500, 0) | |
| `Grass_Small_Old/New`, `Grass_Large_Old/New` | (−900, −1900 / −1780 / −1600 / −1480, 0) | old heights 35 / 59 = the new sizes |
| `Water_Bend` | (2500, −1000, −69) | Advisor placement, area B: top 1 cm above ground |
| `Water_Basin` | (−5200, 1800, **−98**) | Advisor said −100; raised 2 cm so it draws over the live water (top −28 vs −30) instead of flickering |

**Live grass test cluster** (`ENVLIVE_…`, BP_Grass: walk-through + clickable profile kept, gatherable). 3 per row at x −1600 / −1450 / −1300.
| Row | y | Mesh | Amount |
|---|---|---|---|
| `Grass_Old_01..03` (control) | −1250 | BP default (SM_Cylinder, 35×35×50, MI_Gym_Grass) | 3 |
| `Grass_Small_01..03` | −850 | SM_Grass_Small, scale 1, slot-0 override cleared | 3 |
| `Grass_Large_01..03` | −450 | SM_Grass_Large, scale 1, slot-0 override cleared | 6 |

## 3. Script checks (editor world, no PIE)
- Bounds/position of all 26 actors match the table (sizes = Roundtrip.csv; ground lines 0, dirt 2…4, bend −69…+1, basin −98…−28).
- Collision: display copies `NoCollision`; live grass `Custom` profile, closest-point collision 17.5 cm on all 4 sides for old/small/large → **gather stance is unchanged** (stance comes from the closest collision point, `ANomadsResource::GetClosestPointTo`; since MS2 T2 it measures at the height of the mesh's middle, `NomadsResource.cpp:195`).
- Footprint radius (`GetFootprintRadius`, render bounds) = 17.5 for all 9 live grass (same as today).
- Click: a Visibility trace from above hits each live grass actor itself (9/9).
- Navigation: 279 sample points in areas A/B unchanged (0 diffs); 3 reference paths identical (A 5099 cm, B 2126, pond 3290). Grass does not carve the navmesh, old or new.
- Log: no shader, FBX or environment errors/warnings.
- **Not run:** PIE gather (Amount 6 actually yields 6, shrink looks right), PIE stance. Left for the eye-check below.
- Dirty after save: nothing. Saved: `Lvl_Gym` (single-file level) + 11 meshes.

## 4. Decisions / assumptions (review)
1. **No live tree, stockpile or water swap (this round; done later, see "Since then").** Trees: `GetFootprintRadius` uses the root mesh's *render* bounds (`NomadsResource.cpp:268`), so swapping the root mesh would give a 214 cm footprint (canopy) instead of 40 (trunk) and nomads would stand at the canopy edge. **Correction (after reading Import.md):** keep the cylinder root (gameplay, footprint, label, click all read the root only), hide only the root's visual and show the new art as a separate visual component. That is what `DisplayMesh` does now (`NomadsResource.h:176`). Stockpile: `DiscDisplayMesh` on `ANomadsResourcePatch` replaces the disc visual only (`NomadsResourcePatch.h:103`). Water: Producer listed it under "do not replace"; a live water resource has no display mesh (`env_live.py`).
2. Live test = **new grass actors** (9), not edits to the existing 60, so the field stays the control and revert is just deletion.
3. Basin display copy raised 2 cm (see table). It hides the live water's height shrink while it is present (gathering still works underneath).
4. Old-look display copies added beside each new tree/grass/stockpile, so old and new share one frame.
5. Grass Amounts 3 / 6 are the designer's values (via Advisor). They apply only to the ENVLIVE cluster; BP_Grass and the field are unchanged.

## 5. Revert
- Remove everything placed: in the Editor, `import NomadsLook.env_import as m; m.revert(confirm=True)`, then save `Lvl_Gym`. Or delete the `ENVDISPLAY` and `ENVLIVE` outliner folders. Or `git checkout nomads_v1/Content/Maps/Lvl_Gym.umap` (the level was clean before this session).
- Remove the meshes: delete the 5 new folders above in the Content Browser (nothing live references them).

## 6. Framing helper (`NomadsLook/framing.py`)
For shader/material tests: `f.editor(name)` sets the editor viewport to the game-camera pose (no PIE). `await f.pie(name)` drives the real camera pawn in a running Lvl_Gym PIE (reset rotation, pitch/yaw, zoom to arm, focus). `f.names()` lists framings.
| Name | Focus | Arm cm | Pitch |
|---|---|---|---|
| `gameplay` / `gameplay_pond` | area A centre / pond | 2500 | −55 (standard) |
| `rock` / `rock_baseline` | `Res_Rock_2` (new) / `Res_Rock_4` (sphere) | 1100 | −40 |
| `grass` / `grass_display` | ENVLIVE cluster / display grass | 900 / 800 | −40 |
| `tree` | tree pairs (aim z 300) | 2300 | −35 |
| `water` / `water_bend` | pond / bend | 2300 | −55 |
| `stockpile` / `campfire` | disc vs dirt / fires | 1500 / 1300 | −50 / −40 |
Verified: `editor()` for all 11 (gameplay camera = 1434 behind, 2048 above focus, matches preflight). `pie()` written but **not yet run**.

## 7. User eye-check (PIE)
1. Trees, old vs new (area A, `tree` framing): crown reads as a tree from 55°; trunk/fork visible; doesn't hide nearby nomads.
2. Grass, old vs small vs large (live cluster): the two sizes read as different amounts; order a gather on a large tuft → 6 units, a small → 3; tufts shrink and vanish at 0; easy to click near nomad feet.
3. Dirt stockpile vs old disc: reads as walkable ground; scale right for piles.
4. Campfires (3 sizes): sizes read distinct; visual only.
5. Water: pond with the basin (shoreline band, ripples) vs hiding `ENVDISPLAY_Water_Basin` (the old flat look); bend on flat ground in area B reads as water of another shape.
6. All new meshes: authored vertex colours show (not flat grey); no outline (by design).

## 8. Open / next
- Basin re-import: done (section 1). Stills for the Advisor's HTML: use `framing.py` names.
- Live tree test: done through `DisplayMesh` (see "Since then"); not re-run by eye here.
- Grass Amount 6 for the large tier is the designer's later answer (Producer relay); Import.md predates it.
- PIE gather/stance run on the ENVLIVE cluster and a `framing.pie()` test: next Editor slot.
