# Nomad Gen Tool morphs

## Status

C++ and Editor Python checks are on disk. Not built or run in Unreal. Claude owns the batched full build and Editor scheduling. No Git writes or changes to pilot-owned files.

## Changed files

- `Genetics/NomadGeneticsConfig.h` — palette and marking weights plus default IDs. Existing configs have empty morph pools and Original defaults.
- `Tools/NomadGenSession.h/.cpp` — one preview appearance, deterministic morph rolls using a separate stream, compatibility filtering, snapshot and dirty tracking. The current preview is not saved with the config.
- `Tools/NomadGenToolWidget.h/.cpp` — palette and marking selectors, effective preview status, roll weights and default controls. Uses the existing biped rig Apply path and leaves preview camera controls alone.
- `Notes/morph-gen-tests/check_session.py` — transient-config checks for body seed parity with morphs disabled/enabled, pool order independence, randomise, resets and invalid picks.

## Build and verification

1. Batch full build with the Editor closed. Open the Gen Tool and select Lagoon / Star on a mixed build. Confirm the palette reaches all parts, effective status makes sense and Reset Camera keeps the morph.
2. Run the Python test from the Editor console using `exec(open(r"F:/UnrealProjects/Nomads/Notes/morph-gen-tests/check_session.py", encoding="utf-8").read())` or load the file as a module and call `run()`.
3. Set nonzero weights in a scratch config or as authorized on the proof asset. Verify Randomise All, then Save to asset / Reset to saved. Keep the preview choice if its IDs remain valid. Check part swap and fallback visually. Script deliberately avoids save tests on shared assets.
4. Spot-check the pilot path in PIE and portrait with the same morph IDs. This change does not wire runtime random morph generation, breeding or save-game integration. The current saved asset data remains unchanged until settings are configured in the Editor.
