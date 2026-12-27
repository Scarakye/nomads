# MS4 · Campsite art

The user asked “Have you considered art requirements for the above features, and that codex is available to create art?” The [milestone](milestones/M4-campsite.md) gives the order and the [board](producer/board.md) assigns the work. MS3 feedback is on hold.

## Current work

Offline production for parts 1–5 ran 27 December 2026, 21:00–21:11 UTC. Source art, scripts and checks stay in [Saved/MS4Art](../nomads_v1/Saved/MS4Art/). At 21:16 UTC the Producer cleared import of the 17 new assets after Behaviour and World finish their Editor visits. The owning lanes connect each piece only after its gameplay target passes QA. Empty slots keep their existing fallback.

The import specialist saved all **17 new assets for parts 1–5** in the real project and reloaded them in a fresh rendered Editor. See the [package list](../nomads_v1/Saved/MS4Art/Install/packages.txt) and [reload receipt](../nomads_v1/Saved/MS4Art/Install/verify-before-212109.json). No binding, gameplay or level changes.

**Part 6 · zone edge.** World passed its own 14 checks. At 21:36 UTC the Producer cleared the new material for import. World owns the connection to `ZoneEdgeMaterial` after independent QA. Aim for a broken warm gold line with a dark border that stays flat on the ground.

**Producer commit check.** The project's `Build/` ignore rule hides ten of the new packages. When committing, explicitly include the five named assets in each of the two Build folders below with `git add -f -- <exact paths>`. Check the staged list for all 17. Future zone materials in that folder will need the same care.

## Imported assets and owner checks

Paths start at `/Game/Nomads/`. All material and mesh assignments to gameplay slots belong to the named owners after QA.

| Owner | Paths and checks |
|---|---|
| Build menu | `UI/MS4/Build/T_{Build,Campfire,Stockpile,CampsiteZone,Erase}`. All five UI textures read back at 64 × 64 after texture compilation. Check 32 px in the HUD with labels. |
| Behaviour | `Biped/Animations/A_Biped_Build` has 81 keys in 2 s, shared skeleton, root motion off. [Dog check](../nomads_v1/Saved/MS4Art/Paw/result.json) used compressed Unreal poses with the original weighted arm surfaces. The lowest point goes 0.978 cm below a flat floor on the left and 0.975 cm on the right. Retain the shared clip for now. Check varied terrain, facing and spacing in play. |
| World and Search | `Environment/MS4/Campfire/SM_Campfire_Medium_{Low,Out}`. Both 182 cm across. Keep gameplay bounds and clear any inherited material overrides. |
| World | `Environment/MS4/Loose/SM_Loose_{Plants,Wood,Rock,Water}`. Use unit scale. Each pickup has one convex hull. |
| World, Build menu and Search | `Environment/MS4/Build/M_PreviewSite`, `SM_SiteCampfire_{01,02}`, `SM_SiteStockpile_{01,02}`. Use the preview until first work or delivery, then switch to the stage's own material. Preserve selection through gaps. |

## Build 2 visual checks

[Comparison](../nomads_v1/Saved/MS4Art/Visual/CampsiteChecks.png) · [staged PIE receipt](../nomads_v1/Saved/MS4Art/Visual/verify.json) · [pixel measurements](../nomads_v1/Saved/MS4Art/Visual/metrics.json). On 27 December at 21:24–21:25 UTC the test copy matched all 17 package hashes. These were temporary examples in the Gym, with the map revealed, clear weather and no wind. The Editor closed and the specialist released the lock at 21:25:43.

- **Placement.** The material compiled and rendered at 55° from 8 m and 25 m. Green, pale blue and striped red stayed distinct at noon and midnight. At 25 m the centre of the marked site averaged 176 against 153 on the ground at noon and 136 against 13 at midnight (image brightness out of 255). Its white selection outline used stencil 251 both times. The noon before/after pair shows the change. The midnight baseline still had the environment selected because clearing nomads does not clear an environment selection. The comparison omits that baseline. The script now clears both for future runs.
- **Low fire.** Half-scale flame and embers touched the low hearth with the original effect position in three side views. Keep that position. Lowering both by 23 cm gave no clear benefit. The flame still looks tall. Compare full and low in wind with actual light changes and check the out state after binding.
- **Still to test.** The HUD, live site selection, erase brush, hidden ground, placement, resource pickup, fuel and animation transitions depend on gameplay bindings. The captures do not establish those results.

## Production references

| Order | Piece and purpose | Status |
|---|---|---|
| 1 · T1 and T5 | Build, Campfire, Stockpile, Campsite zone, Erase. White shapes at 64 px must survive at 32 px. | [Five icons and offline preview](../nomads_v1/Saved/MS4Art/Icons/preview.png) ready 21:05. Alpha, margins and 32 px shapes passed at three thresholds, repeat identical. Keep the Stockpile label to avoid reading it as wood only. [Import steps](../nomads_v1/Saved/MS4Art/Icons/README.md). |
| 2 · T12 | Hands work at ground level without a tool. Existing shared biped rig. | [Offline loop](../nomads_v1/Saved/MS4Art/Motion/A_Biped_Build.gif) and [FBX](../nomads_v1/Saved/MS4Art/Motion/A_Biped_Build.fbx) ready. 2 s at 40 fps. Each hand plants for 0.20 s about 58 cm forward. Reimport showed no root drift and sole movement below 0.002 cm. Dog paw crosses the floor by 0.974 cm. Check in play. |
| 3 · T13 and T8 | Low wood and cold ash must be distinct from a full fire at play zoom. | [Full, low, out comparison](../nomads_v1/Saved/MS4Art/Fire/FireStates.png), [FBX checks](../nomads_v1/Saved/MS4Art/Fire/validation.json). Identical stone positions, 182 cm span. Keep the original blocker and registration height. See the half-scale test above. |
| 4 · T15 | Loose resources must read differently from stored or growing ones. | [Stored and loose](../nomads_v1/Saved/MS4Art/Loose/Loose.png) and [offline checks](../nomads_v1/Saved/MS4Art/Loose/verification.json). Cut leaves, crossed logs, split stones, stoppered flask. Positions at 2 m spacing are illustrative. Check actual pickup, scale and selection on removal. |
| 5 · T2 and T12 | Indicate valid and blocked placement, then show construction progress. | [Placement study](../nomads_v1/Saved/MS4Art/Preview/Preview.png), [construction stages](../nomads_v1/Saved/MS4Art/Stages/SiteStages.png) and [binding guide](../nomads_v1/Saved/MS4Art/Stages/README.md). All four FBXs passed reimport with zero vertex drift. Medium fire at unit scale. Stockpile XY scale is patch radius in cm divided by 310, Z stays 1. Keep selection through the gaps. |
| 6 · T4 | Mark the merged boundary while Build is open, including at night. | Material and day/night checks in progress. |
| 7 · T10 | Lie down and sleep. | Only if T10 starts |

## Where to tune

| Feature | Where |
|---|---|
| Menu | [Build menu](build-menu.md), widget Look slots. Keep text labels. |
| Motion | Behaviour owns BuildAnimation and SleepAnimation on the nomad. |
| Camp and resources | [World](campsite-zone.md) owns DA_NomadsCamp. CampfireLowMesh and CampfireOutMesh replace the whole 182 cm medium hearth. Search and sites scales down flame and light for low and hides flame, embers and light for out. LooseMeshes maps resource types to mesh references. |
| Sites | GhostMaterial uses Color and Opacity, unlit translucency and custom depth for selection. The first delivery or work replaces the untouched ghost with stage 1. CampfireStageMeshes and StockpileStageMeshes have their own materials. |
| Zone | World supplies instanced planes 25 cm wide. V crosses the edge. U in metres is instance value 0 plus UV.x times instance value 1. Use Color and Opacity, unlit translucent, no fogging, instanced mesh support. See the World note. |

## Decisions and checks

[Placement scripts](../nomads_v1/Saved/MS4Art/Preview/README.md) passed [offline checks](../nomads_v1/Saved/MS4Art/Preview/checks.txt) for Python, standalone HLSL, blocked stripes and repeat rendering. The simulated swatches use sample colours and opacity. Red-dominant input triggers stripes. Check actual tints including the erase brush, outline, camera motion and brightness in Unreal. Loose resources passed four FBX checks including four camera headings. [Loose import](../nomads_v1/Saved/MS4Art/Loose/README.md), [fire import](../nomads_v1/Saved/MS4Art/Fire/README.md), [animation import](../nomads_v1/Saved/MS4Art/Motion/README.md).

Use existing gameplay footprints, selection and visibility rules. A preview must reveal nothing about undiscovered ground. One placement returns to the open menu. Check unfinished against finished but unlit or empty. Check at 55° and 25 m, during motion and zoom extremes, at noon and at night. The owner of the gameplay state controls light, fuel, collision, storage and removal. Outdoor renders and HUD mock-ups are offline evidence. Final checks require the running game.
