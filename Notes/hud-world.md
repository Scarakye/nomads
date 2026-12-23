# HUD and world (session hud-world-1, MS1 lane B)

Status (2026-12-23): **all built; QA passed lane B (152/152) and dead nomads leaving the HUD. T15-T17 art and T18-T19 fog/memory tested by this session: passed (below).**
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

## Test of T18 (discovery, fog) and T19 (memory): tested 2026-12-23, build 8, headless
**Both passed. No bugs.** Every check is green in its latest run.
Script: `Notes/ms1-discovery-tests/verify_ms1_t18_t19.py` (`QA_CASE=fog,memory,tab,other,fps`; it keeps the fog on, `reveal=False`). Results and pictures: `nomads_v1/Saved/QA/ms1-discovery/` (`result_run1.json` holds the memory and frame-time numbers).

| Task | Checked |
|---|---|
| T18 fog | unseen black (0 of 255), no hover or selection · near: seen, hovers, selects · leaving: dimmed, 5 m circle · forgotten: black, selection drops · vision 15 m by day, 4 m at night, 15 m in a light · cheat button both ways, adds no memories · a dead nomad sees nothing |
| T19 memory | one entry with name and amount, one log line, no double on a second visit, not shared · amount updates only while watched · gone and seen = forgotten · wiped on death · tab: "(none yet)", 30 lines at most, newest on top |
| With fog on | gather order, night walk to the light, rescue: all work |
| Frame time (median, 1920x1080) | fog 11.79 ms · fog switched off 11.74 ms · reveal-all 11.92 ms (about 85 fps each: the cost is too small to see) |

Red in earlier runs, all traced to the test: the shared harness reveals the map by default since 05:49 · the pond was used as the 5 m target (large, origin at a corner) · other memories' circles overlapped the measuring spot · the Gym has no spot with nothing in sight · the rescue helper had no water.
Right-click can't be faked headless: covered by hover, which uses the same pick function.

Pictures: `1_fog_by_day`, `2a_seen`, `2b_remembered`, `4_reveal_all`. (`3_night_small_vision` is fully black, see below.)

**For your eye (not bugs):**
- At night outside a light the 4 m circle shows nothing: the screen is black there with or without fog. It still decides what can be clicked and remembered. Should the circle be faintly visible?
- By day, the empty space beyond the map edge shows dim navy, not black (left of `1_fog_by_day`).
- From reading the code, not tested: things in the soft 2 m rim of a circle are clickable while looking nearly dark.

## Eye-check (user; QA keeps the list in `Notes/qa.md`)
- Resource portraits: framing of a tall tree, grass, water and rock.
- Time panel and tabs: size and readability.
- Does the camp look lit out to where nomads stand at night (H2)?
