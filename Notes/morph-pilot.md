# Coat morph pilot — built and verified in Unreal

One coat applies to the whole visible biped in the Gym, Gen Tool and portrait. The shared library has **4 palettes, 4 markings and 35 paint profiles**. [Art and swatches](art-morph-implementation.md) · [Gen Tool controls](art-morph-gen-tool-plan.md) · [QA receipts](qa.md)

## What the rig displays

1. `NomadBiped::Resolve` uses the lowest filled gene slot for each of Torso, Head, LeftArm, RightArm, LeftLeg, RightLeg and Tail. For display, `FNomadBipedRig::Apply` asks for the head set too. The eighth component holds at most one combined ears/horns mesh. Missing parts stay hidden.
2. The primary Head gene stores `HeadAccessoryId`. Unset or Legacy uses the baked head. Bare uses a clean head alone. Native restores that family's ears on its clean head. Crescent and LeafCrescent use shared fitted sets. A wrong-family ID, missing fit or incompatible skeleton/Head bone leaves the baked head visible and the request intact.
3. `NomadMorph::Resolve` checks the resulting visible parts together. The version 1 `FNomadMorphAppearance` stores requested palette and marking IDs. An empty palette means Original, an empty marking means Plain. **Original keeps the chosen shape**, clears coat overrides and uses each mesh's own material. It does not remove a fitted set.

| Profiles in `DA_NomadMorphs` | Count | Painted mesh |
| --- | ---: | --- |
| Seven base parts × Cat, Dog and Rabbit | 21 | Separate `SK_Biped_<Kit>_<Part>_Morph` copies under `/Game/Nomads/Biped/Morph` |
| Head | 3 | `Cat_Bare`, `Dog_Bare`, `Rabbit_Bare` |
| HeadAccessory | 11 | `Cat_Native`, `Dog_Native`, `Rabbit_Native`, `Crescent`, `LeafCrescent`, and `<family>_Crescent` / `<family>_LeafCrescent` for each family (MS3 T17) |

The meshes under `/Game/Nomads/Biped/HeadSets` carry their own paint data. The three family rows in `DA_NomadBipedLookup` → Head Sets yield 12 fitted choices, including Bare. The lookup's Morph Library points to `DA_NomadMorphs`. Wings (genetic Fan or the DogFan study) keep their own materials and take no coat. The study needs its own lookup and the Legacy Cat head, and is disabled on the shared lookup. The Compact Cat display has its own baked coat.

### Fallback and refresh

- Original applies to the whole nomad when disabled, or when the library, palette, base material or material instance is unavailable. A bad visible profile also triggers Original. Checks cover mesh, skeleton, atlas, lock encoding, UV indices, LOD 0 UV count and validated LOD count.
- If a marking is absent, maskless, on another atlas or unsupported on any visible part, the whole assembly uses **the selected palette with Plain**. Unusable Plain falls back to Original. Hidden parts, including an absent tail, impose no requirements.
- `GetMorph()` reads the request. `GetEffectiveMorph()` and `GetMorphStatus()` report what is shown and why. Failures log once in `LogNomads`. Reapplying retries the request. A switch change redraws from the stored genes and morph.
- The library caches immutable material instances shared on slot 0. The key includes palette ID, revision and colours, marking and mask, ink, glint and debug state. Swapping a part clears stale meshes and overrides, refreshes outlines and rebinds followers to the torso. The rig preserves walk position and rate on a walking torso swap.
- `ANomadsPortraitStudio::ShowNomad` sends the same record to the rig. Its fingerprint combines genes including `HeadAccessoryId` with palette ID, revision, swatches, marking ID, record version and switch state. A coat-only or head-set-only change can refresh the portrait.

## Generation and controls

`ANomadsGameMode::RandomiseMorphs` runs in `StartTribe`, after `SpawnNomads` in the Gym. The journey uses `ANomadsWorldGameMode::SpawnTribeAt` to spawn and roll the tribe once, then keeps those same nomads and coats on map changes. It visits spawned and placed nomads in number order. Each stream uses `MorphSeed ^ 0x4D4F5250 ^ (index * 0x9E3779B1)`. Zero requests a fresh logged seed. Repeat it with the same ordered population, genes and configuration to reproduce the mix. Turning off the start roll leaves existing requests alone.

`NomadMorph::Roll` picks a palette then an eligible marking. Eligibility uses the seven base choices before head-set expansion. Plain is a candidate. Other markings need a mask on the library atlas and support on every visible base profile. The display check above also covers fitted heads and accessories.

- Gameplay draws uniformly from the four palettes when palette weights are empty. Original enters only with an explicit positive weight. An empty marking pool draws uniformly from eligible choices including Plain.
- A populated pool uses sorted IDs with positive finite weights. No eligible weighted candidate gives Original for palette or Plain for marking. The [Gen Tool](art-morph-gen-tool-plan.md) uses configured defaults when it cannot make a weighted draw.
- Head sets roll independently and uniformly among compatible choices in fixed order — Bare, family Native, Crescent, LeafCrescent. Legacy is manual or the fallback when no choice fits. A coat reroll leaves genes alone.
- `UNomadBipedAppearanceComponent` exposes `SetMorph`, `RandomiseMorph`, `RandomiseMorphSeeded` and the map's `RandomiseMorphFromStream`. The [cheat panel](hud-features.md) rolls each selected nomad separately. There is no breeding, inherited coat, per-nomad variation seed or save-game reload implementation.

## Where to tune
| What | Where | Value |
|---|---|---|
| Palette colours (sRGB) | `DA_NomadMorphs` > Palettes > Coat / Light / Deep / Accent (bump Revision) | Lagoon, Orchid, Ember, Dusk |
| Ink / eye glint | `DA_NomadMorphs` > Ink Color / Glint Color | #282038 / #FFFCF3 |
| Markings (masks) | `DA_NomadMorphs` > Markings. `T_NomadMorph_*` | Plain, Star, Bloom, Tide |
| Paint profile per part and trait | `DA_NomadMorphs` > Profiles | 35 rows including Head and HeadAccessory |
| Mask sharpness at distance | `M_Nomad_Morph` > `MaskMaxMip` | 3 |
| Coat roughness | `M_Nomad_Morph` > `Roughness` | 0.8 |
| A nomad's morph | console `nomads.Morph.Set Lagoon Star` (selected or all). Unit Details > Appearance > Morph. `SetMorph` | default Original |
| Off switch | console `nomads.Morph 0/1` | 1 |
| Random morphs at map start (on/off, repeat seed) | `BP_NomadsGameMode` > Random Morphs > Random Morphs On Start / Morph Seed | on / 0 |
| Random morph chances (palette / marking) | `DA_NomadGenetics` > Morph > Morph Palette Weights / Morph Marking Weights (Morph roll weights). Empty pools give equal chances in gameplay | see configured pools |
| Random morph on the selected nomads | cheat panel button "Random morph". Or `look.randomise_morph()` / `randomise_morph_seeded(N)` | - |
| Role debug colours | console `nomads.Morph.Debug 1` (Coat grey, Light yellow, Deep blue, Accent magenta, ink red, glint green) | 0 |

## Art export and material

Export folder `F:/3D Modelling/Projects/Nomads/MorphPilot/` (MorphStudies and Biped untouched).
- `Scripts/export_morph.py` runs with `blender -b "<MorphStudies>/Tools/Work/Input.blend" --python-exit-code 1 -P export_morph.py`. Runs the proof's own `coats.prepare(cache=True)`, turns `FaceLock` into UV3 `LockCode`, exports with the Biped exporter settings to `Exports/<Kit>/SK_Biped_<Kit>_<Part>_Morph.fbx` (21) + `Exports/Audit.json`.
- `Scripts/verify_morph.py` passed the FBX comparison. Each copy = the original export (geometry, normals, tangents, colours, skin, material, smoothing, UV0, UV1) + UV2 `CoatUV` (inside 0-1, no zero-area faces) + UV3 `LockCode` (one code per face).
- The original 10,696 faces include 544 ink and 264 glint faces. All 2,424 locked corners are on heads (Cat 158/88, Dog 228/88, Rabbit 158/88 ink/glint faces).
- CoatUV is bit-identical to the approved proof `Nomad_Morphs.blend` (21 meshes, max diff 0). Source hash `7a7ea596...` matched the pilot revision of `Biped_Export.blend`, so the proof masks fit those copies.

The four skeletal UV channels are full. UV0 keeps the tangent layout, UV1 keeps OutlineOct, UV2 carries CoatUV and UV3 carries the face lock. The copies use full precision to avoid a half-float error of about 1.6 texels. The [art note](art-morph-implementation.md) explains the lock values and role blend.

The four 3328 × 3328 masks use BC7, sRGB off and simple-average mips without streaming. Each triangle has a 32 px cell with 3 px padding. `M_Nomad_Morph` clamps the mip to 3 to limit colour bleeding across cells. The lit material uses roughness 0.8 and omits the Blender proof's emissive lift.

**Do not run the original setup or destructive fallback checks against the shared library.** `Content/Python/NomadsMorph/morph_pilot.py` is a reference for the 21-copy pilot. Its `setup` and `pie_checks` paths call `fill_library`, which replaces the profile array with only the original 21 entries, including during restoration. Unreal Python property arrays are live views. Use isolated test data and verify all 35 profiles by value before and after any fault injection.

## Verification scope

- [T19 build 3](ms2-anatomy-tests/verify_t19.py) passed **91/91**. The [fresh reload](../nomads_v1/Saved/MS2Anatomy/T19/Editor/verify.json) passed 42/42 including the original 21 rows and profiles plus eight new profiles. [Independent QA](../nomads_v1/Saved/QA/ms2-anatomy/t19.json) checked three families × three coats with unset head-set IDs, 256 seeded body and coat comparisons, all 12 fitted options, 36 clean swaps, walking and four portrait changes. These are old-style genes in memory. Historical saves, widget clicks, visual fit and tall-set portrait framing remain unverified.
- [Gameplay random morphs](hud-morph-tests/verify_random_morph_headless.py) passed 13 checks with one skipped. PIE ignored the class-default change, so the flag-off case still needs a manual check. The [session test](morph-gen-tests/check_session_headless.py) passed 23/23 on transient data.
- [T20 QA](ms2-anatomy-tests/verify_t20.py) passed 57/57 for the opt-in wing study. Wings are outside the paint profiles.

### Original 21-copy pilot measurements

The following results cover 12 Gym nomads with baked heads. They establish the original visual pilot baseline. They do not measure the cost of fitted sets.

| # | Check | Result |
|---|---|---|
| 1 | Import parity | All 21 copies matched UV0, UV1 and slot 0. Each has one LOD. Paintable / ink / glint counts matched the audit at 9,888 / 544 / 264. |
| 2 | Trio and sharing | Lagoon/Star, Orchid/Bloom and Ember/Tide each used one instance on seven copies. Two nomads shared the same combination. Recolouring one left the other unchanged. |
| 3 | Mid-walk swaps | Only Arm_L changed on a left-arm swap. The walk stayed at 0.044 s with rate 0.93 across that swap, an Original to painted torso change and a colour-only change. |
| 4 | Pairings | All 54 torso-to-part pairings worked. A tailless Ember/Tide nomad had six visible parts. |
| 5 | Fallbacks | Removing a profile or palette gave Original. Removing the mask or marking support gave Ember/Plain. An unusable Plain then gave Original. Restoring the library recovered Ember/Tide with an identical digest. Each failure logged once. |
| 5b | Switches | Disabling morphs restored all original meshes within three frames. Leaving debug mode restored the shared instance. |
| 6 | Outline and portrait | All parts retained custom depth and stencil 1. Portrait meshes and materials matched the unit through recolouring and a return to Original. |
| 7 | Cost | Four shared instances served 12 nomads. Masks used about 15.8 MB each, 63 MB total. GPU times in ms were 9.47 / 9.64 for Original, 9.71 / 9.86 for morphs and 9.67 / 9.77 back on Original. The roughly 0.15 ms difference was within run-to-run variation. |

Pilot stills are in `nomads_v1/Saved/NomadsMorph/stills/trio_{original,morph,debug}_{1100,2500}cm.png` (trio side by side, gameplay camera). Ink/glint are too small to judge at 1,100 cm. Check 1 verifies lock codes.
