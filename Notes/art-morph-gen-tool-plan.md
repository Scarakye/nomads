# Morphs in the Nomad Gen Tool

**Status: built** (`Tools/NomadGenSession.*`, `NomadGenToolWidget.cpp`; summary in `Notes/nomad-gen-tool.md`). The text below is the plan it was built from. Random morphs for gameplay nomads are built in the game mode (`morph-pilot.md`); saving them across a reload is not, as there is no save system.

Next implementation step after the [coat morph pilot](art-morph-implementation.md). Reuse its appearance resolver and its original-material and Plain fallbacks in the tool, gameplay and portrait.

## What the designer sees

Add a Morph section beside the body-part controls. Show the current palette and marking by name with two selectors, including Original and Plain. Apply edits immediately to all visible parts without changing the name, genes, camera or animation phase. If a marking cannot display on the current assembly, show the requested marking and the effective Plain fallback separately. Keep the requested choice so swapping back to compatible parts restores it.

| Action | Expected behaviour |
| --- | --- |
| Randomise All | Roll the name and body genes as today, then roll one morph for the assembled nomad. Select from configured palette weights and eligible marking weights. Refresh once after both the genes and morph are set. |
| Seeded generation | Same seed, config revision and generator version produce the same genes and morph IDs. Keep the existing body random stream unchanged. Derive a separate deterministic morph stream from the same seed using a stable domain identifier. The seeded genes action leaves the name unchanged, as today. |
| Reset to saved | Restore saved config rules, trait definitions and morph pool/default settings. Keep the current preview name and any still-valid selected morph IDs. Apply existing slot cleanup, revalidate the morph, and fall back to the saved default if its IDs were removed. Do not reroll. |
| Save to asset | Save the morph settings alongside the existing config. Refresh the snapshot only after successful save. The current preview character stays session-only. |
| Change body part | Keep the selected morph. Resolve compatibility again without a reroll or camera reset. |

## Implementation

1. Add a versioned morph configuration with stable palette and marking IDs, weights, and an explicit default. Missing configuration uses Original. Exclude zero-weight and missing entries from random generation. Sort eligible IDs deterministically before the weighted draw. Use Plain when there is no compatible weighted marking. Save requested IDs for generated gameplay nomads so reload does not reroll them. Leave breeding and mutation out of this step.
2. Extend `UNomadGenSession` with the preview appearance and make generation set it before broadcasting the existing refresh event. Include tool-editable morph configuration in `TakeSnapshot`, dirty checking, and `ResetToSaved`. Keep shared palette and marking source assets read-only from this UI so reset has a clear scope. If designers later need to save a specific preview character, add a separate preset action.
3. Wire `NomadGenToolWidget` to refresh the controls and preview together. Reuse the pilot appearance resolver and rig path. Preserve Reset Camera behaviour, preview lighting, pose and existing outline handling. Ensure selecting a colour or marking refreshes the portrait when the same appearance is used in-game.

## Acceptance checks

- Compare existing seeded body results before and after enabling morphs. Repeat seeds across separate sessions and after reordering the morph pool. IDs should match for the same logical config.
- Randomise All updates name, genes and morph together, and never rolls per body part. Verify zero-weight exclusion and no-eligible-marking fallback.
- Edit weights and defaults, check dirty state, reset and verify saved settings and valid preview choices. Repeat with a removed selection and with a save failure. Check that Reset Camera only moves the camera.
- Swap a part with incompatible marking support and swap back. Check Plain fallback and recovery, mid-walk phase, and parity between the tool, Gym and portrait. Load an older config or saved nomad without morphs and confirm Original.

The weighted selection rules, reset treatment of a valid preview choice and use of a separate seeded stream are proposed defaults for this implementation step.
