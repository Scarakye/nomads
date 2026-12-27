# MS4 · Campsite art

The user asked “Have you considered art requirements for the above features, and that codex is available to create art?” The [milestone](milestones/M4-campsite.md) gives the order and the [board](producer/board.md) assigns the work. MS3 feedback is on hold.

## Current work

Offline production for parts 1–5 ran 27 December 2026, 21:00–21:11 UTC. All six specialists finished. Source art, scripts and checks stay in [Saved/MS4Art](../nomads_v1/Saved/MS4Art/). No game assets have been saved. The Producer clears each piece once its gameplay target passes QA and assigns an Editor slot. The owning lanes connect the new assets and keep the existing fallback when a slot is empty.

| Order | Piece and purpose | Status |
|---|---|---|
| 1 · T1 and T5 | Build, Campfire, Stockpile, Campsite zone, Erase. White shapes at 64 px must survive at 32 px. | [Five icons and offline preview](../nomads_v1/Saved/MS4Art/Icons/preview.png) ready 21:05. Alpha, margins and 32 px shapes passed at three thresholds, repeat identical. Keep the Stockpile label to avoid reading it as wood only. [Import steps](../nomads_v1/Saved/MS4Art/Icons/README.md). |
| 2 · T12 | Hands work at ground level without a tool. Existing shared biped rig. | [Offline loop](../nomads_v1/Saved/MS4Art/Motion/A_Biped_Build.gif) and [FBX](../nomads_v1/Saved/MS4Art/Motion/A_Biped_Build.fbx) ready. 2 s at 40 fps. Each hand plants for 0.20 s about 58 cm forward. Reimport showed no root drift and sole movement below 0.002 cm. Dog paw crosses the floor by 0.974 cm. Check in play. |
| 3 · T13 and T8 | Low wood and cold ash must be distinct from a full fire at play zoom. | [Full, low, out comparison](../nomads_v1/Saved/MS4Art/Fire/FireStates.png), [FBX checks](../nomads_v1/Saved/MS4Art/Fire/validation.json). Identical stone positions, 182 cm span. Try half size for the low flame. Verify the material’s 46 cm vertical displacement against the 23 cm crown. Keep original blocker and registration height. |
| 4 · T15 | Loose resources must read differently from stored or growing ones. | [Stored and loose](../nomads_v1/Saved/MS4Art/Loose/Loose.png) and [offline checks](../nomads_v1/Saved/MS4Art/Loose/verification.json). Cut leaves, crossed logs, split stones, stoppered flask. Positions at 2 m spacing are illustrative. Check actual pickup, scale and selection on removal. |
| 5 · T2 and T12 | Indicate valid and blocked placement, then show construction progress. | [Placement study](../nomads_v1/Saved/MS4Art/Preview/Preview.png), [construction stages](../nomads_v1/Saved/MS4Art/Stages/SiteStages.png) and [binding guide](../nomads_v1/Saved/MS4Art/Stages/README.md). All four FBXs passed reimport with zero vertex drift. Medium fire at unit scale. Stockpile XY scale is patch radius in cm divided by 310, Z stays 1. Keep selection through the gaps. |
| 6 · T4 | Mark the merged boundary while Build is open, including at night. | Needs T4 and the drawing method |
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
