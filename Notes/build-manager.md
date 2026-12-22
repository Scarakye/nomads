# Build Manager (feature note)

Owner: Build Manager session. Skill: `.claude/skills/build-manager/SKILL.md`. Started 2026-12-22.
**Status: FIRST PACKAGE WORKS (2026-12-22): `F:\NomadsBuilds\001_f597c8e+wip_Development\Windows\nomads_v1.exe`, 1157 MB, 11m56s (cook+package, warm). Run it from there; it is outside the repo.**

## One-command recipe
```
powershell -ExecutionPolicy Bypass -File Tools\Build\Make-Build.ps1 [-Config Development|Shipping] [-SkipEditorBuild]
```
- Output: `F:\UnrealProjects\NomadsBuilds\<NNN>_<commit>[+wip]_<Config>\Windows\nomads_v1.exe` (outside the repo; `+wip` = Source/Config has uncommitted changes).
- Log: `F:\UnrealProjects\NomadsBuilds\logs\<same name>.log`. The script prints only errors + `RESULT exit/time/size/exe`.
- Refuses to run while `UnrealEditor.exe` is running.
- Under the hood: `RunUAT.bat BuildCookRun -platform=Win64 -clientconfig=<Config> -build -cook -map=/Game/Maps/Lvl_Gym -stage -pak -compressed -prereqs -archive -archivedirectory=<out>`.

## Routine (updated 2026-12-22, user OK "Ok to all")
1. **Compile check first (new, built into `Make-Build.ps1`):** `Build.bat nomads_v1 Win64 <Config>` (Game target: UHT + compile, no cook) before the cook. Fails fast with exit 3 and the first errors, log `F:\UnrealProjects\NomadsBuilds\logs\<name>.compile-check.log`. Catches Editor-only code in the runtime module (the 2 errors we hit). Flags: `-CheckOnly` (check, no cook), `-SkipCompileCheck`. Run it whenever `Source/` changed. Not yet run (user playtesting; no builds).
2. Then the cook/package as below. Logs are UTF-16 (script reads them with `-Encoding unicode`).
3. **Firewall, automatic (2026-12-22, user: "make it automatic"; written, NOT yet run):** a firewall rule matches ONE exact exe path, so the no-prompt design is a **stable path**: after every successful package `Make-Build.ps1` mirrors the build to `F:\UnrealProjects\NomadsBuilds\Latest\` (robocopy /MIR; numbered folders stay as history, +~1.2 GB disk) and the ONE rule `Nomads build Latest` allows `Latest\Windows\nomads_v1\Binaries\Win64\nomads_v1.exe`. The rule is created once (one UAC prompt, first build only); later builds replace the files under the same path and need no prompt. **Play from `F:\UnrealProjects\NomadsBuilds\Latest\Windows\nomads_v1.exe`.** If a game is still running from Latest, the mirror fails and says so (numbered folder is still good).
   - Prompt behaviour when the rule is missing: `-NoFirewall` or flag file `Notes\producer\locks\away.flag` (Producer creates it when the user leaves) = no prompt, report line `firewall rule pending: run Allow-Firewall.ps1 -Exe <path>`. Otherwise the script launches `Allow-Firewall.ps1` and waits max 90 s for the UAC answer, then kills it and reports `pending`. Never hangs.
   - Old manual rule for build 001 stays (harmless); remove with the command below if wanted.
   Manual tool (still works):  `Tools\Build\Allow-Firewall.ps1` adds an inbound Allow rule for one exact exe path (rule name `Nomads build <folder>`; one rule per build folder). Needs admin: it self-elevates, so a **UAC prompt appears on the user's screen** - only run when the Producer says so. Command: `powershell -ExecutionPolicy Bypass -File Tools\Build\Allow-Firewall.ps1 [-Exe <path to nomads_v1.exe under ...\Windows\nomads_v1\Binaries\Win64>]` (default = newest build). Remove rules: `Get-NetFirewallRule -DisplayName 'Nomads build *' | Remove-NetFirewallRule` (admin).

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
StagingDirectory=(Path="F:/UnrealProjects/NomadsBuilds/editor-staging")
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
- 2026-12-22 **FIRST PACKAGE ATTEMPT FAILED (6 s, UHT stage, before any compile).** Log `F:\NomadsBuilds\logs\001_f597c8e_Development.log`.
  Error: `Tools/NomadGenToolWidget.h(22): Unable to find parent class type for 'UNomadGenToolWidget' named 'UEditorUtilityWidget'`.
  Cause: UnrealHeaderTool parses every header of the module and does NOT honour `#if WITH_EDITOR` around a `UCLASS`; in the Game target `Blutility` isn't a dependency (Build.cs adds it only when `bBuildEditor`), so the parent class is unknown. The Editor build never shows it. Code is Codex's (Tools/), so not touched by me.
  Fix options (for the Producer/Codex): (A, proper) move `NomadGenToolWidget.*` (+ anything using Blutility/UnrealEd) into a new Editor-only module (e.g. `nomads_v1Editor`, Type=Editor, in .uproject + Target.cs `ExtraModuleNames`); changes the class path `/Script/nomads_v1.NomadGenToolWidget` → needs a CoreRedirect for `EUW_NomadGenTool`. (B, small) make `UNomadGenToolWidget` derive from a plain `UObject`/`UUserWidget` in the runtime module and keep only the Editor-specific parts out of the header. Not decided.
  Editor relaunched detached afterwards (PID 18812); lock released. Nothing else failed (the script stopped at UHT).
- 2026-12-22 (01:10-01:29 UTC) **Editor-module split built + FIRST PACKAGE SUCCEEDED.**
  - Editor build with `nomads_v1Editor` module failed once: `NomadGenToolWidget.h` only forward-declared `UNomadGenSession` but `TStrongObjectPtr` needs the complete type in the generated code. **I fixed it:** `#include "NomadGenSession.h"` in `Source/nomads_v1Editor/Private/NomadGenToolWidget.h` (forward decl removed). Then Succeeded.
  - Smoke after relaunch: `EUW_NomadGenTool` loads, class chain `EUW_NomadGenTool_C > NomadGenToolWidget > EditorUtilityWidget` (redirect works), 0 dirty after opening; `check_session.py` PASS; PIE 12 units; 0 `Error:` in log.
  - Game target compile found a 2nd editor-only call: `Resources/NomadsResourcePatch.cpp` `RerunConstructionScripts()` (Editor-only API). **I fixed it:** wrapped in `#if WITH_EDITOR` (1 line). Owner of `Resources/`: tell them.
  - Package: `Make-Build.ps1` exit 0, 11m56s, 1157 MB, Development. Cook log is UTF-16 (use `-Encoding unicode` / PowerShell Select-String; plain grep fails).
  - Exe smoke test: starts, loads `/Game/Maps/Lvl_Gym`, Game class `BP_NomadsGameMode_C`, "Spawned 12/12 test units", nomads act (heading to Rock), `Error:` = 0. Screenshot 1: HUD shows Nomads list + Activity log, **no Cheats button at start**. After a synthetic F12 press (this time it reached the game), screenshot 2: **Cheats button + panel appear**. So F12 works in the package.
  - Windows Firewall prompt appears on the first run of a new exe path (blocks nothing the game needs). I pressed Cancel (assumption). Each new build folder may prompt again: harmless; the user can click Cancel.
  - Editor relaunched detached (PID 27696), lock released.
  - Not checked: grey Nanite materials / look vs Editor (I only saw a 0.5x screenshot: looks like the Editor: green ground, tinted zones, water), shipping config, sound, performance, quit/ESC behaviour.
- 2026-12-22: Firewall rule Nomads build 001_f597c8e+wip_Development created via Allow-Firewall.ps1 (UAC accepted by the user), verified with netsh (Get-NetFirewallRule needs admin to read; use `netsh advfirewall firewall show rule name=...`).

- 2026-12-22: **Builds folder moved (designer): `F:\UnrealProjects\NomadsBuilds\`** (outside the repo `F:\UnrealProjects\Nomads`). Scripts updated (`Make-Build.ps1`, `Allow-Firewall.ps1`). Build 001 and its logs stay in the old `F:\NomadsBuilds\` (old firewall rule `Nomads build 001_...` points there; harmless, remove with the admin command above when wanted; folder can be deleted by the user). The next build starts numbering at 001 again in the new folder: ignore the old 001. Rule `Nomads build Latest` is created on the first build after the designer returns (away.flag exists = no UAC prompt, report says `firewall rule pending`). Play from `F:\UnrealProjects\NomadsBuilds\Latest\Windows\nomads_v1.exe`.
- 2026-12-22 batch build (14:35-14:55 UTC): Editor build FAILED once on `RTS/NomadsGameMode.cpp:40` (hud-morph-2's file): `TArray<ANomadsUnit*>::Sort` hands the predicate DEREFERENCED elements (`const ANomadsUnit&`), the lambda took pointers. **I fixed it** (lambda params `const ANomadsUnit& A, B`, `A.GetNomadNumber()`). Then Editor build Succeeded; `Make-Build.ps1 -CheckOnly` (Game target) OK in 5m24s; Editor relaunched detached (PID 20364); smoke: PIE 12 units, 0 `Error:` in log, classes `NomadsEnvProp` + `NomadsTimeWeather` exist (CDO ok), `NomadsHighlight` is not a UCLASS (compiled helper). Not done: spawning a TimeWeather actor in PIE (no Python spawn API in the PIE world); lock released.
- 2026-12-22 (15:22-15:35 UTC) **Package #2 (build 001 in the new folder)**: `F:\UnrealProjects\NomadsBuilds\001_746e1a2+wip_Development\Windows\nomads_v1.exe` = mirrored to `...\Latest\Windows\nomads_v1.exe`. Editor build OK, Game compile check OK (0:34 warm), cook+package 3:16 (warm DDC), 1158 MB. Exe smoke from Latest: alive after 40 s, BP_NomadsGameMode_C, Spawned 12/12, LoadMap 0.16 s, 0 `Error:`, no crash lines. Firewall rule for Latest pending (away.flag): a Windows Security Alert appeared and I pressed Cancel again. Editor relaunched detached (PID 20364->new), lock released.
- 2026-12-22 **User rule: no full package/cook unless the user specifically asks.** Default routine = Editor build + Game-target compile check (`Make-Build.ps1 -CheckOnly`) + PIE smoke. The package recipe above stays for explicit requests only.
- 2026-12-22 (18:07-18:20 UTC) user-approved full Editor build (weather-panel-1 headers: UI/NomadsHudWidget.*, Environment/NomadsTimeWeather.*, comment in RTS/NomadsUnit.h): checked 0 dirty + no PIE, closed, Editor build Succeeded (0 errors), Game compile check OK (1:09), Editor relaunched detached on Lvl_Gym (PID 25316), 0 log errors, NomadsTimeWeather/NomadsHudWidget CDOs load, 0 dirty. No PIE, no package. Locks released.
