# Gym vegetation · Batch 3 items 14 and 16

## Placement plan

- Keep the existing Gym fixtures and resource comparison rows available. Add a first pass of three loose pockets using the existing small and large grass meshes and small, medium and large trees. Use a ground-level pocket near the starting view, a pocket along a woodland edge, and a pocket on flat ground beside the raised terrain if the live route checks leave room.
- Place the live wood and grass Blueprints configured by interact-2. Use the existing live small and large grass amounts of 3 and 6. Retain tree trunk collision and the approved canopy visuals. Confirm new grass inherits the doubled root scale, then bring the 60 original grass instances' footprint in line with that default. Preserve their visual size and verify ground contact after the footprint change.
- Replace the campfire display copies with their matching selectable campfire Blueprints in place, retaining transforms and checking appearance and pickability. Coordinate with the time/weather slot for light registration and avoid duplicating light sources.
- Trace down to the terrain at each plant's centre and around its base. Keep the base on one flat surface and reject overlap with nearby resource bases or other blockers. Avoid steps, ramp mouths, the pond edge, stockpile access and nomad spawn space. Give the player clear paths between pockets and room to gather around trees.

## Proof and save

1. In the assigned post-build slot, inspect existing dirty packages and establish a clean on-disk Gym baseline with the lead before editing. Earlier temporary actors left the map dirty after removal. Check the before/after actor and property diff before any save. Capture the default camera and target pockets in PIE before placing anything. Match the pre-build camera at pitch −55°, yaw 0° and 2,500 cm arm. Compare grass using the world-space bounds of their rendering components and the source mesh dimensions. Whole-actor bounds include the resource label. Record the runtime scale and ground contact.
2. Record whether paths reach each cluster and cross the existing wide ramp, narrow stair/step approaches and pond bypass. Use identical endpoints before and after. Leave the intentionally steep slope at its recorded baseline. Then add placements in the editor world and retest in fresh PIE. Try a move order through a cleared corridor and gather from one new tree and both grass sizes. Verify clicks reach the resource and grass remains walk-through.
3. Capture the same pocket views after placement at normal gameplay zoom, plus one closer and one rotated view if those help verify grounding or occlusion. Match focus, pitch, yaw, zoom and viewport dimensions. Report lighting or moving actors if they differ between images.
4. Save only Lvl_Gym in the lead-approved slot after checking PIE has ended and the map is the only dirty package. Read back saved actors and recheck for dirty packages. Preserve the named actor list and the tested route endpoints in the final receipt.

## Baseline completed

- Pre-build default PIE ran 14:28:39–14:28:42 UTC on 2026-12-22. The Gym was clean before and after. The approved read-only slot was released.
- [Gameplay capture](../nomads_v1/Saved/NomadsLook/batch3_vegetation/before_build_default.png) and [camera, actor and bounds receipt](../nomads_v1/Saved/NomadsLook/batch3_vegetation/before_build.json).
- The receipt includes 69 existing grass actors and 10 live wood actors. The screenshot covers the default starting view. The existing comparison rows sit outside that framing, so the post-build proof needs separate matched close views of those rows.

## Saved pass · 15:19–15:21 UTC

- Added 15 trees and 26 grass resources in `B3_CampEdge_*`, `B3_Woodland_*` and `B3_Terrace_*`. Centre and four base-edge traces required flat ground. Placement required the sum of base radii plus 20 cm of separation. Canopies may overlap.
- The 60 `GYM_Grass_*` instances went from 0.35 to 0.70 in X/Y, preserving their Z scale and visible art. Replaced `ENVDISPLAY_Campfire_Small/Medium/Large` with `B3_Campfire_Small/Medium/Large` using the matching selectable Blueprints and original transforms. The campfires rendered lit in PIE.
- Matching wide ramp, upper steps and opening-corridor paths succeeded. The pit-steps query returned the same partial path before and after. A live move order reached within 10 cm horizontally of the corridor goal. The sampled grass visuals were 2.0× on each axis and 70/118 cm tall. Sampled new bases were within 0.75 cm of the flat ground.
- Saved only `Lvl_Gym` at 15:21:32 UTC with PIE stopped. The map was the sole dirty package before save, with zero dirty packages afterward. Fresh gather orders, physical clicks and a played step traversal remain eye-checks for the placed actors.
- [Placement list](../nomads_v1/Saved/NomadsLook/batch3_vegetation/placements.json), [before actor list](../nomads_v1/Saved/NomadsLook/batch3_vegetation/editor_before.json), [after actor list](../nomads_v1/Saved/NomadsLook/batch3_vegetation/editor_after.json) and [runtime checks](../nomads_v1/Saved/NomadsLook/batch3_vegetation/runtime_checks.json). For selective undo, remove the B3 actors, restore X/Y scale on original grass, and restore the three display campfires at the recorded transforms. The level backup is `Saved/NomadsLook/batch3_vegetation/Lvl_Gym_before.umap`.
