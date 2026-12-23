# HUD and world (session hud-world-1, MS1 lane B)

Status (2026-12-23): **all built; QA passed lane B (152/152) and dead nomads leaving the HUD. T15-T17 art tested by this session: passed (below).**
Terms: "nomads" = player units, "resources" = gatherables.

## Progress
- **Done:** T2, light question, T9, T10, T11, T14 light (flicker + size), "Show whole map" button. Tests: `Notes/ms1-lane-b-tests/verify_lane_b.py`.
- **Next:** T18 HUD side if asked.
- **Files open:** none.

## What the user asked
- T2: "Day length: A full day lasts 20 minutes at normal speed."
- T9: "When a resource is selected, the character panel updates to show a portrait of the resource, the resource type it contains and
  current amount. It also shows what Knowledge experience can be gained from interacting with it."
- T10: "Make this panel way more compact by only showing the buttons for left arrow, current speed scale, right arrow." and "time panel
  should show session time and the in-game clock". Approved: clicking the speed pauses and resumes.
- T14 (light only): "actual particle effects that move, glow, emit light in a radius" (the flicker never changes the radius) and
  "Campfire light footprint should grow with asset dimensions" (2026-12-23).
- T11: "Split the UI panel across multiple tabs for Memories (see stretch target), Knowledge (as-is), Personality (currently empty,
  placeholder for future feature) and Genetics (as-is)." Approved: Knowledge is open at the start.

## What exists
- **Day length:** `DaySeconds` 1200 (class default and the Reset snapshot). No level actor, Blueprint or config held 600: the actor is
  spawned at play start.
- **Light question** (for night behaviour) on `ANomadsTimeWeather`, callable from Blueprint and Python:
  | Call | Answer |
  |---|---|
  | `IsDark()` | daylight below `DarkDaylight`. Clock only, weather doesn't count. About 19:00 to 03:30 |
  | `IsLit(Location)` | inside a registered campfire's lit radius (flat distance). True by day too |
  | `FindNearestLight(Origin, OutLocation, OutRadius)` | ground point of the nearest light and its lit radius; false = no light. Python: returns `(location, radius)`, or `None` |
  Lights = the campfires the class registers (level props with Is Light Source, `SM_Campfire_*`, `RegisterCampfire`). A light that is off or at
  intensity 0 doesn't count. A campfire spawned during play counts only after `RegisterCampfire`.
- **Resource in the Character Panel:** with a resource or work site selected (and no nomad): live picture, type, "Resource: Wood",
  "Amount: N", "Gathering Wood: 1 % per minute". Work site: "Point of interest", "Working here: ... % per minute". Selecting a nomad brings the
  nomad back. Stockpile and campfire show nothing.
  - `ANomadsPortraitStudio::ShowResource(Actor)` copies the visible static meshes, fits them to the picture when first shown (so
    shrinking stays visible).
- **Dead nomads** (`ANomadsUnit::IsDead()`): left out of the list, the panels and the overhead bars.

- **Compact time panel (T10):** `Notes/timescale-cheat.md`.
- **Info panel tabs (T11):** name, then Memories · Knowledge · Personality · Genetics (buttons `InfoTabMemories` ...). The open tab stays
  when another nomad is selected. **Hook for Memories (T19):** an `INomadsSidePanelSource` component whose title is exactly "Memories"
  fills that tab; no HUD change needed. Personality says "Nothing here yet".

- **Campfire flicker (part of T14; Codex makes the flames):** the lights this class made for campfires vary 92-108 % around Campfire
  Intensity, on real time, each fire at its own offset. Off with Reduced effects. Radius, `IsLit` and `FindNearestLight` are unchanged.
  A light authored on a campfire actor is not touched.

- **Fog of war hooks (discovery-1, `Notes/discovery-memory.md`):** cheat button "Show whole map" (`RevealMapButton`). The memory
  component's section is titled "Memories", so it lists in the Memories tab only; with no memories the tab says "(none yet)". The panel's
  line cap (Max Info Lines, 30) cuts long memory lists with "+N more lines".

- **Campfire light size (T14):** each fire's size = width of its `SM_Campfire_*` mesh / the Medium mesh's
  (particles don't count; no such mesh = 1). Radius = Campfire Radius x size (Small ~585, Medium 950, Large ~1390), brightness =
  Campfire Intensity x size squared. `IsLit` / `FindNearestLight` use each fire's own radius. The panel sliders ("Medium radius",
  "Medium intensity") set Medium and scale the rest. The light's height also comes from the campfire mesh, so particles can't lift it.
  Authored lights are untouched.
  - **Test numbers that now hold only for Medium fires:** radius 950, lit radius 665, intensity 1250 (and 1500/2500 after the
    panel check in `Notes/weather-panel-tests/verify_weather_panel.py`). Small: 585 / 409 lit; Large: 1390 / 973 lit.

## Where to tune
| What | Where | Default |
|---|---|---|
| Day length (s) | `NomadsTimeWeather` > Clock > Day Seconds (live: weather panel) | 1200 |
| How dim counts as dark (0..1, higher = longer night) | same actor > Light > Dark Daylight | 0.5 |
| Lit share of a light's reach | same actor > Light > Lit Radius Scale | 0.7 (665 cm for a Medium campfire) |
| Medium campfire light radius / brightness | same actor > Campfire > Campfire Radius / Campfire Intensity | 950 cm / 1250 lumens |
| Campfire flicker strength (0 = steady) | same actor > Campfire > Campfire Flicker | 1 |
| Size of a resource in its portrait | `WBP_NomadsHud` > HUD\|Portrait > Resource Fill | 0.85 |
The time/weather actor is spawned at play start, so its values persist only through `Config/DefaultGame.ini`
(`[/Script/nomads_v1.NomadsTimeWeather]`) or the C++ default.

## Assumptions / decisions (to review)
- H1 Darkness level 0.5: matches the night colour grade on screen. The clock keys brighten from midnight on, so morning comes at about 03:30.
- H2 Only 70 % of a light's reach counts as lit: the rim is nearly black.
- H3 Height is ignored for "lit".
- H4 Work sites are called "Point of interest" in the panel (their own name is only on the label above them).
- H5 The knowledge line shows the plain gathering rate: no shared-work bonus, watching or status-effect knowledge.
- H6 Dead nomads also lose their overhead bars.
- H7 The "== Knowledge ==" headings are gone: the tab is the heading.

## Test of Codex's level work: MS1 T15, T16, T17 (tested 2026-12-23, headless, play mode)
**All three passed. No bugs.** No asset changed by the test runs.
Script: `Notes/ms1-art-tests/verify_ms1_art.py` (`QA_CASE=fix` or `walk` re-runs parts). Results and pictures: `nomads_v1/Saved/QA/ms1-art/`.

| Task | Checked |
|---|---|
| T15 water | basin hidden · pond selects (click probe hits it) and is gathered · surface animates (44% of pond pixels change in 1.5 s, plain ground 0%) |
| T16 rocks | 5 of 5 rocks: no sphere, select, gathered, shrink down to 1 left. `Res_Rock_2` looks like the other rocks (grey-beige faceted medium rock, about 2.2 m wide) |
| T17 terrain | Hot 6, Wet 10, Poisoned 4, Cold 6 %/s, equal to the tuned values · all four pieces walkable · 14 Gym surfaces carry their materials · all 12 nomads walk to every area, ramp and level · no game errors in the logs |

Red in earlier runs, all traced to the test itself: weather wraps ground materials in a runtime copy; the pond's origin is at its corner; the "Tier 1 plateau" centre lies under Tier 2; area centres were probed from above the area box.

Pictures: `1_terrains_overview`, `2_pond` (+ `2b_pond_later`), `3_rocks`, `4_res_rock_2`, `5_snow_desert`, `6_night_campfires`.

**For your eye (not bugs):**
- The pond and the Wet area look alike (teal with pale dashes): easy enough to tell apart?
- Plain cylinders remain: 4 cream ones in the pond (`GYM_Water_POI_0-3`) and dark posts on some areas (points of interest). Not rocks, so outside T16: should they get art?
- Trees cover part of the snow piece from the default angle.

## Test script for T18 (discovery, fog) and T19 (memory): written, never run
`Notes/ms1-discovery-tests/verify_ms1_t18_t19.py` · parts via `QA_CASE=fog,memory,tab,other,fps` · results and pictures in `nomads_v1/Saved/QA/ms1-discovery/`.
Waits for the fog material (`setup_fog.py`) and the Producer's go. A full run should take about 4-5 minutes (estimate).
- **Covers:** unseen = black, no hover or select · seen · remembered = dimmed with a 5 m circle · 15 m / 4 m vision · cheat button · one memory per nomad, no doubles, gone when seen gone or on death · Memories tab (30 lines, "(none yet)") · gather order, night walk and rescue with fog on · frame time.
- **Limits:** right-click can't be faked headless; hover uses the same pick function. If `control_cursor_can_be_placed_headless` is red, the hover checks prove nothing. Frame time "fog vs reveal-all" understates the fog's cost: reveal-all still runs the looks and the material. Pictures have no HUD.
- **Seen reading the code (not tested):** the Memories tab cuts off the *newest* discoveries when more than 30 things are in view (in-view lines are sorted oldest first) · things in the soft 2 m rim of a circle are clickable while looking nearly dark.

## Eye-check (user; QA keeps the list in `Notes/qa.md`)
- Resource portraits: framing of a tall tree, grass, water and rock.
- Time panel and tabs: size and readability.
- Does the camp look lit out to where nomads stand at night (H2)?
