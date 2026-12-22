# Nomad Gen Tool morphs

## Status

C++ and Editor Python checks are on disk. Not built or run in Unreal. Claude owns the batched full build and Editor scheduling. No Git writes or changes to pilot-owned files.

## Changed files

- `Genetics/NomadGeneticsConfig.h` — palette and marking weights plus default IDs. Existing configs have empty morph pools and Original defaults.
- `Tools/NomadGenSession.h/.cpp` — one preview appearance, deterministic morph rolls using a separate stream, compatibility filtering, snapshot and dirty tracking. The current preview is not saved with the config.
- `Source/nomads_v1Editor/Private/NomadGenToolWidget.h/.cpp` — palette and marking selectors, effective preview status, roll weights and default controls. Uses the existing biped rig Apply path and leaves preview camera controls alone.
- `Notes/morph-gen-tests/check_session.py` — transient-config checks for body seed parity with morphs disabled/enabled, pool order independence, randomise, resets and invalid picks.

## Build and verification

1. Batch full build with the Editor closed. Open the Gen Tool and select Lagoon / Star on a mixed build. Confirm the palette reaches all parts, effective status makes sense and Reset Camera keeps the morph.
2. Run the Python test from the Editor console using `exec(open(r"F:/UnrealProjects/Nomads/Notes/morph-gen-tests/check_session.py", encoding="utf-8").read())` or load the file as a module and call `run()`.
3. Set nonzero weights in a scratch config or as authorized on the proof asset. Verify Randomise All, then Save to asset / Reset to saved. Keep the preview choice if its IDs remain valid. Check part swap and fallback visually. Script deliberately avoids save tests on shared assets.
4. Spot-check the pilot path in PIE and portrait with the same morph IDs. This change does not wire runtime random morph generation, breeding or save-game integration. The current saved asset data remains unchanged until settings are configured in the Editor.

## Editor module split

- 2026-12-22. Moved `NomadGenToolWidget.h/.cpp` from `Source/nomads_v1/Tools/` into `Source/nomads_v1Editor/Private/`. The window and its preview keep their existing behavior. The Editor module excludes the widget from the Game target's header scan, where its Blutility parent is unavailable.
- Added `Source/nomads_v1Editor/nomads_v1Editor.Build.cs` and `Private/NomadsEditorModule.cpp`. Registered the module in `nomads_v1.uproject` as Editor / Default and added it to `Source/nomads_v1Editor.Target.cs`. Removed Editor dependencies from `Source/nomads_v1/nomads_v1.Build.cs`. The new module uses Blutility and UnrealEd directly. It has no direct use of UMGEditor.
- Added a class redirect in `Config/DefaultEngine.ini` from `/Script/nomads_v1.NomadGenToolWidget` to `/Script/nomads_v1Editor.NomadGenToolWidget` for the existing `EUW_NomadGenTool` asset. Updated the tool and biped notes, including the preview source link. Content/Python has no references to the moved widget class. The session's Python class path stays valid.
- Static Game-target audit found no other Editor-only reflected classes or module dependencies in project runtime source. The session's asset save uses guarded CoreUObject calls, and the portrait's Editor property callback is guarded. The Terminal plugin declares Editor modules. Kept genetics, the generation session, and morph records in the runtime module.
- Code ready, unbuilt. Full Editor build with the Editor closed, then restart and run the existing utility widget to verify parent resolution. Re-run the Game package proof to verify UHT and compilation.
