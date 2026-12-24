# Optional anatomy · Head sets and wings

## MS3 · Genetic wings

The Gen Tool lists Ears / horns under Default parts, with one slot and one default. Wings are a separate cosmetic extra part. `DA_NomadGeneticsProof` adds the Fan trait and one Wings rule with an editable 20% chance. The separate roll keeps existing body, coat and head draws intact. No flight behaviour is attached.

`DA_NomadBipedLookup.WingSets[Fan]` fits all three torsos. `Biped/Wings/SK_Fan` uses the first pose of `A_Fan`, folded at 75% scale on Chest. It shares the map outline and appears in portraits. The independent MS2 study below still uses its own lookup. [Build 6 reload](../nomads_v1/Saved/MS3Wings/reload/result.json) passed 45 combinations and preserved the existing settings. [Trial views](../nomads_v1/Saved/MS3Wings/trial/) show each torso from behind and from the side. Inspect motion, overlap and portrait framing during play.

## Approved implementation brief · 22 December 2026

Prove that the generator can randomise compatible combinations of existing parts. Treat ears and horns as one authored set per selection. Make Bare selectable on a compatible clean head and keep existing baked heads compatible. Use only available compatible parts for random draws. Design wing mounts and articulation for folded and extended poses so the rig can support future flight.

Run repeatable random draws across the available parts. Check that each result fits, Bare removes the head accessories, and repeated swaps clear previous geometry. Check folded and extended wing clearance where a compatible rig exists. Record any missing asset dependency and report the tested combinations. The designer deferred longer limbs for future exploration because the current result "doesn't look good". Limb-length variants, flight behaviour and inheritance rules are out of scope.

## MS2 T19 and MS3 T13, T17 · Ears and horns on the shared biped

`FNomadGene::HeadAccessoryId` belongs to the primary Head. The Gen Tool's **Ears / horns** selector changes one complete set. The seven original body genes still determine the body. `ENomadBodyPart::HeadAccessory` identifies the extra visual and its coat profile. Pairing both sides and authoring the combined option keeps ears and horns clear of one another without rolling each ear separately.

| Selection | Visible head | Extra follower |
| --- | --- | --- |
| Legacy or unset | Original with baked ears | Empty |
| Bare | Matching clean head | Empty |
| Cat_Native, Dog_Native or Rabbit_Native | Matching clean head | Its own ears |
| Crescent | Matching clean head | Cat curl, Dog sweep or Rabbit arc |
| LeafCrescent | Matching clean head | Family horns with pointed, folded or upright ears respectively |

- `DA_NomadBipedLookup.HeadSets` has Cat, Dog and Rabbit rows. `/Game/Nomads/Biped/HeadSets` retains all eight `SK_T19_` meshes, including Bare and Native for each family and the two original shared meshes. MS3 adds [six fitted meshes](../nomads_v1/Saved/MS3Ears/save-progress.json) prefixed `SK_T17_`. Each has four UV channels and doubles as its painted copy. Six new HeadAccessory profiles bring `DA_NomadMorphs` to 35 profiles. The original body rows, skeleton, animations and speed settings remain intact.
- The choice ID stays shared. `NomadBipedLookup.cpp` uses a family paint key such as `Dog_Crescent` only when the fitted mesh and profile match. Otherwise the shared profile remains available to older lookups. [Build 7 reload](../nomads_v1/Saved/MS3Ears/reload.json) passed 38/38 checks. Compare [combined sets](../nomads_v1/Saved/MS3Ears/reload_1798079208060127100/LeafCrescent_close.png) and [horns](../nomads_v1/Saved/MS3Ears/reload_1798079208060127100/Crescent_close.png). [Independent MS3 QA](../nomads_v1/Saved/QA/ms3-art2/t17.json) passed 174/174.
- The set follows the [torso's pose](biped.md) in the same rest space with rigid Head weights. No new joint is needed. On removal the rig clears the follower's mesh, material override, visibility and outline. The portrait refresh key includes the requested ID.
- `GetHeadSetOptions` filters clean hosts and matching assets first. `RollHeadSet` draws uniformly from the available choices. Each complete row has four options including Bare. New random rolls exclude Legacy while manual selection and old records keep it available. With no valid option the roll leaves the ID empty. The Gen Tool uses a separate seeded stream so body and coat draws stay unchanged. Gameplay uses a separate fresh stream.
- Swapping head trait preserves the request. For example, Dog_Native on Cat shows the intact Cat head and reports the mismatch. Returning to Dog recovers the ears. `NomadBiped::Resolve` uses the same fallback for a missing fit. It never puts a second set over baked ears.

**MS2 independent QA passed 91/91** on build 3 before the family variants. The Gen Tool session replayed 256 seeds with matching body and coat results. All 12 host and set combinations appeared. Checks covered old genes, 36 swaps, 360 gameplay draws, moving heads, portrait refresh and outline flags. A real historical save, widget clicks and portrait framing remain unverified. Check the crown, subtle side-on Dog ears and tall horns visually.

## T20 · Fitted Dog wing study

The shared lookup keeps `DogFan.Demo` **Disabled**. `/Game/Nomads/MS2/Wings/DA_DogFanStudy` is an independent copy for the proof. `FNomadBipedRig::Build` allocates one extra component when either the study is enabled or the lookup has genetic wing sets at construction.

The study fit requires Dog torso and legs, intact Legacy Cat head, Cat right arm, Rabbit left arm and Rabbit tail. The study branch of `ApplyWings` checks the seven resolved IDs, host, Chest, independent skeleton and clip. A split head resolves to `Cat_Bare` even with Native ears, so T19 replacements suppress the study pair. With the study disabled, ordinary nomads can roll genetic wings with any fitted head.

`SK_DogFan` attaches to Chest using the study's calibrated `ChestRelativeTransform` and ticks after the torso. The five-bone rig starts at WingMount, with WingBase and WingFan on each side. Its own skeleton lets those four joints move without changing the biped leader. `SK_DogFan_Anim` holds Folded at 0 s or Spread at 0.4 s, or loops in Cycle over 0.8 s. The pair has separate materials and bounds, no collision or navigation, no shared coat and no outline band.

**Two places show different things.**

- A temporary PIE unit built with the duplicate lookup exercised all three modes carrying ten rocks on LoadedWalk. Fresh verification sampled 87 poses using Unreal transforms without measured mount drift, bounds escape or arm or tail intersection. The load has no visible mesh, so load clearance is unproved. [Independent QA](qa.md) passed 57/57 including wrong fits and 150 ordinary rerolls.
- The saved [Gym comparison](art-quadruped-anatomy-plan.md) uses seven standing skeletal mesh actors and one cycling pair tagged `MS2_Q_Demo…`. It copies the fitted pose and mount from the study. These eight actors have no unit, genes or orders. They show the silhouette and clearance at rest. Compare `Folded_back.png` and `Spread_back.png` under `nomads_v1/Saved/MS2Anatomy/T20/Editor/reload`. Folded tips can hide the tail from some angles.

Flight, breeding rules, combining wings with split heads, changing limb lengths and fitting other hosts remain outside this proof.

## Offline Blender evidence and limits

[Offline illustrated plan](<F:/3D Modelling/Projects/Nomads/ExtraBones/Gallery.html>) · [Editable Blender study](<F:/3D Modelling/Projects/Nomads/ExtraBones/ExtraBones.blend>) · [Measurements](<F:/3D Modelling/Projects/Nomads/ExtraBones/Audit.json>) · [Full PNGs](<F:/3D Modelling/Projects/Nomads/ExtraBones/Renders/>)

- [Current biped](biped.md) and [art handoff](biped-art-handoff.md) document 21 base meshes on the same 21-bone skeleton, seven base choices, Torso leading six base followers, a 40 Hz walk of 32 intervals covering 140 cm and a held stand. The existing proof guarantees Tail. Wings and Extra Limbs in the genetics vocabulary do not imply an extra render component or an extra joint.
- The pre-MS2 Gym reference capture `nomads_v1/Saved/NomadsLook/band_final/d2500.png` shows the original nomads for scale and group overlap. The gallery shows Blender 5.3.1 renders. For runtime evidence use the T19 and T20 captures above.
- Copied the packed [coat study](art-morph-implementation.md). The fixed mix is Cat head, Dog torso, Rabbit left arm, Cat right arm, Dog legs and Rabbit tail. Lagoon / Star throughout except the palette plate. All positions below are in the study’s centimetre rest space, +X toward the nomad’s left, −Y forward and +Z up. Recalculate bone-local transforms after import. Do not paste absolute model coordinates into socket offsets.
- The five-head plate removes only the Cat ear shells and insets on copies (453 → 381 vertices). It preserves the face, crown paint and cheek tufts. The runtime sets above include separately cleaned Dog and Rabbit heads. Removing whole connected pieces is specific to this mesh revision. Inspect the skull for holes after a split and keep the original head for old appearances.
- The wing study skins one mirrored pair to two new joints per side on disposable rig copies. The folded fan masks the Rabbit tail from behind. The flared version is a pose for inspecting clearance. In the overhead comparison the ear tips widen the silhouette while the horns shorten in projection. Check the actual gameplay orbit before judging recognition.
- The length studies edit rest geometry **and** joint centres on separate rigs. The hands and paws remain hand-sized. The longer legs raise the pelvis and all upper attachments by 22.44 cm. The three-link arm divides the forearm and reweights it around the inserted joint. Its cuff kinks in the test bend. These distinct binds cannot be interchanged as stock followers.
- Reopened the saved file. It has 16 scenes, 74 assemblies, 518 base objects, 61 added meshes, three packed marking masks and no linked libraries. Checked the new skin weights and rig references. At an identical 60 cm wrist target, the standard 51.48 cm chain stops 8.78 cm short with a 0.5% extension reserve. The 78.76 cm two-link and three-link variants reach it. This is a posed geometry test. No solver was run in Unreal.
- Replayed the original walk on the study rigs for frames 1–33 including the closing sample, both Dog feet. On 42 of 66 foot samples the original lowest vertex was within 1 cm of the ground. On those samples the long version changed sole height by up to **4.85 cm** and moved the ankle up to **10.73 cm** fore/aft relative to the control. These are paired differences. Actual sliding requires a world-space measurement. A matched stand alone is insufficient.
- Before ink the centre-front example at 2500 cm spans about **81 px folded and 142 px open** horizontally. Its length and head are fixed between these two views. Orientation matters. The rear turned example changes only from about 84 to 93 px.
- Field plates use a perspective camera, assumed 90° horizontal field of view, 2560 × 1440, copied project resources and a procedural floor. Compare the same six positions, poses and paint at 55° / 2500 cm, plus a closer view at 1100 cm. A 35° rotated and panned view and a steep 70° / 4600 cm view are stress cases. The camera limits were not measured here. Ink uses a Blender exterior mask. There is no temporal AA, moving occluder, nav, selection, LOD or frame-time proof here.

## Future fit research · outside the built proof

### Family and host fit

Use the following logical names in both anatomy plans. Each lookup needs family, rig and bind revision, host part and trait, geometry revision, landmark key, local parent bone or socket, local translation, rotation and scale, supported set IDs, side, neutral clearance and allowed motion. Validate original and painted versions against the same fit. A mirror changes handedness, so bake the right-side basis with positive scale, outward winding and correct normals. Do not save shared skeleton sockets to fix one head.

| Logical key | Biped trial point (cm) | Future quadruped requirement |
| --- | --- | --- |
| Ear.L / Ear.R | Head, near (±19, 0, 166) on the outer crown | Local temples behind the eye line, oriented from that skull. Clear the neck at head-down and the shoulder at turn. |
| Horn.L / Horn.R | Head, near (±10, −1, 173) on the inner crown | A second pair of crown points. Verify head lowering, pitch, muzzle sightline and ear sweep together. |
| Wing.L / Wing.R | Chest, (±12, 13, 120), behind the shoulders. Study hinge at (±48, 26, 143) | Upper thorax either side of the spine behind the moving shoulder blades. Derive up from the back surface and keep foreleg swing, neck, tail and folded tips clear. |
| ForeLength / HindLength | Shoulder → elbow → wrist and hip → knee → ankle, plus hand, foot and ToeFlex | Map proximal joint, intermediate bend(s), distal joint, paw contact and pole direction per chain. Validate withers and pelvis heights together over four contacts. |

Same logical ID can select a different fitted asset per family. Do not transfer the biped bind, global axes, walk or numeric offsets to the quadruped. Its initial study only needs reference landmarks. If a mount, either side, clean host, compatible revision, pose profile or required mesh is unavailable, suppress that whole set. Restore the intact host for a failed head replacement. Keep supported unrelated extras. Invalid length on either side returns both to Standard, and incompatible four-foot proportions revert to the standard stance together. Show a reason once and keep requested IDs for recovery. A missing mandatory base part still follows the existing missing-part path. Never attach to world origin or leave the previous set visible.

### Options for other rigs and future movement

1. **Rigid pairs.** Use the existing Head transform. A single paired mesh in common rest space with all weights on Head and the verified biped hierarchy can follow Torso. An equivalent rigid asset can use one fitted mesh socket if its outline and paint path support it. Author the two mount points even if the pair draws together. No horn animation. Add ear pivots later only for an expressive pose.
2. **Wings.** Test folded first on Chest. For movement keep the host’s 21-bone leader intact and attach a single self-contained paired rig to a fitted upper-back frame, with WingBase.L/R → WingFan.L/R moving relative to it. Keep the root still in that frame. Drive both sides from one fold parameter. No second copy of chest motion. An alternate shared family rig would need those extra bones evaluated on the leader and validated on all followers. A follower alone cannot supply missing leader transforms. Copy Pose can copy matching bones but needs its own later animation evaluation for extra joints. Evaluate host before accessory. Compare the added cost before adoption.
3. **Lengths.** Use one authored family proportion profile with the same number of joints, verified local segment lengths, compatible rest meshes, joint weights and a contact solution on the leader. A separate matched leader, followers and calibrated clip are simplest for an isolated proof. Runtime rest-offset or bone-length control would require a consistent pose on every part and validation of scale inheritance. Never stretch a single follower, hand, foot, socket or toe to fake reach. Protect shoulder and hip overlaps, maintain volume at bends and add loops or corrective shapes where a crease collapses.
4. **Inverse kinematics (IK)** works backwards from the desired hand or foot position. Solve a two-link chain from the shoulder or hip with a bend guide for the elbow or knee. Keep automatic stretch off, limit reach to a safe interval between the difference and sum of the lengths, soften near straight and preserve the prior bend direction. An unreachable hand target gets a clamped pose or an explicit step request within existing behaviour. An extra articulation needs a separately weighted chain and authored bend limits or preferred angles, with a multi-link solver such as FABRIK plus constraints. A free bend is ambiguous even at the same endpoint.
5. **Ground contact.** Start from the family clip and phase. Adjust body height and pitch before the final leg solve. Plant stance paws in world space, allow swing clearance, align the paw on slopes, retain the toe roll and blend into and out of contact. Recheck step length against actual displacement and playback speed. Use the existing 175 cm/s calibration as a control and measure each new stride. Four legs need a compatible support pattern and a shared body adjustment. Avoid solving each foot against an incompatible fixed torso. Preserve phase across compatible changes and stage unsupported rig changes at a safe stand.

Technical reading — Epic Games on [modular characters](https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-modular-characters-in-unreal-engine), [mesh sockets](https://dev.epicgames.com/documentation/en-us/unreal-engine/skeletal-mesh-sockets-in-unreal-engine), [Two Bone IK](https://dev.epicgames.com/documentation/en-us/unreal-engine/animation-blueprint-two-bone-ik-in-unreal-engine) and [FABRIK](https://dev.epicgames.com/documentation/en-us/unreal-engine/fabrik-animation-blueprint-in-unreal-engine). These are planning references. The live proof uses a rigid head set and separate wing rig. There is no runtime limb solver.

### Reproducing the pose comparisons

Open the saved study, choose a scene from the Blender scene selector and render with F12 for coat masks and ink. Scene 02 isolates Head, 03 and 04 show wing poses, 05 compares lengths, 06 is the posed reach test and 07 holds the original walk. Save edits to a new copy. Use the file for design comparisons only.

| Poses in 03 and 04 | Base rotation about Y, then Z | Fan rotation about Y | Frontal span before ink |
| --- | --- | --- | --- |
| Folded | 25°, 36° | 57° | 144 cm |
| Part-open | 12°, 17° | 26° | 244 cm |
| Display | 0°, 0° | 0° | 250 cm |

These are trial rotations about the study’s rest-space axes, converted into each joint’s own basis. Use the listed signs for the nomad’s left and reverse both axes for its right. The fan inherits the base rotation. The opening plate uses a separate display variation (15°, 22°, 28°) on the combined example. The tiny span change between part-open and display shows why a halfway control value may still obscure a neighbour. Test a tighter tuck and shorter inner feathers before increasing the wing size.

## Credits

Visual references, reproduced with credit in the offline gallery — Joseph Smit, [Loder’s Gazelle, plate LXIII](https://commons.wikimedia.org/wiki/File:The_book_of_antelopes_(1894)_(14780026404).jpg) for ear and horn separation. L. Shyamal after Blanche Stillson, [Wingfeathers](https://commons.wikimedia.org/wiki/File:Wingfeathers.svg) for broad groups around a joint. Eadweard Muybridge, [Animal Locomotion, plate 636](https://www.loc.gov/item/91727224/) for inspecting successive contact positions. The poses, extras and silhouettes were built on project copies.
