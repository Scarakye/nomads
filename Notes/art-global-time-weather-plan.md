# Time of day & weather

Nomads · Visual research and implementation plan · 21 December 2026

[Open the illustrated plan and interactive gallery](<F:/3D Modelling/Projects/Nomads/WeatherStudies/Time-and-Weather.html>) · [Full-resolution PNGs](<F:/3D Modelling/Projects/Nomads/WeatherStudies/Renders>)

**Start with clear midday, clear night and rainy night in the Gym.** If a player can pick out the rabbit ears, the nearest rock and the ramp entrance in all three, build the rest of the day. If the route disappears, solve lighting and surface contrast before adding more particles.

## 01 · What the pictures show

The camera usually looks at the ground. Tell time through the direction, length and colour of shadows. Tell weather through movement, air and what happens where it touches the ground. A fire can mark a gathering place at night. The player still needs to recognise a nomad well away from it.

- **Daylight.** In frames 02 and 04 the shadows fall to different sides. Morning and midday come closest in colour. Keep the shadow change. If the clock must be read more precisely, let the HUD give the hour.
- **Night rain.** In 07 and 12 the fire retains its colour and the cool side of the clearing darkens. In 13 the ears and feet still separate. In 14 the fire is easy to locate but faces are too small to rely on. Give silhouettes priority over fine markings.
- **Storm and snow.** Frame 10 reads without lightning. Its diagonal marks compete with faces. Treat this as an upper limit and start with fewer. In 09 the pale coats depend on their exterior line against snow. Keep some ground colour and gaps between flakes.
- **Sand tornado.** Compare 11, 15 and 16. A narrow foot and wide crown carry the low view. The overhead view needs a broken spiral. The ribbons look solid at their widest. Thin or fade those segments over playable space and keep the ground cue.
- **Ramp.** Frames 25–28 reconstruct the measured Gym shapes. The face stays darker than the path, but rain compresses the difference and snow weakens the toe. Use one response across the join. Check the side of the ramp in motion before approving it.

### How to read the evidence

These are offline Blender 5.3 Cycles renders. The 1920 × 1080 frames use real modular nomads in their original colours from the MorphStudies meadow, the Environment trees, grass, rocks and Medium campfire. The six poses, layout and exposure stay fixed within each comparison. The hearth stays lit even in rain as a visibility test. There is no proposed fire rule.

The main view looks down 55° from 2500 cm. A 90° horizontal field of view is assumed. The low view uses 30° down, yaw −32°, target offset (+280, −80, +130) cm. The steep view uses 83° down, yaw +50°, offset (+530, −200, 0) cm. Near and far use 1100 and 4600 cm. Yaw and offsets are in Blender coordinates.

The second set turns and translates the 400 cm Gym drop and 800 × 800 cm ramp into a small test scene. Placement and surrounding props are illustrative. The separate original Gym screenshot is a historical reference. It has no matched weather pass. The meadow, depth mist, protected coat brightness, broken wet highlights, snow masks, exterior ink and particles approximate the target. The weather is static. These images cannot prove motion, performance, exposure stability, object picking or accessibility in Unreal.

## 02 · One clock, one weather blend

**One shared environment per playable world.** For the proof, let a temporary controller in Play In Editor (PIE) drive the existing lights. In production let a single world owner resolve those same bindings. It receives two independent inputs and writes one final set of values each update. No biome ID, map name, landscape texture, calendar, survival stat or AI dependency is required.

| Input | Designer controls | What it owns |
| --- | --- | --- |
| Clock | Hour, start hour, day length, speed, hold, scrub | Key direction and colour, sky fill, base haze and night floor |
| Weather | Target, intensity 0–1, blend seconds, wind vector, gust, seed | Cloud attenuation, rain, flakes, dust, wetness and snow targets |
| Optional event | World position or path, radius, duration, seed | One visible sand funnel within a global dusty weather state |
| View and quality | Current camera, density cap, reduced effects | Particle coverage and cost. Cannot alter time or world weather |

### Clock rules

1. A source scan found no dedicated day or weather owner. Start with a manual slider. For playback use elapsed game seconds and a positive day duration. Advance by `24 × deltaGameSeconds × clockRate / daySeconds`, then wrap into [0, 24). Freeze an invalid duration. A clock hold leaves weather blending. Game pause stops both. Apply game speed once.
2. Use one looping curve per channel with seven labelled keys. Interpolate colour in linear space and angles continuously across 360°. Match value and slope at midnight. Scrubbing evaluates the requested hour directly, with no catch-up effects.
3. Fade direct sunlight down through twilight, keep blue fill, then bring up a weak moon key. Reorient the key only while its strength is zero. If it also drives the atmospheric sun disk, hide that disk before repurposing the light or use a separate unshadowed night fill. Avoid a second shadow set. Inspect the horizon at shallow pitch.
4. If simulation later owns the clock, feed its hour into the same evaluator. Store hour, rate, weather weights and target, transition progress, persistent surface amounts and event seed/position in the world save if continuity is needed. Restore those values before the first visible frame. Leave individual drops out of saves.

### Weather rules

Use five shared profiles. Clear is the neutral state. Set target weights to `(1 − intensity) × Clear + intensity × chosen profile`. Fade from the **current mixture** to this target, using eased progress over game seconds. Keep weights non-negative and summing to one. A new command in mid-blend starts from the current values. Zero duration means an immediate preview.

- Evaluate the clock first. Multiply its direct and fill colours by blended weather transmission. Bound the fill to a tested night minimum. Add a limited fog contribution. Weather cannot move the sun or write its own exposure.
- Rain and storm feed one rain emitter. Clamp combined precipitation before allocating rain and snow so a crossfade cannot double density. Move the wind in world space. An opposite wind should pass through calm or turn smoothly.
- Wetness and settled snow ease toward independent targets. Clear stops new drops first. Wet ground dries later. Melting snow may leave a damp surface. Apply snow over the damp base without stacking two full-strength tints.
- Keep the funnel location stable when panning. Blend its scale and opacity with the event envelope. A missing anchor leaves broad dust and wind. It never implies damage, navigation changes, resource depletion or a desert requirement.

## 03 · Starting values to test

These are review settings. The Blender lights use different units. Calibrate in the Gym against the saved clear baseline first.

| Clock key | Key × / fill × | Read from the ground |
| --- | --- | --- |
| 05:30 · Dawn | 0.40 / 0.75 | Peach edges, lavender air, first long shadows |
| 08:00 · Morning | 0.85 / 0.96 | Fresh greens and a low warm key |
| 12:00 · Midday | 1.00 / 1.00 | Short shadows and the original terrain palette |
| 16:00 · Afternoon | 0.90 / 0.93 | Opposite shadows, honey light |
| 18:30 · Dusk | 0.55 / 0.63 | Copper side light and a cool shaded face |
| 20:00 · Evening | 0.10 / 0.44 | Violet fill, warm points of interest |
| 00:00 · Night | 0.18 / 0.35 | Blue moon key, readable feet away from the fire |

| Full weather | Key × / fill × | Fog cap | Distinguishing signal |
| --- | --- | --- | --- |
| Clear | 1 / 1 | 0.10 | Neutral response. Existing terrain and shadows |
| Rain | 0.50 / 0.85 | 0.22 | Short slanted drops and a few broken impact rings |
| Snow | 0.60 / 0.95 | 0.26 | Slow irregular flakes, soft upward-facing patches |
| Storm | 0.25 / 0.70 | 0.30 | Longer gusts, steeper cloud contrast, directional rain |
| Sand tornado | 0.75 / 0.88 | 0.24 | Ochre distance haze, spiral at a world anchor |

Start with an 8 s weather change, 20 s dry-down and 45 s snow retreat, all tunable. Try a fill floor of 0.32 × baseline and a fog ceiling of 0.30. At night in rain, direct becomes 0.18 × 0.50 = 0.09 of baseline. Fill would be 0.35 × 0.85 = 0.2975, so the floor lifts it to 0.32. The clock still reads as night. Recheck the floor on a dark coat without the fire.

## 04 · How to build it in Unreal

### Reuse the current lighting

The project targets UE 5.9. The Gym notes record a movable directional light at intensity 4, source angle 3°, a movable Sky Light at 1.2 with real-time capture, and the unbound `LOOK_Grade` volume. Verify these in the running map. Start with their measured colours, shadow quality and grade. Multiply from that stored baseline on every update to avoid cumulative drift.

- Bind the existing [directional light](https://dev.epicgames.com/documentation/unreal-engine/light-properties-in-unreal-engine) and [Sky Light](https://dev.epicgames.com/documentation/unreal-engine/sky-lights-in-unreal-engine?lang=en-US). Soften direct shadows under cloud. Leave real-time capture time slicing enabled where supported. Avoid forcing sky recaptures every tick. Check that a captured dark sky plus reduced fill does not dim the image twice.
- Match the existing sky at shallow angles. If a map lacks a sky, supply one shared gradient with a sun tint and cloud amount. Check horizon, reflections and capture support before enabling real-time updates. A fixed captured skylight with a driven tint is a cheaper fallback.
- Measure midday [exposure](https://dev.epicgames.com/documentation/unreal-engine/auto-exposure-in-unreal-engine?lang=en-US) after it settles. Test holding that value with matching Min and Max EV100. Check local exposure and bright fire separately. If a clamp is needed, keep the range narrow. Never let adaptation make midnight look like noon.
- Use non-volumetric [Exponential Height Fog](https://dev.epicgames.com/documentation/en-us/unreal-engine/exponential-height-fog-in-unreal-engine). Start near 0.85 × camera-to-focus distance, smooth the value during zoom and test a maximum opacity from the table. Adjust density against the ramp and distant trees. Volumetric fog does not support the same start-distance and opacity limits.
- Keep the exterior ink in `LOOK_Grade`. The latest refinement runs before depth of field with pre-exposure compensation. Its warm charcoal is about 75% opaque, with 3 / 2 / 1 / 0.75 px at 1100 / 2500 / 4600 / 6000 cm normalised to 1080p. Preserve that distance response and the stencil. Check shadowed ears before considering any ink change. The older hull is a rollback option.

### Keep maps interchangeable

**Hand-authored levels** bind one optional shared rig through explicit references. **Generated levels** ask the same owner for the rig once on world creation, then register terrain as it streams. Reuse a valid authored rig before spawning any default. Exclude preview worlds. Do not search by actor label each tick, spawn a second sun per tile, or store world state on a camera.

Bind after the map is ready, record the baseline, and apply the current state immediately to late arrivals. If the rig is ambiguous, leave the authored lights untouched and log the conflict once. If a component is missing, disable only that layer. Rebind on travel, release emitters and restore borrowed overrides on teardown. For the proof, hold clock controls and clear-weather reset on the temporary controller.

### One shared surface function

Use a [Material Parameter Collection](https://dev.epicgames.com/documentation/en-us/unreal-engine/using-material-parameter-collections-in-unreal-engine) for wetness, settled snow, wind and two shared tints. A material reads these values only if its parent is wired to them. Send the same evaluated wind and rates separately to particle user parameters. Do not create a material instance per tree or per tile.

1. Start with a temporary copy of the terrain parent. Blend the existing ground, ramp and plateau colours first. Then apply one weather function using world position and the unperturbed upward normal. World-space breakup should line up across tile edges. Test negative coordinates and world-origin shifts.
2. Darken wet ground slightly and reduce roughness toward a starting floor of 0.55. Keep broad glints sparse. Use the same endpoint values at the ramp toe and crest. The mock-up uses painted-looking highlights, so real reflections need checking.
3. Fade snow onto faces with upward normal Z roughly 0.55–0.80. The wide ramp reaches about 0.89. Cap coverage initially near 50% on playable terrain. Preserve the face split and the toe-to-crest difference. Test an exposed overhang separately. Upward normals alone cannot tell whether a roof covers the ground.
4. Add compatible rock and foliage parents only after terrain passes. Exclude water, fire, UI, eyes, coats and ink. Unsupported materials retain the light, fog and precipitation. If no shared roof or shelter data exists, omit local accumulation and impacts under suspect cover. Do not require painted masks for each map.

### Air, gusts and the sand tornado

Use one pooled [Niagara](https://dev.epicgames.com/documentation/unreal-engine/render-module-reference-for-niagara-effects-in-unreal-engine?lang=en-US) precipitation system per active gameplay view. Spawn within a padded region over the camera footprint. Cap the footprint at shallow pitch and let fog carry the distance. Simulate drops in world space so orbiting does not turn rain with the screen. Refill on large jumps, fade near-camera particles and limit density by screen coverage. Derive streak length from velocity. Steep views need a few world-aligned impact arcs because falling drops become dots.

Rain and storm share a streak and splash material. Snow uses slower chips with lateral drift. First try a sparse set of sampled surfaces, with impacts on valid ground only. Avoid per-drop physics and traces. Use existing roof or height data when available. Test occlusion under the Gym overhang. Reduce the effect or disable unsupported impacts if they clip.

**Global dust, local column.** Make the weather apply everywhere. Give it one optional world-space event using a reusable spiral mesh or a few tapered ribbons, a broken ground swirl and a small debris emitter. Start around 9–10 m high and 5–6 m across the crown. Drive rotation, width, lean and fade from the same wind and event phase. Project its foot onto valid ground once and refresh as it travels. Fade out at a missing surface or map boundary. Avoid silently moving it with the player.

Leave gaps through the column. Soften it when the camera enters it or when it hides a selected nomad. Keep the footprint in place. Use a single spiral mesh and ground arc at low quality. At steep pitch, tighten the crown so the contact point stays visible. Avoid a complete ring that could resemble a selection marker.

## 05 · Performance and comfort

**Storm reads through wind, cloud and rain. Ship the proof with no flashes.** Keep lightning disabled by default. If later requested, prototype a slow, local cloud brightening with a separate off switch. Avoid white screen pulses, red bursts and camera shake. Reduced effects suppresses brightening, cuts foreground streaks and slows the spiral while preserving the weather cue. Test recorded worst cases including fast time changes and camera movement against [Xbox accessibility guidance on photosensitivity](https://learn.microsoft.com/en-us/xbox/accessibility/xbox-accessibility-guidelines/118). Static images cannot certify a moving effect.

| Cost or failure | First response |
| --- | --- |
| Too much translucent overlap | Reduce near-camera coverage and splash count. Share rain and storm. Keep opaque or masked streaks where they look clean. |
| Effects vanish on orbit | Inspect [Niagara bounds](https://dev.epicgames.com/documentation/en-us/unreal-engine/system-settings-reference-for-niagara-effects-in-unreal-engine) at maximum gust and camera travel. Use bounded regions and [Effect Types](https://dev.epicgames.com/documentation/unreal-engine/scalability-and-best-practices-for-niagara) for culling and quality. |
| Moving shadows or sky capture spike | Profile them separately. Reduce shadow reach or update rate only if motion remains smooth. Use a fixed sky capture and adjustable colour if needed. |
| Material or particle layer unavailable | Leave original surfaces in place. Retain light and capped fog. Reduce debris first, then impacts, then flake count. Keep the ground spiral when the event is active. |
| Missing setup or reset | Restore saved settings, release temporary systems, clear shared weather values and return to the original scene without touching navigation or the HUD. |

Compare clear, peak storm, funnel and interrupted transitions on the same PC, camera route, resolution and quality. Warm shaders, then record three 30 s runs per case. Report median and 95th-percentile GPU, game and render-thread milliseconds, active particles, overdraw and peak hitches. Use [stat unit and stat GPU](https://dev.epicgames.com/documentation/unreal-engine/stat-commands-in-unreal-engine?lang=en-US) plus a recorded trace. Check the normal crowd and a 50-nomad stress case. A provisional investigation trigger is +1 ms GPU or +0.3 ms game thread at 1080p versus matched clear. These are proposed thresholds, with no Unreal timings yet.

## 06 · Gym proof and acceptance

The implementation team should use an approved Editor slot. Begin in a disposable PIE session. Keep the level unsaved. Obtain separate asset scope if a scratch material or Niagara system must be authored. Existing names below identify inspection targets only.

1. **Record the baseline.** Read actual light transforms, mobility and intensities, sky capture, fog, grade, exposure, blendables, camera and material slots. Frame `GYM_Ground_02`, `GYM_Ramp_T0-T1_Wide_2cell` and `GYM_Tier1_Plateau`. The saved palette uses `MI_Proof_Ground`, `MI_Proof_Ramp` and `MI_Proof_Top`. Lock a repeatable group, rock and target. Capture the untouched scene and a neutral reset. Check move orders, gathering and selection first.
2. **Prove the hardest three views.** Compare midday clear, night clear and night rain at 55° / 2500 cm. First light alone, then fog, then streaks. Keep the clock still while changing weather. Repeat with rain held while moving the clock. Stop here for a visual decision if the dark coat, drop or resource disappears.
3. **Complete the controls.** Sweep seven clock keys against five profiles. Save a 35-state contact sheet and paired greyscale checks for the worst reads. Add snow, wetness and the funnel one layer at a time. Test midnight, dawn and dusk in both directions, 1× and accelerated playback, pause, direct scrub and a rain → snow → clear interruption. Check for abrupt shadow flips, exposure pulses, residual particles and doubled precipitation.
4. **Move the camera.** Cross 800 / 1100 / 2500 / 4600 / 6000 cm with 20° / 55° / 85° downward pitch. Rotate a full turn, sweep across the horizon and ramp, pan through the column, jump focus and reverse zoom. Watch for a travelling fog wall, near-lens streaks, exposed emitter bounds, overhead ring confusion and trails that follow the camera. Repeat with reduced effects, labels and selection markers on.
5. **Check play and transfer.** Without labels, locate a specific nomad, a resource and the route before clicking. Repeat in greyscale. Check moving silhouettes in shadow, touching nomads, occlusion behind a rock, selection, travel up and down, an attempted cliff click and gathering against baseline. Reuse the same states on one hand-built map and two procedural seeds, including a tile seam and sheltered patch. If generation is unavailable, use two rearranged layouts and leave actual streaming unverified.
6. **Measure and restore.** Run the cost comparison above. Let exposures settle before slowing time for matched captures. The look-dev notes report that pause blocked grade updates, so capture while ticking and restore time dilation in cleanup. Verify neutral grey pixels. End PIE, check original settings and asset cleanliness, then return the images, measurements and remaining failures for review.

**Decisions for review.** Is the night floor bright enough outside the fire pool? Is storm too busy? Should sand weather always have a visible column, or only during a placed event? The recommended first proof uses a placed column, no damage and no lightning.

## 07 · Reference shelf

Use these for light, value, weather marks and silhouette. All eight source images are embedded with credits in the HTML. The seven museum images are public-domain works from The Metropolitan Museum of Art. The Library of Congress lists no known publication restrictions for the cyclone photograph.

- Joseph Michael Gandy, [Landscape with rising sun](https://www.metmuseum.org/art/collection/search/370637) (1828). Test peach air above cool shadows at dawn. Keep the nearest ground clear.
- Worthington Whittredge, [Evening in the Woods](https://www.metmuseum.org/art/collection/search/13313) (1876). Separate a warm opening from cooler trunks. Keep the shaded route visible.
- Henri-Joseph Harpignies, [Moonrise](https://www.metmuseum.org/art/collection/search/436632) (1885). A tiny bright accent anchors a dark scene. Lift the surrounding values for play.
- David Johnson Kennedy, [Entrance to Harbor—Moonlight](https://www.metmuseum.org/art/collection/search/11305) (1881). Use a narrow band of light for orientation. Test its value in greyscale.
- Utagawa Hiroshige, [Sudden Shower over Shin-Ōhashi Bridge and Atake](https://www.metmuseum.org/art/collection/search/37094) (1857). A shared slant makes rain clear. Use fewer marks across the nomads.
- Utagawa Hiroshige, [A Snowy Evening at Kanbara Station](https://www.metmuseum.org/art/collection/search/36937) (c. 1833–34). Keep dark edges on pale fields. Settle snow on tops and leave verticals legible.
- William Keith, [Approaching Storm](https://www.metmuseum.org/art/collection/search/11289) (1880). Darken distant air and leave a lighter path. The wind can signal danger without a flash.
- Clinton Johnson, [A North Dakota cyclone](https://www.loc.gov/item/2013646365/) (c. 1895). Study the taper against the bright horizon. The broken spiral and ochre colour are design choices.

[John Roenfeldt, Inflow Images, via NWS Flagstaff](https://www.weather.gov/fgz/DustDevil?lv=true) provides a further dust-column reference. The sand tornado here is a stylised weather event. Its dimensions are a gameplay choice.

### Project sources

[Art direction](art-direction.md) · [Latest lighting and outline notes](look-dev.md) · [Terrain test brief](art-terrain-implementation.md) · [Saved terrain and measured dimensions](terrain-proof.md) · [Ownership](producer/roles.md) · [Camera defaults](../nomads_v1/Source/nomads_v1/RTS/NomadsCameraPawn.h)

Offline only. No Unreal session, project source edits, runtime features, asset changes or Git operations. The implementation work remains with the lead Producer.
