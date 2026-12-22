# Build Manager (feature note)

Owner: Build Manager session. Skill: `.claude/skills/build-manager/SKILL.md`. Started 2026-12-22.
**Status: research DONE, script written, first package NOT run yet (needs Editor closed: waiting on the Producer).**

## One-command recipe
```
powershell -ExecutionPolicy Bypass -File Tools\Build\Make-Build.ps1 [-Config Development|Shipping] [-SkipEditorBuild]
```
- Output: `F:\NomadsBuilds\<NNN>_<commit>[+wip]_<Config>\Windows\nomads_v1.exe` (outside the repo; `+wip` = Source/Config has uncommitted changes).
- Log: `F:\NomadsBuilds\logs\<same name>.log`. The script prints only errors + `RESULT exit/time/size/exe`.
- Refuses to run while `UnrealEditor.exe` is running.
- Under the hood: `RunUAT.bat BuildCookRun -platform=Win64 -clientconfig=<Config> -build -cook -map=/Game/Maps/Lvl_Gym -stage -pak -compressed -prereqs -archive -archivedirectory=<out>`.

## Facts found (2026-12-22)
| Item | Value |
|---|---|
| Engine | `C:\Program Files\Epic Games\UE_5.9` (Launcher install, CL 61469031) |
| RunUAT | `...\Engine\Build\BatchFiles\RunUAT.bat` exists |
| Project | `nomads_v1\nomads_v1.uproject`, module `nomads_v1` (Runtime), game target `nomads_v1.Target.cs` (Type=Game) exists |
| Default map | `GameDefaultMap=/Game/Maps/Lvl_Gym` (DefaultEngine.ini). Only one map exists. |
| Packaging settings | **None set**: `DefaultGame.ini` has no `[/Script/UnrealEd.ProjectPackagingSettings]`. Script passes `-map=` so it still works. |
| Git LFS | 275 files tracked, 0 pointer-only (all real on disk). `Content` = 114 MB. |
| Disk | C: 113 GB free, F: 238 GB free. Output goes to F:. Intermediate is 2.7 GB. |
| Editor-only code | Guarded with `WITH_EDITOR`; `Blutility/UnrealEd` only added when `bBuildEditor` (OK for a Game build). Not proven until the compile runs. |
| Plugins | ModelingTools (Editor-only allow-list), GameplayStateTree, ControlRig, FullBodyIK, Terminal. `Terminal` is an Editor-oriented plugin: watch it in the first compile. |
| Render | DX12 SM6, `r.RayTracing=True`, Substrate on, Nanite meshes: **first cook will be slow (shader compile)** and needs a ray-tracing-capable GPU to look the same. |
| Time estimate | Not measured yet. Guess: 15-40 min first time (shaders), 5-10 min after (DDC warm). Replace with real numbers. |

## Why the Editor must be closed
The cook builds the Editor target too (needed to run the cooker) and rewrites `UnrealEditor-nomads_v1.dll`; an open Editor locks it. Also the board lists **unbuilt code on disk** (batch 2b): the first package build compiles it, so it doubles as the batch-2 build check. If another session's code is half-edited, the compile fails: that is a code problem, not a packaging problem.

## Config lines the project NEEDS (NOT applied; shared files: Producer OK first)
Nothing is strictly required (`-map=` covers it). **Recommended** in `nomads_v1/Config/DefaultGame.ini`, so Editor "Package Project" and the script agree:
```
[/Script/UnrealEd.ProjectPackagingSettings]
BuildConfiguration=PPBC_Development
StagingDirectory=(Path="F:/NomadsBuilds/editor-staging")
FullRebuild=False
UsePakFile=True
bGenerateChunks=False
bUseIoStore=True
+MapsToCook=(FilePath="/Game/Maps/Lvl_Gym")
```
Other things to check after the first run (listed, not changed):
- **Game mode / startup (checked by reading, 2026-12-22):** `Lvl_Gym.umap` stores a World Settings GameMode override = `BP_NomadsGameMode` (string found in the map; notes say it was saved), so the stale `GlobalDefaultGameMode=BP_TopDownGameMode` is bypassed on that map. A packaged exe starts on `GameDefaultMap=/Game/Maps/Lvl_Gym` (DefaultEngine.ini), so it loads Lvl_Gym with the right mode. Optional tidy-up (Producer's OK): point `GlobalDefaultGameMode` at `BP_NomadsGameMode`. Still eye-check in the first build.
- Window mode / resolution defaults (`DefaultGameUserSettings.ini` does not exist) — fine for tests.
- Nanite materials going grey in packages (see `unreal-mcp-lessons.md` §6): eyeball the first build.

## DECIDED (user, 2026-12-22): cheats toggle = F12 key press only
No launch arg, no console route. Works in Development and Shipping (a raw key bind, not the console). Plan for the Producer to route (I don't edit HUD files):
1. `RTS/NomadsRTSController.cpp/.h` (+1 function): in `SetupInputComponent` add `InputComponent->BindKey(EKeys::F12, IE_Pressed, this, &ANomadsRTSController::OnCheatsKey)`; `OnCheatsKey` calls `GetHUD<ANomadsHUD>()->GetHudWidget()->ToggleCheatsVisible()`. (Legacy BindKey runs beside Enhanced Input; no new Input Action asset.)
2. `UI/NomadsHudWidget.cpp/.h` (owner: timescale-cheat-1): add public `ToggleCheatsVisible()`; make the whole cheat area (panel, Cheats button, time-scale panel) hide/show with it.
3. Default: cheats hidden in a packaged build, as today in Editor: set the start state with `#if WITH_EDITOR bCheatsStartOpen #else false #endif` (or just set the UPROPERTY false; the user decides if the Editor should also start hidden).
Header change = needs Editor restart + full build; batch with timescale-cheat-1's pending header work. Config for playtests: **Development**.
Check later: F12 in PIE may be swallowed by the Editor; test it in the package.

## Health checks (long term, not started)
Order: compile 0 errors → LFS pointers real → no unsaved/dirty assets → required assets load → redirectors/missing refs → smoke PIE log has no `Error` → map list → version bump → disk space. Each ≤1 line pass/fail.

## Log
- 2026-12-22: research + script written. Not run (Editor open on pid 13872; unbuilt batch-2b code on disk).
- 2026-12-22: Producer answer (assumption for the user): Editor keeps cheats visible; only packaged builds start hidden. `bCheatsStartOpen` stays a UPROPERTY(EditAnywhere), default via `#if WITH_EDITOR true #else false`. F12 toggles in both. Code edit waits for timescale-cheat-1 to release `NomadsHudWidget.*`; then I get `RTS/NomadsRTSController.*` + the HUD toggle, built in the same full build as the package proof.
- 2026-12-22: **F12 code on disk, UNBUILT.** `UI/NomadsHudWidget.h/.cpp`: `bCheatsStartOpen = (WITH_EDITOR != 0)` now means "cheat area visible at start"; new `ToggleCheatsVisible()` (public), `ApplyCheatsVisible()`, `CheatColumnWidget`, `bCheatsVisible`; `bCheatsOpen` always starts true (inner panel open once the area is shown). Time panel hides with the area. `RTS/NomadsRTSController.h/.cpp`: `OnCheatsKey()` bound via `InputComponent->BindKey(EKeys::F12, IE_Pressed, ...)`. Test: F12 hides/shows Cheats button + panel + time panel; packaged build starts hidden.
- 2026-12-22 full Editor-target build (Build.bat nomads_v1Editor Win64 Development): **Succeeded, 0 errors, 0 warnings, 2m21s** (Gen Tool + F12 + timescale code). Editor closed clean (0 dirty), relaunched via Task Scheduler (PID 19508, port 8000 up, 0 `Error:` lines in log). Smoke: `NomadsHudWidget` CDO `cheats_start_open=True` in Editor; NomadGenToolWidget class present. Not tested: F12 key in PIE, unit count (no PIE run by me). Note: this proves the EDITOR target; the Game target compile is first proven by the package run.
- 2026-12-22 PIE checks (Editor slot, released): PIE on Lvl_Gym: 1 HUD widget, 12 NomadsUnit, Editor start state CheatColumn/CheatPanel/CheatToggleButton = Visible, TimeScalePanel = Collapsed (as designed). 0 `Error:` lines in log; PIE stopped, 0 dirty maps. **F12 NOT machine-verified**: synthetic key presses (keybd_event, with/without a viewport click, and a 3 s hold) never reached the game (`is_input_key_down(F12)` stayed false), so the toggle needs a real keypress by the user. Gen Tool `check_session.py`: PASS (seeds_checked 5, body_stream_preserved, reset_passed).
