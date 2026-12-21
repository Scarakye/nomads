# Terrain art · first pass

Planning proposal · 21 December 2026

## What the player needs to see

At the 55° gameplay view, the player should recognise flat ground, the upper tier and the ramp that connects them, then pick out nomads and resources against all three. Use soft colour changes across broad areas, a readable shaded cliff face and a restrained edge at the drop. Keep the ramp surface continuous with the ground at its foot and the tier at its crest. The strongest small-scale edges should still belong to figures and interactable shapes.

## Visual references

- **Spiritfarer · Thunder Lotus.** Soft layers of colour sit behind clear foreground silhouettes. Try broad related greens and a softly shaded face in the Gym, where the ground itself has to provide separation behind the nomads. [Studio screenshots](https://thunderlotusgames.com/press-kits/spiritfarer-press-kit/) · [Shoreline screenshot](https://www.fandomspot.com/images/07/42495/01-the-double-jump-ability-shrine-in-hummingberg-spiritfarer.jpg)
- **Sable · Shedworks.** A few crisp edges and large rock planes explain the landform. Try one selective edge at the cliff lip and let the face shading carry the rest of the height change. [Raw Fury credits and gallery](https://rawfury.com/games/sable/) · [Illustrated cliff screenshot](https://www.pcgamer.com/sable-is-a-gorgeous-contemplative-exploration-game-made-by-two-friends-who-work-in-a-shed/)
- **Cult of the Lamb · Massive Monster.** Plant detail gathers around the clearing in the base screenshot. If the surface proof reads, try two low groups on a quiet edge with clear space around the ramp, resource approach and nomad feet. [Studio page](https://massivemonster.com/games/cult-of-the-lamb) · [Base screenshot](https://images.igdb.com/igdb/image/upload/t_original/sccrh7.jpg)
- **Don't Starve · Klei Entertainment.** The supplied camp reference gives ground marks less weight than the tent and pots. Use that hierarchy to keep the travel surface quiet behind small silhouettes. [Klei gallery](https://www.klei.com/games/dont-starve)

## What the Gym already provides

- The blockout uses modular static meshes with a 400 cm grid and 400 cm tier rises. It includes narrow and wide walkable ramps (800 cm run for a tier rise, about 26.6°), a 45° ramp excluded in the recorded navigation check, sheer cliffs, choke points, overhangs, a canyon, a sunken pit and a water basin. Ground consists of seven merged slabs. The first proof uses the elevation zone and samples one ground slab, one tier and one confirmed walkable ramp adjoining a visible drop. [Environment plan](environment-plan.md)
- Disk contains the Gym map and twelve terrain material instances. The dated save/readback records 35 terrain actors switched from prototype grid materials to flat-colour instances, with warm sun at 4.0 and 3°, cool sky fill at 1.2, and a level grade. Grass resource actors and marker materials sit outside the terrain preset. The saved level's live grade, exposure and lighting still need a fresh gameplay capture. [Look-dev record](look-dev.md) · [Preset specification](art-look-dev-implementation.md)
- The archived standard 5 cm comparison shows a quiet, mostly flat olive field, hard-edged bright test markers and small nomads whose ink is subtle at that distance. Its framing gives little evidence about the ramp and tier; it predates the saved level preset. Existing resources include the grass tufts and rock placeholders. Use them as scale and contrast checks and repeat with the medium rock proof when available, in a matched frame. [Archived 5 cm view](../nomads_v1/Saved/NomadsLook/20261221_181713_580349_standard/03_outline.png) · [Resource proof](art-resource-first-pass.md)

## Smallest reversible Gym proof

1. In an approved future Editor session, find the test transition and record its actor/slot assignments, the active grade and camera, and the result of move orders on the ramp, tier and below the cliff. Frame the transition plus assembled Cat, Dog and Rabbit and a representative nearby resource. Save a fresh baseline from the current Gym at 55° and 2500 cm arm length, in colour and greyscale.
2. In that same PIE session, use temporary actor-level material overrides for just the selected ground, tier and ramp. Start with a plain rough lit surface. Use face orientation to separate the darker tier face from the lighter top while treating the ramp slope as part of the travel surface. Record original assignments and end PIE without saving to restore the baseline. If the quiet palette alone reads clearly, keep that version for review.
3. If the drop still disappears, add one muted broken band on a short section of the upper cliff face, below the lip. Use a mask in the test material so the band stops at the actual ramp opening. Compare with the palette-only version. Skip foliage during the first comparison so its effect remains easy to judge.
4. Capture the candidate in colour and greyscale at the same position, yaw, zoom, exposure, lights, grade, nomad positions and resource state. Keep the preferred 5 cm ink active for both versions and verify the loaded build applies it. Use the existing slow-time capture approach so the view keeps updating. Check that the greyscale capture is actually desaturated. Then inspect from a second yaw, at close (1100 cm) and far (4600 cm), and during a move order.
5. Reuse the existing meshes and transforms, collision and trace responses, navigation settings and gameplay actors. The temporary overrides affect rendering only. Hold the saved Gym lights and grade constant between variants. Pit, water, walls elsewhere, mesh bevels and decor are later proposals.

## Proposed starting settings

| Surface | Starting point |
|---|---|
| Lower ground | Muted olive. Start from Gym Ground linear RGB (0.30, 0.45, 0.22). |
| Upper tier | Related lighter top, starting from Gym Tier (0.39, 0.51, 0.25). |
| Ramp | Blend between the lower and upper colours along the direction of travel. Keep both joins visually continuous and soften any remaining seam before raising colour contrast. |
| Tier face | Try warm earth (0.29, 0.25, 0.18) linear RGB. Compare the rendered values in grey, including the shadowed side. |
| Surface finish | Roughness about 0.9, metallic 0. Start with broad colour and light. |
| Optional lip band | Start around 20–40 cm high on the vertical face, with about 10% darker base colour than the adjacent face. Judge at 2500 cm and soften or remove it if it competes with the nomads. |

These are tunable starting points. A lighter tier should still read like the same ground cover. Any foliage follow-up can be tested as a second comparison with two low groups clear of travel and gather space.

## Acceptance checks

- **Route is legible.** At standard zoom with labels hidden, a reviewer can point to the high ground, the drop and the route up before issuing an order. The same distinction holds in greyscale and at the second yaw. The optional band marks the drop without suggesting a barrier across the ramp.
- **Gameplay silhouettes hold.** A nomad's body and feet read on the lower ground, ramp and upper tier, including a dark Dog beside the shaded face. A nearby resource remains easy to spot by silhouette. Check that the cliff edge, surface treatment and markers do not visually swallow the preferred ink.
- **Orders match the baseline.** A single nomad and a small group can walk up and down the same ramp and reach the same destination. Clicking near the sheer face gives the same route or rejection as baseline. Ground picking and nearby resource inspect and gather still behave as recorded. Log any baseline failure before judging the visual variant.
- **Proof stays reversible.** End PIE and confirm the original assignments are back. Return matched baseline and candidate pairs and stop for designer review before saving any treatment.

This session audited files and archived images. Live camera, material and navigation checks are pending the implementation session.
