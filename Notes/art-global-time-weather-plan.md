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

