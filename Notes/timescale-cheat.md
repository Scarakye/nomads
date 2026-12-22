# Time scale cheat (session timescale-cheat-1)

Started 2026-12-21 (batch mode, Opus). Status: **BUILT (batch-2b) and PIE script-tested 24/24 PASS (2026-12-22); user eye-check pending.**
Revised the same day to ONE speed spin bar (user: "One spin bar makes more sense"; the first draft had separate Speed up /
Speed down toggles + bars, never built). Checked by reading only (no compile yet): braces balance, every new function
declared once + defined once, no leftovers of the first draft, SpinBox calls exist in 5.9, names checked against UMG
base-class members (UE 5 treats shadowing as an error). Then PIE script checks per "Verification plan".
Terms: "nomads" = player units.

## REVISION batch 3 (2026-12-22, hud-morph-2; built + 29/29 PIE checks): spin bar -> arrows bar
User (playtest): "Behaviour works but UI/UX could be improved. Let's use a bar with left/right arrows with the default setting at 1x" and steps 0.25x, 0.5x, (1x), 1.5x, 2x, 4x, 8x, 16x.
- Row 1 of the panel is now `Speed scale  [<] [0.25x][0.5x][1x][1.5x][2x][4x][8x][16x] [>]`: arrows move one step, the current cell is green, an arrow greys out at its end. Default step 1x on every open. The text below ("Design", "Files", "Decisions") describes the OLD spin bar where it mentions it; everything about pause, 0.0001 dilation, real-time camera, session clock, panel OFF reset is unchanged and still true.
- Code: `UI/NomadsHudWidget.*`: `BuildTimePanel` (bar), `SetSpeedIndex`, `StyleSpeedBar`, `NearestSpeedIndex`, `HandleSpeedDown/Up`. `SpeedValue` still holds the speed (kept while paused; arrows while paused only set the speed used after Pause OFF).
- Removed properties (were at defaults, never edited): Time Scale Min / Max / Step / Slider Exponent, Time Spin Width. New: **Time Scale Steps** (list), **Time Bar Cell Width**. Kept: Time Scale Default, Time Panel Offset, Time Panel Starts Open.
- Named widgets for scripts: `TimeScalePanel`, `SpeedBar`, `SpeedDownButton`, `SpeedUpButton`, `SpeedCell0..7`, `PauseButton`, `SessionTimeText`, `TimePanelToggleButton` (`SpeedSpin` is gone).
- A8 (no "x" suffix) no longer applies: cells read `0.25x ... 16x`. Typing a speed is no longer possible (steps only); add steps to the list instead.
- Test: `Notes/timescale-tests/verify_timescale.py` ported (clicks the arrows; top step 16x replaces 20x). **Run 2026-12-22 after the build: 29/29 PASS** (details `Notes/hud-features.md` Batch 3 results).

### Where to tune (current)
`WBP_NomadsHud` -> Class Defaults -> **HUD|Time Scale**. Applies at the next PIE start.
| What | Field | Default |
|---|---|---|
| Speeds on the bar, left to right (x normal) | Time Scale Steps | 0.25, 0.5, 1, 1.5, 2, 4, 8, 16 |
| Step used each time the panel opens (nearest step) | Time Scale Default | 1 |
| Width of each speed cell (px) | Time Bar Cell Width | 52 |
| Panel position: X = gap right of the activity log, Y = height above the bottom margin (px) | Time Panel Offset | (16, 0) |
| Panel open at game start | Time Panel Starts Open | false |
Code-only: pause value 0.0001 (`PausedTimeScale`), cell colours (`StyleSpeedBar`). Engine cap 20x (World Settings -> Max Global Time Dilation); steps above it are dropped.

## User request (verbatim)
"Add the test speed up, speed down and pause as a cheat in runtime. There should be spin bars to set speed scale, and the
current session time should be displayed. Place the panel next to the activity log (above or to the right, where there's
space). In the regular cheats menu, there should be a toggle button to activate the time scale cheat panel."
Decision on the layout (user, via Producer): "One spin bar makes more sense".

## Design
**Panel** (bottom of the screen, right of the activity log; hidden until turned on):
```
 Time scale
 Speed scale [====1.00        ]   <- spin bar: drag right = faster, left = slower; or click it and type a value + Enter
 [        Pause: OFF          ]
 Session time: 3:05
```
- **Speed scale** spin bar = the live game speed (x normal, 0.05 .. 20, starts at 1). The fill shows where the speed sits in
  the range. Dragging changes the speed immediately. Speed up / speed down = moving the bar; no separate buttons.
- **Pause** = toggle in the cheat style (`Pause: ON/OFF`, green ON / red OFF). ON freezes the game; OFF resumes the bar's
  speed. Dragging the bar while paused only sets the speed used after Pause OFF.
- **Session time** = game time since play started, `m:ss` (`h:mm:ss` from one hour). Same clock as the activity log
  timestamps: runs faster above 1x, slower below, stops while paused.
- **Cheats menu** gets one more toggle, `Time scale panel: OFF` (default OFF). ON shows the panel at the default speed (1).
  OFF hides it AND returns the game to normal speed (Pause OFF too).
- Collapsing the whole "Cheats" menu does not touch the time panel (it has its own toggle).

**How speed works (engine facts, checked in UE 5.9 source):**
- Speed = the world's global time dilation (`AWorldSettings::SetTimeDilation`), the same thing as the console command
  `slomo` and what the look-dev / material-test scripts use. The engine clamps it to 0.0001 .. 20 (World Settings → Min/Max
  Global Time Dilation, `BaseGame.ini`). The bar's range is capped to those limits when the panel is built.
- **Pause = time dilation 0.0001 (the engine minimum), not a real game pause.** A real pause stops the camera manager
  (`LevelTick.cpp`: no `UpdateCameraManager` while paused → camera grading freezes, `Notes/look-dev.md`), most player input
  and every component tick (the live portrait capture would freeze). At 0.0001 the world still ticks but ~0.36 s of game time
  passes per real hour: nomads, needs, AI, animation, timers and particles are effectively still.
- **The player's camera and controls stay at real speed.** Camera pan runs in the RTS controller's `PlayerTick`, zoom/glide in
  the camera pawn's `Tick`; both use their own tick time. While the panel is ON the HUD sets `CustomTimeDilation = 1 / world
  dilation` on the player controller and its pawn (engine: an actor's tick and its components' ticks are multiplied by it,
  `Actor.cpp` / `Actor.h`). So panning/zooming feels the same at 20x and while paused. Back to 1 when the panel turns OFF.
- **UI keeps working at any speed:** UMG widgets tick on Slate's real clock (`FPlatformTime::Seconds`), not game time, so the
  HUD refresh (0.1 s), buttons, the spin bar and the overhead bars are unaffected. The portrait capture is a component tick,
  which still runs every frame at 0.0001 (only its delta is tiny); its copy holds a standing pose anyway. The outline band is
  a post-process (no game time); look-dev already captured it under 0.0001.
- **Spin bar feel:** UMG `SpinBox` with a slider range draws a fill bar and drags along it (`SSpinBox.cpp`). A linear 0.05–20
  bar would put 1x at 5% of its width, so `Slider Exponent` 3 spreads it: 1x ≈ 14% of the bar, 4x ≈ 48%, 8x ≈ 78%. Drag
  snaps to the step (0.05); typed values are kept as typed. Mouse wheel works once the bar has keyboard focus.

## Files (one header batch → one full build)
| File | Change |
|---|---|
| `UI/NomadsHudWidget.h` | Tunables in `HUD\|Time Scale`; time panel members/state; `BuildTimePanel`, `SetTimePanelOpen`, `ApplyTimeScale`, `KeepPlayerRealTime`, `RefreshTimePanel`; UFUNCTIONs `HandleTimePanelToggle`, `HandlePauseToggle`, `HandleSpeedChanged`. **Header change** |
| `UI/NomadsHudWidget.cpp` | The functions above; cheats-menu toggle in `BuildCheatPanel`; `RefreshTimePanel()` in the refresh tick; reset in `NativeDestruct`; start-open flags set before the layout is built |
No new assets, no `Build.cs` change (UMG already in), no change to `NomadsUnit.*`, `AI/`, `ST_Nomad`, camera pawn or controller files.

## Where to tune
`WBP_NomadsHud` (Content Browser → Nomads/UI) → Class Defaults → **HUD|Time Scale**. Applies at the next PIE start.
| What | Field | Default |
|---|---|---|
| Speed the bar starts at each time the panel opens (x normal) | Time Scale Default | 1 |
| Lowest / highest speed on the bar | Time Scale Min / Time Scale Max | 0.05 / 20 |
| Drag snap step | Time Scale Step | 0.05 |
| Bar shape (1 = even; higher = more room for slow speeds) | Time Scale Slider Exponent | 3 |
| Panel position: X = gap right of the activity log, Y = height above the bottom margin (px) | Time Panel Offset | (16, 0) |
| Spin bar width (px; wider = finer dragging) | Time Spin Width | 150 |
| Panel open at game start | Time Panel Starts Open | false |
Code-only: pause value 0.0001 (`PausedTimeScale` in `NomadsHudWidget.cpp`, the engine floor). Engine cap: above 20 needs
World Settings → Max Global Time Dilation raised (level setting; not done).

## Decisions / assumptions (for the user to review)
- A1 RESOLVED by the user: one speed spin bar. The old Speed up / Speed down toggles are removed (simplest: the bar itself
  goes up and down).
- A2 Pause is its own toggle; OFF resumes the bar's speed. Dragging while paused sets the speed for after the pause.
- A3 Session time counts **scaled game time** (matches the activity log); real time is not shown.
- A4 Clock format follows the log (`3:05`, not `03:05`); `1:02:03` from one hour.
- A5 Panel OFF = normal speed (also when the HUD is destroyed, so the game is never left paused or fast). Each opening starts
  at `Time Scale Default` (1), so opening never jumps to an old speed.
- A6 Camera/controls kept real-time only while the panel is ON. With the panel OFF the HUD never touches time dilation, so
  test scripts that freeze the world (look-dev `FROZEN`) behave as before.
- A7 While the panel is ON, a console `slomo` still works and the camera follows the real speed (compensation reads the
  world's actual value every refresh), but the bar does not move to show it.
- A8 No "x" suffix in the bar (UMG spin boxes have no suffix option); the label says "Speed scale".
- A9 The bar clears keyboard focus after Enter, so camera keys work again after typing a value.
- A10 Small fix in the same function: the existing `bLogStartsOpen` / `bCheatsStartOpen` were applied AFTER the panels were
  built, so setting them to false needed two clicks. The assignments now run before the layout is built (no change with the
  defaults, which are all true).
- A11 Above ~10x at low frame rates movement gets coarse (engine walk substeps cover 0.4 s of game time per frame); 20x at
  60 fps = 0.33 s per frame, inside that.

## For other features
Nothing exported. The panel's widgets are named (for scripts and restyling): `TimeScalePanel`, `SpeedSpin`, `PauseButton`,
`SessionTimeText`; cheats-menu button `TimePanelToggleButton`.

## Verification plan (after the Producer's full build; Editor slot via the Producer; PIE script checks only)
**Build:** batch-2b full build SUCCEEDED (2026-12-22, Producer); HUD|Time Scale defaults read back OK (1 / 0.05 / 20 / 0.05 / 3).
**Slot attempt 2026-12-22 00:27:** slot given; my first call (`read_me`, harmless) ran at 00:27:11, then the Editor process
was gone: log ends there with no shutdown lines, no crash report, no Windows "Application Error" event, no build/cook
process running. Nothing of mine ran (no PIE). Producer: Editors die when the session that launched them ends its run.
**RESULT 2026-12-22 00:35 (relaunched Editor, Lvl_Gym): 24/24 checks PASS** (stage speed 14/14, stage pause 10/10).
Numbers: 20x → game/real ratio 20.0, session clock +20 s per real s, controller+pawn custom dilation 0.05; nomad walked
1593 → 120 cm from its goal in 0.2 s real; 0.25x → ratio 0.25, custom 4.0. Paused → dilation 0.0001, custom 10000,
session clock frozen (34 → 34 over 2 s), camera glided 986 cm to a newly selected nomad, info panel + portrait followed it
(1 studio, capture every frame, image brush = capture target). Bar to 2 while paused → stays paused; Pause OFF → 2.
Panel OFF → 1x, customs 1; reopen → bar 1. PIE ended with the panel open at 3x + paused: no errors; editor world still 1x,
0 dirty packages. Log during the run: 22× `LogCharacterMovement: Max iterations 8 hit` only inside the 1.4 s at 20x
(expected, see A11); 2× `GetSimpleCollisionCylinder: Called on default object` (pre-existing, also in older logs);
1× MCP HTTP socket send failure (harmless). Eye-check (look/feel of the panel) still for the user's playtest.
Afterwards (Producer request): Editor closed cleanly and relaunched DETACHED via the Task Scheduler (method in
`Notes/unreal-mcp-lessons.md` §5, "Editor dies with the launching session"). It was up at the end (Lvl_Gym, MCP OK, 0 dirty).
Script fixes for UE 5.9 Python: `unreal.WidgetBlueprintLibrary` is now `unreal.WidgetLibrary`; `get_widget_from_name` is
C++-only, so named widgets are found by object path `<hud>.WidgetTree.<Name>` (`wfn()` in the script).
**Script:** `Notes/timescale-tests/verify_timescale.py`. Two `execute_python` calls: the whole
file (stage "speed": starts PIE, steps 2–3 + 0.25x), then `import sys` + `await sys.modules["timescale_verify_state"].main("pause")`
(steps 4–6, ends PIE with the panel open + paused to test the teardown reset). Then grep `Saved/Logs/nomads_v1.log`.
1. Readback: `WBP_NomadsHud` has `time_scale_default` 1, `time_scale_min` 0.05, `time_scale_max` 20, `time_scale_step` 0.05,
   `time_scale_slider_exponent` 3, `time_panel_starts_open` false.
2. PIE `Lvl_Gym`: HUD has the named widgets; `TimeScalePanel` collapsed; `TimePanelToggleButton` caption `Time scale panel: OFF`.
3. Panel toggle (`on_clicked.broadcast()`) → panel visible, caption ON, world dilation 1. Bar to 20 (`SpeedSpin.set_value` +
   `on_value_changed.broadcast(20)`) → dilation 20, controller + pawn `custom_time_dilation` 0.05; a walking nomad still
   reaches its target. Bar to 0.25 → dilation 0.25.
4. Pause ON → dilation 0.0001; session time text unchanged over 2 s; HUD still refreshes (select another nomad → panel name +
   portrait studio shows it). Bar to 2 while paused → still 0.0001. Pause OFF → 2.
5. Camera stays real-time: controller/pawn custom dilation x world dilation = 1 at 1x, 20x and paused.
6. Panel OFF → dilation 1, custom dilations 1, Pause OFF; reopen → bar back at 1. Log: no new errors/warnings.
