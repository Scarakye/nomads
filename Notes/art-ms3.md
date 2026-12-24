# MS3 art

The designer chose **C · Charcoal** and started [MS3](milestones/M3-third-milestone.md) on 24 December 2026. The [board](producer/board.md) controls file ownership and Editor order. The [world plan](world-maps.md) defines how the generator uses art.

## Current work

Build 7 (02:23 UTC) includes T13, T16 and T17 code. T12, T16, T17 and T18 are saved. The Producer coordinates independent QA. The two art batches ran in the real project without saving. Work under `nomads_v1/Saved/` is local and excluded from the game.

| Target | What to look for | Status |
|---|---|---|
| T26 · Generated maps | Grass, forest litter and dirt should blend across tiles. Cliff bands mark steep faces. Damp shores follow the water and tree crowns have a colour gradient. | [Combined installer](../nomads_v1/Saved/MS3Terrain/README.md) passed 13 offline checks. Trees share a single material slot, so the shader identifies crowns by green vertex colour. The generated map still needs a check. |
| T9 · Sight | In Charcoal, living nomads see colour near them. It fades to dull grey in memory and black in unknown places. The small moonlit area has a cool tint. | [Day](../nomads_v1/Saved/MS3Sight/C_day.png) and [night](../nomads_v1/Saved/MS3Sight/C_night.png) are staged Gym previews using a temporary camera effect. [Draft](../nomads_v1/Saved/MS3Sight/Draft/README.md) passed offline shader, colour and rebasing checks. QA needs new expectations for moonlight on and 710 cm softness. Review brightness after T19. |
| T23 · Remains | A fallen nomad leaves bones, then dust. One shape for all families, without collision. | [Offline Blender proof](../nomads_v1/Saved/MS3Remains/preview.png) and [mesh checks](../nomads_v1/Saved/MS3Remains/verified.json). The skeleton follows the dead pose. The small sprout is decorative. Check for confusion with gatherable plants. D controls age, position, facing and persistence. |
| T19 · Dawn outlines | The outline around each nomad should stay dark as the sun rises. | [Before](../nomads_v1/Saved/MS3Outline/probe/original_0360min.png) and [first correction](../nomads_v1/Saved/MS3Outline/probe/flag_0360min.png) in Gym PIE. On 12 stationary nomads, [a pale rim in shadow](../nomads_v1/Saved/MS3Outline/probe_cap/flag_0360min.png) disappeared with [the ink limit](../nomads_v1/Saved/MS3Outline/probe_cap/cap_0360min.png). Check the new map too. |
| T10 · Campfires | All three sizes should lean in the wind while keeping their current light and reach. | [Round 1 at one zoom](../nomads_v1/Saved/MS3Fire/WindFix/reload/sameZoom.png) and [before and after](../nomads_v1/Saved/MS3Fire/WindFix/reload/phone1.png) in Gym PIE with full reveal. Trial and reload 41/41 each. QA passed 15/15 wind picture checks with the bright flame filter. |
| T11 · Reeds | A reed bed should give plants and work like the other food resources. | [Stage](../nomads_v1/Saved/MS3Reeds/stage.json) 5/5, [install](../nomads_v1/Saved/MS3Reeds/install.json) 4/4 and [reload](../nomads_v1/Saved/MS3Reeds/reload.json) 5/5. Check actual gathering and eating, memory, panel and hover, D's placement and regrowth separately. |
| T12 · Pond | Keep the ripples without distracting lines. | [Phone comparison](../nomads_v1/Saved/MS3Pond/review.html) on Your Actions. Removed bank dashes and scattered glints and softened stripes. The designer judges whether those were the unwanted lines. |
| T13 · Ears and horns | One slot under Default parts, one default. | [15 static checks](../nomads_v1/Saved/MS3HeadSlot/offline.json) passed. Built in build 4. Retain Bare and legacy appearances. Check the actual Gen Tool, saves and family choices. |
| T16 · Wings | Wings can appear with any ears or horns, have the outline and appear in portraits. Looks only. | [Reload](../nomads_v1/Saved/MS3Wings/reload/result.json) 5/5 groups. All 45 combinations passed. Inspect clipping in motion, portrait framing and how often wings appear. |
| T17 · Family ears | Compare Cat, Dog and Rabbit with the same coat and set. | Build 7 Gym [combined sets](../nomads_v1/Saved/MS3Ears/reload_1798079208060127100/LeafCrescent_close.png), [horns](../nomads_v1/Saved/MS3Ears/reload_1798079208060127100/Crescent_close.png) and [wider view](../nomads_v1/Saved/MS3Ears/reload_1798079208060127100/LeafCrescent_RTS.png). A distant side view hides some of the spread. Check tall Rabbit tips in portraits. |
| T18 · Compact Cat | The tail, torso and head should follow the walk. | [Offline walk](../nomads_v1/Saved/MS3Cat/walk.gif) and [matched frames](../nomads_v1/Saved/MS3Cat/compare.png) show the middle stride. [Unreal reload](../nomads_v1/Saved/MS3Cat/reload/result.json) measured under 0.15 cm left hind slip in two loops. The display remains a noninteractive test. |

T9 changed `Discovery/NomadsDiscovery.h` and `.cpp` (drawing and clearing the image on map changes) and `Environment/NomadsTimeWeather.h` and `.cpp` (moon settings). [Offline checks](../nomads_v1/Saved/MS3Sight/Draft/offline.json) passed, including isolated shader compilation. Red preserves the old visibility channel. Green and blue describe colour in current sight. The four-channel upload costs four times as much data.

Build 7 [moving frame time](../nomads_v1/Saved/MS3Sight/Performance/README.md), 04:01–04:04 UTC. In isolated Gym PIE on an RTX 2070, actual viewport 1093 × 624, 12 scripted moving nomads and moving camera, VSync off, live Charcoal measured 10.46 ms median and 11.93 ms at the 95th percentile. One of 1,128 intervals exceeded 16.67 ms. With discovery and fog off the median was 9.84 ms, a 0.62 ms difference. Freezing discovery also stops memory updates. Build 7 lacks the original drawing code, so this cannot quantify the change since MS2 or predict packaged performance. All temporary settings were restored.

T23 [map memory](world-maps.md) now restores each map's memories. Short and long return tests verified distant recall. Check visually that `OnMapReady` never flashes the last map's fog during a transition.

## Saved assets and checks

T26 and T23 share one [binding receipt](../nomads_v1/Saved/MS3Terrain/bind.json) and a [fresh Editor verification](../nomads_v1/Saved/MS3Terrain/verify.json). Paths below start at `/Game/Nomads/`.

- T26 added `Environment/MS3/Materials/M_MS3_Ground`, `M_MS3_Cliff`, `M_MS3_Canopy` and `T_MS3_GrassFallback`. Set the canopy override after compiling `Blueprints/Resources/BP_Wood_Small`, `BP_Wood_Medium` and `BP_Wood_Big` because compilation reset the first attempt. Tree gameplay settings matched on reload. Check weather, seams, shore placement, selection, gathering and shrinking in play.
- T23 added `Environment/MS3/Remains/SM_Skeleton` and `SM_Dust`. Both reloaded with NoCollision and zero simple shapes. Check the sprout, body alignment, age transitions and travel with D's persistence code.
- `Data/DA_NomadsWorld` has all four references below. The two known terrain placeholders were replaced. D owns the rest.
- T19 [reloaded both changes](../nomads_v1/Saved/MS3Outline/verify_cap.json) in `LookDev/M_OutlineBand`. [Five checks](../nomads_v1/Saved/MS3Outline/probe_final.json) matched the camera and 12 nomads. A 23 × 23 patch of ground on a 0–255 scale went from 138 to 85 at [dawn before](../nomads_v1/Saved/MS3Outline/probe_final/original_0360min.png) and [after](../nomads_v1/Saved/MS3Outline/probe_final/final_0360min.png), and 140 to 152 at [noon before](../nomads_v1/Saved/MS3Outline/probe_final/original_0720min.png) and [after](../nomads_v1/Saved/MS3Outline/probe_final/final_0720min.png). The camera's exposure settings are unchanged.
- T9 saved only `Discovery/M_FogOfWar`. The [trial](../nomads_v1/Saved/MS3Sight/trial/result.json) and [reload](../nomads_v1/Saved/MS3Sight/reload/result.json) passed 22/22 each. Actual Gym views at [dawn](../nomads_v1/Saved/MS3Sight/reload/dawn.png), [day](../nomads_v1/Saved/MS3Sight/reload/day.png), [night](../nomads_v1/Saved/MS3Sight/reload/night.png) and [by a fire](../nomads_v1/Saved/MS3Sight/reload/fire.png) keep the chosen darkness. T8 shifted the framing from the reference. No further brightness change.
- T10 changed `BP_Campfire_Small`, `BP_Campfire_Medium` and `BP_Campfire_Large`. Six Niagara systems and six materials under `Environment/Campfire/MS3` use the original MS2 creation method because copying the compiled systems failed. Hidden legacy sprites, one flickering light, unchanged blocker and reach verified on reload. Check clicking, night sight without reveal, generated fires and travel independently.
- T12 changed only `Environment/Resources/Water/M_Water_Still` on build 6. [Trial](../nomads_v1/Saved/MS3Pond/trial/result.json) 48/48, [save](../nomads_v1/Saved/MS3Pond/save/result.json) 1/1 and [reload](../nomads_v1/Saved/MS3Pond/reload/result.json) 29/29. Cleared selection before comparing. In eight [reload frames](../nomads_v1/Saved/MS3Pond/reload/motion.json), 8.85% of interior samples changed by over four levels, with no average drift. Depletion lowered the surface and emptying hid it. Gym PIE used a 60° lens, 55° pitch and a 43.3 m camera arm for the play view, a held clock, clear weather and full reveal. Verify clicking, gathering, weather and generated ponds separately.
- T13 changes `Genetics/NomadGeneticsTypes.h` to classify ears and horns as a default part. `Tools/NomadGenSession.cpp` shows one family-compatible slot backed by the existing `HeadAccessoryId`. `nomads_v1Editor/Private/NomadGenToolWidget.cpp` replaces the separate dropdown with that slot. This keeps older appearance data readable without changing assets.

### T11 Gym placement

Saved only `BP_Reeds`, `DA_NomadsWorld.ReedsClass` and the four Gym replacements in `Lvl_Gym`. Each new resource replaces one decorative clump and its hidden water cylinder. All four are reachable, selectable and clear of the pond trace. Direct taking, shrinking, restoring and depletion passed. Positions in cm, original rotations retained.

| Original clump and cylinder XYZ | New reed base XYZ |
|---|---|
| −5600, 1600, −30 | −5600, 1090, 0 |
| −4960, 1480, −30 | −4960, 1090, 0 |
| −4720, 2080, −30 | −4290, 2080, 0 |
| −5440, 2200, −30 | −5440, 2510, 0 |

## Where to tune

These are the agreed inputs for the first proof. They still need in-game checks.

| What | Where |
|---|---|
| T26 ground, cliffs and shores | D supplies `GroundMask` with forest in red, dirt in green and shore proximity in blue. Use world XY and the map bounds so patterns align at tile joins. Read wetness and snow from `MPC_FireTrial`. |
| T9 Charcoal reference | [Capture settings](../nomads_v1/Saved/MS3Sight/capture.py), look C. Day fade over 7.1 m, blue disappears by 3 m at night, moon strength 0.15 instead of 0.4. Keep the gameplay distances of 15 m and 4 m, exposure, clicks and memory rules unchanged. |
| T23 and T26 map references | `DA_NomadsWorld` gets `GroundMaterial`, `CliffMaterial`, `SkeletonMesh` and `DustMesh` after D creates it. Leave other fields intact. |
| T19 outline | [Test sequence](../nomads_v1/Saved/MS3Outline/README.md) for `M_OutlineBand`. Disable Pre Exposure Scale removes the second brightness adjustment. The [saved ink limit](../nomads_v1/Saved/MS3Outline/cap.json) prevents the line from brightening a darker background. It may disappear in deep shadow. The existing night fade switches the band off in darkness. |
| T10 fires | Size both Niagara effects from hearth width on each `BP_Campfire_*`. Assumes unit actor scale. In the three `M_CampfireFlames_*` materials, lean is 0.081 and bend is 0.178. Wind response caps at 600. |
| T11 reeds | `BP_Reeds` inherits from `BP_Grass`. Start with three units of plants per clump and a 110 cm gap from the blocked bank. Verify the actual footprint and walking route. |
| T12 pond | `M_Water_Still` controls the ripple colour and shading. Leave the separate river material available. |
| T13 ears and horns | Gen Tool → Default parts. The biped has one head attachment, so its 1/1 counts are fixed. |
| T16 wings | Start with a tunable 20% chance in the extra slot. Review the frequency. The active asset is `DA_NomadGeneticsProof`. Leave the dummy `DA_NomadGenetics` unchanged. |
| T17 family shapes | [Builder](../nomads_v1/Saved/MS3Ears/build.py) sets horn, ear and inset control points in cm. The two family slots live in `DA_NomadBipedLookup.HeadSets`. Keep `DA_NomadMorphs` in sync. |
| T18 Compact Cat | [Baked walk](../nomads_v1/Saved/MS3Cat/build.py) controls paw targets, hip height, shoulder turn, head delay and tail sweep. Keep the sequence aligned with the 40 fps export. |

## T10 · Wind lean fix round 1

Changed only `Environment/Campfire/MS3/M_CampfireFlames_{Small,Medium,Large}`. Increased the upper flame displacement from 0.058 to 0.081 and bend from 0.146 to 0.178. No changes to the base, embers, Niagara systems, Blueprints, light, interaction or C++. [Trial](../nomads_v1/Saved/MS3Fire/WindFix/trial/result.json) and [reload](../nomads_v1/Saved/MS3Fire/WindFix/reload/result.json) each passed 41/41. [Package and image checks](../nomads_v1/Saved/MS3Fire/WindFix/verified.json). A first launch lost the lock and stopped without changing assets. Final Editor released 04:34:20 UTC.

Pixel displacement from calm at +550 / −550 with the final QA captures as the [baseline](../nomads_v1/Saved/MS3Fire/WindFix/before/metrics.json). The two methods below use the same images. [Reload measurements](../nomads_v1/Saved/MS3Fire/WindFix/reload/metrics.json).

| Size | Original QA before | Original QA after | Bright flame before | Bright flame after |
|---|---|---|---|---|
| Small | +2.3 / −4.2 | +4.9 / −5.5 | +10.7 / −10.4 | +15.2 / −13.2 |
| Medium | +1.5 / −0.6 | +2.5 / −0.8 | +19.2 / −17.5 | +26.1 / −23.4 |
| Large | +2.7 / −2.7 | +3.2 / −2.7 | +34.5 / −30.7 | +33.4 / −40.9 |

The old orange mask includes hearth and ground, and the narrow crop clips the tips. Medium and Large still miss the provisional 4 px threshold by that method. QA passed the picture checks using [the bright flame check](../nomads_v1/Saved/MS3Fire/WindFix/measure.py) with the added red ≥248 and green ≥80 filters and half-width 1.2 times projected height. Check multiple phases on both sides, calm upright, saturation at 800, flicker, light, reach, picking and night visibility. Every sampled direction separated after reload. Large leaned slightly less to the right in this sample. Recheck Small near the screen edge because the optional wide shot cropped it.

## Anatomy implementation

T18 [saved only](../nomads_v1/Saved/MS3Cat/save/result.json) `MS2/Quadruped/A_Q_Walk` and `MS2/Quadruped/LS_Q_CompactPass`. The 2.4 s in-place clip includes entry and exit poses matching the existing idle. The old overlaps and compensating height keys are gone. Across [trial](../nomads_v1/Saved/MS3Cat/trial/result.json), save and reload, all six Unreal loops passed 28 motion checks each. Worst left hind slip was 0.42 cm rounded to two decimals and worst any paw 0.73 cm. Compare against MS2 QA's 3.95–5.37 cm left hind. Independent QA passed 112/112, including the first footfall.

## One QA request · MS3 T12, T16, T17 and T18

[QA](qa.md) reported the following results at 04:50 UTC on 24 December. Generated-map checks continue separately.

- [T12](../nomads_v1/Saved/QA/ms3-art2/t12.json) passed 27/27 and [daytime image analysis](../nomads_v1/Saved/QA/ms3-art2/t12_images.json) passed 6/6. This method cannot establish night or rain visibility. The designer judges [pond lines](../nomads_v1/Saved/MS3Pond/review.html).
- [T16](../nomads_v1/Saved/QA/ms3-art2/t16.json) passed 62/63. Replacing the lookup on an existing nomad after construction leaves the original Fan visible. The appearance component builds the rig once and RefreshAppearance reapplies its genes using the rig's cached lookup. MS3 does not support changing the lookup on a live rig. No code change agreed with Producer. The [first test](ms3-art-tests/verify_ms3_t16.py) used a new blank lookup after construction and checked the pair only. QA is testing a populated lookup with no WingSets and DogFan disabled before construction, checking all seven base meshes and no pair with a forced Fan gene.
- [T17](../nomads_v1/Saved/QA/ms3-art2/t17.json) passed 174/174 including 35 profiles and three distinct meshes per shared selection. Check family recognition and portrait framing by eye.
- [T18](../nomads_v1/Saved/QA/ms3-art2/t18.json) passed 112/112. All planted paws stayed under 2 cm. Judge the motion from the side and rear separately from the intentional reset.

## Code and asset details

Build 7 includes T17's code. [Eight packages](../nomads_v1/Saved/MS3Ears/save-progress.json) saved. [Trial](../nomads_v1/Saved/MS3Ears/trial.json) 42/42, [save](../nomads_v1/Saved/MS3Ears/save.json) 44/44, [reload](../nomads_v1/Saved/MS3Ears/reload.json) 38/38 including eight hashes. The trial camera stopped at close range. Use the reload images for distance comparisons, 55° pitch with camera arms of 15.07 m and 34.47 m.

T17 changes `Appearance/NomadBipedLookup.cpp` for build 7. The inherited choice remains Crescent or LeafCrescent. The fitted head uses a family paint profile only when that profile points to the same mesh. Older lookup copies keep the shared profile. [Installation and checks](../nomads_v1/Saved/MS3Ears/README.md) cover six sets with 35 total profiles.

T16 code changes `Genetics/NomadGeneticsConfig.h` and `.cpp` for wing options, `NomadGeneticsGenerator.cpp` for a separate seeded roll, `Appearance/NomadBipedLookup.h` for fitting, and `NomadBipedRig.h` and `.cpp` for attachment and outline. The shared rig and gene fingerprint already supply portraits. `NomadGenToolWidget.cpp` removes generic ear weights and clarifies the headless state.

T16 [saved](../nomads_v1/Saved/MS3Wings/save/result.json) only `Biped/Wings/SK_Fan`, `Biped/Wings/A_Fan`, `Data/DA_NomadBipedLookup` and `Data/DA_NomadGeneticsProof`. The latter received only Fan and the Wings rule, preserving hand tuning. Never repopulate all proof data. [Offline fit](../nomads_v1/Saved/MS3Wings/mounts.png) uses frame 7 at 75% scale for tail clearance. The [Gym trial](../nomads_v1/Saved/MS3Wings/trial/) shows all three mounts. A neighbour partly obscures a wing on reload. 50 of 256 rolls at 20% added wings. Checks at 0% and 100% preserved base genes and coats. QA's old no-wing expectation applies only to the separate DogFan study configuration.
