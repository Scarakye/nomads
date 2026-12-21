# Nomad biped art handoff

Ready for the Producer/biped-code session. No Editor work has been performed by the art session.

## Files

- Local package folder is `F:\3D Modelling\Projects\Nomads\Biped\Exports`. The adjacent `Nomads_Biped_UE.zip` contains the same import set.
- Cat, Dog and Rabbit folders each contain seven skeletal FBXs in full-body coordinates. `Lookup.csv` maps all 21 filenames to BodyPart and TraitId for DA_NomadBipedLookup. It is a mapping reference, not an Unreal DataTable.
- Animations contains A_Biped_Stand and A_Biped_Walk. The skeleton is embedded in every FBX. One shared material slot named M_Nomad_VertexColor carries the same vertex colour convention across all parts. Create the actual material in Unreal.
- Editable originals are Biped_Cat_V2.blend, Biped_Dog_V2.blend and Biped_Rabbit_V2.blend in the parent folder. Biped_Export.blend is the derived centimetre-scale rig with all parts, initially showing Rabbit only.

## First import and checkpoint

1. Import Cat/SK_Biped_Cat_Torso.fbx first as a skeletal mesh, creating a fresh shared Skeleton. Use scale 1, scene conversion, imported normals and vertex colours from the FBX (Replace). Keep the bind pose. Disable animation, material, texture and physics asset creation for mesh imports. Leave geometry at the common origin.
2. Inspect the hierarchy before batching. Expect Root, Pelvis, Tail under Pelvis and both ToeFlex.L/R under their respective Foot bones. The exported rig contains 19 original bones plus two toe helpers. An importer may normalise dots or retain the Armature wrapper. Use the same importer and settings throughout. Verify the full hierarchy including unweighted bones on the torso. Avoid stripping limb or toe bones from the leader.
3. Import the other six Cat parts and Dog left arm with that Skeleton. Use a single opaque lit material connecting Vertex Color RGB to Base Color, roughness about 0.8. Assign it to slot 0 on every part. The FBX does not recreate the Blender shader graph. Missing markings or eyes indicate the colour import or material needs checking.
4. Import both animation files as **animation only** against that Skeleton. Each includes a Cat torso bind reference to preserve bone transforms. Skip mesh creation. Use exported time and 40 samples/s. Stand is one held pose encoded with two identical samples to avoid a zero-duration take. Walk is in place, 32 intervals plus the closing sample, 0.8 s, 140 cm per cycle. Keep pelvis and toe translations from the animation.
5. In /Game/Nomads/Data/DA_NomadBipedLookup assign Walk Animation, Standing Animation and **Authored Walk Speed = 175 cm/s**. Keep threshold 10 cm/s initially. Test at 175 cm/s for the approved cadence. Movement at 400 cm/s drives 2.29x playback. Tune movement separately. Do not change clip calibration to slow the unit.
6. Check placement in preview. Feet at local Z zero, Blender forward -Y, up +Z, centimetre FBX units. Start with zero offset. Confirm the muzzle faces the unit's movement direction before locking Mesh Yaw. Use 0 degrees if imported facing +X, -90 if +Y. The 180 cm template fits the capsule height before ears. Ears, arms, long feet and tails intentionally extend outside the gameplay capsule. Keep visual collision disabled.
7. In a controlled test use all Cat parts. While moving, swap only LeftArm to Dog. Confirm the shoulder stays closed, other limbs keep their phase and the unit stops in the standing pose. Then import the remaining 13 parts and populate all 21 lookup rows per CSV, replacing all Manny references. Keep the proof genetics config.
8. Check Randomise All in EUW_NomadGenTool and mixed units on map startup. Test Rabbit legs on Cat and Dog torsos in particular. Verify both toes bend on push-off without sinking. Check facing, selection, labels, navigation, stops and repeated rolls. Follow the existing Editor and PIE coordination rules.

## Validation and regeneration

The Blender originals passed all 54 torso pairings during standing and 32 walk frames. The export copy replaces Rabbit toe shape-key drivers with two translating helper bones on every rig. Only Rabbit feet use their weights. No additional clips or species logic are required by the export design.

Blender 5.3.1 reimported the 23 FBXs. All bind hierarchies matched. Comparing every vertex on all 21 pieces against the evaluated originals gave maximum errors below 0.001 cm for standing and all 33 walk samples. The Blender verifier disables automatic bone connection after import to allow pelvis translation. Unreal scale, colour, bone retention, animation compression and Leader Pose still require Editor checks.

To regenerate, run Scripts/export_biped.py in background Blender with Biped_Rabbit_V2.blend open. It reads both other V2 sources and overwrites the derived files and validation reference. Run Scripts/verify_fbx.py in a fresh Blender process. Refresh the ZIP after regeneration. The approved source files remain separate.
