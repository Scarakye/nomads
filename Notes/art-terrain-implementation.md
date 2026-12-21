# Gym terrain proof implementation

Handoff for Claude · [Research and design rationale](art-terrain-first-pass.md)

## Scope and permissions

Build one temporary surface comparison in /Game/Maps/Lvl_Gym. Get an approved Editor slot before opening the map, running PIE or scripts, or compiling a material. Confirm the intended scratch material workflow with the designer before authoring any temporary material package. Run actor overrides in PIE. Keep the map and proof materials unsaved. Geometry, transforms, collision, traces, navigation, resource actors, source and Git are outside this proof. If the approved session cannot host a transient material, get separate approval for an isolated scratch asset before proceeding with that variant.

## Targets and preflight

- Primary pair: GYM_Tier1_Plateau and GYM_Ramp_T0-T1_Wide_2cell, slot 0. Alternate ramp: GYM_Ramp_T0-T1_Narrow_1cell if the wide ramp cannot be framed alongside a sheer face.
- Lower-ground candidates: GYM_Ground_00 through GYM_Ground_06, slot 0. In the live map, identify the slab touching the chosen ramp toe by inspecting actor bounds and checking the visible joins. Confirm whether the cliff face belongs to the plateau mesh or a neighbouring actor before including an edge treatment.
- Labels and slot indices come from Content/Python/NomadsLook/gym_original.json. That file records pre-preset material assignments. Record actual live materials from the components before overriding them. Expect MI_Look_Ground, MI_Look_Tier and MI_Look_Ramp from the saved preset readback. Record actor identity, transforms, slot indices, material paths and the exact camera framing.
- In fresh PIE verify the gameplay camera and saved light/grade, and check that the preferred 5 cm ink is applied. Use the existing resource and nearby Cat, Dog and Rabbit where possible. Keep their placement, resource state and labels matched across captures. Check that single and group move orders already reach both ends and record what happens when clicking the adjacent sheer face. Report a broken baseline before continuing gameplay comparisons.

## Material and capture sequence

1. Capture the current Gym as baseline A. Use 55° and a 2500 cm arm length. Capture colour and greyscale from the same gameplay camera, yaw, target, exposure and actor positions. Take greyscale via the existing look-dev slow-time method and verify neutral pixels. Avoid the preset-applying capture path if it reapplies lighting, palette or grade on top of the saved Gym setup.
2. Make a temporary rough, lit proof parent with metallic 0 and roughness 0.9. Expose top colour, face colour, ramp toe and crest colours, and ramp height endpoints in world centimetres. For the plateau use a geometric face-normal mask to separate horizontal top and steep faces, with a small blend around the threshold if needed. Ground is a flat colour. On the ramp interpolate toe to crest by clamped world height across the measured endpoints. The ramp uses its own mode so it stays in the walkable colour family. Parameter values are linear RGB. Start at Ground (0.30, 0.45, 0.22), Tier (0.39, 0.51, 0.25), Face (0.29, 0.25, 0.18). Set ramp toe to Ground and crest to Tier. Check the actual joins before capture.
3. Apply temporary per-component instance overrides to the recorded slots on the chosen actors only. Capture palette B in colour and greyscale with the same conditions as A. If the drop remains ambiguous, compare optional C using a 20–40 cm band below the lip on steep faces, roughly 10% darker than the cliff colour. Restrict the band to the short visible drop and keep it clear of the ramp opening. Skip C if the material cannot localise the band reliably or if B already reads clearly.
4. Use paired filenames such as A_baseline_colour, A_baseline_grey, B_palette_colour and B_palette_grey. Store the receipt with target actors, parameters and camera settings. Check the candidate from a second yaw, 1100 cm and 4600 cm, and during a move order. Leave foliage and any resource art swap for a separate comparison.

## Acceptance and rollback

- A reviewer can identify the upper level, drop and route before clicking in colour and greyscale. Ramp joins read as continuous. Nearby silhouettes remain clear, including a dark nomad near the shaded face. Report any marker interference.
- Repeat baseline move orders up and down with one nomad and a small group, and repeat the click near the sheer face. Ground picking, nearby resource inspection and gathering should match the baseline.
- In cleanup, restore each saved slot, post-process override and time dilation even if a capture fails. End PIE and confirm the original assignments in the editor world. Discard any unsaved scratch material through the agreed workflow. Return the paired captures, tested settings, baseline and candidate behaviour, and any checks that could not run. Stop for designer selection before any save or rollout.

Open decisions are the exact lower slab and face ownership after live inspection, whether B needs the optional band, and which treatment the designer wants to keep. The wide ramp is the default candidate. This handoff was prepared from disk only.
