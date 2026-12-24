# Build Manager (feature note)

Owner: Build Manager session. Skill: `.claude/skills/build-manager/SKILL.md`. Started 2026-12-22.
**Status (2026-12-24, MS3 T27): DONE. Build 004 (`004_19b8bfd_Development`, committed code, mirrored to `Latest`), exe test `DONE 5/5`, 0 errors, 5 pictures looked at: fine. Times: compile check 0:56, cook+package 1:43 (warm), whole run ~5 min, 1167 MB.** Older: package recipe proven twice (build 001 in `F:\NomadsBuilds`, build 001 in `F:\UnrealProjects\NomadsBuilds`). **User rule: no full package/cook unless the user specifically asks.** Last done: full Editor build + Game compile check (2026-12-22, 18:07-18:20 UTC). Firewall rule `Nomads build Latest` does NOT exist yet (checked 2026-12-22 with netsh).

## MS3 T27: the journey build (run 2026-12-24: build 004 OK, first run from a committed tree)
- Pictures of build 004 (menu, start, travel, game over, back) copied to `nomads_v1/Saved/MS3Review/JourneyTest_{1_menu,2_start,4_gameover}.png` for the review page. Run with `-NoFirewall`; firewall rule still pending (needs the user).
- The script takes `build.lock` itself: do not write one first (it stops with exit 2).
**One command, then say "go":** `powershell -ExecutionPolicy Bypass -File Tools\Build\Make-Build.ps1` = lock check, Editor build, compile check, cook, cook check, mirror to `Latest`, exe test.
- **Maps:** `-Map` defaults to `Lvl_Menu+Lvl_World+Lvl_Gym`. `-map` only picks what to cook; the start map is `GameDefaultMap=Lvl_Menu` (DefaultEngine.ini). Nothing in the script or launch args names the Gym as start.
- **Cook gaps** (loaded by NAME in C++, no map/Blueprint refs them, so the cook would drop them): `MI_NomadInk` (`StaticLoadObject`, Appearance/NomadBipedRig.cpp:32, silent), `MI_ResourceHighlight` (soft ptr default in a native CDO, RTS/NomadsRTSController.h:205), `M_FogOfWar` (constructor + LoadObject fallback, Discovery/NomadsDiscovery.cpp). Fix: `-cookdir=<absolute path of Content/Nomads/LookDev>+<...Discovery>` (the `/Game/...` form is silently ignored: build 002 lacked both materials; absolute paths work: build 003 has them). Referenced elsewhere, so cooked anyway: `DA_NomadBipedLookup`, `DA_NomadGenetics` (BP_NomadsUnit), `DA_NomadsWorld` (BP_NomadsWorldGameMode), `SM_Campfire_Medium`, `MPC_FireTrial`. Lane-owned files are untouched; if a lane adds another by-name load, add its folder to `-cookdir` and to `$must` in the script.
- **Cook check:** IoStore deletes the cooked files, so the script greps the package list in `nomads_v1-Windows.utoc` (plain text) for the 3 maps + 8 by-name assets; missing = exit 4. (PowerShell 5.1 has no `Encoding.Latin1`: use `GetEncoding(28591)`.)
- **Exe test:** `Notes/build-tests/` (`README.md`, `Test-Build.ps1`). No clicking: starts the exe with `-ExecCmds="nomads.JourneyTest"` (lane D, build 10) off-screen, judges its `JourneyTest: PASS|FAIL|DONE` lines + no Lvl_Gym + 0 errors; time limit closes a hang. Exit 5 = failed, `-NoTest` skips. Real run: PASS menu, start, travel, gameover, back, DONE 5/5 in ~1 min. Pictures are in `Latest\Windows\nomads_v1\Saved\Screenshots\Windows\JourneyTest_*.png` (overwritten by the next test).
- **Locks:** needs no `editor.lock`, no `build.lock`, no Editor on `F:\UnrealProjects\Nomads` (an Editor on `Nomads-test` may stay open). The script TAKES `build.lock` for compile check + cook (Editor build inside it) and always releases it (`finally`), not during the exe test. No speed measurement at the same time. Nobody running from `Latest`.
- **Measured:** compile check 4:24 cold, Editor build + cook + package 6:25 (build 002), cook-only rerun with skips similar; 1168 MB. Estimate was: Editor build 2-3 min + compile check 0:34-5:24 + cook/package ~4-5 min warm (1 map was 3:16; generated maps are not cooked, so the extra 2 maps are small) up to ~12 min cold shaders + mirror ~1 min + exe test ~3-5 min. About 12-18 min warm, 25 min worst case. Size ~1.2 GB; keep 3 GB free on F:.
- Only a cooked build shows: full NavMesh rebuild, missing assets, grey materials (see `Notes/world-maps.md` "In the packaged .exe").

## Default routine (no package)
1. Check 0 dirty assets + no PIE, close the Editor (Editor slot from the Producer first).
2. Editor build: `Build.bat nomads_v1Editor Win64 Development` (2-3 min).
3. Game-target compile check: `Make-Build.ps1 -CheckOnly` (0:34 warm to 5:24 cold).
4. Relaunch the Editor detached (Task Scheduler), smoke: 0 `Error:` in log, CDOs of changed classes load, 0 dirty. PIE smoke when asked (expect 12 NomadsUnit, 1 HUD widget).
5. Release the lock.

## One-command package recipe (only on request)
```
powershell -ExecutionPolicy Bypass -File Tools\Build\Make-Build.ps1 [-Config Development|Shipping] [-SkipEditorBuild] [-CheckOnly] [-SkipCompileCheck] [-NoFirewall]
```
- Output: `F:\UnrealProjects\NomadsBuilds\<NNN>_<commit>[+wip]_<Config>\Windows\nomads_v1.exe` (outside the repo; `+wip` = Source/Config has uncommitted changes).
- **Play from the stable mirror:** `F:\UnrealProjects\NomadsBuilds\Latest\Windows\nomads_v1.exe` (robocopy /MIR after every successful package; numbered folders stay as history, +~1.2 GB each). If a game is still running from Latest the mirror fails and says so (the numbered folder is still good).
- Log: `F:\UnrealProjects\NomadsBuilds\logs\<same name>.log`; compile check log `<name>.compile-check.log`. Script prints only errors + `RESULT exit/time/size/exe`. Logs are UTF-16 (`-Encoding unicode` / PowerShell Select-String; plain grep fails).
- Refuses to run while `UnrealEditor.exe` runs (exit 2). Compile-check failure = exit 3 with first errors.
- Under the hood: `RunUAT.bat BuildCookRun -platform=Win64 -clientconfig=<Config> -build -cook -map=/Game/Maps/Lvl_Gym -stage -pak -compressed -prereqs -archive -archivedirectory=<out>`.
- Compile check (`Build.bat nomads_v1 Win64 <Config>`: UHT + Game-target compile, no cook) runs first inside the script. Run it whenever `Source/` changed.
- **Real times (warm DDC):** cook+package 3:16 (build 001 new folder, 1158 MB); first package 11:56 (1157 MB). Cold-shader first cook was shorter than the 15-40 min guess.
- Numbering restarted at 001 in `F:\UnrealProjects\NomadsBuilds`; the old `F:\NomadsBuilds\001_f597c8e+wip_Development` and its logs are stale (user may delete that folder).

## Firewall
A firewall rule matches ONE exact exe path, so the design is one rule `Nomads build Latest` for `Latest\Windows\nomads_v1\Binaries\Win64\nomads_v1.exe`; later builds replace files under the same path and need no prompt.
- **Not yet created** (away.flag was set during the builds; a Windows Security Alert appeared and I pressed Cancel; harmless). The auto-create path (script launches `Allow-Firewall.ps1`, waits max 90 s for UAC, then reports `pending`) has never run: unconfirmed.
- Missing rule + `-NoFirewall` or `Notes\producer\locks\away.flag` (Producer creates it when the user leaves) = no prompt, report line `firewall rule pending: run Allow-Firewall.ps1 -Exe <path>`.
- Manual: `powershell -ExecutionPolicy Bypass -File Tools\Build\Allow-Firewall.ps1 [-Exe <path to ...\Windows\nomads_v1\Binaries\Win64\nomads_v1.exe>]` (default = newest build). Self-elevates: a **UAC prompt appears on the user's screen**, only run when the Producer says so.
- Verify without admin: `netsh advfirewall firewall show rule name="Nomads build Latest"` (`Get-NetFirewallRule` needs admin to read).
- Old rule `Nomads build 001_f597c8e+wip_Development` points at the old folder (harmless). Remove all: `Get-NetFirewallRule -DisplayName 'Nomads build *' | Remove-NetFirewallRule` (admin).

## Facts
| Item | Value |
|---|---|
| Engine | `C:\Program Files\Epic Games\UE_5.9` (Launcher install, CL 61469031) |
| RunUAT | `...\Engine\Build\BatchFiles\RunUAT.bat` |
| Project | `nomads_v1\nomads_v1.uproject`; modules `nomads_v1` (Runtime, game target `nomads_v1.Target.cs`) and `nomads_v1Editor` (Editor-only, `nomads_v1Editor.Target.cs`) |
| Default map | `GameDefaultMap=/Game/Maps/Lvl_Gym` (DefaultEngine.ini). Only one map exists. |
| Packaging settings | None set: `DefaultGame.ini` has no `[/Script/UnrealEd.ProjectPackagingSettings]`. Script passes `-map=`, so it works. |
| Git LFS | 275 files tracked, 0 pointer-only (checked 2026-12-22). `Content` = 114 MB. |
| Disk | C: 113 GB free, F: 238 GB free (2026-12-22). Output goes to F:. Intermediate 2.7 GB. |
| Plugins | ModelingTools (Editor-only allow-list), GameplayStateTree, ControlRig, FullBodyIK, Terminal (Editor-oriented; compiled and packaged without problems). |
| Render | DX12 SM6, `r.RayTracing=True`, Substrate, Nanite: needs a ray-tracing-capable GPU to look the same as the Editor. |
| Package size | ~1157 MB Development. |

## Gotchas (with fixes)
- **Editor must be closed for a build:** the Editor target is rebuilt and rewrites `UnrealEditor-nomads_v1.dll`, which an open Editor locks. If another session's code is half-edited, the compile fails: a code problem, not packaging.
- **UHT ignores `#if WITH_EDITOR` around a `UCLASS`** (Game target has no Blutility): `UEditorUtilityWidget` parent not found. Fixed by moving `NomadGenToolWidget.*` into the Editor-only module `nomads_v1Editor` with a CoreRedirect (`EUW_NomadGenTool` loads; class chain `EUW_NomadGenTool_C > NomadGenToolWidget > EditorUtilityWidget`).
- In that module, `NomadGenToolWidget.h` must `#include "NomadGenSession.h"` (a forward declaration fails: `TStrongObjectPtr` needs the complete type in generated code).
- Editor-only API in the runtime module breaks the Game compile only (e.g. `RerunConstructionScripts()` in `Resources/NomadsResourcePatch.cpp`): wrap in `#if WITH_EDITOR` (done). Tell the `Resources/` owner when this recurs.
- `TArray<T*>::Sort` passes the predicate DEREFERENCED elements: lambda params must be `const ANomadsUnit&`, not pointers (fixed in `RTS/NomadsGameMode.cpp`).
- The Editor build alone does NOT prove the Game target; the compile check does.
- Smoke-test keypresses: synthetic F12 did not reach the Editor PIE (`is_input_key_down(F12)` stayed false) but did reach the packaged exe.
- The firewall prompt on a new exe path blocks nothing the game needs; Cancel is fine.

## Optional Config lines (NOT applied; shared files: Producer OK first)
Nothing is required. Recommended in `nomads_v1/Config/DefaultGame.ini`, so Editor "Package Project" and the script agree:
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
Also optional (Producer's OK): point `GlobalDefaultGameMode` (stale `BP_TopDownGameMode`) at `BP_NomadsGameMode`. Not needed: `Lvl_Gym` overrides it and the package runs `BP_NomadsGameMode_C`.

## Cheats toggle: F12 (DECIDED by user, 2026-12-22) — built and working
- F12 key press only: no launch arg, no console route. Works in Development and Shipping (raw key bind).
- Code: `RTS/NomadsRTSController` binds `EKeys::F12` to `OnCheatsKey()`; `UI/NomadsHudWidget` has `ToggleCheatsVisible()`, `ApplyCheatsVisible()`, `CheatColumnWidget`, `bCheatsVisible`. `bCheatsStartOpen` (UPROPERTY EditAnywhere) = `(WITH_EDITOR != 0)`: Editor starts with cheats visible, packaged builds start hidden (Producer's answer, assumption for the user). Time panel hides with the area.
- Verified: Editor PIE start state (CheatColumn/CheatPanel/CheatToggleButton Visible, TimeScalePanel Collapsed); packaged exe: no Cheats button at start, after F12 the Cheats button + panel appear.
- Not verified: F12 by a real keypress in PIE.

## Not yet checked (open items)
- Package look vs Editor: grey Nanite materials (`unreal-mcp-lessons.md` §6); only a 0.5x screenshot seen (looked like the Editor).
- Shipping config, sound, performance, quit/ESC behaviour, window mode/resolution defaults (`DefaultGameUserSettings.ini` does not exist; fine for tests).
- NomadsTimeWeather actor spawn in PIE (no Python spawn API in the PIE world).

## Health checks (long term, not started)
Order: compile 0 errors → LFS pointers real → no unsaved/dirty assets → required assets load → redirectors/missing refs → smoke PIE log has no `Error` → map list → version bump → disk space. Each ≤1 line pass/fail.

## Last results
- Package build 001 (new folder): `F:\UnrealProjects\NomadsBuilds\001_746e1a2+wip_Development`, mirrored to `Latest`. Editor build OK, compile check OK (0:34 warm), cook+package 3:16, 1158 MB. Exe smoke from Latest: alive after 40 s, `BP_NomadsGameMode_C`, Spawned 12/12, LoadMap 0.16 s, 0 `Error:`, no crash lines.
- Latest Editor build (weather-panel-1 headers: `UI/NomadsHudWidget.*`, `Environment/NomadsTimeWeather.*`, comment in `RTS/NomadsUnit.h`): 0 errors, compile check OK (1:09), Editor relaunched detached on Lvl_Gym, 0 log errors, CDOs load, 0 dirty. No PIE, no package.
- Gen Tool `check_session.py`: PASS.
