# Morphs in the Nomad Gen Tool — built

Carried out; current state: [Tool guide](nomad-gen-tool.md) (controls) and [morph-pilot.md](morph-pilot.md) (coats).

[Tool guide](nomad-gen-tool.md) · [Coat art and swatches](art-morph-implementation.md) · [Runtime and fallback rules](morph-pilot.md)

## Designer controls

The palette and marking selectors show the requested coat. The status line reports what the preview rig can display. Selecting Original clears the marking. A part swap keeps the coat request, so a marking that fell back to Plain can return when the compatible part comes back.

| Control | Effect |
| --- | --- |
| Ears / horns (one slot under Default parts) | Legacy uses the baked head. Bare shows the clean head alone. Family Native, Crescent and LeafCrescent add one fitted set. A head swap keeps the request and displays Legacy if the fit fails. |
| Use as morph default | Copies the requested palette and marking to the configuration defaults. |
| Morph roll weights | Sets relative chances by ID. Zero removes an entry. Negative and non-finite values are rejected. |
| Randomise All | Rolls the name and body, then a single coat and one compatible head set. Refreshes the preview once. |
| Reset to saved | Restores the saved rules, traits, weights and defaults. Keeps the name and valid preview morph IDs, cleans up invalid slots and uses the default if the selected IDs no longer exist. No reroll. |
| Save to asset | Saves the configuration and updates the clean snapshot after success. The preview character stays in the session. |

The selectors read the shared palette and marking library. The tool edits generation settings on the genetics config. Palette colours, masks and the 29 mesh profiles live in `DA_NomadMorphs`. Reset Camera only changes the view.

## Generation rules

`UNomadGenSession::RandomiseGenesSeeded` keeps the name and body random stream intact (the optional wing slot rolls on its own stream too). It uses separate streams for the coat (`Seed ^ 0x4D4F5250`) and head set (`Seed ^ 0x54313901`). The same seed and unchanged inputs reproduce the choices. Body, coat and head set are ready before `OnGenesChanged`.

1. Start with valid configured defaults or Original. Draw the palette first using sorted eligible IDs and positive finite weights. With no weighted candidate, keep the default. Original ends the coat draw.
2. Plain is always a candidate. Other markings need a mask on the library atlas and support from every visible part among the seven base choices. With no weighted candidate, keep an eligible default marking, otherwise use Plain.
3. Draw uniformly among compatible Bare, family Native, Crescent and LeafCrescent in that order. Legacy is a manual choice and the fallback when nothing fits. The primary Head gene holds `HeadAccessoryId`.
4. `NomadGenToolWidget.cpp` passes the genes and versioned coat request to `FNomadBipedRig::Apply`. The rig checks paint support again on the actual shape, including any visible HeadAccessory. The whole coat can fall back to Plain or Original without overwriting the request.

**Empty pools differ in gameplay.** With empty weights and no defaults the tool shows Original. Map start and the cheat draw evenly from library palettes and eligible markings. Gameplay needs a positive weight for Original to enter a populated palette pool. Saving specific preview characters, save-game persistence, breeding and mutation remain outside the tool.

## Verification

- [Session checks](morph-gen-tests/check_session_headless.py) passed [23/23](../nomads_v1/Saved/QA/gen-session/result.json) using a transient configuration. They cover seeded body parity, pool order, weighted rolls, invalid IDs, dirty state and reset. [Interactive script](morph-gen-tests/check_session.py) uses scratch data too.
- [Build 3 head-set checks](ms2-anatomy-tests/verify_t19.py) passed [91/91](../nomads_v1/Saved/QA/ms2-anatomy/t19.json) across assets, session and PIE. The 256 seeded comparisons preserved earlier body and coat hashes and reached all 12 family/set choices. Coverage alone does not establish equal frequency.
- The scripts do not click the Ears / horns menu or exercise real asset save failures. Visual preview changes, camera reset, tall-set portrait framing and removed-selection reset remain manual checks. [QA details](qa.md)
