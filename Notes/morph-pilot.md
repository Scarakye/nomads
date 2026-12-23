# Morph pilot (coat palettes + markings in Unreal)

Session morph-pilot-1 (Opus, batch mode). Source plan: `Notes/art-morph-implementation.md` (+ HTML). Art proof: `F:/3D Modelling/Projects/Nomads/MorphStudies`.
Scope: the plan's visual PILOT in Unreal (import, data, material, resolver, fallback, verification). **Out of the pilot:** genetics/inheritance (still not built). Random rolls (see "Random morphs") and the Gen Tool morph UI (`Notes/art-morph-gen-tool-plan.md`) were added later.

## Status
| Step | State |
|---|---|
| 0. Plan (this note) | done 2026-12-21 |
| 1. Art export (Blender, scripted) | done + verified 2026-12-21 (see "Art export") |
| 2. C++ (Appearance/ + D14 portrait lines) | built 2026-12-22 (Producer, batch-2b, 0 errors) |
| 3. Editor: import, material, data asset | done + saved 2026-12-22 (built 2026-12-22, batch-2b) |
| 4. Verification (script + PIE + stills) | **all 7 PASS** 2026-12-22 (see "Results"); committed (`023fb73`) |

## Decisions (batch mode: logged, not asked)
- **D1 Separate painted copies.** 21 new meshes `SK_Biped_<Kit>_<Part>_Morph` = the current art + UV2 `CoatUV` + UV3 lock code. Originals, `MI_Nomad_*`, `M_Nomad_VertexColor` untouched. **Original look = the original mesh + its own material** (exactly today).
- **D2 Art export by script** into a new folder `F:/3D Modelling/Projects/Nomads/MorphPilot/` (reads MorphStudies + its hash-locked `Input.blend` = current `Biped_Export.blend`; writes nothing in MorphStudies or Biped). CoatUV is regenerated with the proof's own `coats.prepare(cache=True)`, so it matches the approved masks cell for cell.
- **D3 Lock code (plan step 3):** UV3 U constant per face: 0.125 paintable, 0.5 ink (#282038), 0.875 glint (#FFFCF3). Decode thresholds 0.3125 / 0.6875. The Blender `FaceLock` attribute is converted, then dropped (not an FBX contract).
- **D4 UV limit:** skeletal meshes allow exactly 4 UV channels (`MAX_TEXCOORDS = 4`, engine). UV0 grid, UV1 OutlineOct, UV2 CoatUV, UV3 lock: full. Full-precision UVs on the copies (half floats err ~1.6 texels at 3328).
- **D5 Masks as-is:** the proof's 4 packed masks (3328², not a power of two: engine still builds mips, but no streaming). BC7, sRGB off, simple-average mips.
- **D6 Mip clamp:** the proof atlas gives every triangle its own 32 px cell (3 px pad). Below mip 3 cells blur into neighbours, so the material clamps the mask mip (`MaskMaxMip` = 3). Uses the engine's `DDX/DDY` (0 in ray-tracing shaders; project has ray tracing on).
- **D7 Role blend as the plan says:** weights = mask RGB, normalised if the sum > 1, rest = Coat; blend the 4 linear swatches, then the lock overrides. Lit, roughness 0.8 like `M_Nomad_VertexColor`. No "pigment lift" emissive (Blender-only).
- **D8 Data:** one data asset `DA_NomadMorphs` (`UNomadMorphLibrary`): palettes (ID, label, revision, 4 sRGB `FColor`s), markings (ID, label, atlas ID, mask), part profiles (part + trait, painted mesh, atlas, UV indices, lock version, supported markings, validated LOD count), ink/glint colours. Linked from `DA_NomadBipedLookup` > Morph Library (new field), so map, tool and portrait all find it.
- **D9 Not in the pilot (plan marks them future):** seam IDs, required anchors, appearance seed. No save system exists: "reload" = re-apply from the stored record.
- **D10 Shared instances:** one material instance per palette + marking (+ debug view), cached on the library, made once and never changed. Same combination = same instance on every nomad.
- **D11 Explicit selection only, no roll (pilot; random rolls added later, see "Random morphs"):** per-unit record `Appearance > Morph` (default empty = Original), `SetMorph()` (Blueprint/Python), console `nomads.Morph.Set <Palette|Original> [Marking]` (selected nomads, or all when none selected).
- **D12 Walk phase kept** when the torso mesh swaps mid-walk (original <-> painted copy, or a torso re-roll): same skeleton and clip, so the rig re-plays the walk at the same position. Before, a torso change restarted the walk.
- **D13** (pilot only) The Gen Tool preview stayed Original; it now shows the session's morph.
- **D14 Portrait** needs 4 lines in `UI/NomadsPortraitStudio.cpp` (owner portrait-1): pass the unit's record to `Rig.Apply` and add `Rig.GetMorphFingerprint()` to its gene fingerprint. Approved by the Producer 2026-12-21 (portrait-1 told); applied, UNBUILT.

## Runtime (Appearance/)
- `NomadBiped::Resolve` still picks the 7 meshes. Then `NomadMorph::Resolve(choices, record, library)` decides the coat ONCE for the whole assembly (hidden parts ignored: no tail is fine).
- **Fallback order:** (1) record empty / `nomads.Morph 0` -> Original. (2) no library, base material or palette -> Original. (3) any visible part without a valid profile (missing, no mesh, other atlas, other lock version or UV indices, other skeleton, too few UV channels, more LODs than validated) -> Original on the whole nomad. (4) requested marking missing, maskless, other atlas or unsupported by any visible part -> Plain with the chosen palette. (5) Plain unusable -> Original. Each failure is logged once (`LogNomads`, "Morph: ..."); every re-apply retries.
- `FNomadBipedRig::Apply(genes, missing, record = {})`: painted copies + the shared instance on slot 0 when active; otherwise the lookup meshes with overrides cleared. Leader pose, outline overlay and stencil code untouched. Stores the last genes + record, so flipping `nomads.Morph` / `nomads.Morph.Debug` redraws within a frame.
- Readbacks: `GetMorph()` (requested), `GetEffectiveMorph()` (shown), `GetMorphStatus()` ("Lagoon / Star", "Lagoon / Plain (fallback: ...)", "Original (...)").

## Art export (done 2026-12-21)
New folder `F:/3D Modelling/Projects/Nomads/MorphPilot/` (MorphStudies and Biped untouched).
- `Scripts/export_morph.py`: `blender -b "<MorphStudies>/Tools/Work/Input.blend" --python-exit-code 1 -P export_morph.py`. Runs the proof's own `coats.prepare(cache=True)`, turns `FaceLock` into UV3 `LockCode`, exports with the Biped exporter settings to `Exports/<Kit>/SK_Biped_<Kit>_<Part>_Morph.fbx` (21) + `Exports/Audit.json`.
- `Scripts/verify_morph.py` (plain Python, reads the FBXs): **PASS**. Each copy = the original export (geometry, normals, tangents, colours, skin, material, smoothing, UV0, UV1) + UV2 `CoatUV` (inside 0-1, no zero-area faces) + UV3 `LockCode` (one code per face).
- Counts: 10,696 faces; ink 544 + glint 264 faces = 2,424 locked corners (= plan audit); locks on heads only (Cat 158/88, Dog 228/88, Rabbit 158/88).
- CoatUV is bit-identical to the approved proof `Nomad_Morphs.blend` (21 meshes, max diff 0). Source hash `7a7ea596...` = current `Biped_Export.blend`, so the proof masks fit the meshes already in Unreal.

## Editor run order (after the build, with the slot)
Editor Python console; full list in the `morph_pilot.py` docstring. Asset steps need `confirm=True` and refuse to run in PIE.
1. `from NomadsMorph import morph_pilot as mp` then `mp.setup(confirm=True)`: 21 meshes + 4 masks into `/Game/Nomads/Biped/Morph/`, `M_Nomad_Morph`, `DA_NomadMorphs`, lookup link. Nothing saved yet.
2. `mp.check_assets()`: readback receipt (verification 1). Then `mp.save(confirm=True)` (only the pilot's assets + `DA_NomadBipedLookup`).
3. PIE on `Lvl_Gym`: `await mp.pie_checks()` (verification 2-7), `await mp.stills()` (PNG paths for the Advisor).
- The fallback test edits `DA_NomadMorphs` in memory only and restores it from untouched copies, then checks it is intact. `build_config` builds a throwaway genetics config; `DA_NomadGeneticsProof` is never edited.

## Files
| File | Change |
|---|---|
| `Appearance/NomadMorphLibrary.h/.cpp` | NEW: record structs, `UNomadMorphLibrary`, `NomadMorph::Resolve/Fingerprint`, cvars `nomads.Morph`, `nomads.Morph.Debug` |
| `Appearance/NomadBipedLookup.h` | + `MorphLibrary` property |
| `Appearance/NomadBipedRig.h/.cpp` | `Apply` takes the record; status/fingerprint getters; phase keep; switch poll |
| `Appearance/NomadBipedAppearanceComponent.h/.cpp` | `Morph` record + `SetMorph/GetMorph/GetEffectiveMorph/GetMorphStatus`; console `nomads.Morph.Set` |
| `UI/NomadsPortraitStudio.cpp` | D14 patch (approved): include + record read + fingerprint + `Apply(..., Morph)` in `ShowNomad` |
| `Content/Python/NomadsMorph/` (`__init__.py`, `morph_pilot.py`) | NEW folder (this session): import, material, data asset, checks, PIE tests |
| `F:/3D Modelling/Projects/Nomads/MorphPilot/` | NEW folder (this session): `Scripts/export_morph.py`, `Scripts/verify_morph.py`, `Exports/` (21 FBX + `Audit.json`) |
| `/Game/Nomads/Biped/Morph/` | NEW assets: 21 meshes, 4 masks, `M_Nomad_Morph`, `DA_NomadMorphs` |
| `DA_NomadBipedLookup` | Morph Library = `DA_NomadMorphs` |

## Verification plan (plan "Next pilot" 1-3; step 4 is the designer's search test)
1. Import parity per part: 4 UV sets, UV0/UV1 unchanged vs original, lock codes only 0.125/0.5/0.875 and constant per face, ink/glint faces on heads only, slot/skeleton/tangent settings as the originals. Debug role view still.
2. Trio builds (all 21 meshes) Lagoon/Star, Orchid/Bloom, Ember/Tide: right copies + one shared instance each; same combination on 2 nomads = same instance; colour change on one leaves the other unchanged.
3. Swap the left arm mid-walk: walk position continuous, only that part changes. Original <-> morph mid-walk: phase kept.
4. All 54 torso-to-part pairings + no tail + stand/walk: always 7 (or 6) parts, painted copies, no log errors.
5. Fallback: remove a profile / mask / palette in memory in turn -> Original / Plain / Original; restore -> recovers. Off switch: every base slot back to original.
6. Outline band still drawn (stencil + custom depth unchanged on morphed parts); portrait matches the unit after colour-only change (if D14 approved).
7. Cost: mask memory, instance count, frame time 12 units original vs morph. Stills for the Advisor (few, paths in report).

## Results (2026-12-22, Lvl_Gym PIE, 12 nomads; re-run any time with `morph_pilot.py`)
| # | Check | Result |
|---|---|---|
| 1 | Import parity (`check_assets`) | PASS: 0 problems on 21 meshes; locks 9,888 / 544 / 264 = audit; UV0/UV1 = originals; slot 0 = original material; 1 LOD; build settings as D4 |
| 2 | Trio + sharing | PASS: Lagoon/Star, Orchid/Bloom, Ember/Tide each = 7 painted copies + one instance; same combo on 2 nomads = same instance; recolouring one leaves the other |
| 3 | Mid-walk swaps | PASS: left-arm swap changes only Arm_L; walk clip position identical (0.044 s @ 0.93) across arm swap, Original <-> morph torso swap (D12) and colour-only change |
| 4 | 54 pairings + no tail | PASS: 9 builds x 6 parts, 0 misses; no tail = 6 parts, Ember / Tide |
| 5 | Fallbacks | PASS: profile gone -> Original; mask gone -> Ember / **Plain**; marking unsupported -> Ember / **Plain**; Plain unusable too -> Original; palette gone -> Original; restore -> Ember / Tide, library digest identical. Each reason logged once (`LogNomads`, "Morph: ...") |
| 5b | Off / debug switches | PASS: `nomads.Morph 0` -> every nomad original art within 3 frames (0 stale parts); `nomads.Morph.Debug 1` -> debug instance, 0 -> same shared instance back |
| 6 | Outline + portrait | PASS: every part keeps custom depth on + stencil 1; portrait (D14) = unit's meshes + same instance for morph, colour-only change and Original |
| 7 | Cost | 4 shared instances for 12 nomads (one per combo). Masks 15.8 MB each (63 MB for 4). GPU 12 nomads on screen: Original 9.47 / 9.64, morph 9.71 / 9.86, Original again 9.67 / 9.77 ms = ~0.15 ms, within the run-to-run spread (not measurable here) |

Stills (Advisor HTML only): `nomads_v1/Saved/NomadsMorph/stills/trio_{original,morph,debug}_{1100,2500}cm.png` (trio side by side, gameplay camera). Ink/glint are too small to judge at 1,100 cm; lock codes are proven by check 1.

**Test lesson:** `get_editor_property` returns LIVE views of an asset's arrays, so "keep a copy, edit, restore the copy" edits the copy too (first run left `DA_NomadMorphs` broken in memory; repaired + re-saved, never saved broken). The fallback test now rebuilds arrays (`fill_library`) and compares a value-only digest (struct `str()` includes memory addresses).

## Portrait patch (D14, approved + applied 2026-12-21, built + verified 2026-12-22)
In `ANomadsPortraitStudio::ShowNomad`: read `Unit->GetAppearance()->GetMorph()` (no component = empty record = Original), fingerprint = `PortraitGeneFingerprint(Genes) + Rig.GetMorphFingerprint(Morph)`, call `Rig.Apply(Genes, Missing, Morph)`; include `Appearance/NomadBipedAppearanceComponent.h`. No morph set: the fingerprint gains a constant suffix, so portraits re-apply only when genes, record, palette colours or the switches change.

## Random morphs (batch 3, 2026-12-22, hud-morph-2; built, PIE script 13/14 + 1 skipped)
User: "Implement random morph combinations in-game on map start" + cheat button "applies random morph combination to selected nomad(s)". Earlier decision still in force: no inheritance rules, no new parts, just random combinations of the EXISTING palettes / markings.
- **Roll:** `NomadMorph::Roll(Genes, Lookup, Config, Stream)` (`Appearance/NomadMorphLibrary.*`). Same draw order and weighted pick as the Gen Tool's `RollMorph` (palette first, then a marking every VISIBLE part supports; Plain always allowed), same seed domain `NomadMorph::SeedDomain` (0x4D4F5250, "MORP"). Chances come from `DA_NomadGenetics` > Morph > `MorphPaletteWeights` / `MorphMarkingWeights` when set. **While those pools are EMPTY (today) every option is equally likely and Original is never rolled** (the tool itself keeps Original when its pools are empty; a game start where nobody gets a coat would show nothing).
- **Component:** `UNomadBipedAppearanceComponent::RandomiseMorph()` (fresh seed; cheat button, Python), `RandomiseMorphSeeded(int32)` (repeatable; tests), `RandomiseMorphFromStream(FRandomStream&)` (map start). All end in `SetMorph`, so the walk keeps going and the portrait re-applies via its morph fingerprint.
- **Map start:** `ANomadsGameMode::RandomiseMorphs()` after `SpawnTestUnits()`: every `ANomadsUnit` in the world (spawned or hand-placed), sorted by nomad number, one stream per nomad = `MorphSeed ^ SeedDomain ^ index*0x9E3779B1`. `MorphSeed` 0 = fresh each play (the seed is logged: `LogNomads: Random morphs: N nomads, seed S`; set it to repeat a mix). Flag `bRandomMorphsOnStart` (default ON) turns it off: nomads then keep Original.
- **Cheat:** cheat panel button "Random morph" (selected nomads, new roll per nomad per press). Details `Notes/hud-features.md`.
- Parity: for the same genes and a stream seeded `Seed ^ SeedDomain`, `Roll` equals the Gen Tool preview roll when the pools are set. `NomadGenSession::RollMorph` still has its own copy of the logic (not refactored: `Tools/` is the Gen Tool owner's active file); folding it onto `NomadMorph::Roll` is a later tidy-up.
- Assumptions: R1 empty pools = equal chances, no Original (above). R2 morphs apply to all `ANomadsUnit` at start incl. hand-placed ones (the brief said "every spawned nomad"). R3 units without a biped Lookup are skipped silently.
- Result 2026-12-22: 13/14 PASS, flag-OFF check SKIPPED (class-default flip ignored by PIE; verify by hand on `BP_NomadsGameMode`). Test: `Notes/hud-morph-tests/verify_random_morph.py` (PIE twice: flag ON checks + seeded repeat + cheat button on selected only; flag OFF = all Original, restored after).

## Where to tune
| What | Where | Value |
|---|---|---|
| Palette colours (sRGB) | `DA_NomadMorphs` > Palettes > Coat / Light / Deep / Accent (bump Revision) | Lagoon, Orchid, Ember, Dusk (plan table) |
| Ink / eye glint | `DA_NomadMorphs` > Ink Color / Glint Color | #282038 / #FFFCF3 |
| Markings (masks) | `DA_NomadMorphs` > Markings; `T_NomadMorph_*` | Plain, Star, Bloom, Tide |
| Which painted copy per part + trait | `DA_NomadMorphs` > Profiles | 21 rows |
| Mask sharpness at distance | `M_Nomad_Morph` > `MaskMaxMip` | 3 |
| Coat roughness | `M_Nomad_Morph` > `Roughness` | 0.8 |
| A nomad's morph | console `nomads.Morph.Set Lagoon Star` (selected or all); unit Details > Appearance > Morph; `SetMorph` | default Original |
| Off switch | console `nomads.Morph 0/1` | 1 |
| Random morphs at map start (on/off, repeat seed) | `BP_NomadsGameMode` > Random Morphs > Random Morphs On Start / Morph Seed | on / 0 |
| Random morph chances (palette / marking) | `DA_NomadGenetics` > Morph > Morph Palette Weights / Morph Marking Weights (Gen Tool morph tab); empty = equal | empty |
| Random morph on the selected nomads | cheat panel button "Random morph"; or `look.randomise_morph()` / `randomise_morph_seeded(N)` | - |
| Role debug colours | console `nomads.Morph.Debug 1` (Coat grey, Light yellow, Deep blue, Accent magenta, ink red, glint green) | 0 |

## Log
- 2026-12-21: plan written; engine checked (UV limit 4, NPOT mips, DDX in ray tracing).
- 2026-12-21: art export + FBX verify PASS (CoatUV = proof, bit-identical). C++ written (header changes batched: `NomadMorphLibrary.h` new, `NomadBipedLookup.h`, `NomadBipedRig.h`, `NomadBipedAppearanceComponent.h`), statically reviewed, UNBUILT. `morph_pilot.py` written (not run): fixed framing dict name, actor move call, and made the fallback test never edit the saved copies. Waiting: one full build, D14 answer, Editor slot.
- 2026-12-21: D14 approved; portrait patch on disk (UNBUILT). Build goes with timescale-cheat-1's change; Editor queue after the build: morph-pilot-1 first.
- 2026-12-22: full build OK (Producer, batch-2b). Editor was gone when I got the slot (killed ~00:13, no crash); relaunched 00:16. Editor step DONE + SAVED (28 assets: 21 meshes, 4 masks, `M_Nomad_Morph`, `DA_NomadMorphs`, `DA_NomadBipedLookup`). Material compiles (227 PS instr., no shader errors). **Verification 1 PASS** (`check_assets`: 0 problems; locks 9,888/544/264 = audit; UV0/UV1 = originals; slot 0 = original material; build settings as planned). Masks: 15.8 MB each (4 = 63 MB).
- 2026-12-22: PIE verification 2-7 PASS + portrait + cost + 6 stills (see "Results"). Test script fixed twice (live array views; digest without addresses); added `fill_library`, `library_digest`, `portrait_check`, `frame_cost`. End state: PIE stopped, cvars default, 0 unsaved packages, all nomads Original. Nothing committed. Gen Tool plan may start once the Advisor / user approve the pilot.
