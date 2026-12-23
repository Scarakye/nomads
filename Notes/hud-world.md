# HUD and world (session hud-world-1, MS1 lane B)

Status (2026-12-23): **all built (build 4, 00:40 UTC). QA: 152/152 green, no bugs. Still testing: dead nomads leaving the HUD.**
Terms: "nomads" = player units, "resources" = gatherables.

## Progress
- **Done:** T2, light question, T9, T10, T11, T14 light (flicker + size), "Show whole map" button. Tests: `Notes/ms1-lane-b-tests/verify_lane_b.py`.
- **Next:** QA report on dead nomads → fix (max 2 rounds). Later: T18 HUD side if asked.
- **Files open:** `UI/NomadsHudWidget.h/.cpp` (for QA fixes).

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

## Eye-check (user; QA keeps the list in `Notes/qa.md`)
- Resource portraits: framing of a tall tree, grass, water and rock.
- Time panel and tabs: size and readability.
- Does the camp look lit out to where nomads stand at night (H2)?
