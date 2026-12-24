# Unreal MCP — working lessons

Read before any Editor tool work. Adapted for this project (Windows, PC target, UE 5.9.0) from the MIT-licensed
[unreal-5.9-skill](https://github.com/chongdashu/unreal-5.9-skill) (v3.4.0, read 2026-12-19). That skill was tested on
macOS. **Tag** on each lesson: `[verified]` = checked in this project, `[skill]` = from the skill and not yet checked here.

CLAUDE.md rules win over anything here: ask before compiling, PIE, automation tests, or opening/closing the Editor.

## 1. Before touching the Editor
- **Ask first** if the action changes Editor state (see CLAUDE.md). Reading is fine.
- **Is PIE running?** Level edits during PIE fail quietly and spawns return `None`. Never stop a PIE session the user started. `[skill]`
- **Which level is open?** Read it back before editing. `[skill]`
- **"Slow task" refusal** = shaders/assets still compiling. Retry later. `[skill]`

## 2. Trust readbacks, not return values
- The Editor can report success without doing the thing (a 5.9 delete returned `True` and deleted nothing). `[skill]`
- After every change, read back the proof: positions, property values, an asset existing, a PNG on disk.
- Decide **what number or file proves it worked** before running.

## 3. Python scripts (`PythonScriptingTools`)
- Full toolset name here: `editor_toolset.toolsets.python_scripting.PythonScriptingTools`. `[verified]`
- Use it for anything that creates, places or measures. Use a direct tool call for one-off reads.
- **Last expression is the result.** End every script with a JSON "receipt" of what happened, errors included.
  `print` goes to the Output Log, not back to Claude. `[skill]`
- **Re-runnable:** check `does_asset_exist` before creating; give Claude-placed actors a label prefix so they can be
  found and wiped by prefix. `[skill]`
- **Rejected:** `time.sleep`, `subprocess`, `requests`, nested/star imports. Use `asyncio`. `[skill]`
- **Top-level `await asyncio.sleep(n)`** lets the game run during PIE: press, wait, read. Time loops by game time, not
  iteration count. `[skill]`
- **Gotchas:** build `unreal.Rotator(roll=, pitch=, yaw=)` by keyword; `unreal.Color` positional order is `(B, G, R, A)`;
  `get_editor_property` returns live references, so copy values before comparing across ticks. `[skill]`
- **Collision: set the profile, not the flag.** `set_collision_enabled(NO_COLLISION)` reads back fine but the component's
  profile (e.g. `BlockAll`) restores it on reload. Use `set_collision_profile_name('NoCollision')`, and verify after
  `load_level` reload. `[verified]`
- **NavMesh volumes from Python:** `unreal.CubeBuilder` isn't exposed; use
  `unreal.new_object(unreal.load_class(None, '/Script/UnrealEd.CubeBuilder'))` + `EditorActorSubsystem.rebuild_brush`. `[verified]`
- **StateTree assets from Python** work (5.9): `StateTreeFactory` + `state_tree_schema_class`, then
  `StateTreeState.add_child_state/add_task/add_transition/add_transition_condition`, then
  `StateTreeEditingSubsystem.mark_as_modified` + `compile`. Structs: `unreal.find_object(None, '/Script/<Module>.<Struct>')`. `[verified]`
- **Task values a struct doesn't expose to Python:** `get_node_instance_data` → `InstancedStruct.import_text('/Script/...Data(Field=...)')`
  → `set_node_instance_data`. Read back with `export_text()`. `[verified]`
- Python property names drop the `b` prefix of bools (`bShowStateLabel` → `show_state_label`). `[verified]`
- Call PythonScriptingTools tools with `toolset_name` + short `tool_name` (`execute_python`); its `get_symbol` result is a plain string. `[verified]`
- **Saving:** changes aren't saved automatically. Force-save Python-made assets with `only_if_is_dirty=False`. `[skill]`

## 4. Tool calls
- **Don't dump `list_toolsets`** into the conversation (~35 KB). Use `describe_toolsets` on the few you need. `[verified]`
- Tool names drift between versions: check `describe_tools` before calling. `[verified]`
- `CaptureGameViewport`: pass both `world: null` and `maxResolution`; omitting `world` errors. `[skill]`
- Imports: `bReplaceExisting` and `bSave` default to false; a re-import removes sockets (re-add them in the same script);
  `.glb` positions are baked into the mesh, so place imported props at the origin. `[skill]`

## 5. C++ on Windows: keep Editor restarts rare
Goal: the user shouldn't have to close and rebuild often. A restart is needed when a class's *shape* changes
(header: variables, functions, new classes), not its *behaviour* (`.cpp` bodies).

| Change | What it needs |
|---|---|
| Logic inside a `.cpp` function | Live Coding (`LiveCodingToolset`), Editor stays open |
| New/renamed `UPROPERTY`/`UFUNCTION`, new class or file | Close Editor, build, relaunch |
| Tuning value exposed as `UPROPERTY(EditAnywhere)` | Nothing: user edits it in the Details panel |

Workflow (ask before every compile, per CLAUDE.md):
1. **Headers first, in batches.** When starting a feature, design its headers up front (variables, functions, hooks
   it will likely need) so it costs one restart. Then iterate in `.cpp` with Live Coding. Save up any further header
   changes and do them together; tell the user when one is queued.
2. **Default to Live Coding** for `.cpp`-only changes. Say when a change will need a restart instead, and why.
3. **Tuning values in data, not code:** speeds, distances, colours, timings → `UPROPERTY(EditAnywhere, Category=...)`,
   or a DataAsset/DataTable when shared by many actors. No hard-coded magic numbers.
4. **C++ base + Blueprint child:** C++ holds systems; a Blueprint subclass (e.g. `BP_NomadsUnit`) holds values and
   visuals. Add `BlueprintImplementableEvent` hooks for behaviour the user will want to prototype.
5. **Console variables** for values worth tweaking live during PIE (e.g. `nomads.CameraSpeed`).
- **Live Coding reinstancing** (Editor Preferences → Live Coding → Enable Reinstancing) can apply some header changes
  without a restart, but can break Blueprints derived from the class. Off unless the user agrees, and only after a commit.
- Closing the Editor can stall on a Save dialog Claude can't see. Ask the user to close it; never force-kill. `[verified]`
- After the Editor exits, port 8000 can stay unbindable for ~20 s; relaunching too fast gives an Editor with no MCP server.
  Check the log for `unable to bind`. `[skill]`
- **Editor dies with the launching session.** A session's shells run inside a Windows job object together with its Claude
  CLI. A program started from them (`Start-Process`, `cmd /c start`, `&`) joins that job, and it dies when that session's run
  ends: two Editors vanished exactly then on 2026-12-22, and their logs just stop, with no crash report. Launch the Editor
  through the Task Scheduler instead. The Scheduler service creates the process (parent `svchost`), outside every session's
  job. No admin needed. The settings line also fixes 3 scheduler defaults: a 72 h kill limit, below-normal priority, and
  no start on battery.
  ```powershell
  $a = New-ScheduledTaskAction -Execute 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe' -Argument '"F:\UnrealProjects\Nomads\nomads_v1\nomads_v1.uproject" -AutoDeclinePackageRecovery'
  $s = New-ScheduledTaskSettingsSet -ExecutionTimeLimit ([TimeSpan]::Zero) -Priority 4 -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries
  Register-ScheduledTask -TaskName NomadsEditor -Action $a -Settings $s -Force | Out-Null; Start-ScheduledTask -TaskName NomadsEditor
  # when up (log "(Engine Initialization) Total time" + port 8000 LISTENING):
  Unregister-ScheduledTask -TaskName NomadsEditor -Confirm:$false
  ```
  Checked 2026-12-22 (timescale-cheat-1):
  - The Editor started by `Start-Process` was in the job. The scheduler's Editor is not in the session's job (`QueryInformationJobObject`).
  - The scheduler's Editor ran at normal priority on the user's desktop (Interactive, not elevated), survived deleting the task, and MCP was up.
  - `-AutoDeclinePackageRecovery` skips the "Restore Packages" prompt after an unclean exit.
  - Clean close used: `(Get-Process UnrealEditor).CloseMainWindow()`, only after a script showed 0 dirty packages (then the log shows `LogExit: Exiting.`).
  - Survival past the launching run's end: the Producer checks after the report. `[verified in-turn]`

## 5b. Keep tool output small (tokens)
Every line a tool returns is re-read on every later turn of the session. Filter at the source. Agreed 2026-12-20.
- **Builds:** never stream the build into the conversation. Send it to a file, then show only what matters:
  `Build.bat ... > Saved/Logs/build-latest.txt 2>&1`, then
  `grep -E "error|warning C[0-9]+|Result:|Total execution" Saved/Logs/build-latest.txt | tail -40`.
  Read more of the file only to diagnose a specific error.
- **Editor / Python readbacks:** print only the values being checked, one line each (`slot 3 = Cat ✔`).
  No whole-object, whole-actor or asset-registry dumps; cap lists (`[:20]`) and print a count.
- **Screenshots:** check behaviour with text readbacks. One small screenshot (scale ≤ 0.5) for the final visual check
  only, or when a text check can't answer the question.
- **Logs:** search, don't read: `grep -E "Error|Warning" Saved/Logs/nomads_v1.log | tail -30`, filtered to the feature's
  category where possible.
- **Code:** read the function or line range you need, guided by the feature notes; don't read whole files to explore.
- **MCP tool lists:** call `describe_tools` for one toolset when needed, not all toolsets.

## 6. Look and packaging
- `r.RayTracing=True` needs `r.SkinCache.CompileShaders=True`. Both are already set in `DefaultEngine.ini`. `[verified]`
- Imported meshes become Nanite; in packaged builds their materials can draw grey until given the Nanite usage flag. `[skill]`
- The Editor's picture isn't the packaged picture. Do a first Win64 package as soon as the level has imported meshes. `[skill]`
- UHT ignores `#if WITH_EDITOR`: an editor-only `UCLASS` (e.g. on `UEditorUtilityWidget`) in the runtime module breaks the packaged build, and Editor-only builds never show it. Put such code in an Editor module, and run a Game-target compile check when writing it.
- Keep agent plugins out of the shipped game with `"TargetAllowList": ["Editor"]`. `[skill]`

## 7. Ideas for later (not decided)
- **Make the game testable by Claude:** give each input a console-variable twin and expose debug state as
  `VisibleAnywhere` properties, so play can be scripted and checked. Needs C++ and a design decision.
- **Fixed random seed** (`game.Seed`-style cvar) so test runs repeat exactly.

## Live Coding patches do not survive an Editor restart (2026-12-21)
Live Coding only patches the running Editor in memory. Until a full build is done, the saved binary is the OLD code. If the Editor restarts, a Live-Coded change is gone (e.g. the nomad outline vanished: `nomads.Outline` cvar missing).
Rule: a session that Live-Codes a change reports it as "UNBUILT: live-patch only". The Producer keeps an "Unbuilt code" line on the board and schedules ONE full rebuild (Editor closed) before the user's eye-check, a commit, or any Editor restart. Verify by script that a new cvar/function exists after relaunch before saying "done".

## Python in the Editor (knowledge-1, 2026-12-21)
No gameplay-tag library in Editor Python: read tags with `tag.export_text()`. A script on disk with top-level await can run via `compile(src, name, 'exec', flags=ast.PyCF_ALLOW_TOP_LEVEL_AWAIT)`.

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- FBX collision helper must be named USP_<mesh node name>_00 (sphere) or UCX_<name>_00 (convex); a mismatched name or a UBX_ box is silently dropped, giving 0 shapes and no warning.
- Test tip: wandering nomads strip all rocks in about 70 s; pin them with set_held_still(True) and release one for gather tests.
- Scripted PIE driver API: pc.select_unit, pc.issue_move_order_to, pc.issue_gather_order (call game code directly, so real mouse input/camera controls are never exercised and need a human).

## Headless Editor tests (2026-12-22, weather-panel-1)
Run PIE + Python checks in a SECOND, windowless Editor, never through the user's window / MCP port 8000 (the second instance just logs "could not bind 8000", harmless). Take `editor.lock` first, delete it after. Tests run in the test copy of the project, `F:/UnrealProjects/Nomads-test`, under its own lock (`Notes/producer/locks.md`, "Two folders").
```powershell
$a=@('F:\UnrealProjects\Nomads\nomads_v1\nomads_v1.uproject','/Game/Maps/Lvl_Gym',
 '-ExecCmds="py F:/path/to/script.py"','-RenderOffscreen','-ResX=1920','-ResY=1080','-unattended','-nosplash','-nosound','-NoSteam',
 '-abslog=F:\path\headless.log','-stdout','-FullStdOutLogOutput')
$p=Start-Process "C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList $a -PassThru -WindowStyle Hidden
```
Poll for the script's result file, then confirm `$p.HasExited` (the script quits with `QUIT_EDITOR`); the user's `UnrealEditor.exe` stays untouched. A run takes about 1.5 min.
- **Use `-ExecCmds="py <file>"`, NOT `-ExecutePythonScript`**: the latter quits the Editor the moment the script returns, so nothing async survives.
- No top-level `await` (that is MCP-only). Pattern: an `async def main()` driven by `unreal.register_slate_post_tick_callback`; a tiny awaitable hands the wake-up time to the callback. Template: `Notes/weather-panel-tests/verify_weather_panel.py`. Script ends with `QUIT_EDITOR`, writes its JSON receipt to a file.
- `LevelEditorSubsystem.editor_request_begin_play()` works in `UnrealEditor-Cmd`. Open the map by putting it on the command line.
- **Never end an Unreal process from a script inside it** (`os._exit`, a timer thread): the likely cause of two `-game` runs that hung at exit on 2026-12-23 and blocked builds until a PC restart. Quit normally (`QUIT_EDITOR`, `quit_game`), also when the script fails; the time limit belongs outside, in `run_headless.ps1`.
- **`-nullrhi` does not tick widgets** (HUD `NativeTick` never runs): fine for logic, wrong for anything the HUD refreshes. Use `-RenderOffscreen` (cheap enough, no window).
- `HighResShot` captures the scene only, no UMG. Offscreen viewport was 1093x624 despite `-ResX/-ResY`, and widget cached geometry was all zeros: UI overlap checks stay an eye-check.
- UE 5.9 Python names drop "Blueprint": `unreal.WidgetLibrary`, `unreal.SlateLibrary`. Bool property `bFoo` reads as `foo`.
- `USlider::SetValue` FIRES `OnValueChanged` when the value differs (engine source). Guard any code that syncs sliders from state.
