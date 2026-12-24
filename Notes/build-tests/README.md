# Testing the packaged .exe without the user (T27)

Run: `powershell -ExecutionPolicy Bypass -File Notes\build-tests\Test-Build.ps1` (also runs at the end of `Make-Build.ps1` unless `-NoTest`).
No clicking and no desktop: it starts `Latest\Windows\nomads_v1.exe -ExecCmds="nomads.JourneyTest"` off-screen (`-RenderOffscreen`, sound off). `-Windowed` is the fallback if off-screen rendering fails in the packaged build. Time limit `-TimeoutSec` (600): a hanging game is closed and counts as FAIL.
`nomads.JourneyTest` is a console command from lane D (build 10). It plays menu, start, travel, game over, back, logs `JourneyTest: PASS|FAIL <step> <details>`, then `JourneyTest: DONE <passed>/<total>`, takes a screenshot per step and quits.

Judged by (one PASS/FAIL line each, log copy in `<OutDir>\game.log`, default `NomadsBuilds\logs\<build>.test`):
| Check | PASS when |
|---|---|
| each `JourneyTest` step | its line says PASS |
| done | `DONE n/n`, n > 0 (no line = hang or crash) |
| no-gym | no `LoadMap` line with `Lvl_Gym` |
| menu-start | a `LoadMap` line with `Lvl_Menu` |
| log | 0 lines with `Error:`, `Fatal error`, `Assertion failed`, `Ensure condition/failed` |

Screenshots: the game writes them (in its `Saved\Screenshots`, under the staged build); look there after a FAIL.
Not run yet: needs build 10 (the command) and a cook. Unverified: that `-ExecCmds` runs this command at start in a packaged Development build, and that off-screen rendering works there.
