# Time of day & weather

**Built (batch 3 item 19, 2026-12-22; light and exposure changed since, MS2 build 3). This note says what the game does now, what was planned but not built, and where the picture study is.**
The rest of the light system (night behaviour, exposure values, campfires, moonlight, where to tune) is in `Notes/hud-world.md`. The test panel is in `Notes/weather-panel.md`.

## What the game does
Code: `Environment/NomadsTimeWeather.h/.cpp`. Each playing world has exactly one owner of time and weather.

- **Setup per map:** an authored `NomadsTimeWeather` actor is used if the map has one, otherwise one is created. A second one is removed with a log warning. It drives the map's sun, sky light and fog. With several of a kind, assign them on the actor or tag one of each `NomadsGlobalLight`; otherwise the lights stay as authored.
- **Clock:** starts at 12:00, a day is 1200 s (20 minutes) at normal speed. Holding the clock leaves the weather running. `GetDaysElapsed()` counts days on the game clock and `SkipDays(Days)` lets them pass at once (MS3).
- **Night:** daylight from sun and sky light goes to zero from 20:00. Moonlight is on by default (MS3 T9; cheat button): a dim blue light, `MoonStrength` 0.15, that doesn't count as daylight. With it off, the ground outside a light is black, bounced light and reflections go off in full darkness, and the nomads' outline fades out.
- **Exposure:** held. It follows the clock and the weather, never the picture.
- **Weather:** clear, rain, snow, storm, sand. A change blends over 8 s, starting from whatever is on screen, also halfway through another change.
- **Ground:** wet ground gets up to 16 % darker and shinier, and dries in about 20 s. Snow covers up to half of the flat ground colours, not the ramp's face, and melts in about 45 s. Works on terrain whose material comes from `M_TerrainProof`.
- **Rain, snow and dust** are small lit meshes around the camera: 300 at most, 96 with Reduced effects, moved 30 times a second. Storm adds gusts.
- **Sand funnel:** stands at one place on the ground, about 9.5 m high, and only shows in sand weather. It does no damage.
- **Materials** can read `Wind`, `Wetness` and `SettledSnow` from `MPC_FireTrial` (the particle campfire does).

| Hour | Sun x | Sky x | Look |
|---|---|---|---|
| 5.5 dawn | 0.40 | 0.75 | peach light, long shadows |
| 8 | 0.85 | 0.96 | low warm light |
| 12 | 1 | 1 | the original palette, short shadows |
| 16 | 0.90 | 0.93 | honey light, shadows on the other side |
| 18.5 dusk | 0.55 | 0.63 | copper light, cool shade |
| 20 and 0 | 0 | 0 | dark |

| Full weather | Sun x | Sky x | Most fog |
|---|---|---|---|
| Clear | 1 | 1 | the map's own |
| Rain | 0.50 | 0.85 | 0.22 |
| Snow | 0.60 | 0.95 | 0.26 |
| Storm | 0.25 | 0.70 | 0.30 |
| Sand | 0.75 | 0.88 | 0.24 |

The clock values are `Clock Keys` on the actor. The weather values are in the code (`Profiles`).

### Console commands (while playing)
| Command | Use |
|---|---|
| `nomads.Time 12` or `nomads.Time 0` | jump to noon or midnight and hold the clock |
| `nomads.Time 18 0` | continue normally from 18:00 |
| `nomads.Weather rain 1 0` | full rain at once |
| `nomads.Weather snow 1 8` | blend to full snow over 8 game seconds |
| `nomads.Weather storm 0.7 8` | 70 % storm, the rest clear |
| `nomads.SandFunnel -1500 2000 0 275 30` | funnel at a place on the ground: radius in cm, seconds |
| `nomads.Weather clear 1 0` | stop the weather at once; the ground then dries or melts |

## Planned, not built
- Niagara particles for rain and snow, splashes where drops land, broken-up snow edges in the material.
- Roofs and overhangs keeping rain and snow off.
- Saving the hour and the weather with the game.
- Snow and wetness on trees, rocks and other objects.
- Lightning: left out on purpose (flashing). If it is ever wanted: slow, local brightening with its own off switch, no white flashes.
- Checks not done: the 7 hours x 5 weathers picture sheet, two generated maps, 50 nomads in a storm. GPU times by day, at night and in rain are in `Notes/hud-world.md`.

## Changed from the plan
- The plan had a weak moon and a minimum of sky light at night. The user wanted unlit ground to disappear, so both were zero; since MS3 T9 the moonlight is on at the start again.
- The plan let the exposure adapt within a narrow range. It flickered while panning, so it is held.

## Gym check, 2026-12-22 (before the exposure change)
- At midnight with the lights off, all 26,061 sampled pixels were black. A nomad showed inside a medium fire's circle (950 cm), vanished outside it and showed again on return.
- Two overlapping lights didn't reveal the rest of the map. The ramp's foot could be read with one light, in clear and rainy night.
- Rain and storm showed fine streaks by day; night rain was very faint in stills.
- [Pictures](../nomads_v1/Saved/NomadsLook/timeweather/batch3): `02-midnight-unlit.png`, `06-overlap.png`, `16-ramp-single-rain.png`.

## The picture study (2026-12-21, made in Blender)
Rendered outside Unreal, so it says nothing about motion, speed or exposure. Its night still has the weak moon.
[Illustrated page](<F:/3D Modelling/Projects/Nomads/WeatherStudies/Time-and-Weather.html>) · [Full-size pictures](<F:/3D Modelling/Projects/Nomads/WeatherStudies/Renders>)

What it showed, still useful when the look is tuned:
- **Day:** the direction, length and colour of shadows tell the time. Morning and midday look closest; the HUD clock gives the exact hour.
- **Night rain:** the fire is easy to find, but faces are too small to rely on. Silhouettes matter more than fine markings.
- **Storm:** reads without lightning. Its streaks compete with faces, so fewer is better.
- **Snow:** pale coats need their outline against it. Keep some ground colour visible.
- **Sand funnel:** needs gaps, and a broken spiral from above. A full ring would look like a selection marker.
- **Ramp:** rain makes the face and the path look more alike, and snow weakens the foot of the ramp.

### Reference pictures (all shown with credits in the illustrated page)
- Gandy, [Landscape with rising sun](https://www.metmuseum.org/art/collection/search/370637): peach air over cool shadows at dawn.
- Whittredge, [Evening in the Woods](https://www.metmuseum.org/art/collection/search/13313): warm opening, cooler trunks.
- Harpignies, [Moonrise](https://www.metmuseum.org/art/collection/search/436632): a tiny bright accent in a dark scene.
- Kennedy, [Entrance to Harbor, Moonlight](https://www.metmuseum.org/art/collection/search/11305): a narrow band of light for orientation.
- Hiroshige, [Sudden Shower over Shin-Ōhashi Bridge](https://www.metmuseum.org/art/collection/search/37094): one shared slant makes rain clear.
- Hiroshige, [A Snowy Evening at Kanbara](https://www.metmuseum.org/art/collection/search/36937): dark edges on pale fields.
- Keith, [Approaching Storm](https://www.metmuseum.org/art/collection/search/11289): dark distance, a lighter path.
- Johnson, [A North Dakota cyclone](https://www.loc.gov/item/2013646365/) and Roenfeldt, [dust column](https://www.weather.gov/fgz/DustDevil?lv=true): the taper of the funnel.
