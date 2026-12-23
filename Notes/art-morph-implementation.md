# Nomad coat morphs — visual pilot built in Unreal

One palette ties a mixed biped together while each part keeps its shape. [Runtime and test results](morph-pilot.md) · [Gen Tool](art-morph-gen-tool-plan.md)

[Open the offline gallery](<F:/3D Modelling/Projects/Nomads/MorphStudies/Gallery.html>) · [Mixed trio](<F:/3D Modelling/Projects/Nomads/MorphStudies/Renders/01_Trio.png>) · [Editable Blender proof](<F:/3D Modelling/Projects/Nomads/MorphStudies/Nomad_Morphs.blend>) · [Measured checks](<F:/3D Modelling/Projects/Nomads/MorphStudies/Audit.json>)

## What to judge in the offline gallery

- **At 2,500 cm**, use coat colour and the ear silhouette to find a nomad. The six projected bodies span 74–94 pixels vertically at 2560 × 1440 before ink. Cheek spots are too small to carry identity. At 1,100 cm the range is 180–227 pixels.
- **Up close**, compare the same Cat-headed mix in four colours, then four marking treatments. Star puts a broad signal on the crown where the overhead camera can see it. Bloom needs more space around chest tufts. Tide reads particularly well on long tails.
- **Shared look** puts Dusk and Star on all three mixes. Check the dark eyes against Dusk before approving it. The lighter Lagoon, Orchid and Ember coats leave more contrast.

The middle nomad has a Rabbit head, Cat torso, Dog arms, Rabbit legs and Cat tail. The trio together uses all 21 original meshes once. Left and right refer to the nomad’s own sides.

| Build | Head | Torso | Left arm | Right arm | Legs | Tail |
| --- | --- | --- | --- | --- | --- | --- |
| Lagoon / Star | Cat | Dog | Rabbit | Cat | Dog | Rabbit |
| Orchid / Bloom | Rabbit | Cat | Dog | Dog | Rabbit | Cat |
| Ember / Tide | Dog | Rabbit | Cat | Rabbit | Cat | Dog |

## Paint by role

A **mask** says where colour belongs. A **palette** supplies the colours. A long Rabbit foot and a short Dog paw can use the same light colour without sharing a texture layout.

| Role | Where it goes | Lagoon | Orchid | Ember | Dusk |
| --- | --- | --- | --- | --- | --- |
| Coat | Main fur and joint borders | #23C8C7 | #B27AF8 | #FF7460 | #5265C6 |
| Light | Muzzle, bib, paws and tail tip | #FFF4D1 | #FFEEDA | #FFF1BD | #FFE5EB |
| Deep | Ear edges, stripes and marking borders | #3E419B | #60348D | #A22B61 | #302354 |
| Accent | Ear insets, crown, cheek and cuff details | #FFB634 | #7FFFD4 | #FFCB40 | #FF7998 |

Eyes and noses use fixed ink #282038. Eye glints use #FFFCF3. Give the eyes a clear margin. Keep eyebrows readable and check dark palettes in shadow. Palette values above are sRGB swatches. Convert them once to linear colour for shading.

### Blender proof

- Copies the centimetre-scale Biped export, keeps the 21-bone rig, stand and walk, original vertex colours, UV0 tangent layout and UV1 `OutlineOct`. A UV is a coordinate that tells the material where to sample an image.
- Adds UV2 `CoatUV` on the copies. Four packed 3328² RGB masks cover all 21 parts. Red selects Light, green Deep, blue Accent, black Coat. A separate corner attribute `FaceLock` protects ink and glints. A single material covers all seven meshes of each rig.
- The helper builds padded triangle cells from the resting mesh, with nine samples per pixel. It uses this export’s face colours, vertex order and shape measurements to seed masks. Those shortcuts are specific to this mesh revision. The bake refuses a different input hash. The generated triangle grid can show small steps at high magnification and wastes space at lower texture resolutions.

### Unreal paint contract

- Keep original vertex colours, materials, skin weights, UV0 and UV1. The 21 base parts have painted copies. The three clean heads and five fitted accessories carry paint data directly on their own meshes.
- UV2 uses the padded triangle grid. Each marking, including Plain, has one shared mask with sRGB off. The material normalises RGB if the sum exceeds one and gives the remainder to Coat. It blends the four linear swatches before lighting.
- The exporter converts Blender's `FaceLock` to UV3 U. Every corner of a face has one value — 0.125 for paintable, 0.5 for ink or 0.875 for glint. Decode thresholds are 0.3125 and 0.6875. Apply locks last. This uses all four skeletal UV channels.
- Inspect the roles with `nomads.Morph.Debug 1`, then compare Original. Check for exposed eyes, mixed lock codes on a face, stale atlas revisions, missing channels and mask bleed at distance. Check normals, tangents, outlines and toe weights after import.

Continuous UV2 islands for the face, crown, chest, back, paws and tail remain an authoring option. That change would require repacking and rebaking the masks together, matching paint density and checking padded edges at smaller mip levels.

### Seams and mark placement

- Keep both sides of the neck, shoulders, hips and tail socket in Coat. Reserve a painted exclusion strip wide enough for the full walk and texture filtering. Check both sides at maximum bend. The proof uses rest-space cutoffs, so an artist should refine the borders around tufts and ears.
- Finish every mark within its part. Repeat a star, spot cluster or chevron in the same visual direction on the next part. Anchor cuffs to the wrist or ankle and rings to distance along the tail. Mirror the motif for opposite limbs, accounting for different lengths. A Rabbit tail gets a small local motif.
- For a future continuous stripe, define matching seam IDs, orientation, width and endpoint on both meshes. Approve each pairing in motion first. Without a match, use the local version. Bake in the rest pose so markings follow the skin when it moves.

## What Unreal stores

| Record | Current fields |
| --- | --- |
| Palette | Stable ID, label, revision and four sRGB role colours |
| Marking | Stable ID, label, atlas ID and mask. Plain is the library fallback |
| Paint profile | Part and trait ID, painted mesh, UV indices, lock encoding, atlas ID, supported markings and validated detail count |
| Nomad appearance | Requested palette ID, marking ID and version. The primary Head gene separately stores the ears/horns request |

`DA_NomadBipedLookup` points to `DA_NomadMorphs`. Its **29 profiles** cover the 21 base parts, three clean heads and five HeadAccessory meshes. The rig resolves the chosen head shape before checking paint compatibility, including any visible fitted ears or horns. A missing tail is fine. An unsupported motif falls back to Plain across the body. Invalid paint data or unusable Plain restores the selected meshes' original materials. The requested IDs survive fallback.

The Gym, Gen Tool and portrait use the same rig and shared immutable material on slot 0. Portraits track both coat and head-set changes. Random coats are built for map start, the selected-nomad cheat and the Gen Tool. [Generation and fallback rules](morph-pilot.md) explain how their defaults differ.

### Genetics boundary

Inheritance, required marking anchors, matching seam IDs, a saved variation seed and save-game persistence remain outside the pilot. A future inheritance test could choose one parent's whole palette and inherit the marking separately. Parent weighting, rarity, mutation and whether a shared mark denotes a group remain design decisions.

## Verification and next test

**Checked in Blender 5.3.1.** The saved file reopened with four packed masks and no linked libraries. Compared 21 meshes with the source copy, including geometry, weights, colour, UV0 and UV1. Checked 53 seven-part assemblies across 13 scenes, 2,424 protected face corners and matched camera pairs. Compared the stand plus 33 walk samples against the existing deformation reference for every part. Maximum difference was 0.000465 cm across 714 part samples.

**Approximation.** The 55° camera uses an assumed 90° horizontal field of view. The clearing uses copies of project trees, grass and rock with a procedural floor, Blender lighting and a screen-space exterior ink pass. These stills do not measure the Unreal grade, outline jitter, occlusion, performance or player recognition.

**Checked in Unreal.** The [pilot measurements](morph-pilot.md) cover import parity, all 54 torso-to-part pairings, a missing tail, mid-walk swaps, shared materials, fallback and recovery, outlines, portraits and a 12-unit cost sample. Build 3 [head-set QA](ms2-anatomy-tests/verify_t19.py) also verified the original look with unset genes, fitted swaps and portrait refresh. The original copies have one detail level. Transitions between levels remain untested.

**Open design check.** Repeat the unlabelled six-nomad search in sun and shade at 1,100 and 2,500 cm. Compare original, plain and marked coats on grass, dirt and wetland, including greyscale. Record search mistakes, eye readability and moving edges. Check dark palettes and tall head sets at the RTS camera and in portraits. Compare GPU time, draw calls and texture memory on the same views.
