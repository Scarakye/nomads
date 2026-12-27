# Discovery and memory (MS1 T18–19, MS2 T8 and T10, MS3 T7, T9 and T23)

The map shows what living nomads see now and dims places they remember. Everywhere else goes black. Each nomad keeps its own memories. The map combines them for the player. MS2 adds a softer fog edge, a blue map border and a grouped Memories tab. Independent T8 QA passed 55/55.

## What the user asked
- T18: "Places and resources stay hidden until a nomad has seen them. Fog of war is applied across the whole map, but a small radius around
  each nomad acts as their vision area. Weather effects can affect vision, e.g. all nomads' vision area reduces significantly at nighttime if they
  are not within a source of light. A cheat shows everything."
- T19: "Nomads remember points of interest (e.g. resources, terrain features) they have seen before. [...] In the meantime, memories are
  logged and displayed in the Memory section of the UI panel."
- Fog after leaving: fully dark again, "unless the fog is in memory".

## How it works

1. The Nomads game mode spawns `ANomadsDiscovery`. Ten times a second it checks living nomads after movement. Each sees 15 m, reduced to 4 m in darkness outside a light. Vision uses horizontal distance and ignores walls and height. Nomads start with only their immediate surroundings known.
2. Each nomad's `UNomadsMemoryComponent` records resources, work sites, stockpiles, campfires and status areas touching its sight circle. Another visit updates the same entry. A vanished actor stays in memory until its place is seen again. Death clears that nomad's memories.
3. A remembered place keeps a 5 m circle or its own size if larger. A pond can stay visible in full. The dimmed view shows the world as it is now. A resource another nomad depleted may be gone even while the original observer still remembers its last amount.
4. The cursor uses the full circles. `PickEnvActorUnderCursor` checks `CanSeePoint` at the hit for hover, click and orders. `UpdateHover` uses `CanSeeActor` against the actor's bounds to clear a selection that leaves visibility. Remembered resources remain interactive. The last 1–1.5 m of a sight circle can look nearly black and still accept clicks. The nomads' own decisions ignore fog.

## Drawing

`PaintCircle` takes the strongest contribution where circles overlap, in three channels per cell: R = visibility (seen 1, remembered 0.35; also used by the map edge), G = ordinary sight, B = moonlit colour (only in the dark with moonlight on, outside a light; it fades out by `MoonColourRadius` and never widens vision). How bright remembered ground looks is the material's `RememberedBrightness` (0.28). The smooth falloff lies inside each circle and spans at most 60% of its radius. The mask fades towards the new values every frame over 0.4 s of real time. That lag only affects the picture.

The grid covers the navigation bounds. At 32 cm per cell the Gym measured 407 × 307 cells (4 bytes each, `PF_B8G8R8A8`). Larger maps increase cell size to keep each side within 1024 cells. The saved `/Game/Nomads/Discovery/M_FogOfWar` runs after tone mapping. It projects the view ray onto Z = 0 to compare with `MapMin` and `MapSize`. The border blends over 50 cm either side. Visible ground inside the map takes priority over the blue fill. The flat projection matters if the ground height changes.

On a journey (`Notes/world-maps.md`) the picture is cleared when a map is ready (`ClearMapPicture`), and each nomad's memories of a map are taken out on leaving it and put back on return (`TakeMemories`, `RestoreMemories`).

The original `Content/Python/NomadsDiscovery/setup_fog.py` refuses to overwrite the asset and lacks the blue border. Preserve the saved material when making changes. If loading fails, discovery logs the problem and reveals the map.

## Memory and UI

Use `ANomadsUnit::GetMemory()` for the component. `GetMemories()` returns individual entries, newest last sighting first, breaking ties by most recent first sighting. `Remembers(Actor)` and `ForgetEverything()` also operate per nomad.

`GetSidePanelLines` groups by `GetPointName` and sorts the kinds alphabetically. Each row is three aligned columns: "Tree:" · "Count: 6" · "Closest: 23 m" (horizontal distance to the nearest remembered bounds). Amounts are stored but not shown. White means the nearest entry is in sight, grey means it is remembered. First sightings are batched in the activity log, at most once every five seconds by default.

`ANomadsDiscovery::Get(World)` exposes `IsSeenNow`, `GetVisionRadius`, `SetRevealAll` and `IsRevealAll`. The HUD's `RevealMapButton` bypasses fog without teaching every nomad the map. The static `CanSeePoint` and `CanSeeActor` helpers allow access if the map has no discovery actor.

## Where to tune
The actor `NomadsDiscovery` is spawned at play start. Change it live in the Outliner. Persist settings in `Config/DefaultGame.ini`,
`[/Script/nomads_v1.NomadsDiscovery]`, or the C++ default.
| What | Where | Default |
|---|---|---|
| Vision by day and in light | Vision > Vision Radius | 1500 cm |
| Vision at night outside light | Vision > Night Vision Radius | 400 cm |
| Circle kept visible around a remembered place | Vision > Memory Radius (bigger things: their own size) | 500 cm |
| How bright remembered places are | Fog > Remembered Brightness | 0.28 |
| How grey remembered places are | Fog > Remembered Grey | 1.0 (fully grey) |
| Fade inside a circle | Fog > Edge Softness | 710 cm, capped at 60% of the radius |
| Ground covered by one pixel at play start | Fog > Cell Size | 32 cm, increased for maps over 1024 cells wide or tall |
| Fade time | Fog > Fade Seconds | 0.4 s |
| Reach of the moonlit colour | Fog > Moon Colour Radius | 300 cm |
| Start with everything visible | Cheat > Reveal All | off |
| Shortest time between two "Remembers ..." log lines | `BP_NomadsUnit` > Memory > Log Pause Seconds | 5 s |
| Outside map colour | `M_FogOfWar` → `VoidColour` | 0.145, 0.215, 0.29 |

## Evidence and limits

- Build 3 QA recorded 14/14 logic checks and 41/41 image checks in `nomads_v1/Saved/QA/ms2-art/t8.json` and `t8_images.json`. Day and night border pixels measured RGB 37/55/74. The visible transition spanned about 300–350 cm. The largest step was 6–9% of the contrast. A faint ring remains.
- Build 2 fresh PIE captures at 800, 2500 and 6000 cm are in `nomads_v1/Saved/MS2Fog/plane_reload/`. With 12 moving nomads, mean frame time was 10.02 ms with fog and 9.86 ms with fog disabled. These samples describe that run only.
- The QA harness normally reveals the map. Use `QA_FOG=1` or `start_pie(reveal=False)` to check discovery. Direct gather orders bypass the cursor test. World-space order markers disappear in fog.
- Check actual mouse input near the dark edge, moving rain and snow, night readability and panning by eye. See [HUD and world](hud-world.md) for the panel and weather controls.
