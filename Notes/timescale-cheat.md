# Time scale cheat (cheats menu "Time scale panel")

Status: **built and committed as one compact row (MS1 T10), QA 47/47; the user's MS1 review (2026-12-23): "Good"**.
Terms: "nomads" = player units.

## User request (verbatim)
"Add the test speed up, speed down and pause as a cheat in runtime. There should be spin bars to set speed scale, and the
current session time should be displayed. Place the panel next to the activity log (above or to the right, where there's
space). In the regular cheats menu, there should be a toggle button to activate the time scale cheat panel."
MS1: "Make this panel way more compact by only showing the buttons for left arrow, current speed scale, right arrow." and
"time panel should show session time and the in-game clock".

## What exists
One row, bottom of the screen right of the activity log: `[<] [1x] [>]   Session 3:05   12:00`.
- Arrows step through the speeds and grey out at the ends; while paused, a new speed waits until you resume. The speed button pauses and resumes (green; red "1x  II" while paused).
- Session = game time since play started. The clock is the weather panel's hour (empty if the level has no time/weather actor).
- Session time runs with the game speed: faster at 4x, still while paused.
- Closing the panel restores normal speed and cancels pause. F12 only hides it with the other cheats and keeps the current speed. Build painting uses cursor samples rather than game time. Each opening starts at the default speed. Code: `UI/NomadsHudWidget.*` (`BuildTimePanel`, `ApplyTimeScale`, `KeepPlayerRealTime`, `StyleSpeedBar`, `RefreshTimePanel`).
- Named widgets for scripts: `TimeScalePanel`, `SpeedBar`, `SpeedDownButton`, `PauseButton` (the speed), `SpeedUpButton`,
  `SessionTimeText`, `ClockText`, cheats button `TimePanelToggleButton`.
- Test: `Notes/timescale-tests/verify_timescale_headless.py` (QA).

## Where to tune
`WBP_NomadsHud` -> Class Defaults -> **HUD|Time Scale**. Applies at the next PIE start.
| What | Field | Default |
|---|---|---|
| Speeds the arrows step through | Time Scale Steps | 0.25, 0.5, 1, 1.5, 2, 4, 8, 16 |
| Step used each time the panel opens | Time Scale Default | 1 |
| Half the smallest width of the speed button (px) | Time Bar Cell Width | 52 |
| Panel position: X = gap right of the log, Y = height above the bottom margin (px) | Time Panel Offset | (16, 0) |
| Panel open at game start | Time Panel Starts Open | false |
Code-only: pause value 0.0001 (`PausedTimeScale`). Engine cap 20x (World Settings); steps above it are dropped.

## Engine facts
**How speed works (engine facts, checked in UE 5.9 source):**
- Speed = the world's global time dilation (`AWorldSettings::SetTimeDilation`), the same thing as the console command
  `slomo` and what the look-dev / material-test scripts use. The engine clamps it to 0.0001 .. 20 (World Settings → Min/Max
  Global Time Dilation, `BaseGame.ini`). Steps outside those limits are dropped when the panel is built.
- **Pause = time dilation 0.0001 (the engine minimum), not a real game pause.** A real pause stops the camera manager
  (`LevelTick.cpp`: no `UpdateCameraManager` while paused → camera grading freezes, `Notes/look-dev.md`), most player input
  and every component tick (the live portrait capture would freeze). At 0.0001 the world still ticks but ~0.36 s of game time
  passes per real hour: nomads, needs, AI, animation, timers and particles are effectively still.
- **The player's camera and controls stay at real speed.** Camera pan runs in the RTS controller's `PlayerTick`, zoom/glide in
  the camera pawn's `Tick`; both use their own tick time. While the panel is ON the HUD sets `CustomTimeDilation = 1 / world
  dilation` on the player controller and its pawn (engine: an actor's tick and its components' ticks are multiplied by it,
  `Actor.cpp` / `Actor.h`). So panning/zooming feels the same at 20x and while paused. Back to 1 when the panel turns OFF.
- **UI keeps working at any speed:** UMG widgets tick on Slate's real clock (`FPlatformTime::Seconds`), not game time, so the
  HUD refresh (0.1 s), buttons and the overhead bars are unaffected. The portrait capture is a component tick,
  which still runs every frame at 0.0001 (only its delta is tiny); its copy holds a standing pose anyway. The outline band is
  a post-process (no game time); look-dev already captured it under 0.0001.
