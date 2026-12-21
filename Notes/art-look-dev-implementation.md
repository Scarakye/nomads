# Look-dev implementation plan

## Goal and scope

Bring the corrected look-dev pass into normal Lvl_Gym play without running Python. Use the designer’s preferred **5 cm nomad outline**. Carry the terrain, lighting and camera grade forward as a reversible Gym preset for review. Their values come from the prototype and still need a designer eye-check. Keep gameplay zoom defaults and other maps unchanged.

Reference: [look-dev notes](look-dev.md), [art direction](art-direction.md), [corrected captures](../nomads_v1/Saved/NomadsLook/20261221_181713_580349_standard/), and [prototype settings](../nomads_v1/Content/Python/NomadsLook/__init__.py).

## Implementation order

1. **Nomad outline.** Reuse the existing `M_NomadInk` masked, unlit overlay. It expands the back faces along mesh normals to draw the silhouette. Create a tunable instance with Width 5 cm and the tested linear Ink colour (0.032, 0.043, 0.052). Integrate at the existing visual-part setup point so populated skeletal parts get the overlay on spawn and after appearance rebuilds. Preserve unrelated overlays and base materials. Apply only to visible nomad body parts. Keep an enable switch or nullable asset setting so the outline can be turned off. Scope initial rollout to the gameplay Gym.
2. **Terrain and lighting.** Use the tested `PALETTE` in the prototype as the source for material instance colours. Assign only the Gym geometry that matched the comparison. Leave markers and unmatched Grass and Water_Surface unchanged and report their actual assignments. Apply the tested warm sun (4.0, source angle 3°) and cool sky fill (1.2) to the intended Gym lights. Copy their linear colours from `_lighting`. Check sky capture and shadows with the authored setup before changing light mobility. Keep the values editable in the Editor.
3. **Camera grade.** Author the tested Gym grade in the existing camera or level post-process setup, whichever owns the view there. Use exposure bias 0.0, contrast 0.96, saturation 1.04 and RGB gain (1.025, 1.0, 0.98), with the same channel placement as the prototype. Check override flags and blending so the active gameplay camera receives the grade without affecting other maps.
4. **Keep comparison tools separate.** Keep Python capture, greyscale and zoom presets as review tools. Preserve the slow-time capture fix so camera grading can update. Restore time dilation after capture. When comparing widths again, use matching exposure, camera and unit positions. Capture baseline, grade without ink, grade with 5 cm ink, and greyscale. Once the look is authored, use an unchanged reference or disable the look for the baseline and prevent the script from applying the authored settings twice.

## Checks and handback

- Coordinate the Editor slot and follow project permissions for builds, PIE and saved changes. Confirm the intended map and asset set before saving. Keep changes scoped so the outline and Gym preset can be reverted independently.
- Fresh Gym PIE without the prototype running. Check spawn and appearance changes across Cat, Dog and Rabbit at standard zoom (2500 cm), then inspect at close and far zooms. Check the dog ears after the separate mesh fix, part joins, shadow-side outlines, and silhouette readability across terrain. Toggle the outline off and confirm base materials remain intact.
- Compare with the corrected captures under matching conditions. Verify the terrain assignments, camera grading, and a greyscale capture with no colour warning. Smoke-test a representative crowded scene for frame-time or rendering regressions from the extra overlay pass. Report actual results and any visual differences.
- Return the changed assets and comparison captures to the designer. Treat the 5 cm width as selected and the rest of the look as provisional until the eye-check.
