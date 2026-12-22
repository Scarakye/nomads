# Terrain definition · Nomads

**Keep the climb clear. Give the grass a cut edge.** Start with broad warm and cool shapes on the existing greens. Look between the feet of the blue Dog and the two ends of the ramp. If that route reads instantly, try some small, broken brush marks away from it.

[Open the illustrated comparison](<F:/3D Modelling/Projects/Nomads/TerrainStudies/Terrain-Definition.html>) · [Comparison sheet](<F:/3D Modelling/Projects/Nomads/TerrainStudies/Overview.png>) · [All full-size renders](<F:/3D Modelling/Projects/Nomads/TerrainStudies/Renders>)

Design handoff for Claude · Offline art study · 21 December 2026. No Editor use or changes to the game. All settings below are test values. The first live session stops at a reversible comparison.

## 01 · What to keep

The saved Gym already answers **where can I walk?** The brown wall is the strongest boundary. The ground below is olive, the plateau is lighter and the ramp connects their colours. Keep that order in grey. Keep the preferred 5 cm nomad ink and the current band treatment. No new outlines on the ground.

| Frame | What changes | What to look for |
|---|---|---|
| A · Palette | Reconstructed saved colours | Large empty spaces. The opening in the face carries the route. |
| S · Soft | A slow colour change across the same scene | Colour variation alone leaves few edges to focus on. This is an analogy for the soft look. |
| B · Shapes | Asymmetric pools of leaf green and straw, split tips and small cut-outs | First choice for the route test. A long stroke continues from the ramp towards the top without drawing a line across it. |
| C · Strokes | B with short pale brush marks | The floor feels drawn beside the faceted rocks. A few marks are close to the Dog. Test the extra detail at reduced strength. |
| D · Dense | C with repeated fan-shaped groups | Deliberately too busy. The light fans beside the ramp resemble collectible grass. Keep this as a failure example. |
| L · Local | Broad shapes, quieter strokes, hand-placed edge groups and a few face chips | Art target if B still feels plain. This bundles several changes. Isolate each after review. |
| E · Resolution | C with the same design drawn at 2048 instead of 1024 | Compare the short marks close up. Doubling texture width cannot invent edges on an untextured floor. |

The floor, ramp and plateau have the same pattern scale. The transition follows the ground through both joins. The drop keeps a quiet middle value, with no continuous lip stripe. The rock facets and upright grass silhouettes carry more local contrast than the painted marks.

## 02 · Evidence from the project

- **Saved terrain.** The latest save section of [terrain-proof.md](terrain-proof.md) supersedes its earlier rollback log. Slot 0 uses `MI_Proof_Ground` on `GYM_Ground_02`, `MI_Proof_Top` on `GYM_Tier1_Plateau` and `MI_Proof_Ramp` on `GYM_Ramp_T0-T1_Wide_2cell`. The six neighbouring ground slabs may still use `MI_Look_Ground`. Record the live assignments before comparing.
- **Older capture.** [Palette B at the ramp](../nomads_v1/Saved/NomadsLook/terrain_proof/B_palette_y0_colour.png) shows the warm drop and continuous climb with placeholder cylinders. The saved material uses solid colours, a normal-based face split and a height blend. There is no authored grass texture to sharpen on those three surfaces. In this study A means that saved palette B.
- **Later PIE material tests.** [Material test](material-test.md) and the [capture folder](../nomads_v1/Saved/NomadsLook/material_tests/20261221_232942) record separate test overrides. At 1093 × 595, 90° horizontal field of view, 55° down and 2500 cm, the grassland pools are soft while the forest patches, stockpile edge and tree silhouettes remain distinct. Recorded screen percentage was 100, AA method 4, fixed exposure EV100 0.31 and the saved outline band. Verify actual internal resolution in the new session.
- **Why the difference is plausible.** [Ground graph](material-test/mt_build.py) mixes two kinds of world-space noise. The [tested grassland](material-test/mt_plan.py) used variation scale 1200 cm and patch scale 1400 cm with a 0.15 transition in noise values. Forest used 260 cm and 0.12 for the litter. Grass and dirt used only broad variation at 900 and 700 cm. A large input scale plus a gradual colour blend gives the eye few sharp boundaries. The softness control is a range of noise values, not a distance. These stills cannot identify the contribution of temporal filtering or motion.
- **Production distinction.** The flat-floor material test, the saved Gym palette and these Blender renders are three different things. Compare options inside one family with the same camera. Do not infer a final surface selection or a change to the saved level from the test manifest.

## 03 · Diagnose softness before changing settings

Start at the native PNG at 100% scale. Keep the same patch, a stockpile rim, a rock edge, grass blades and a nomad in view. Capture settled, moving and settled again. Change one variable at a time. These are **live checks**, including every proposed cause below.

| Symptom | Controlled check | Action if confirmed |
|---|---|---|
| The ground has broad soft transitions while nearby geometry stays clear | Compare the base colour buffer and lit view. Tighten only the patch transition. Check the same area under the same light. | If detail returns in base colour, tune shape and contrast first. If only the lit view loses it, check grade, exposure, fog and local contrast. |
| All edges are soft, including the outline | Compare a native lossless viewport frame at 1∶1 with the gallery thumbnail and any video. Log viewport pixels, primary and secondary scale, dynamic resolution and capture resizing. | Fix the capture or display path first. Repeat with fixed native rendering and the same output size. |
| Details vanish during motion, then settle | Pan at constant speed, stop, then rotate. Compare current temporal AA to one temporary non-temporal reference at the same input and output size. Isolate motion blur and depth of field individually. | Check history, jitter, velocity and post effects. Return each setting immediately. Avoid global sharpening or changing the shipping AA on this evidence. |
| Only the new mask blurs, especially at a grazing angle | Inspect the source channels and cooked compression. Compare an overhead sample with a low-angle one. Check sampler filtering and anisotropy separately at fixed resolution. | Use linear mask data, normal filtered sampling and a wider brush if needed. Keep distance filtering. |
| A distinct pop occurs at a distance or after a cut | Check the current mip, wanted and resident texture sizes, streaming budget and mip bias. Inspect each lower resolution copy in the texture viewer. Compare a held mesh LOD for one frame separately. | A mip changes texture detail. A mesh LOD can change normals, silhouette or material slots. Fix only the failing layer. Restore automatic selection. |

A 40 cm stroke near screen centre spans roughly **9 px** at 1093 px wide and **15 px** at 1920 px wide with a 2500 cm arm and 90° horizontal view. Its 12 cm width is only about 2.6 px in the smaller capture before foreshortening. Tiny marks can disappear even with a perfect source. Keep the large shapes visible when that happens.

## 04 · The cheapest Gym proof

**One question for the first pass** — does a tighter boundary remove the soft look while keeping the colours recognisable?

1. **Record the current level.** Claude coordinates Editor access. Use unsaved Play In Editor (PIE) component overrides only. Record the map, actor paths, original slot 0 objects, transforms, surface parameters, lighting, grade, camera, pose, exposure, resolution, time dilation and any diagnostics. Get colour and verified neutral grey images. Preserve visibility, collision, navigation, movement and resource state.
2. **Try one existing material on a flat slab first.** If available, use an in-memory dynamic instance of `/Game/Nomads/MaterialTest/M_MT_Ground` on a verified flat ground component in the display area. Keep the saved ramp and plateau untouched. Record the live floor, then recreate grassland with BaseColor (0.36, 0.45, 0.20), VarColor (0.40, 0.47, 0.22), VarAmount 0.4, VarScale 1200, PatchColor (0.47, 0.44, 0.24), PatchAmount 0.8, PatchScale 1400, PatchThreshold 0.35 and PatchSoftness 0.15. Keep wetness, slope, height and bands at zero on this slab.
3. **Isolate the change.** Try PatchSoftness **0.045** with every other value fixed. If the pools still look oversized, keep 0.045 and try PatchScale **700 cm**. Record whether patch coverage also changed. Do not turn the whole floor into a stipple. This test needs no new texture or parent. If the result is enough, restore and return those frames for review.
4. **If it still looks generic, test B.** Use an approved, isolated scratch copy of the saved terrain parent and match its three modes and instance values. Never edit either shared parent. Confirm a zero-strength copy matches the real baseline. Apply one world-space sample to the three recorded actors together. Compare baseline, B, then only if needed C with half-strength strokes. The full C render is the upper reference. Leave D, L and face work out of the first proof.
5. **Stop and restore.** Return matched captures, measurements, settings and any failures. If a scratch asset workflow is unavailable, stop with the parameter comparison. No new tools, permanent assignments or global rollout in this proof.

## 05 · Where to tune

Keep the saved material math. Multiply the finished travel colour by a small local tint. A single packed image can store three independent greyscale masks. Its red and green channels describe the larger shapes. Blue adds the short marks.

| Control | Starting point | Reason |
|---|---|---|
| Existing modes | Ground 2, plateau 0, ramp 1. Metallic 0, roughness 0.9, BandDarken 0 | No changes to the saved lighting response or cliff silhouette. |
| Linear colours | Ground (0.30, 0.45, 0.22), top (0.39, 0.51, 0.25), face (0.29, 0.25, 0.18) | Hold all three at live values if the level has changed. |
| Ramp | Clamp (world Z − toe Z) / max(crest Z − toe Z, 1 cm) to 0…1. Blend ground to tier. Here toe 0, crest 400 cm. | Both ends inherit the touching palette. Recompute endpoints per ramp on other tiers. Slope lighting may still change. |
| Walkable paint | Reuse the plateau's 0.55–0.75 normal-Z blend. Gate paint to intended travel surfaces. Leave ramp side faces on their existing base. | The wide slope has up component ≈0.894. A 45° blocker is ≈0.707 and would get partial paint from this mask alone. Use explicit surface roles, never derive navigation from colour. |
| Mask | [paintC.png](<F:/3D Modelling/Projects/Nomads/TerrainStudies/Masks/paintC.png>), 1024 square, 4096 cm repeat, 4 cm per texel. Linear data, sRGB off, wrap, mip chain, default filtered sampling | One sample. Inspect compression for channel bleed. Only compare [paintE.png](<F:/3D Modelling/Projects/Nomads/TerrainStudies/Masks/paintE.png>) at 2048 if short tips still smear at close range. Both are offline proof inputs. |
| Shapes | 350–850 cm long, 140–320 cm wide, irregular taper and a few small notches. BroadStrength 1.0, try 0.7 if intrusive. | The rendered mask covers about 23% of the tile above 0.1 in either broad channel. Keep large quiet intervals. |
| Strokes | Favour 40–85 × 12–24 cm, short broken pairs. DetailStrength 0 for B, 0.5 first live trial, 1 for C | About 3.2% of texels exceed 0.1 in blue. Narrow strokes should disappear first. Fade by camera-to-pixel distance from 2800 to 4600 cm. |
| Optional placement | In L, DetailStrength 0.6. Clear the 800 cm ramp plus 40 cm each side and 130 cm past each end. Soften the exclusion over another 160 cm sideways and 230 cm lengthways. | The broad paint stays continuous. Test separate local groups near a few trees, outside gather approaches and markers. Add no actors with interaction or collision. |

**Mapping.** Use absolute world XY in centimetres, with one stable map origin and one orientation on all connected surfaces. To match the proxy, use U = 0.5 + (world Y − 2000) / 4096 and V = 0.5 − (world X + 1200) / 4096. Let the sampler wrap without applying a manual fractional operation before sampling. Never normalise to the bounds of each slab. Slope projection stretches the 800 cm run to about 894 cm along the surface. That small stretch is preferable to a restart at either join.

**Tint recipe for B and C.** Sample once. Start the multiplier at (1, 1, 1). Add BroadStrength × [red × (0.25, 0.114, −0.047) + green × (−0.245, −0.125, 0.045)]. Add blue × DetailStrength × fade × (0.42, 0.31, 0.095). Multiply the existing linear travel colour by that result. Blend back to the original where the paint mask is zero. Keep the zero-strength path identical. No normal or displacement layer.

**Only after approval.** L also shows a few broken marks on the vertical west face. If wanted, compare separately at about ±10% of the wall colour, projected along face distance and Z, at least 50 cm below the lip and clear of the ramp. A continuous cap or stacked ledges could suggest a path. Remove the marks if the wall becomes harder to read.

## 06 · Extend without losing surface identity

The four lower-floor studies reuse B on different bases to expose problems. They use an illustrative 18% lift on the upper floor and the same brown wall. They are stress tests. Retain the existing surface definitions and tune each independently before any rollout.

| Surface | Character to preserve | Local variation to try |
|---|---|---|
| Grass · (0.24, 0.42, 0.16) | Fresh green carpet | Cool tapered islands. Keep upright shapes for the actual grass resource. |
| Grassland · (0.36, 0.45, 0.20) | Drier and warmer | Wider straw patches, fewer strokes. Keep the long, irregular edge. |
| Dirt · (0.36, 0.27, 0.17) | Warm matte soil | Flat scuffs in short fans. The wall nearly disappears in this proxy. Darken the local face first, try a 0.75 multiplier and recheck in grey. |
| Forest · (0.16, 0.20, 0.10) | Dark floor with warmer litter | Group broken leaf shapes under canopies. Keep the real forest test's colour separation. Check a dark Dog in shadow. |
| Wetlands | Gradual darkening near water | Keep the 350 cm damp transition soft. Break the dry side into occasional mottled edges. Leave water and readability of the bank alone. The current box mask fits a rectangular basin only. |
| Rocky floor and mountains | Walkable planes distinct from steep blockers | Try short angular facets on the flatter surface. Keep the recent slope and band test as a reference. Preserve stronger wall separation than the plain rocky test. No grass fans or continuous contour stripes. |

**Procedural and hand-placed maps.** The [environment plan](environment-plan.md) uses 400 cm cells, merged slabs and reserved set pieces. This is an integration proposal. No generator is needed for the proof.

1. Assign surface type, tier, travel role, ramp endpoints and a stable map seed. Derive clump candidates from the seed and global integer cell coordinates. A shared field crosses rotated and scaled tiles. Never rotate or offset the base independently per cell.
2. Reserve instance footprints before scattering. A placed Level Instance or Packed Level Actor carries its own local exclusions and optional art anchors. Transform them with the piece. Keep floor sampling world-anchored and match boundary colours. Never double-place detail inside a reserved footprint.
3. Preserve designer overrides separately from generated output. Manual clear wins, then manual paint or replacement, then authored set-piece defaults, then generated detail. Keep travel and gather exclusions enforced. Store overrides by stable world cell or piece ID and local anchor. Regeneration must preserve deletions and never duplicate manual placements.
4. Cross from Ground_00 to Ground_02 around (−2400, 1200, 0), both ramp ends and a rotated 2× slab. Check internal seams with the **same** material on both sides, then compare against an unmodified neighbour. A line at the perimeter of a temporary three-actor patch is a coverage mismatch. Do not hide it by blurring all edges.
5. At 6000 cm, about three repeats can span the centre of a 90° view. Scan bare ground before placing props. If a repeated island stands out, first redraw that distinctive island or reduce its contrast. Then try one slow regional strength variation using an existing field. Avoid per-cell noise or extra texture layers until needed. Regenerate twice with the same seed, then change it and confirm the manual exception stays put.

## 07 · Acceptance and rollback

**Readability.** With names and debug labels hidden, ask a fresh viewer to point to the floor, tier, drop, climb, one named nomad and the nearest gatherable grass and rock. Try colour and grey, including a dark Dog against the shaded face. A misplaced click on painted grass, a false ledge or a lost ramp entrance is a failure. Disable small marks first, then lower broad strength. Retain the original if the route still suffers.

**Camera.** Start at 55° down, arm 2500 cm, yaw 0°, target (−1100, 2000, 150). Also use 1100 and 4600 cm, turn 60° and 180°, pan a slab width in both directions and pitch low and overhead. Check the actual Blueprint limits first. The camera header gives 800–6000 cm and 20–85° down. Record continuous zoom, pan across negative coordinates and the crest, orbit and stop. Check for crawl, swimming, streaks, sudden detail loss, tree occlusion and seams. Repeat at the original capture size and at native 1920 × 1080.

**Orders.** Compare before and after with one nomad and a group going both ways on the wide ramp, then inspect the narrow approach, sheer face and excluded steep ramp. Confirm ground clicks, marquee selection, target markers, grass and rock inspection, gathering and return. The historical path query found a complete three-point route from (−2200, 2000) to (400, 2800) and no path to the recorded sheer target (−700, 3200, 420). Repeat queries and real orders. A baseline failure gets logged separately.

**Cost.** Target one opaque colour sample, no extra passes, draws, moving geometry or decorative collisions. Warm shaders and let streaming settle. With fixed resolution and scene, run A → B → A three times over the same 10-second camera path. Compare median and p95 GPU time, CPU frame time, base-pass cost, draw calls, shader stats and resident texture memory. Use a provisional +0.2 ms median GPU review threshold above baseline variation, flag repeatable p95 spikes or visible stutter and record hardware. A full mip chain at 4 bits per pixel would use about 0.67 MiB at 1024 and 2.67 MiB at 2048. Verify actual cooked format and residency. A zero-strength scalar can still cost a sample. Measure against the original parent.

**Cleanup even on failure.** Restore recorded slot objects, material parameters, diagnostics, AA, motion settings, camera, exposure, time and actor state. End PIE, verify saved-world assignments and dirty flags, discard only approved scratch changes, and confirm the original view and path still match. Do **not** run the old permanent revert helper. It would undo the approved palette. No map save, asset replacement, code, navigation rebuild or commit.

**Return to the designer.** Supply the matched A/B and optional C stills in colour and grey, movement evidence, the parameter receipt, cost deltas, failures and rollback readback. Stop for a choice between the saved palette, broad shapes alone and broad shapes with selected marks.

## 08 · Evidence, limits and credits

**Observed offline.** The distant route remains visible through the break in the brown face. At 83–85° the visible face shrinks to a sliver. The ground-to-top difference and the interruption of the edge become important. At 6000 cm repeated shapes are apparent in the bare field. At 60° yaw the ramp side is more exposed. At 1100 cm E gives the small marks cleaner points than C. The masked version L gives the Dog more room. None of the stills can establish motion stability.

**Measured offline.** In the 1920 × 1080 A and C images, median display luma on a 0–255 scale is approximately 173 on the tier, 119 on its face, 154 on the ground and 179 on the lit ramp. These are four fixed sample areas, not whole-surface statistics. They show that the main value order survives in those areas. The ramp catches more light than the tier. A separate coordinate check compared 2406 points across six shared edges, including negative coordinates and a rotated, stretched neighbour. World mapping gave zero disagreements, separate local coordinates gave 480, and offsets of one full texture period repeated exactly. That checks the mapping math only. Inspect seams and actual mip behaviour in motion. [Sample rectangles and results](<F:/3D Modelling/Projects/Nomads/TerrainStudies/Work/audit.json>)

**How these were made.** 32 offline Blender 5.3 Cycles renders, 1920 × 1080, horizontal FOV 90°. The three shapes use the measured 400 cm rise, 800 cm run and width and 4000 cm square plateau. The proxy centres on the ramp with extra floor beyond the Gym. Six project rigs in the colourful 10_Meadow coat study and project tree, grass and rock meshes are staged consistently. The camera, sun, exposure and poses match within each pair. The coloured coats, lights, simulated ink, denoising, shadowing, props and grade differ from Unreal. S uses a 900 cm noise field. L is an authored composition test. The colour and resolution trials are material renders, with no sharpening of the captured game images.

**Compare the current captures.** In the [later relief set](../nomads_v1/Saved/NomadsLook/material_tests/20261221_232942/relief__gameplay__0_current.png), two nomads stand at the toe. The plain rocky override reduces the contrast of the drop. The banded version restores a visible edge but adds parallel stripes. Keep the saved green and brown read. The [forest seam test](../nomads_v1/Saved/NomadsLook/material_tests/20261221_232942/seam__close__forest_proposed.png) shows irregular patches through the join. It does not test the new mask.

**Visual reference credits.** The gallery contains published screenshots for design study only. No image from these games is used as a texture or model.

- [Dorfromantik · Toukana Interactive](https://www.toukana.com/dorfromantik/presskit) · [Image](https://cdn.prod.website-files.com/6597deaceb07a4bb88deff29/65f5746677dca897361da9d3_Dorfromantik_8.webp) — Patches of gold join into fields that are easy to follow from far away. Use the broad colour grouping. Leave the tile outlines out.
- [Don’t Starve · Klei Entertainment](https://www.klei.com/games/dont-starve) · [Image](https://assets.klei.com/f/259446/1280x720/7b25eef79c/dont_starve_gameplay-4.jpg) — Compare the marks inside the camp with the outlines of the cooking pot and tent. Keep the ground lighter in line weight than anything the player can use.
- [The Wild at Heart · Moonlight Kids](https://store.steampowered.com/app/1093290/The_Wild_at_Heart/) · [Image](https://shared.akamai.steamstatic.com/store_item_assets/steam/apps/1093290/ss_f66a5fb365e948f8e397ff5f247ce341ebb5ccc7.1920x1080.jpg?t=1773699551) — Look at the plants grouped on either side of the lit opening. Move the densest detail to the edges and preserve quieter ground underfoot.
- [Terra Nil · Highlands · Free Lives](https://freelives.net/terra-nil-press-kit/) · [Image](https://freelives.net/uploads/2024/04/Terra-Nil-Screen-3.webp) — The thin green tops turn into much darker sides at the drop. Keep that separation even where the dry floor is brown.
- [Terra Nil · Coast · Free Lives](https://freelives.net/terra-nil-press-kit/) · [Image](https://freelives.net/uploads/2024/04/Terra-Nil-Screen-2.webp) — A broken line of foam contrasts with broad water and sand. Borrow the uneven edge at a bank while keeping the wetness transition gradual.

**Sources for live checks.** Epic Games documents [Temporal Super Resolution](https://dev.epicgames.com/documentation/en-us/unreal-engine/temporal-super-resolution-in-unreal-engine), [anti-aliasing and upscaling](https://dev.epicgames.com/documentation/en-us/unreal-engine/anti-aliasing-and-upscaling-in-unreal-engine), [texture streaming](https://dev.epicgames.com/documentation/en-us/unreal-engine/texture-streaming-overview-for-unreal-engine) and [texture mip inspection](https://dev.epicgames.com/documentation/en-us/unreal-engine/texture-asset-editor-in-unreal-engine).

**Project reading.** [Art direction](art-direction.md) · [Saved terrain and measured geometry](terrain-proof.md) · [Material test](material-test.md).

**Designer decision after the proof** — do the broad shapes give enough definition on their own, or do a few quieter marks improve the ground without making painted grass look gatherable?

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- Result 2026-12-22: 24 matched PIE stills (colour and grey) at 2500 cm, 1100 cm and an alternate yaw/pitch; gallery at nomads_v1/Saved/NomadsLook/terrain_definition_20261222_004709/Terrain-Proof.html (Saved/ is not in git).
- PatchSoftness 0.15 to 0.045 on M_MT_Ground (PatchScale 1400) clarified patch edges at gameplay distance, but the large empty slab still reads plain; PatchScale 700 was the alternative option. No rollout recommended.
- Not captured in that slot: continuous motion, native-resolution and GPU cost. Original slot restored, PIE ended, zero dirty map/content packages.
