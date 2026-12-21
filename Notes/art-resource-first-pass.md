# Resource environment art · first pass

Designer approved this plan on 21 December 2026. The first deliverable is the medium rock proof. Visual and gameplay checks are still pending.

## Goal and scope

Replace the four natural source forms in the Gym with four original static meshes, starting with one medium rock in a controlled comparison. Retain resource identities, amounts, placements and gameplay. Storage and landmarks get a separate pass.

## Disk audit

Blueprint packages exist under `nomads_v1/Content/Nomads/Blueprints/Resources/`. The configured values below are from the dated Editor readbacks in [unit-state-system-plan.md](unit-state-system-plan.md), with the later rock fix superseding its initial table. Package presence and native code were checked on disk. Current Blueprint and map overrides still need Editor readback.

| Source | Recorded form and material | Recorded variants and amount | Interaction |
|---|---|---|---|
| Rock · BP_Rock_Small/Medium/Big | Engine sphere, partly buried, MI_Gym_Rock and type tint off after fix | Uniform 1/1.6/2.6, recorded Z −10/−20/−40 cm. Amount 10/25/60. Gym notes list 2/2/1 instances | Solid |
| Wood · BP_Wood_Small/Medium/Big | SM_Cylinder, MI_Gym_Tree | Scale (.45,.45,4.5)/(.6,.6,6)/(.8,.8,7.5), amount 15/30/50. Gym notes list 3/4/3 | Solid |
| Plants · BP_Grass | SM_Cylinder, MI_Gym_Grass | Scale (.35,.35,.5), amount 3. 60 placed, with instance heights | Walk-through, clickable |
| Water · BP_Water | SM_Cube, MI_Gym_Water | Scale (16,12,.7), amount 1000. Gym readback names GYM_Water_Surface | Solid, gathered from edge |
| Storage · BP_ResourcePatch and BP_ResourcePile | Flat cylinder disc, type-tinted half-buried sphere pile, capacity and slot previews | Piles use the four resource types. Native min/max diameter 50/180 cm, cap 50. Patch spawns piles per delivery and may fill additional slots | Clickable, walk-through. Preserve slots, growth, type/count label and room for delivery |
| Landmark · BP_PointOfInterest | Package present. Gym notes identify separate water POI cylinders | Verify live instances independently | Landmark role takes visual priority over resources |

Native ANomadsResource starts as a sphere with a slot-zero Color parameter and has a bounds-based inspection label. The mesh is the root, drives footprint radius and provides the closest collision point for gathering and facing. Depletion scales from full size on configured axes, compensates for pivot height, and destroys the actor at zero. The native default is all-axis shrink, 20% minimum. Header comments describe height-only shrink for grass, trees and water. Confirm the actual per-Blueprint and instance settings. Recorded Water depletion removes the whole pond. The latest [look-dev notes](look-dev.md) document the Gym palette and outline changes and their outstanding live grade check.

## Human references and what to test

- **Sable · Shedworks, art credited to Shedworks at Tribeca.** Broad rock steps and crisp silhouettes give a contour a clear job. Use one top plane and one large break in the rock edge that survive a 55° downward view. A coloured shadow face can carry the internal division with less visual weight than another line. [Tribeca credits](https://tribecafilm.com/festival/archive/sable-2021) · [Raw Fury gallery](https://rawfury.com/games/sable/)
- **Niche · Stray Fawn Studio.** Broad wildlife forms and large pattern blocks read alongside small vegetation. Use the same scale of decisions for the rock's shoulder and grass blades, then judge them against the assembled Cat, Dog and Rabbit. Tiny speckle would compete with nomad markings in a crowd. [Studio press kit](https://strayfawnstudio.com/presskit/sheet.php?p=niche_a_genetics_survival_game)
- **Don't Starve · Klei Entertainment.** Use the supplied camp image to compare firm contours on interactable objects against sparse ground marks. For Nomads, place the strongest line on the figures, then use selective separation on resources when terrain values merge. A low-contrast floor gives a small tuft room to read. [Klei game gallery](https://www.klei.com/games/dont-starve)
- **Spiritfarer · Thunder Lotus, creative director Nicolas Guérin.** Layered colour gives the setting depth while foreground forms keep clear edges. Translate the layers into broad softly lit planes and calm shoreline bands. Judge the palette against muted Gym ground in-frame, where there is no sky backdrop to separate silhouettes. [Studio press kit](https://thunderlotusgames.com/press-kits/spiritfarer-press-kit/)
- **The Wild at Heart · Moonlight Kids.** The overhead greenery offers a mood and layering reference. Keep one large leaf or crown rhythm at the size resources occupy in the frame. Save distributed fine marks for closer views. The supplied Shardfall, Hi-Fi Rush and Neon White shots are secondary prompts for edge treatment and value hierarchy from [art-direction.md](art-direction.md). [Studio gallery](https://www.moonlightkids.co/the-wild-at-heart)

## Build order and shapes

1. **Rock (proof).** Make one asymmetric, broad, carved chunk with a stepped shoulder and two or three large planes. A warm grey top and quieter shadow face should distinguish it from green terrain. Reuse it under the existing three sizes with uniform scale. Shape alone reads as a squat angular mass.
2. **Plants.** Make one low open fan of three to five broad tapering blades. Keep a clear gap between two tips and a lighter upper face. The repeated Gym placement makes this the best check for visual noise and clickability near nomad feet.
3. **Wood.** Make one trunk with a clearly visible fork and a compact grouped crown as approved by the designer. Use bark and canopy as large blocks. From above, canopy separates wood from a rock, while the fork and trunk establish height. Keep the crown compact enough to show nearby nomads and communicate the narrow trunk footprint. Reuse across the three capacities with measured bounds.
4. **Water.** Make one broad low water form following the current pond surface and edge, with a light shoreline band or two broad broken ripple strokes. The wide smooth interior enclosed by the shore reads in grey. Keep water last because the apparent shoreline must match where units stop. Use an opaque rough surface for the proof of recognition.

Retain existing size tiers, runtime shrink and zero removal. Check full, partial and last unit for each source before adding states. Keep separate stumps, regrowth, decorative variants, animated ripples and new storage meshes outside the first pass. If storage is picked up next, use a low bundle, loose stones, cut stalks or a water container so the four piles read by form. Patch art should read as a walkable ground area. Check current growth and slot math first, since the pile assumes a 100 cm sphere with only the upper half visible.

## Blender to Unreal proposal

1. Read back one source of each type in the Gym, including actor and component transforms, local/render bounds, effective ground line, simple collision, material overrides, type tint, amount and shrink settings. Check all three rock sizes and one instance per Wood tier. Compare the 180 cm gameplay capsule and assembled biped as visual rulers. Record centimetres and use the current collision/ground envelope as the target. Confirm the actual pond dimensions from the level rather than relying on mesh names or scale multipliers.
2. Model one named static mesh per source at a known size in Blender. Use a ground-centred pivot on new meshes. When replacing a buried primitive, explicitly account for the original pivot and any instance offsets to preserve the visible ground contact. A proof swap can instead match the old pivot and below-ground extent to avoid moving the actor. Apply rotation and scale, set intentional smooth or hard edges and export selected mesh as FBX with sensible normals. Keep one editable source and repeatable settings.
3. Import one static FBX at a time, import normals and vertex colours if used, disable material/texture generation, and check dimensions and pivot at scale 1 on import. Author simple convex collision matching the measured usable footprint, or explicitly carry over equivalent simple collision in the proof. Verify hulls in Unreal. Avoid non-uniform scaling on sphere/capsule collision. Preserve visibility queries on all sources and nav behaviour for blockers versus grass. Both collision and render bounds matter because the AI uses both. Confirm a tall crown or wider render extent does not inflate gather stand spacing. [Epic Static Mesh FBX guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/fbx-static-mesh-pipeline-in-unreal-engine)
4. Use a shared rough lit base with a few broad vertex-colour regions or existing flat-colour material instances. Check slot-zero overrides and whether runtime tint drives a parameter named Color. Preserve the existing tint contract where enabled or deliberately use authored colours on the proof variant. Use base shading first. Compare with a thinner subdued silhouette as an optional variant only if separation fails. The nomads' preferred 5 cm ink is the comparison baseline. Check seams, dark-side contrast, tiny blades filling in and double edges near the ground before carrying an overlay forward.

## Working proof and stop point

- Capture an untouched medium rock and a temporary swap of the same resource, with matching location, zoom, camera yaw, lighting/exposure, ground and nomad positions. Use a known reachable instance and check the pre-existing medium-rock reach report separately. Keep the original available for reversal.
- At 55° and standard 2500 cm, compare colour and greyscale with labels hidden, then check close and far zoom and a second yaw. Use assembled nomads beside the rock, including a dark Dog against the shadow side. The rock should be recognisable at a glance by shape, stay grounded and avoid drawing attention away from nearby nomads. Compare outline off and, if needed, subdued ink on under identical conditions. See [biped handoff](biped-art-handoff.md), [biped setup](biped.md) and [look-dev implementation](art-look-dev-implementation.md).
- In the approved future PIE session, compare click/inspect and ground clicks at the edge, gather from several sides with one and several nomads, verify no path through or on top, and check stance distance before and after shrink. Verify label height, minimum size, zero removal and nav reopening. Verify a normal delivery to the unchanged patch. Then stop for the designer's comparison before producing the other three meshes.

## Designer decisions and open checks

- Wood is a compact leafy tree. See [Oak Tree by Esdras Paravizo](https://poly.pizza/m/56cDueZB7TR) for grouped foliage and trunk shape.
- Water depicts the whole pond, with an accessible shoreline that matches the existing gathering footprint. See the [Stardew Valley farm pond](https://stardewvalleywiki.com/File:Farm_Pond.jpg) for an overhead silhouette reference.
- Editor confirmation covers live Blueprint/instance settings, current camera overrides and grade, collision/reach baseline, and whether the optional resource edge improves the same frame. No Editor checks or asset work were performed in this planning session.
