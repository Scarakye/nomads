# Rock proof (medium rock, 2026-12-21)

Owner: rock-proof-1. Plan: [art-resource-first-pass.md](art-resource-first-pass.md). **Stop point: waiting for the designer's look comparison.** Numbers only below; nothing was judged by eye.

## What exists
- Mesh: `/Game/Nomads/Environment/Resources/SM_Rock_Medium` (from `F:/3D Modelling/Projects/Nomads/Environment/Resources/Rock/SM_Rock_Medium.fbx`). Scale 1, normals + vertex colours Replace, no auto collision, no lightmap UVs, no material import. Bounds read back: extent 50/50/50 cm, origin 0 (centred pivot). Not Nanite, 1 LOD.
- Material: `/Game/Nomads/Environment/Resources/M_Env_VertexColor` (opaque, default lit, Vertex Color RGB to Base Color, Roughness 0.84). Set as the mesh's slot 0.
- **Collision (fix needed):** the FBX helper is named `USP_SM_Rock_Medium_00` but the mesh node is `Rock_Medium`, so Unreal ignored it (0 simple shapes after import). I added the equivalent by hand: one sphere, radius 50 cm, centred (same as the engine sphere it replaces). For future rocks, name the helper `USP_<mesh node name>_00`, or the shape won't import.
- Not checked: that vertex colours actually imported (no readback API found). Eye-check in PIE: the rock should show its authored colours, not flat grey.

## SAVED 2026-12-21 (away mode, user: "save what's there")
`Lvl_Gym` saved with `Res_Rock_2` swapped (`Res_Rock_4` untouched), after a NavMesh rebuild; `SM_Rock_Medium` and `M_Env_VertexColor` saved. Nothing else saved, not committed.
**Revert:** `git checkout nomads_v1/Content/Maps/Lvl_Gym.umap` (note: this also drops the earlier uncommitted look-dev level changes) or re-point `Res_Rock_2` to the old mesh/material (values below).
**User eye-check (PIE, Res_Rock_2 vs Res_Rock_4):**
1. Shape: reads as a rock at a glance, stepped shoulder visible from 55 degrees?
2. Colour: painted vertex colours show (not flat grey); warm top / quieter shadow face; separates from the ground.
3. Grounding: sits in the ground like the sphere (no floating, no gap); check after a few gathers as it shrinks.
4. Silhouette vs nomads: does it pull attention from nearby nomads (try a dark Dog beside it)?
5. Click the corners: clicks near mesh corners may pass through (sphere collision).
6. Outline is not applied to it, by design.

(The sections below were written before the save; ignore "UNSAVED" and "Do NOT save".)

## Gym state at proof time (was unsaved)
- **`Res_Rock_2` is still swapped** (left on purpose for the user's eye check): mesh `SM_Rock_Medium`, slot-0 override cleared (shows `M_Env_VertexColor`), `Color By Type` off. Transform, scale 1.6, Amount 25, shrink all-axis, min 0.2 unchanged.
- **`Res_Rock_4` is the untouched baseline** (Sphere, `MI_Gym_Rock`, same Amount/scale/shrink). Both rocks are yaw-rotated differently (40 vs 120), fine for comparing.
- **Do NOT save `Lvl_Gym`** unless the swap is wanted. Also unsaved: a NavMesh rebuild (`RebuildNavigation`) I ran in the editor world.
- **Original state of `Res_Rock_2`** (for revert): mesh `/Engine/BasicShapes/Sphere`, slot 0 `/Game/Gym/Materials/MI_Gym_Rock`, `Color By Type` false (same as the BP default). Revert = set those back (or close the level without saving). Nothing on disk changed except the new assets.

## Readbacks (original sphere = baseline)
| Check | Baseline sphere | New mesh | Result |
|---|---|---|---|
| Size | 100 cm sphere x 1.6 = 160 cm, centre z -20 (top +60, bottom -100) | 100 cm box bounds x 1.6, same pivot | same envelope |
| Collision | BlockAll, sphere r 50 (x1.6 = 80) | BlockAll, sphere r 50 (x1.6 = 80) | same |
| Footprint radius (code uses AABB of mesh box) | 109.3 (yaw 120) | 112.7 (yaw 40) | same box; differs only by yaw |
| Closest collision point | 80 cm from centre, all 4 sides | 80 cm, all 4 sides | same |
| Label height at full size | z 100 | z 100 | same |
| Click (Visibility ray from above) | hits at 0 and 50% of footprint, misses beyond ~80 cm | same | same |
| Gather stance, full size | 153 cm from centre (91 cm from edge) | 149 cm (98 cm) | same |
| Reach | true at stance | true at stance | same |
| Shrink at 5 left | scale 0.53, bottom stays at -100 | scale 0.533, rel z -73.3 (= bottom -100) | same maths |
| Zero removal | destroyed | destroyed (within the test, last events at 2-4 left shrink smoothly) | OK |
| Delivery | n/a | unit carried 10, delivered, carried reset to 1 and returned to the rock | unchanged |

## Not conclusive: nav blocking
- The saved Gym NavMesh does not carve the **baseline** sphere rocks either (path through baseline Rock_4 is a straight line; NavMesh exists at its centre). Only Rock_3 (big) shows carving. So there is no baseline to be worse than.
- `Res_Rock_2` sits at a ground edge with walls, so its profile is dominated by those.
- A/B on the same actor and spot (sphere vs new mesh, tiles refreshed): identical nav profile both times, and identical after removal. So the new mesh changes nothing. Whether rocks should carve is a separate existing issue (stale/unbuilt NavMesh, see `cheats-fixes.md`).
- Easy eye test: PIE, press `P` (show navigation) near Res_Rock_4 and Res_Rock_2.

## Test notes
- Wandering nomads strip resources fast (all rocks gone in ~70 s). I pinned all 12 nomads with `set_held_still(True)` and released one for the test.
- Click check is a Visibility line trace, not a real mouse click.
- Stance after delivery moved back to 165 cm from centre (the stand point is re-claimed). Baseline also varies (153, then 125, then 198). Not a mesh effect.

## Where to tune
- Collision size/shape: open `SM_Rock_Medium`, Collision menu (Static Mesh Editor). Sphere radius 50 cm now. Mesh corners may poke outside the sphere (clicks there pass through): add a convex hull if that matters.
- Look: `M_Env_VertexColor` (roughness 0.84 is the constant node). Colours are painted in the Blender file (vertex colour layer `Rock_VertexColor`).
- Which material shows: actor `Mesh` component slot 0 override (cleared on the proof) and `Color By Type` (off).
- Shrink: `Resource|Depletion` on the actor (`Min Shrink Scale` 0.2, `Shrink Axes` 1,1,1).
- Mesh replacement at scale: re-import over `SM_Rock_Medium` keeps references, but a re-import wipes the hand-set sphere. Redo it.
