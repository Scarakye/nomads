# MS4 · Campsite art

The user asked “Have you considered art requirements for the above features, and that codex is available to create art?” The [milestone](milestones/M4-campsite.md) gives the order and the [board](producer/board.md) assigns the work. MS3 feedback is on hold.

## Current work

**28 December, 01:02–01:27 UTC · revised poses saved and reloaded.** The user's words
> The "dead" pose should very flat with limbs splayed and face flat on the floor (face down or to the side). The "sleeping" pose should be curled up, looking comfortable, relaxed and on its side

The [new poses](../nomads_v1/Saved/MS4Art/PoseRevision/PoseComparison.png) keep the separate collapse animation used while a rescue is possible. The dead pose splays the limbs, with the head turned to the side. The [lie-down](../nomads_v1/Saved/MS4Art/PoseRevision/A_Biped_Sleep.gif) brings the knees and paws in and settles on one side. The belly-down sleep below is the first version, superseded by this direction.

[Low angle](../nomads_v1/Saved/MS4Art/PoseRevision/FloorContact.png) · [Blender measurements and sources](../nomads_v1/Saved/MS4Art/PoseRevision/README.md). These are offline renders. The earlier side-facing head pushed optional horns and ears through the floor by up to 25.52 cm. Turning the face down and shifting the sleeping forearm cleared those collisions. Eyes remain fixed. The Cat tail has a fixed curve. The Rabbit tail meets the top of the thighs in death.

[Live Unreal deaths](../nomads_v1/Saved/MS4Art/PoseRevision/Install/views.png) · [reload and measurements](../nomads_v1/Saved/MS4Art/PoseRevision/Install/verify.json). Only `A_Biped_Dead` and `A_Biped_Sleep` were saved. Build 12, 54 meshes, no root drift. The staged Gym check used native ears and flat ground. All three went from distress to dead without clipping. With the 2.15 cm capsule offset, Cat, Dog and Rabbit face gaps measured 5.39, 0.49 and 5.54 cm. Some paws and shorter muzzles visibly clear the floor at 5°. A single head position leaves room for the Dog muzzle and the widest headsets. Sleep was checked from reloaded poses only. No slot assignments or changes to Collapse.

**Part 7 · original sleep proof, 27 December.** The [original reload](../nomads_v1/Saved/MS4Art/Sleep/Install/verify.json) and [gameplay test](../nomads_v1/Saved/handover/T10/verify_t10_b11.json) predate the pose revision above. Gameplay used the seated fallback. Both versions play once over 2.4 s, then hold. In play with the revised pose, a sleeper gets up in the morning and for an order without sliding.

[Offline Cat animation](../nomads_v1/Saved/MS4Art/Sleep/A_Biped_Sleep.gif) · [Cat, Dog and Rabbit at 8, 25 and 36 m](../nomads_v1/Saved/MS4Art/Sleep/PlayView.png) · [FBX checks](../nomads_v1/Saved/MS4Art/Sleep/validation.json). The head rests between curled paws. The shared rig has fixed eyes. Check that it reads as sleep beside a collapsed nomad, especially at far zoom. The GIF repeats for inspection. The Blender camera uses 55° pitch and a 60° horizontal field of view. Colours and shadows are illustrative.

Offline production for parts 1–5 ran 27 December 2026, 21:00–21:11 UTC. Source art, scripts and checks stay in [Saved/MS4Art](../nomads_v1/Saved/MS4Art/). At 21:16 UTC the Producer cleared import of the 17 new assets after Behaviour and World finish their Editor visits. Empty slots keep their existing fallback.

The import specialist saved all **17 new assets for parts 1–5** in the real project and reloaded them in a fresh rendered Editor. See the [package list](../nomads_v1/Saved/MS4Art/Install/packages.txt) and [reload receipt](../nomads_v1/Saved/MS4Art/Install/verify-before-212109.json). No binding, gameplay or level changes.

**Part 6 · zone edge.** World passed its own 14 checks. The Producer cleared import at 21:36 UTC. The specialist saved and reloaded [M_ZoneEdge](../nomads_v1/Saved/MS4Art/Edge/verify.json) in the real project and released the Editor at 21:40:35 UTC.

## Bound in the game (T11, 28 December, build 13)

All art slots are filled. Saved, reloaded in a fresh Editor and checked in play in the Gym: 39 of 39 checks ([main](ms4-art-tests/verify_art_result.json), [zone edge](ms4-art-tests/verify_art_zone.json)). Claude committed the bindings in `b02ad87`. User review is pending.

| Asset · slot | Bound now | Old value (to undo) |
|---|---|---|
| DA_NomadsCamp · ZoneEdgeMaterial | M_ZoneEdge | empty |
| DA_NomadsCamp · CampfireLowMesh, CampfireOutMesh | SM_Campfire_Medium_Low, _Out | empty |
| DA_NomadsCamp · LooseMeshes (Plants, Wood, Rock, Water) | SM_Loose_* per type | empty |
| DA_NomadsCamp · CampfireStageMeshes, StockpileStageMeshes | SM_SiteCampfire_01 and 02, SM_SiteStockpile_01 and 02 | empty |
| DA_NomadsCamp · GhostMaterial | M_PreviewSite (bound before T11) | unchanged |
| BP_NomadsUnit · BuildAnimation, SleepAnimation | A_Biped_Build, A_Biped_Sleep | empty |

`CollapsedAnimation` stays A_Biped_Distress and `DeadAnimation` stays A_Biped_Dead. Old values: [values_before.json](ms4-art-tests/values_before.json). Scripts: [bind.py](ms4-art-tests/bind.py), [verify_art.py](ms4-art-tests/verify_art.py), run with [run.ps1](ms4-art-tests/run.ps1).

**Build 14 checks in the Gym**
- [Pond edge](../nomads_v1/Saved/MS4Fix/Review13/Pond/verify_pond.json) passed 4/4. The mesh surface is at −30 cm. The +66 cm reading included the label. All 68 sampled edge points over water now sit 8 cm above the surface. The 48 samples under dry props stayed near ground and loose water still dropped to the bed. This checks placement when the edge is drawn. Water depletion was outside this check.
- [Fire overlap](../nomads_v1/Saved/MS4Fix/Review13/FireSleep/result.json) passed 8/8. Placing a fire at the reconstructed screenshot position puts the Gym's Compact Cat display inside the hearth at the end of its walk. Compare [display visible](../nomads_v1/Saved/MS4Fix/Review13/FireSleep/frame_276.png) and [hidden](../nomads_v1/Saved/MS4Fix/Review13/FireSleep/frame_276_display_hidden.png). The original screenshot lacks simultaneous positions. Use a spot clear of the display track for future sleep pictures. No seat, level or clip changes.

**Open points from play** ([pictures](../nomads_v1/Saved/MS4Art/InGame/)):
- Stockpile stages 1 and 2 look almost the same from the normal zoom: only the amount of dirt differs.
- A sleeper is lying (highest bone 48 cm, 260 cm from the fire) but is hard to read as asleep at night in the firelight.
- Low and full fire were not compared in wind. The dog paw on uneven ground was not checked.

## Imported assets and owner checks

Paths start at `/Game/Nomads/`. All slots are assigned (see above).

| Owner | Paths and checks |
|---|---|
| Build menu | `UI/MS4/Build/T_{Build,Campfire,Stockpile,CampsiteZone,Erase}`. All five UI textures read back at 64 × 64 after texture compilation. Check 32 px in the HUD with labels. |
| Behaviour | `Biped/Animations/A_Biped_Build` has 81 keys in 2 s, shared skeleton, root motion off. [Dog check](../nomads_v1/Saved/MS4Art/Paw/result.json) used compressed Unreal poses with the original weighted arm surfaces. The lowest point goes 0.978 cm below a flat floor on the left and 0.975 cm on the right. Retain the shared clip for now. Check varied terrain, facing and spacing in play. |
| World and Search | `Environment/MS4/Campfire/SM_Campfire_Medium_{Low,Out}`. Both 182 cm across. Keep gameplay bounds and clear any inherited material overrides. |
| World | `Environment/MS4/Loose/SM_Loose_{Plants,Wood,Rock,Water}`. Use unit scale. Each pickup has one convex hull. |
| World, Build menu and Search | `Environment/MS4/Build/M_PreviewSite`, `SM_SiteCampfire_{01,02}`, `SM_SiteStockpile_{01,02}`. Use the preview until first work or delivery, then switch to the stage's own material. Preserve selection through gaps. |
| World | `Environment/MS4/Build/M_ZoneEdge`. Bound to `DA_NomadsCamp.ZoneEdgeMaterial`. |

## Zone edge in Unreal · 21:37–21:41 UTC

[Day and night comparison](../nomads_v1/Saved/MS4Art/Edge/ZoneEdge.png) · [World handoff](../nomads_v1/Saved/MS4Art/Edge/README.md)

[Noon](../nomads_v1/Saved/MS4Art/Edge/noon_game.png) · [midnight](../nomads_v1/Saved/MS4Art/Edge/midnight_game.png) · [near join](../nomads_v1/Saved/MS4Art/Edge/noon_close.png) · [far view](../nomads_v1/Saved/MS4Art/Edge/noon_far.png) · [test setup](../nomads_v1/Saved/MS4Art/Edge/proof.json) · [measurements](../nomads_v1/Saved/MS4Art/Edge/measure.json).

The two overlapping sites produced a single outer boundary. The Gym test drew all 128 segments from `GetZoneEdge` on a temporary instanced mesh with the map revealed and clear weather. The test used 55° pitch at 8, 25 and 36 m. At 25 m the gold strokes raised median brightness by 46.5 at noon and 137.5 at midnight on a 0–255 scale. The spaces between strokes changed by 0 and 0.7 respectively. The dark border helps on pale ground. At 36 m in daylight the line is finer and easier to lose around campfire light.

Two joins in the supplied geometry had 39 and 46 cm of open space. They blend with the 58 cm dash gaps in this example. In play the line follows painting, erasing and removing a site, and hides when Build closes. Terrain slopes are still unchecked.

## Build 2 visual checks

[Comparison](../nomads_v1/Saved/MS4Art/Visual/CampsiteChecks.png) · [staged PIE receipt](../nomads_v1/Saved/MS4Art/Visual/verify.json) · [pixel measurements](../nomads_v1/Saved/MS4Art/Visual/metrics.json). On 27 December at 21:24–21:25 UTC the test copy matched all 17 package hashes. These were temporary examples in the Gym, with the map revealed, clear weather and no wind. The Editor closed and the specialist released the lock at 21:25:43.

- **Placement.** The material compiled and rendered at 55° from 8 m and 25 m. Green, pale blue and striped red stayed distinct at noon and midnight. At 25 m the centre of the marked site averaged 176 against 153 on the ground at noon and 136 against 13 at midnight (image brightness out of 255). Its white selection outline used stencil 251 both times. The noon before/after pair shows the change. The midnight baseline still had the environment selected because clearing nomads does not clear an environment selection. The comparison omits that baseline. The script now clears both for future runs.
- **Low fire.** Half-scale flame and embers touched the low hearth with the original effect position in three side views. Keep that position. Lowering both by 23 cm gave no clear benefit. The flame still looks tall. Full, low and out switch correctly in play. Compare full and low in wind.
- **Still to test.** The HUD, live site selection, erase brush and hidden ground. These captures predate the bindings.

## Production references

| Order | Piece and purpose | Status |
|---|---|---|
| 1 · T1 and T5 | Build, Campfire, Stockpile, Campsite zone, Erase. White shapes at 64 px must survive at 32 px. | [Five icons and offline preview](../nomads_v1/Saved/MS4Art/Icons/preview.png) ready 21:05. Alpha, margins and 32 px shapes passed at three thresholds, repeat identical. Keep the Stockpile label to avoid reading it as wood only. [Import steps](../nomads_v1/Saved/MS4Art/Icons/README.md). |
| 2 · T12 | Hands work at ground level without a tool. Existing shared biped rig. | [Offline loop](../nomads_v1/Saved/MS4Art/Motion/A_Biped_Build.gif) and [FBX](../nomads_v1/Saved/MS4Art/Motion/A_Biped_Build.fbx) ready. 2 s at 40 fps. Each hand plants for 0.20 s about 58 cm forward. Reimport showed no root drift and sole movement below 0.002 cm. Dog paw crosses the floor by 0.974 cm. Check in play. |
| 3 · T13 and T8 | Low wood and cold ash must be distinct from a full fire at play zoom. | [Full, low, out comparison](../nomads_v1/Saved/MS4Art/Fire/FireStates.png), [FBX checks](../nomads_v1/Saved/MS4Art/Fire/validation.json). Identical stone positions, 182 cm span. Keep the original blocker and registration height. See the half-scale test above. |
| 4 · T15 | Loose resources must read differently from stored or growing ones. | [Stored and loose](../nomads_v1/Saved/MS4Art/Loose/Loose.png) and [offline checks](../nomads_v1/Saved/MS4Art/Loose/verification.json). Cut leaves, crossed logs, split stones, stoppered flask. Positions at 2 m spacing are illustrative. Check actual pickup, scale and selection on removal. |
| 5 · T2 and T12 | Indicate valid and blocked placement, then show construction progress. | [Placement study](../nomads_v1/Saved/MS4Art/Preview/Preview.png), [construction stages](../nomads_v1/Saved/MS4Art/Stages/SiteStages.png) and [binding guide](../nomads_v1/Saved/MS4Art/Stages/README.md). All four FBXs passed reimport with zero vertex drift. Medium fire at unit scale. Stockpile XY scale is patch radius in cm divided by 310, Z stays 1. Keep selection through the gaps. |
| 6 · T4 | Mark the merged boundary while Build is open, including at night. | Saved and checked in staged PIE. See Zone edge in Unreal. |
| 7 · T10 | Lie down and sleep. | [Source FBX](../nomads_v1/Saved/MS4Art/Sleep/A_Biped_Sleep.fbx) · 97 samples at 40 Hz, 2.4 s. No root drift in Blender. Maximum gap to the floor during the transition is 1.78 cm, under 0.46 cm at rest. |

## Where to tune

| Feature | Where |
|---|---|
| Menu | [Build menu](build-menu.md), widget Look slots. Keep text labels. |
| Motion | Behaviour owns BuildAnimation and SleepAnimation on the nomad. |
| Camp and resources | [World](campsite-zone.md) owns DA_NomadsCamp. CampfireLowMesh and CampfireOutMesh replace the whole 182 cm medium hearth. Search and sites scales down flame and light for low and hides flame, embers and light for out. LooseMeshes maps resource types to mesh references. |
| Sites | GhostMaterial uses Color and Opacity, unlit translucency and custom depth for selection. The first delivery or work replaces the untouched ghost with stage 1. CampfireStageMeshes and StockpileStageMeshes have their own materials. |
| Zone | `M_ZoneEdge` defaults to linear `Color` (1, 0.73, 0.25) and `Opacity` 0.96. [Shader](../nomads_v1/Saved/MS4Art/Edge/edge.hlsl) uses 1.42 m rounded marks every 2 m and a 4.5 cm dark edge. World supplies 25 cm wide planes. Verified UV.x runs along the plane and UV.y crosses it. Distance in metres is instance value 0 plus UV.x times instance value 1. Unlit translucent, fogging off, instancing enabled. |

## Decisions and checks

[Placement scripts](../nomads_v1/Saved/MS4Art/Preview/README.md) passed [offline checks](../nomads_v1/Saved/MS4Art/Preview/checks.txt) for Python, standalone HLSL, blocked stripes and repeat rendering. The simulated swatches use sample colours and opacity. Red-dominant input triggers stripes. Check actual tints including the erase brush, outline, camera motion and brightness in Unreal. Loose resources passed four FBX checks including four camera headings. [Loose import](../nomads_v1/Saved/MS4Art/Loose/README.md), [fire import](../nomads_v1/Saved/MS4Art/Fire/README.md), [animation import](../nomads_v1/Saved/MS4Art/Motion/README.md).

Use existing gameplay footprints, selection and visibility rules. A preview must reveal nothing about undiscovered ground. One placement returns to the open menu. Check unfinished against finished but unlit or empty. Check at 55° and 25 m, during motion and zoom extremes, at noon and at night. The owner of the gameplay state controls light, fuel, collision, storage and removal. Outdoor renders and HUD mock-ups are offline evidence. Final checks require the running game.
