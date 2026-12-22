# Gym terrain definition proof

Editor handoff for the [terrain definition plan](art-terrain-definition-plan.md). No new art asset is needed for the first comparison.

1. Get the Editor slot. In fresh PIE verify a flat ground component near the review framing. Prefer GYM_Ground_02 slot 0 if it fills enough of the view. Record actual material, actor transform, current look, resolution and screen percentage. Do not change the ramp, plateau, collision or navigation.
2. Fix exposure to match the original look, freeze unit motion without pausing the camera, and capture the saved material. Use matched framing at 55° and 2500 cm, with a close check at 1100 cm. Restore camera and time settings on exit.
3. Attach a transient dynamic instance of /Game/Nomads/MaterialTest/M_MT_Ground to that slot. Use the grassland values in the handoff, including PatchSoftness 0.15 and PatchScale 1400. Capture this as the material control. Confirm parameter readback.
4. Change only PatchSoftness to 0.045 and repeat the captures. If the patches are still too broad, capture a third option with PatchScale 700 and all other values fixed. Record if changing scale affects visible coverage.
5. Compare colour and greyscale. Record a continuous pan, pitch, rotate and slow zoom at native resolution, if available. Check whether blur follows motion or distance, whether surface edges stay readable, and whether the treatment competes with resources. Compare GPU cost in the same view.
6. Restore the original slot even if capture fails, end PIE without saving, and verify the original level is clean. Return capture paths, settings, readings and blockers. The designer selects a direction before any material rollout.

Do not attempt the later ramp accents, mask authoring or terrain rollout during this proof. Those depend on the first comparison.

## Result

Ran 24 matched PIE stills in colour and grey at 2500 cm, 1100 cm and an alternate yaw/pitch. [Comparison gallery](../nomads_v1/Saved/NomadsLook/terrain_definition_20261222_004709/Terrain-Proof.html). Lower softness clarified the patch boundary at gameplay distance, but the large, mostly empty slab still reads plain. The smaller patch scale is available alongside it. No recommendation to roll out from stills alone. Continuous motion, native-resolution and GPU checks were not captured in this slot. Original slot restored, PIE ended, and the Editor reported zero dirty map and content packages.
