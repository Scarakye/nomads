# HUD and world (lane B)

Status (2026-12-24): MS1 and MS2 built and approved. **MS3 running: see "MS3 progress".** T numbers in "MS2 progress" are MS2's, below it MS1's.
Terms: "nomads" = player units, "resources" = gatherables.

## MS3 progress
**Now:** built (build 8, 2026-12-24 04:04 UTC), own checks green, waiting for QA. Flow test 42/42 on build 8 (2026-12-24, test copy), including the walk to the edge, black screen and arrival. **Files open:** none.

| Target | State (own checks) |
|---|---|
| T8 camera | Gym 13/13 on build 1 (3240 settings, 0 cm past the bounds); journey map corner green on build 8 |
| T6 panel | Built; buttons seen in pictures, the panel itself not tested by script here (the flow test uses Kill's function) |
| T7 memory lines | Green: three aligned columns |
| T22 world map | Green: panel, refusal, packing count, cancel, black screen, arrival |
| T24, T25 | Green: menu, Esc panel, game over, back, clean second journey |

**Next:** QA.

**Review page (drafted 2026-12-24, not delivered):** `Notes/milestones/M3-review.html`, 25 checks. Pictures in `nomads_v1/Saved/MS3Review/` (copies, so test runs don't overwrite them). For the Producer: drop the `T` flag of closed checks ("still being tested"), fill the `BUGS` and `TIME` blocks.

**For the user's review:** on arrival the tribe stands at the bottom edge of the screen (the camera stops at the map edge), so a nomad can be behind the activity log. Seen in `flow_worldmap_arrived` (test copy, `nomads_v1/Saved/QA/ms3-hud/`).
**By hand (no script can):** hold the camera-rotate button and press Esc: the panel stays closed, the cursor is free after letting go.

### QA request (written, not sent: QA is on the art batches)
```
Read .claude/skills/qa/SKILL.md and follow it.
from: MS3 B HUD, camera, flow · thread: mcp:launch:16fbcb465d480750a362ec2e7a9daf7aeeaa092d472f18b851e48f7e928b5003 · request: test
Feature: MS3 lane B (T6 panel, T7, T8, T22 world map screen, T24, T25) · note: Notes/hud-world.md · what changed: menu, game over, Esc panel, world map screen, cheat actions panel, memory columns, slower camera that never shows past the edge
The user asked for: T6 "with a nomad selected, buttons for: kill, collapse, exhausted, tired, bored; eat, drink, call, help, give, take, drop off, rest, walk loaded, walk tired, get up" · T7 "each line reads `Burned area: Count: 3 Closest: 10 m`, as three clear fields" · T8 "all camera movement is 30 %* slower, with a speed slider in the cheats. On a full screen, at every zoom, turn and tilt, the edge of the map never comes into view" · T22 "they open a world map and pick a neighbouring map" · T24 "the game starts in the main menu; 'Start Journey' loads the first map with 6 random nomads. 'Quit' too" · T25 "the last nomad dies: a screen with a short summary of the journey, and a button back to the main menu"
Build: 2026-12-24 04:04 UTC (build 8)
Files: UI/NomadsFlowWidgets.*, UI/NomadsWorldMapWidget.*, UI/NomadsHudWidget.*, UI/NomadsIdButton.*, RTS/NomadsCameraPawn.*, Flow/NomadsMenuGameMode.*, Memory/NomadsMemoryComponent.cpp, SidePanel/NomadsSidePanelSource.h, Config/DefaultEngine.ini
Own scripts: Notes/ms3-hud-tests/ verify_ms3_flow.py, verify_t8_camera.py
```

**Measured (T8):** at tilt 22 the camera is at about 8 m whatever the zoom; at 30 about 19 to 22 m; at 40 about 28 to 33 m; from 55 the full 36 m.
**Wide windows (T8, lane A's bug, fixed in source 2026-12-24, not built or tested yet):** where even the closest zoom would show more ground than the map has, `GetShownPitch` tilts the camera down until it fits (per turn angle). 16:9 is unchanged.

**Built this way (differs from the plan or worth knowing):**
- The journey screens are widgets of their own that read the journey every frame. Lane D's events aren't needed.
- Esc is bound in `ANomadsHUD`, so the player controller is unchanged. In the Editor, Esc stops Play: test through `ToggleEscapeMenu`.
- The camera's location, zoom and tilt are what the player asked for; the spring arm gets what fits the map. Spring arm lag is replaced by the pawn's own easing.
- `SpeedScale` also applies to `Rotate`, `Zoom` and `Pan` called by scripts. Old scripts that set exact angles or arm lengths need `set_speed_scale(1.0)`, and the spring arm's length is now x1.73 (60° lens) of the asked arm.

**Scripts** (`Notes/ms3-hud-tests/`): `run.sh <script> <copy|real> "<why>"` · `make_lvl_menu.py` (real project, ran once) · `verify_t8_camera.py` · `verify_ms3_flow.py` (T24, T25, T22, T7).

**Assumptions (for review):** the game pauses while the Esc panel is open (setting) · zoom: each notch is 30 % smaller, its easing as before · the Gym's edge ground is height 0 (its 4 m pit is checked by picture).

### Where to tune (MS3)
| What | Where |
|---|---|
| Lens, camera speed, follow easing, edge limit on/off | `NomadsCameraPawn`: `FieldOfView`, `SpeedScale`, `FollowSpeed`, `bKeepViewOnMap` |
| Zoom limit, flattest tilt | same: `MaxArmLength` (3600), `MaxPitch` (-22) |
| Game over delay, pause on Esc | `NomadsJourneyWidget`: `GameOverDelaySeconds`, `bPauseWhileEscapeMenu` |
| Cheat slider range, note time | `NomadsHudWidget`: `CameraSpeedRange`, `ActionNoteSeconds` |

## MS3 plan (lane B; written 2026-12-23)
Minutes: "write" = Claude's own work, "Editor" = own scripts in a headless Editor. Not in here: 2 shared builds, QA, waiting for other lanes.
Built on lane D's interface (`Notes/world-maps.md`): it owns the journey, the counting and the map change. This lane makes what the player sees.
| Target | Write | Editor | Approach | Biggest risk |
|---|---|---|---|---|
| T24 menu | 3 | 6 | New `Lvl_Menu` + `ANomadsMenuGameMode` + a widget in the HUD's look (dark, gold title). Start Journey calls lane D's `StartJourney`; Quit | `Lvl_World` isn't ready: until then I test with the Gym and lane D's game mode (6 nomads) |
| T25 game over | 3 | 7 | `OnTribeDied` shows the screen after 3 s*, filled from `GetStats()`; the button calls `ReturnToMenu` | A death or a map change that isn't counted |
| T7 memory lines | 2 | 2 | Three aligned columns: `Burned area:` · `Count: 3` · `Closest: 10 m` | None. "8 left" goes away: the user's format has no field for it |
| T8 camera | 6 | 11 | One speed factor (0.7) for pan, zoom, turn, tilt, height and glide, with a cheat slider. Edge: below | The lens, see below |
| T6 cheat panel | 3 | 4 | Second column "Actions" next to the cheats, built from lane A's list | Lane A's functions come late |
| T22 world map | 6 | 9 | HUD button "World map": 3 x 3 cells, neighbours can be clicked, then "Packing 4/6" and Cancel. Also the black screen during the change, the camera on the arrivals, and no glide to a body on another map | The screen stays black if `OnMapReady` never comes: a time limit with a log line |
**Total: 23 write + 39 Editor = 62 min.**

**Order:** headers with lane D's in build 1 → T8, T7 → `Lvl_Menu` (headless script) → T24, T25 → T6 → T22 → build 2 → QA.

### T24, T25: maps, clean start, numbers
- **Maps:** `Lvl_Gym` (12 nomads, no menu, no game over; stays the map the Editor opens) · `Lvl_Menu` (new, what the .exe starts with: `GameDefaultMap`) · lane D's `Lvl_World` (6 nomads). Our launch scripts name the Gym themselves, so they never see the menu.
- **Clean second journey:** nothing to reset by hand. Opening `Lvl_World` again throws away nomads, resources, clock, weather, fog, memories, HUD, game speed and lane D's journey, which belongs to the level. No code keeps nomad data outside a level today (searched).
- **Test:** kill all 6 → numbers right → menu → Start Journey: 6 other nomads, day 0, 12:00, nothing gathered, one visited map.
- **Numbers, all from `GetStats()`:** days survived (game clock) · maps visited · units gathered per type (counted when they go into the bag) · each nomad's name and cause, written down at its death.

### T8: what is possible
Worked out for today's camera (90° lens, map 128 x 96 m, 16:9, 2 m margin). **Not possible at every tilt:** the upper edge of the screen looks 29° higher than the middle, so any tilt flatter than 29° shows the horizon. No position on the map fixes that.
| Lens | Zoom-out limit at tilt 35 / 45 / 55 (start) / 85 | Flattest tilt (closest zoom) | Corner of the map that stays hidden until the player turns |
|---|---|---|---|
| 90° (today) | 9 / 20 / 28 / 40 m | 35° | 23 x 41 m |
| **60° ★** | 25 / 31 / 36 / 40 m | 22° | 12 x 36 m |
| 50° | 25 / 31 / 37 / 40 m | 20° | 10 x 36 m |

Today's limits: tilt 20 to 85°, zoom 8 to 60 m. Metres are for today's lens; a narrower lens stands further back, so nomads keep their size on screen. **So zooming out to 60 m has to give with every lens. With 60° most of the tilt range survives; with today's lens it doesn't.**
- **How:** every frame, take the 4 screen corners (real window shape) down to the lowest ground, plus the point under the camera. That outline must fit inside the map: too large = the camera comes closer, too near the edge = it slides inwards. All sight lines then end inside the map, whatever stands on it.
- Tilting flatter brings the camera closer by itself; tilting back restores the zoom. The spring arm's lag is replaced by smoothing before the limit, or a fast turn would still flash the edge.
- **Bounds:** lane D's `GetMapBounds()`; without a journey (Gym) the NavMesh volume, 2 m* smaller.
- A click on a name near a corner zooms in until the nomad shows. At the closest zoom about 4 x 11 m of a corner can still stay hidden.
- Not checked: the Gym's pit (4 m deep) touches the map's edge. A picture decides if it needs its own limit there.
- **Test:** 5 zooms x 12 turns x 6 tilts x map corners by numbers, then pictures of the worst cases with the whole map shown.

### Needed from other lanes
- **A (T6):** one enum `ENomadsCheat` with the 16 actions + `bool ANomadsUnit::DoCheat(ENomadsCheat)`, false = not possible now (the button says so). Kill goes through `Die`, with the cause "Killed (cheat)".
- **D, on top of its interface:** the day of each death in `FNomadsJourneyStats` · why travel is refused, as text · for T8: `GetMapBounds()` covers all the ground, with the lowest ground at the edge as its lowest height, and the invisible walls stand 4 m* inside it, so no nomad ends up in a corner the camera can't show.
- **Build Manager (T27):** `Make-Build.ps1` cooks only the Gym; it must also cook `Lvl_Menu` and `Lvl_World`.
- **C (T9) touches these of mine:** `Moonlight` (on at the start), `MoonStrength` 0.15, `MoonTint`, `MoonPitch` -50, `NightEV100` 1, the EV100 clock keys (leave alone, the whole game is tuned on them), cheat button "Moonlight". Not mine but the same picture: `RememberedBrightness`, `RememberedGrey`, `EdgeSoftness`, `M_FogOfWar`. Its blue border beyond the map is never seen after T8.

### Headers, all in build 1
- **New:** `NomadsMenuGameMode` (new folder Flow), and in UI: `NomadsFlowWidgets` (menu, game over, black screen), `NomadsWorldMapWidget`, `NomadsIdButton` (a button that knows its number: cheats, map cells).
- **Changed:** `RTS/NomadsCameraPawn.h`, `UI/NomadsHudWidget.h`, `SidePanel/NomadsSidePanelSource.h` (optional columns).
- **Shared:** `Memory/NomadsMemoryComponent.cpp` (T7; lane D adds functions to it) · `Config/DefaultEngine.ini` (start map). I change nothing in `RTS/NomadsGameMode.*`, `RTS/NomadsUnit.*` or `Environment/NomadsTimeWeather.*`.

### Questions and assumptions
- **Q1 Lens:** ★ 60°: more zoom and tilt left, less of the map hidden; the picture looks a little flatter. Or keep 90°. It is one setting, so pictures of both can come first.
- **Q2 Esc during a journey:** ★ a small panel: Continue, Main menu, Quit (+4 min). Without it, only Alt+F4 or the tribe's death ends a journey.
- Assumed: food eaten straight from a plant isn't "gathered". What an unvisited map shows, and where the tribe starts: lane D's questions.

## MS2 progress
- **T5 list:** QA passed 10/10 on build 1. Test: `Notes/ms2-world-hud-tests/verify_ms2_t5_list.py`.
- **T1, T7, T9 (name), T10, T14, T18: built (build 3, 2026-12-23 19:46 UTC), own checks passed,** `verify_ms2_hud.py` 25/25. **T1 passed QA and is committed,** with the outline fix.
  - **T7:** the fires' light makes at most 0.8 % of the picture very bright (closest camera, 04:00), 0.2 % at 25 m, 0.05 % at 60 m. Before: 5 to 6 % at 25 m, counted with everything
    pale in view. Midnight looks as in build 2.
  - **T14:** on = the ground in a nomad's circle shows at about 22 of 255; off = 0.
  - **T7:** passed QA.
  - Pictures: `nomads_v1/Saved/QA/ms2-world-hud/review/` (`t7_dawn_before_after.png`, `t14_moonlight_off_on.png`, `outline_midday.png`, `outline_0600.png`, `outline_night.png`).
- **For the user's review:** hover over trees and pan across them: is the flash gone, and is the outline bright enough? · 06:00: the ground is about 15 % brighter on one side of the screen, does it bother you? · at 06:00 the nomads' dark outline looks white (was so before) · tearing and dark bands while panning · is panning sharp enough · 04:00 is pale by daylight alone: fine? · moonlight on or off, and how strong.
- **MS1 tests adapted:** campfire brightness by day (`verify_lane_b.py`, `verify_weather_panel.py`), portrait name "Tree"/"Grass" (`verify_lane_b.py`).
- **Open point, waiting for the user's review: the nomads' dark outline looks white at 06:00.** Suspected cause, not proven: `M_OutlineBand` has the same fault as
  the outline under the cursor had (exposure applied twice). The same tick would fix it, but it would also change the brightness of the whole game, so exposure and light would need tuning again.
- **Files open:** none.
- **Measuring tools** (`Notes/ms2-world-hud-tests/`): `run.sh <script> <result> "<why>"` runs a script in the headless Editor and takes and frees
  `editor.lock`. With `420 game` at the end it runs the game itself (`-game`, real 1920x1080, refuses to start next to another Unreal): only for GPU
  times. `analyse.sh <folder>` reads the pictures.
  - **Never end a game process from a script inside it** (`os._exit`, a timer thread): on 2026-12-23 that left two processes stuck until a restart, 3 GB each. All
    four runs that only called `quit_game` closed cleanly. The watchdog sits in `run_game.ps1`.

### Exposure (T1 + T7): decided 2026-12-23, for T8 too
**The exposure is held at all times. It follows the clock and the weather, never the picture.** So how dark the fog is, or where it is drawn, can't change
the brightness any more. A material drawn before the tonemapper gets these values. The engine already multiplies its
result by `View.PreExposure`: do that yourself only with "Disable Pre Exposure Scale" ticked. `M_OutlineBand` does it twice (see the flash below).
| Hour, clear | 0 | 5.5 | 8 | 12 | 16 | 18.5 | 20 |
|---|---|---|---|---|---|---|---|
| EV100 by day | -3 | -1.5 | 0 | 0.35 | 0 | -1.65 | -5 |

Added per weather: Rain -0.4 · Snow +0.15 · Storm -0.8 · Sand -0.05. In the dark it blends to `NightEV100` (1), so the values at 0 and 20 only shape the
blend. They are what the automatic exposure settled on, so the picture keeps its brightness. Live value: `GetHeldEV100()`.

### Causes found (T1, T7)
| Symptom | Cause | Fix |
|---|---|---|
| Screen gets darker and lighter while panning | automatic exposure by day (the user's test: `r.EyeAdaptationQuality 0` stops it) | exposure held |
| **The whole picture flashes when an object under the cursor gets its outline** (hovering, or panning and gliding over trees) | `M_ResourceHighlight` multiplies the picture by the exposure twice: x0.8 at midday, x2.5 at 06:00, x0.5 at night. proven | "Disable Pre Exposure Scale" ticked on the material |
| Tearing, dark bands | no VSync | `r.VSync=1`, `r.VSyncEditor=1` |
| Blur while panning | not proven: frames too slow for 60 Hz in the Editor (17.8 ms), so some are shown twice | fewer ms (below). The user judges it |
| Fires white at dawn | at 04:00 the exposure was open to EV -1.7 against 1 at night: 6.5 times too bright. And fire light adds to ground that daylight already makes bright | fires dim by as much as the exposure opens, and look a quarter as bright by day (`GetCampfireExposureScale`) |

### Steady picture (T1; builds 2 and 3, 4 runs, 3 of them QA's)
Brightness of the same sunlit ground after an instant 45 m camera jump out of the dark:
| | Exposure held | Hold switched off (automatic) |
|---|---|---|
| 06:00 | 1.5 to 2.3 % | 5.8 to 11.4 % |
| Midday | 3.7 to 6.0 % | 15 to 22 % |
| Midnight, moonlight (whole picture) | 0.1 to 0.2 of 255 steps | - |

- **Held: only the first picture differs** (2 to 8 of 255 steps). From the second one, about 0.25 s later, the ground is steady within 1 step. The exposure value itself doesn't move. What
  causes the rest isn't proven; bounced light catching up is likely.
- **The whole picture's average is the wrong measure:** the spring arm's camera lag lets the view glide out the last metres, so the first two pictures show another piece of
  the map. That made 06:00 look worse (up to 3.9 %) and midday better (0.8 to 2.0 %) than they are. `analyse_exposure.py` now follows the ground's colour; its limits are unchanged.
- **Can a player meet it?** Not this jump: a click on a name glides for 0.5 s (`FocusDuration`, `DeadFocusSeconds`) and panning is slower still. Measured below.
- **Panning and a name click, frame by frame** (`measure_motion.py`, 2026-12-23 21:12 UTC, build 3 with the outline fix, about 3.5 min, no errors). Limit 2 % on the same sunlit
  ground, (1) from frame to frame, (2) moving against a still picture from the same camera spot, (3) outline on against off with a still camera (Producer's decision).
  | Exposure held | Frame to frame | Against still | | Before the fix |
  |---|---|---|---|---|
  | Pan, midday | 0.07 % | 0.62 % | pass | 0.07 / 0.86 % |
  | Pan, 06:00 | 0.26 % | 1.04 % | under the limit, but **invalid** | 0.27 / 1.15 % |
  | Name click, midday | 0.53 % | 1.08 % | pass | **13 / 7.7 %** |
  | Name click, 06:00 | 0.57 % | 0.83 % | pass | **39 / 23 %** |
  | Hovering, midday / 06:00 | - | 0.04 / 0.06 % | pass | **7.6 / 29 %** |
  - **Why the 06:00 pan is invalid:** automatic exposure must break the limit in the same case, and here it doesn't (0.31 % and 1.74 %), also with 5 s instead of 1.5 s to settle.
    The Producer counts this case as "no proof", so `measure_motion.py` ends in RED on that line alone. In the other three it does (4.6 %, 5.0 %, 8.5 %).
  - **View angle, for the user's eye:** over a whole pan the same ground changes 2 % at midday and 15 % at 06:00, because it is brighter on one side of the screen even at rest
    (06:00: 8 % per half screen). Switching off shine, reflections, bounced light, sky light, bloom, local exposure or the vignette one at a time doesn't remove it.
- **The flash of the outline, proven and fixed** (`probe_hover.py`): with the engine's pre-exposure held at 1 it was gone (0.2 %), and with the fix too (0.1 %). The fix is the tick "Disable
  Pre Exposure Scale" on `M_ResourceHighlight` (this session owns it and `NomadsEnv/setup_highlight.py`, function `patch_exposure`). A freshly started Editor still has the tick.
  - The outline's own brightness, of 255: midday 184 to 194, 06:00 242 to 228, night 52 to 80. Close to before, so the ink setting is unchanged. Pictures: `review/outline_*.png`.
  - Night isn't measured on the ground (too dark for the test).
- **Leave the nomads' outline (`M_OutlineBand`) alone for now:** same fault, but it is always on, so its factor is part of the brightness everything was tuned with. It probably also
  explains why the nomads' dark outline looks white at 06:00.

### GPU time (the game without the Editor, 1920x1080, ms: middle / slowest 5 %)
| Camera | | Day | Night | Rain | Night, rain |
|---|---|---|---|---|---|
| 25 m | build 1, before | 12.5 / 14.1 | 8.1 / 9.5 | 12.6 / 14.1 | 8.2 / 9.5 |
| 25 m | **build 2, after** | 10.5 / 12.0 | 7.2 / 8.7 | 10.5 / 12.0 | 7.2 / 8.7 |
| 60 m | build 1, before | 11.6 / 13.0 | 8.2 / 9.5 | 11.7 / 13.1 | 8.3 / 9.7 |
| 60 m | **build 2, after** | 9.8 / 11.4 | 7.3 / 8.7 | 10.1 / 11.6 | 7.4 / 8.8 |

Target: 14 ms. Measured in the game, not in the Editor.
The user saw 17.8 ms in their Editor window. Why the Editor adds about 5 ms isn't known.
**Quality lowered** (`Config/DefaultScalability.ini`, day, 25 m, each measured alone): kept picture 1x instead of 2x the screen size, 12.7 to 11.2 ms, slightly less
fine detail · bounced light at the engine's High level instead of Epic, 12.7 to 11.1 ms, softer bounced light. Both together: about 2 ms less (table).
Tried, no gain: shadows, reflections, post-processing and effects at High. Slower: Lumen in software, 85 % screen percentage.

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
- **Resource in the Character Panel:** with a resource or work site selected (and no nomad): live picture, name ("Tree"), "Resource: Wood",
  "Amount: N", "Gathering Wood: 1 % per minute". Work site: "Point of interest", "Working here: ... % per minute". Selecting a nomad brings the
  nomad back. Stockpile and campfire show nothing.
  - `ANomadsPortraitStudio::ShowResource(Actor)` copies the visible static meshes, fits them to the picture when first shown (so
    shrinking stays visible).
- **Dead nomads** (`ANomadsUnit::IsDead()`): stay in the list as "<name> · Dead", greyed, below the living; a click glides the camera to the body
  and keeps the selection. Left out of the panels and the overhead bars.
- **Above a nomad** (T18): name, task and bars show only when it is selected, the nearest one within 30 px of the cursor, or in urgent need
  (thirst or hunger from 80 %). Cheat "All bars" (`AllBarsButton`) shows them on every living nomad.
- **Names of things** (T9, T10): `UNomadsMemoryComponent::GetPointName(Actor)` = what the player calls it: "Tree", "Rock", "Grass", "Water", "Stockpile"...
  Used by the portrait name, the Memories tab and the "Remembers Tree" log line. The line below the portrait keeps the type: "Resource: Wood".
- **Memories tab** (T10): one line per name: "Tree · 6 seen · nearest 23 m · 8 left".
- **Moonlight** (T14): cheat button "Moonlight" (`MoonlightButton`). It doesn't count as daylight: nomads still find it dark.

- **Compact time panel (T10):** `Notes/timescale-cheat.md`.
- **Info panel tabs (T11):** name, then Memories · Knowledge · Personality · Genetics (buttons `InfoTabMemories` ...). The open tab stays
  when another nomad is selected. **Hook for Memories (T19):** an `INomadsSidePanelSource` component whose title is exactly "Memories"
  fills that tab; no HUD change needed. Personality says "Nothing here yet".

- **Campfire flicker (part of T14; Codex makes the flames):** the lights this class made for campfires vary 92-108 % around Campfire
  Intensity x `GetCampfireExposureScale()` (1 at night, less by day), on real time, each fire at its own offset. Off with Reduced effects. Radius, `IsLit` and `FindNearestLight` are unchanged.
  A light authored on a campfire actor is not touched.

- **Fog of war hooks (discovery-1, `Notes/discovery-memory.md`):** cheat button "Show whole map" (`RevealMapButton`). The memory
  component's section is titled "Memories", so it lists in the Memories tab only; with no memories the tab says "(none yet)". The panel's
  line cap (Max Info Lines, 30) cuts long memory lists with "+N more lines".

- **Campfire light size (T14):** each fire's size = width of its `SM_Campfire_*` mesh / the Medium mesh's
  (particles don't count; no such mesh = 1). Radius = Campfire Radius x size (Small ~585, Medium 950, Large ~1390), brightness =
  Campfire Intensity x size squared x `GetCampfireExposureScale()`. `IsLit` / `FindNearestLight` use each fire's own radius. The panel sliders ("Medium radius",
  "Medium intensity") set Medium and scale the rest. The light's height also comes from the campfire mesh, so particles can't lift it.
  Authored lights are untouched.
  - **Test numbers that now hold only for Medium fires:** radius 950, lit radius 665, intensity 1250 at night (and 1500/2500 after the
    panel check in `Notes/weather-panel-tests/verify_weather_panel.py`). Small: 585 / 409 lit; Large: 1390 / 973 lit.

## Where to tune
| What | Where | Default |
|---|---|---|
| Day length (s) | `NomadsTimeWeather` > Clock > Day Seconds (live: weather panel) | 1200 |
| How dim counts as dark (0..1, higher = longer night) | same actor > Light > Dark Daylight | 0.5 |
| Lit share of a light's reach | same actor > Light > Lit Radius Scale | 0.7 (665 cm for a Medium campfire) |
| Medium campfire light radius / brightness | same actor > Campfire > Campfire Radius / Campfire Intensity | 950 cm / 1250 lumens |
| Exposure per hour / per weather / at night | same actor > Clock > Clock Keys (EV100) / Weather > Weather EV100 / Clock > Night EV100 | table in "Exposure" |
| Moonlight on, strength, colour, angle | same actor > Clock > Moonlight, Moon Strength, Moon Tint, Moon Pitch | on, 0.15, blue, -50 |
| Fires by day, share of the night (on screen) | same actor > Campfire > Campfire Day Share | 0.25 |
| Bars above all nomads; hover distance | `WBP_NomadsHud` > HUD\|Overhead > All Overhead Bars, Overhead Hover Radius | off, 30 px |
| Campfire flicker strength (0 = steady) | same actor > Campfire > Campfire Flicker | 1 |
| Glide to a body clicked in the list (s) | `WBP_NomadsHud` > HUD > Dead Focus Seconds | 0.5 |
| Size of a resource in its portrait | `WBP_NomadsHud` > HUD\|Portrait > Resource Fill | 0.85 |
The time/weather actor is spawned at play start, so its values persist only through `Config/DefaultGame.ini`
(`[/Script/nomads_v1.NomadsTimeWeather]`) or the C++ default.

## MS2 assumptions
| What | Why | Where to change it |
|---|---|---|
| T5: clicking a dead nomad keeps the current selection | a body can't be selected | `HandleRowClicked` in `UI/NomadsHudWidget.cpp` |
| T1: every hour keeps about the brightness the automatic exposure gave it | "don't change the art style" | EV100 values above, in the constructor of `NomadsTimeWeather.cpp` |
| T7: by day the fires look a quarter as bright as at night | at a quarter the ground looks nearly as without fires, and they still glow; the night is unchanged | `NomadsTimeWeather` > Campfire > Campfire Day Share (0.25) |
| T1: two render settings lowered, VSync always on | 60 Hz needs every frame under 16.7 ms | `Config/DefaultScalability.ini`, `Config/DefaultEngine.ini` |
| T14, changed by MS3 T9: moonlight is on at the start; it is a dim blue sun, 15 % of noon, falling at 50 degrees (chosen from pictures at 20, 30, 40 and 60 %) | the user compares both | `NomadsTimeWeather` > Clock > Moonlight, Moon Strength, Moon Tint |
| T9, T10: Wood is called "Tree", Plants "Grass"; Rock and Water keep their name | each type has one kind of object so far | `GetPointName` in `Memory/NomadsMemoryComponent.cpp` |
| T10: "left" is the nearest one's amount; lines sorted by name; white = the nearest is in view | lines sorted by distance would swap places while walking | `GetSidePanelLines`, same file |
| T18: name and task above the nomad hide together with the bars | they are one widget, and the goal is a clean screen | `UpdateOverheadPositions` in `UI/NomadsHudWidget.cpp`; cheat "All bars" |
| T18: urgent = thirst or hunger from 80 % | the level at which a nomad interrupts its work | `UrgentThreshold` on the survival component |
| T5: the row says "<name> · Dead"; living rows still show only the name | the list has no task column | `RefreshName` in `UI/NomadsListRowWidget.cpp`; grey: Look > Dead Text Color |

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
