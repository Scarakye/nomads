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
- **Saving:** changes aren't saved automatically. Force-save Python-made assets with `only_if_is_dirty=False`. `[skill]`

## 4. Tool calls
- **Don't dump `list_toolsets`** into the conversation (~35 KB). Use `describe_toolsets` on the few you need. `[verified]`
- Tool names drift between versions: check `describe_tools` before calling. `[verified]`
- `CaptureGameViewport`: pass both `world: null` and `maxResolution`; omitting `world` errors. `[skill]`
- Imports: `bReplaceExisting` and `bSave` default to false; a re-import removes sockets (re-add them in the same script);
  `.glb` positions are baked into the mesh, so place imported props at the origin. `[skill]`

## 5. C++ on Windows (once the project has a Source folder)
- Live Coding works on Windows (`LiveCodingToolset`), unlike the Mac setup the skill was written on.
- Function body changes → Live Coding. New classes, `UPROPERTY` fields or headers → close Editor, build, relaunch.
- After the Editor exits, port 8000 can stay unbindable for ~20 s; relaunching too fast gives an Editor with no MCP server.
  Check the log for `unable to bind`. `[skill]`

## 6. Look and packaging
- `r.RayTracing=True` needs `r.SkinCache.CompileShaders=True`. Both are already set in `DefaultEngine.ini`. `[verified]`
- Imported meshes become Nanite; in packaged builds their materials can draw grey until given the Nanite usage flag. `[skill]`
- The Editor's picture isn't the packaged picture. Do a first Win64 package as soon as the level has imported meshes. `[skill]`
- Keep agent plugins out of the shipped game with `"TargetAllowList": ["Editor"]`. `[skill]`

## 7. Ideas for later (not decided)
- **Make the game testable by Claude:** give each input a console-variable twin and expose debug state as
  `VisibleAnywhere` properties, so play can be scripted and checked. Needs C++ and a design decision.
- **Fixed random seed** (`game.Seed`-style cvar) so test runs repeat exactly.
