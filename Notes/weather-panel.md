# Time & weather cheat panel

Status: **built and committed (MS1 T1), QA 39/39 on MS1 (2026-12-23), no open bugs; approved by the user 2026-12-23.**
How the light, weather and exposure themselves work: `Notes/hud-world.md` and `Notes/art-global-time-weather-plan.md`.
Terms: "nomads" = player units.

User request (verbatim): "Add a cheat button that toggles a panel to test time and weather effects, the panel should contain all
settings to instantly apply the selected option in runtime."

## What exists
- Cheats menu button **Time & weather panel: OFF/ON** (`WeatherPanelToggleButton`). Panel starts closed. F12 hides it with the other cheats.
- Panel (top of the screen, right of the cheats menu; scrolls if taller than 700 px). Each control applies the moment it changes:
  - **Now:** line with the live hour + active weather.
  - **Time:** Hour slider (follows the running clock), Dawn / Noon / Dusk / Midnight buttons, Hold clock toggle, Day length, Clock rate, Night brightness (`NightEV100`: a higher number is a darker night).
  - **Weather:** Clear / Rain / Snow / Storm / Sand buttons (active one green), Intensity, Wind strength, Wind direction, Reduced effects toggle, Start sand funnel, Dry time, Melt time.
  - **Campfire:** Medium radius, Medium intensity (other fire sizes scale from them: `Notes/hud-world.md`). Marked sites have no light, and an out fire stays out until fuel is delivered.
  - **Reset to level start**.
- Not in this panel: **Moonlight ON/OFF** is its own button in the cheats menu (on at the start since MS3), and Reset leaves it as it is.
- No time/weather actor in the level: panel shows "No time/weather in this level"; every handler is a safe no-op.
- Left out on purpose (start-only): StartHour, StartWeather, StartWeatherIntensity, WeatherSeed, DefaultBlendSeconds, ClockKeys.

## Code
| File | What |
|---|---|
| `UI/NomadsHudWidget.h/.cpp` | `FNomadsPanelRange` struct; props under `HUD|Weather Panel`; `BuildWeatherPanel`, `SetWeatherPanelOpen`, `RefreshWeatherPanel` (every 0.1 s), `GetTimeWeather`, `Read/WriteWeatherValue`, one handler per control (`HandleWP...`). Hooked into `BuildDefaultLayout`, `BuildCheatPanel`, `ApplyCheatsVisible`, `NativeTick`. |
| `Environment/NomadsTimeWeather.h/.cpp` | `SetWeatherInstant`, `GetWeatherTarget/Intensity`, `ApplyCampfireSettings`, `ResetToStartSettings` (+ private start snapshot taken at the end of BeginPlay). |

### Runtime check, setting by setting
| Setting | Read at runtime already? | Hook added |
|---|---|---|
| Hour, hold, day length, clock rate | Yes (Tick) | none. Day length starts at 1200 s (`DaySeconds`, 20 minutes; `Notes/hud-world.md`) |
| Night brightness (NightEV100) | Yes (every UpdateEnvironment). Only shows at night: by day the exposure follows the clock and the weather | none |
| Weather choice / intensity | Weights yes, but wetness + snow ease in slowly (4 s / 12 s) | `SetWeatherInstant`: blend 0 AND wetness / settled snow jump to their targets (same formulas as Tick). Normal `SetWeather` unchanged |
| Wind | Yes (Tick: rain, snow, dust, and the particle campfire through `MPC_FireTrial`) | none |
| Reduced effects | Yes (every FX update) | none |
| Dry / Melt time | Yes (Tick) | none |
| Sand funnel | Only draws in sand weather | button switches to full sand first if needed |
| Campfire radius / intensity | **No**: only read when a light was created | `ApplyCampfireSettings` pushes them onto existing lights, scaled by each fire's size. By day the fires look dimmer than the set intensity (`GetCampfireExposureScale`, `CampfireDayShare`) |

## Where to tune
`WBP_NomadsHud` -> Class Defaults -> **HUD|Weather Panel** (applies at next PIE start).
| What | Field | Default |
|---|---|---|
| Panel position (X gap right of cheats menu, Y extra below top margin, px) | Weather Panel Offset | (390, 0) |
| Panel width / max height before scrolling | Weather Panel Width / Max Height | 440 / 700 |
| Open at game start | Weather Panel Starts Open | false |
| Quick time buttons (hour) | Dawn / Noon / Dusk / Midnight Hour | 6 / 12 / 18 / 0 |
| Slider min / max / step | **Ranges**: Hour, Day Length, Clock Rate, Night Brightness, Weather Intensity, Wind Strength, Wind Direction, Dry Time, Melt Time, Campfire Radius, Campfire Intensity | see header |
Code-only: label width 130 px, value width 64 px (`BuildWeatherPanel`).

## Assumptions / decisions (to review)
- A1 Slider ranges are placeholders (night EV -2..8, wind 0..800, campfire radius 0..3000, intensity 0..10000). Actor values outside a range still work; the slider just shows its end.
- A2 Quick time buttons and the Hour slider do NOT hold the clock; press Hold clock to freeze. (Dragging Hour while the clock runs: the clock keeps moving.)
- A3 Clicking a weather button keeps the current intensity (full if it was dragged to 0). Reset restores the start intensity.
- A4 "Start sand funnel" switches to full sand if another weather is active (it only draws in sand). Spawns at the shown nomad, else under the camera pawn.
- A5 Campfire sliders affect the weather actor's lights, including the lights registered when a campsite fire is finished; a campfire with its own authored light is not touched. The weather actor also flickers and dims the lights it created (`Notes/hud-world.md`).
- A6 Reset = values at the end of BeginPlay (Hour = StartHour, start weather, config values), including the campfire sliders.
- A7 A slider under the mouse is not moved by the live refresh (so the clock cannot fight the player's drag).
- A8 Closing the panel leaves every setting in place (nothing is reset on close).
- A9 Panel layout at 1080p (estimated, not seen): top y 16..~660, x ~584..1024. Time-scale panel and log are at the bottom (log top ~y 750); since MS3 there are two cheat columns. Not eye-checked.

## Eye-check list (user, after the build)
1. Open the panel: no overlap with cheat column, Nomads list, log, time-scale panel, right-hand panels (all open, 1080p). F12 hides it.
2. Snow / Rain / Storm: full ground effect at once; Clear removes it at once. Normal blends elsewhere unchanged.
3. Night brightness slider visibly changes how dark the night is (set hour to Midnight).
4. Wind direction visibly turns the rain/snow slant; Reduced effects thins the particles.
5. Sand + Start sand funnel: funnel appears at the nomad.
6. Campfire sliders change the glow of a campfire (if none changes, A5 applies).
7. Reset puts everything back; closing/reopening keeps the chosen values.

## Test (headless Editor, `-RenderOffscreen`, Lvl_Gym)
Script `Notes/weather-panel-tests/verify_weather_panel.py` (its campfire check was adapted in MS2, because fires are dimmer by day); command in `Notes/unreal-mcp-lessons.md` "Headless Editor tests". Receipt: `nomads_v1/Saved/WeatherPanelTest/result.json`.
- **Covers:** 29 named widgets exist; starts closed; opens; hour slider follows the running clock; Hold clock; hour slider; Dawn/Noon/Dusk/Midnight; day length; clock rate; night brightness; snow/rain/storm ground jumps at once (snow 1.0, wet 0.8 / 1.0); Clear dries both to 0 at once; active weather button green; intensity slider; wind strength + direction (0 deg/90 deg -> wind (0, 400)); reduced effects; funnel switches to sand; dry/melt time; campfire radius + intensity reach the existing campfire lights; closing keeps settings; Reset restores every value + the weather; missing actor shows "No time/weather in this level", content hidden, clicks are safe no-ops.
- **Keep the guard flag `bSyncingWeatherSliders`:** `USlider::SetValue` fires the slider's change event. Without the flag, the live refresh moving the Intensity slider re-applies the weather at once and cuts a normal 8 s blend short.
- **NOT checked:** F12 (key handler `OnCheatsKey` is not callable from Python; code reads correct: `ApplyCheatsVisible` hides the panel); sand funnel visual (only that the weather switches); panel overlap at 1080p (offscreen viewport was 1093x624 and widget geometry was empty; HighResShot has no UI); all visuals (eye-check list above).
- Headless notes: `-nullrhi` does not tick the HUD, so use `-RenderOffscreen`.

