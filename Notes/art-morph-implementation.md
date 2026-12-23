# Nomad coat morphs

**Visual proof · 21 December 2026** — One palette per nomad. Keep the shape of each inherited part and choose the colours together.

**Status:** carried out in Unreal since: the pilot, random morphs at map start ([morph-pilot](morph-pilot.md)) and the Gen Tool controls ([plan](art-morph-gen-tool-plan.md)). Current behaviour is in `morph-pilot.md`; the text below is the original proposal. Inheritance (see "Genetics boundary") is not built.

[Open the offline gallery](<F:/3D Modelling/Projects/Nomads/MorphStudies/Gallery.html>) · [Mixed trio](<F:/3D Modelling/Projects/Nomads/MorphStudies/Renders/01_Trio.png>) · [Editable Blender proof](<F:/3D Modelling/Projects/Nomads/MorphStudies/Nomad_Morphs.blend>) · [Measured checks](<F:/3D Modelling/Projects/Nomads/MorphStudies/Audit.json>)

## What to judge

- **At 2,500 cm**, use coat colour and the ear silhouette to find a nomad. The six projected bodies span 74–94 pixels vertically at 2560 × 1440 before ink. Cheek spots are too small to carry identity. At 1,100 cm the range is 180–227 pixels.
- **Up close**, compare the same Cat-headed mix in four colours, then four marking treatments. Star puts a broad signal on the crown where the overhead camera can see it. Bloom needs more space around chest tufts. Tide reads particularly well on long tails.
- **Shared look** puts Dusk and Star on all three mixes. Check the dark eyes against Dusk before approving it. The lighter Lagoon, Orchid and Ember coats leave more contrast.

The middle nomad has a Rabbit head, Cat torso, Dog arms, Rabbit legs and Cat tail. The trio together uses all 21 existing meshes once. Left and right refer to the nomad’s own sides.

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

### What the proof actually does

- Copies the centimetre-scale Biped export, keeps the 21-bone rig, stand and walk, original vertex colours, UV0 tangent layout and UV1 `OutlineOct`. A UV is a coordinate that tells the material where to sample an image.
- Adds UV2 `CoatUV` on the copies. Four packed 3328² RGB masks cover all 21 parts. Red selects Light, green Deep, blue Accent, black Coat. A separate corner attribute `FaceLock` protects ink and glints. A single material covers all seven meshes of each rig.
- The helper builds padded triangle cells from the resting mesh, with nine samples per pixel. It uses this export’s face colours, vertex order and shape measurements to seed masks. Those shortcuts are specific to this mesh revision. The bake refuses a different input hash. The generated triangle grid can show small steps at high magnification and wastes space at lower texture resolutions.

### Production authoring proposal

1. **Keep a clean fallback.** Duplicate the mesh for the pilot. Preserve its original vertex colour layer and material, skin weights, UV0 and UV1. UV0 already holds a triangle grid and UV1 serves outlines. Never repurpose either.
2. **Paint a separate UV2.** Give the artist continuous islands for face, crown, chest, back, paws and tail. Use equal paint density, pad island edges and inspect the smaller texture levels used at distance. Keep one atlas layout per compatible kit revision. Start with one shared mask per marking, including Plain. Use non-colour sampling, sRGB off. Author one dominant role at a time. For filtered edges, normalise RGB if their sum exceeds one and give the remainder to Coat. Blend the four swatches by those weights before lighting.
3. **Transfer the locks explicitly.** A second Blender colour attribute is not an agreed FBX contract. On pilot copies, try a constant UV3 U value on all corners of each face — 0.125 for paintable, 0.5 for ink, 0.875 for eye glints. Decode with thresholds halfway between codes. Verify the imported coordinates and every level of detail. Apply the locks last. Avoid guessing roles from shaded RGB.
4. **Check a diagnostic render.** Show each role in a distinct debug colour. Reject unassigned eyes, mixed lock codes on one face, out-of-atlas islands, missing masks, stale revisions or a missing UV channel. Check the source-colour material separately. Recheck normals, tangents, outline direction and toe weights after import.

### Seams and mark placement

- Keep both sides of the neck, shoulders, hips and tail socket in Coat. Reserve a painted exclusion strip wide enough for the full walk and texture filtering. Check both sides at maximum bend. The proof uses rest-space cutoffs, so an artist should refine the borders around tufts and ears.
- Finish every mark within its part. Repeat a star, spot cluster or chevron in the same visual direction on the next part. Anchor cuffs to the wrist or ankle and rings to distance along the tail. Mirror the motif for opposite limbs, accounting for different lengths. A Rabbit tail gets a small local motif.
- For a future continuous stripe, define matching seam IDs, orientation, width and endpoint on both meshes. Approve each pairing in motion first. Without a match, use the local version. Bake in the rest pose so markings follow the skin when it moves.

## Data and runtime proposal

| Record | Minimum data |
| --- | --- |
| Palette | Stable ID, four role colours, revision and artist label |
| Marking | Stable ID, compatible atlas revision, mask reference, required anchors and Plain fallback |
| Mesh paint profile | Mesh reference keyed to the existing body part and trait row, UV indices, lock encoding version, atlas ID, supported marks, seam IDs and validated detail levels |
| Nomad appearance | One saved palette ID and marking ID, version, optional seed for later variations |

- Keep `DA_NomadBipedLookup` and `NomadBiped::Resolve` responsible for selecting meshes. Resolve a single appearance against all visible profiles **after** the seven choices are known. An absent tail is fine. Do not invent a part to carry a mark.
- For the pilot, explicitly select an appearance in the preview. Pass the same record through `FNomadBipedRig::Apply` for the map, generation tool and portrait. Use one shared material instance on base slot 0 per compatible palette, mask and atlas revision. Cache immutable combinations, or use one private instance per nomad while tuning. Never mutate an instance shared by other nomads.
- Refresh on initial assembly, `OnGenesGenerated`, part swaps or a palette change. Include appearance IDs and revisions in the portrait’s current gene fingerprint so a colour-only change redraws it. Clear stale overrides when a mesh changes or empties. Leave leader pose, walk phase, overlay ink and stencil handling alone. No per-frame palette roll.
- **Fallback in order.** If any visible part lacks the requested motif, use Plain across the whole nomad with its chosen palette. If any visible part lacks a valid base profile, lock data, compatible atlas, palette or material, restore original materials on the entire assembly. Old saves with no appearance stay original. Keep missing meshes hidden under existing rules. Log the failed combination once and retry after a valid swap. An off switch restores all original base slots.

### Genetics boundary

For a future inheritance test, choose a parent’s entire palette ID once and optionally inherit a marking ID separately. Keep the intended IDs when a compatibility fallback changes only the display. Save the result so reloads and part swaps preserve identity. Parent weighting, rarity, mutation and whether a shared mark denotes a group remain design decisions. No new gene slots, stat effects, breeding rules or randomiser changes in this proof.

## Verification and next test

**Checked in Blender 5.3.1.** The saved file reopened with four packed masks and no linked libraries. Compared 21 meshes with the source copy, including geometry, weights, colour, UV0 and UV1. Checked 53 seven-part assemblies across 13 scenes, 2,424 protected face corners and matched camera pairs. Compared the stand plus 33 walk samples against the existing deformation reference for every part. Maximum difference was 0.000465 cm across 714 part samples.

**Approximation.** The 55° camera uses an assumed 90° horizontal field of view. The clearing uses copies of project trees, grass and rock with a procedural floor, Blender lighting and a screen-space exterior ink pass. These stills do not measure the Unreal grade, outline jitter, occlusion, performance or player recognition.

**Next pilot** (run; results in `morph-pilot.md`)

1. Import copies of one complete mixed build plus a replacement arm. Validate the UV and lock transfer, colour conversion, original fallback and outline on/off. Confirm no new visible seams while swapping that arm mid-walk.
2. Expand to all three kits and all 54 torso-to-part pairings. Check both arms, Rabbit toe flex, no tail, mixed tails, stand, the full walk and detail-level transitions. Deliberately remove a mask, profile and palette in turn. Verify the fallback order and recovery.
3. Match the map, generator and portrait after a reroll, a colour-only change, a swap and a reload. Ensure another nomad sharing the same material remains unchanged.
4. Repeat the unlabelled six-nomad search in sun and shade at 1,100 and 2,500 cm. Compare original, plain and marked coats on grass, dirt and wetland, including greyscale. Record search mistakes, readability of eyes, moving edges, GPU time, draw calls and texture memory against the current look before deciding on rollout.
