# Look-dev (visual comparison tooling)

Owner: look-dev-1. Taking over the `NomadsLook` Python prototype (ChatGPT advisor). **Tooling only: no art direction is decided.**

## Status (2026-12-21)
- Phase 1 done (no Editor): notes + code reviewed, 7/7 offline tests pass (`python -B nomads_v1/Content/Python/NomadsLook/test_offline.py`).
- User approved (via Producer, 2026-12-21: "Yes, test the full pass including outlines"): PIE tests AND creating `M_NomadInk`. Lvl_Gym stays unsaved.
- **Run order once I hold the slot:** (1) PIE stopped → `setup_ink.create(confirm=True)`, wait for shaders; (2) fresh PIE → `await look.capture("standard", width=2.5)` (one set only); (3) end PIE without saving; (4) send PNG paths to the ChatGPT Producer, report to the Producer.
- Waiting for the Editor slot (queue: cheats-fixes-1 → me → biped-code-1 smoke test).

## Live results (2026-12-21, Editor slot released after this)
- `setup_ink.create(confirm=True)` OK: `/Game/Nomads/LookDev/M_NomadInk` saved (masked, two-sided, unlit; WPO/mask/emissive connected, verified by readback). Only asset saved; `Lvl_Gym` untouched.
- Fresh single-player PIE, `await look.capture("standard", width=2.5)` OK. Output: `nomads_v1/Saved/NomadsLook/20261221_181118_193567_standard/` with `01_baseline.png`, `02_after.png`, `03_outline.png`, `04_grey.png`. PIE ended unsaved.
- Receipt: lights 1 sun + 1 sky; terrain recoloured Ground 7, Tier 2, Ramp 4, Wall 5, TallWall 1, UTrap 3, Pillar 3, Overhang 5, Canyon 2, Pit_Floor 1, Pit_Ramp 1, Water_Floor 1; **outlines 84 parts**.
- Not matched: `Grass` (0), `Water_Surface` (0): labels differ or none in view. Check before judging grass.
- Eye check of 02 vs 03: ground/light change is clear; at standard zoom (2500 cm) the 2.5 cm outline is **not visibly distinct** on the small nomads. Try `width=5..8` or `capture("close", width=2.5)` in a new PIE.
- Colourful squares/blue pad are gym marker meshes with their own materials (not in allowlist, by design).

## Fix round: grey shot was still coloured (2026-12-21, offline)
- **Cause (engine source, `LevelTick.cpp:1848`):** `UpdateCameraManager` runs only when NOT paused, and it is what copies the camera component's post-process grade into the view. `capture` paused first, so `grey()` and apply's colour grade (gain, contrast, saturation, exposure bias) never reached the screen. Lights and materials do show because the renderer reads them directly. So `02_after`/`03_outline` had lights + palette but **no camera grading**.
- **Fix:** freeze with `set_global_time_dilation(w, 0.0001)` instead of `set_game_paused`; restore the previous value in `finally`. The world still ticks, so grading applies; units move ~10,000x slower (effectively still).
- **Self-check:** `capture` measures `04_grey.png` (stdlib PNG decoder, ~1 s) and returns `grey_check` + `warnings`. On the old shots it reports 98% coloured, matching the QA finding.
- Shot wait now needs the file size stable for one poll (avoids reading a half-written PNG).
- Tests: 8/8 (new: grey check on synthetic PNG filters 0-4, RGB/RGBA; freeze-not-pause; receipt warning).
- **Caveat:** eye adaptation advances with dilated time, so a non-zero `exposure` may not settle while frozen. Default 0.0 is unaffected. Check in the retest.
- **Retest plan (needs slot):** one fresh PIE: `await look.capture("standard", width=5)` (earlier was 2.5); confirm `grey_check.ok`, check that 02 now shows the warm gain; end PIE unsaved.

## Retest result (2026-12-21, slot released afterwards)
- Folder: `nomads_v1/Saved/NomadsLook/20261221_181713_580349_standard/`: `01_baseline`, `02_after`, `03_outline` (**5 cm**), `04_grey`, `05_outline_2p5` (2.5 cm, taken in the same PIE after the capture).
- **Grey fixed:** `grey_check` ok, 0.0% coloured pixels, no warnings. Eye check: clean greyscale. Camera grading now applies (02 vs 01 shows the grade).
- Outline: still 84 parts at 5 cm. At standard zoom the line is **still hard to see** on the small nomads (dark ink against grey/orange fur); it reads best on the dark shadow side. Next to try if wanted: close zoom, or 8-10 cm (limit 10), or a lighter/coloured ink.
- PIE ended unsaved; `Lvl_Gym` unsaved; no other assets saved.

## Implementation (look-dev-2)
**CP1 DONE 2026-12-21: Live Coding compiled OK, `MI_NomadInk` created + saved (Width 5), PIE checked, slot released.**
- PIE readback: 84/84 mesh parts had the ink overlay (Cat, Dog, Rabbit all present); `nomads.Outline 0` -> 0 overlays, base materials `MI_Nomad_Cat/Dog/Rabbit` unchanged; `1` -> 84 again.
- Captures: `nomads_v1/Saved/NomadsLook/cp1_outline_5cm/` (`standard|close` x `outline_on|off`). Close zoom: thin dark line visible; standard: subtle (same as earlier finding). Not checked: crowded frame-time, dog ears by eye, spawn after a live re-roll.
- Live Coding adds a patched module: a full rebuild is still advisable before commit.
(Original plan notes below.)
- Design: no header change. All in `Appearance/NomadBipedRig.cpp` (file-local helper `SyncOutline`).
  - Overlay = one shared `/Game/Nomads/LookDev/MI_NomadInk` (instance of `M_NomadInk`, Width 5, Ink 0.032/0.043/0.052). Missing asset = no outline, no error (nullable).
  - Set in `Apply` (spawn + every appearance rebuild) and re-checked in `UpdateMotion` (cheap pointer compares) so the switch works live.
  - Only touches an EMPTY overlay slot or one already holding the ink family; any other overlay is left alone. Only parts with a mesh, only on `ANomadsUnit` owners (gen-tool preview is unaffected). Base materials never touched.
- Switch: console variable `nomads.Outline 1|0` (default 1).
- Asset: `setup_ink.create_instance(confirm=True)` (PIE stopped).
- Needs: compile (`.cpp` only: Live Coding if it holds, else Editor closed + rebuild).

**CP2: Gym preset (user approved 2026-12-21; saves `Lvl_Gym` + new assets only). Provisional values, user eye-checks in own PIE.**
Exact changes (script `gym_preset.apply(confirm=True)`, editor world, PIE stopped):
1. Terrain: 12 kinds x their actors (Ground 7, Tier 2, Ramp 4, Wall 5, TallWall 1, UTrap 3, Pillar 3, Overhang 5, Canyon 2, Pit_Floor 1, Pit_Ramp 1, Water_Floor 1 = 35 actors) get ALL slots replaced by new `/Game/Nomads/LookDev/Terrain/MI_Look_<Kind>` (parent BasicShapeMaterial, `Color` = `PALETTE`). Originals were `MI_PrototypeGrid_*`.
   NOT changed: `GYM_Grass_*` (60 `BP_Grass_C` resource actors, own `MI_Gym_Grass`), `Water_Surface` (no such actor), POI/marker meshes.
2. Sun (`DirectionalLight`, already Movable): intensity 6.0 -> 4.0, source angle 0.7357 -> 3.0, colour -> (1, .86, .68) linear. Temperature setting untouched.
3. Sky (`SkyLight`, already Movable, real-time capture): intensity 1.0 -> 1.2, colour -> (.72, .85, 1), recapture.
4. Grade: new unbound `PostProcessVolume` labelled `LOOK_Grade`: exposure bias 0.0, contrast 0.96, saturation 1.04, gain (1.025, 1.0, 0.98). Level-only, so other maps unaffected.
- **APPLIED + `Lvl_Gym` SAVED 2026-12-21.** Readback: Ground = `MI_Look_Ground`, sun 4.0/3.0, sky 1.2, grade volume unbound with 0.96/1.04/1.025. No PIE capture (user checks by eye). Not verified: grade reaching the live gameplay camera, sky capture look, grey shot.
- Originals stored in `Content/Python/NomadsLook/gym_original.json` (written before the first change).
- **Revert:** `gym_preset.revert(confirm=True)` then save `Lvl_Gym` (or discard: just don't save / `git checkout` the level). Quick grade off: untick `Enabled` on `LOOK_Grade`.

## Outline fix round 2 (user: face parts outlined, gaps)
- **Step 1 = review captures only, no runtime/art change.** Script `NomadsLook/outline_review.py` (written, offline-tested, NOT run in Editor yet): `await outline_review.review()` in a fresh PIE. One frozen all-Dog unit, close camera (arm 300), 4 yaw angles x variants A ink-off / B current 5 cm / C bright magenta ink / H Dog hidden. Eye adaptation + Dog shadows off during the run; everything restored in `finally`.
- Mock-up D: `python -I -B outline_review.py mockup <folder>` (stdlib only, no new dependency): merged silhouette mask = A minus H, outside-only flat band of 1/2/3/4/6 px on the A frame -> `yawNNN_D_band_Npx.png`. Art-direction still only; no pixel-to-cm match yet (Advisor picks the width that matches the clean crown).
- Current implementation stays selectable (`nomads.Outline 1` + `MI_NomadInk`; `UseSmoothed` OFF gives the old vertex-normal hull).
- Output goes to `Saved/NomadsLook/outlinereview_<time>/`. Nothing saved in the project.
- **RUN 2026-12-21 20:06:** `Saved/NomadsLook/outlinereview_20261221_200641/` = 36 PNGs: per yaw 0/90/180/270: `_A_off`, `_B_5cm`, `_C_bright`, `_H_hidden`, and `_D_band_{1,2,3,4,6}px`. Unit `BP_NomadsUnit2` (mixed genes: no unit had all 7 Dog parts in this roll, the script picks the most Dog parts, Dog head preferred). Camera is the fixed top-down gameplay camera at arm 300, so "views" are the unit turned 0/90/180/270, not a true side view. Other units still creep (time dilation 0.0001), so the D bands show a few stray dots next to them. The Dog's own mask is clean. Eye-adapt + shadows were off for the Dog only; slot released, PIE ended, Lvl_Gym untouched.

## Exterior screen-space band: RESULT (away mode, 2026-12-21 ~20:20-20:45). Band is now the DEFAULT outline in Lvl_Gym.
**Done:** full build OK; `M_OutlineBand` + `MI_NomadBand` created and saved; band added to the `LOOK_Grade` PostProcessVolume blendables and **`Lvl_Gym` saved** (the only level-side change); `DefaultEngine.ini`: `r.CustomDepth=3` (RendererSettings) and `[SystemSettings] nomads.OutlineBand=1`; Editor restarted to apply. Slot released.
**Judgement (assumption, logged):** band is clearly better than the hull on the user's complaints (my own shots in `Saved/NomadsLook/band_test/`): no face rings or internal lines, no gaps, one clean exterior line; at standard 2500 zoom 3 px is crisp where the 5 cm hull was nearly invisible. So default = band. Fresh-session readback: cvars band 1 / shared 1 / hull 1 / `r.CustomDepth` 3; 84/84 parts write stencil 1; 0 hull overlays; band 0 brings 84 hull overlays back.
**Shared vs per-unit (seen):** shared merges touching nomads (no line between them); per-unit draws a line on the farther one. Default = shared (simplest). Change: `nomads.OutlineBandShared 0`.
**NOT verified (be honest):** no-ink-through-wall depth reject (my wall test did not frame the wall; logic is on paper only), terrain occlusion, GPU cost, stand vs walk, profile nose from the side, width at other resolutions (WidthPx is real pixels, so it thins out at 4K).
**What the user should eye-check:** gameplay zoom outlines (is 3 px right? tune `WidthPx` on `MI_NomadBand`), nomads walking behind walls/rocks (no ink on the wall, no outline through it), two touching nomads (merged is intended), nose/ears in profile, crowded group, frame time.
**Revert:** hull back = set `nomads.OutlineBand=0` in `DefaultEngine.ini` [SystemSettings] (or console `nomads.OutlineBand 0`); band off completely = also untick `LOOK_Grade` blendable / remove `MI_NomadBand` from it (Lvl_Gym), and `r.CustomDepth=1`. Files changed: `NomadBipedRig.cpp`, `DefaultEngine.ini`, `Lvl_Gym`, new `M_OutlineBand`/`MI_NomadBand`, `setup_band.py`.
**Where to tune:** `MI_NomadBand` (`WidthPx` 3, `Bias` 20 cm, `Opacity`, `InkColor`); `nomads.OutlineBandShared`; environment later = a new instance of `M_OutlineBand` (needs a per-instance stencil range so environment and nomads don't share a mask).
(Original plan text below.)
- **Approach:** the assembled nomad writes **custom stencil** (all 7 parts); a **post-process material** (`M_OutlineBand`, After Tonemapping) inks a pixel when a ring neighbour (radius `WidthPx`, 16 taps per ring) belongs to a nomad with a different stencil. Depth reject: neighbour must be visible there (custom depth <= scene depth + `Bias`) and not behind what this pixel shows; a nomad pixel hidden by nearer scene geometry counts as scene (no ink through walls). Exterior only: no inner lines, no face rings.
- **Shared vs per-unit:** `nomads.OutlineBandShared 1` = stencil 1 for everyone (touching nomads merge, no line between them); `0` = stencil `1 + UniqueID % 200` per unit (touching nomads get a line on the farther one). Compare both.
- **Baseline kept:** `nomads.OutlineBand 0` (default) = today's hull (`nomads.Outline 1`, `MI_NomadInk`). Band on turns the hull OFF so the hull cannot pollute the mask.
- **Per-instance tuning:** `MI_NomadBand` (`WidthPx` 3, `Bias` 20 cm, `Opacity`, `InkColor`). Environment later = another instance of `M_OutlineBand` with its own values and its own stencil filter (not built yet; needs a per-instance stencil range parameter).
- **Files touched:** `Appearance/NomadBipedRig.cpp` only (CVars `nomads.OutlineBand`, `nomads.OutlineBandShared`; `SetRenderCustomDepth` + `SetCustomDepthStencilValue` in `SyncOutline`; hull wanted only when band off). **No header change, but C++ = full build with Editor closed.** New assets: `/Game/Nomads/LookDev/M_OutlineBand`, `MI_NomadBand` (`setup_band.create(confirm=True)`). No level change: for the prototype `setup_band.enable(...)` adds the instance to the PIE camera's post-process in memory.
- **Project setting needed (not changed yet, shared file):** `r.CustomDepth` is 1 (depth only); stencil needs 3 (`Enabled with Stencil`) in `Config/DefaultEngine.ini` `[/Script/Engine.RendererSettings]`. The prototype sets it at runtime by console (`r.CustomDepth 3`) so no ini edit is needed to test. Keeping the band means asking the Producer for that ini line, plus deciding the permanent hookup (camera pawn C++ or the `LOOK_Grade` volume in Lvl_Gym).
- **Open risks to verify in Editor:** custom HLSL compiles (scene texture ids `PPI_*`, stencil read from `.r`, `View.BufferSizeAndInvSize`); stencil written by skeletal parts incl. Leader-Pose followers; cost of 48 taps at 3 px (GPU time via stats); width in px vs 2500 cm gameplay zoom (assess before choosing thickness); profile nose, stand/walk, overlapping units, terrain occlusion, no neighbour speckle.
- **Plan after build:** (1) create assets, (2) PIE readback + own checks on matched shots (reuse `outline_review.py` with `enable()` instead of the hull) incl. shared vs per-unit with two touching nomads and a wall, (3) report to the Advisor.

## Diagnosis: "no outline at all" (user PIE, 2026-12-21)
**Cause:** the outline C++ (`NomadBipedRig.cpp`) was only ever applied by Live Coding. The Editor was restarted since (log opened 19:44; my patch was earlier), so the loaded module is the old build: console variable `nomads.Outline` does not exist (`SearchCVars` empty). Assets are fine (`MI_NomadInk` Width 5, `UseSmoothed` ON, `M_NomadInk` used-with-skeletal-mesh true), but nothing assigns the overlay.
**Fix:** one full rebuild with the Editor closed (user closes it). No code change needed. Then verify in PIE: cvar exists, 84/84 overlays.
**Lesson:** a Live Coding patch does not survive an Editor restart; any `.cpp` that matters must be rebuilt before the user's next session.

## Fix round: smoothed outline normals (user 2026-12-21: "Go with smoothed outline normals"; env assets later, balanced differently)
**Status 2026-12-21: ROLLED OUT. All 21 parts re-imported with UV1 outline normals; `MI_NomadInk` `UseSmoothed` = ON (saved). Slot released.**
- Import: `NomadsLook/biped_import.py` (`reimport`, `rollout(species, confirm=True)`, `snap`, `uv_report`). Legacy FBX importer (`Interchange.FeatureFlags.Import.FBX 0`), NORMALS AND TANGENTS imported, same shared skeleton, re-imported over the same paths. Backups of the old assets: scratchpad `bak/` (also in git HEAD).
- Per-part readback (21/21): material slot, sockets, skeleton, LOD count unchanged; 2 UV sets; UV1 decodes to the upper hemisphere (98-100% of vertices; the rest are hard-edge corners); no extra assets created.
- **Tangents:** after import the mesh build setting `Recompute Tangents` was still TRUE (also on the old assets), so the engine would have recomputed. Set to FALSE (+ `Recompute Normals` false, `High Precision Tangent Basis` TRUE) on all 21 by `set_tangent_build`. Per-section skin-cache recompute was already off. Any FUTURE re-import must run `set_tangent_build` again.
- **Tangent parity:** checked by eye in my own PIE shots (Saved/NomadsLook/cp3_dog_head/): old vertex-normal outline on a Dog Head = fractured dashes; smoothed = one clean closed loop. Wrong tangent frame would have skewed it. Crowd shot `rollout_check.png`: clean outlines on Cat/Dog/Rabbit.
- PIE readback: 84/84 overlays, `nomads.Outline 0` -> 0, `1` -> 84.
- UV0 is now a triangle-chart layout; materials use vertex colours so they look the same (seen in the shots).
- New meshes without UV1 must NOT use the `UseSmoothed` instance (they decode (0,0) to garbage): use a separate instance with the switch OFF.
- `M_NomadInk` rebuilt in place (same path; `MI_NomadInk` Width 5 kept). Graph: UV1 -> Custom HLSL oct-decode ([0,1] -> [-1,1], `z = 1-|x|-|y|`, fold, normalize) -> Transform Tangent->World -> Normalize -> StaticSwitch `UseSmoothed` (True = this, False = `VertexNormalWS`) x `Width` -> WPO. Mask = back faces (unchanged), Ink = emissive (unchanged). Built by `setup_ink.upgrade(confirm=True)`.
- **`UseSmoothed` is OFF** on `MI_NomadInk` (current meshes have no UV1). After the re-import: set it ON on that instance only (Details > Static Switch Parameters, or `lib.set_material_instance_static_switch_parameter_value`). Environment: make a new instance of `M_NomadInk` with its own Width/Ink and the switch ON only once those assets carry UV1.
- Checks done: shader compiled with the switch ON (no errors in log), switched back OFF + saved; PIE readback 84 / 0 / 84 for `nomads.Outline` on / off / on. Switch-ON look NOT seen (no mesh has UV1 yet).
- **Import parity check (ready for when FBXs arrive):** per part after import: (1) UV channel count >= 2 (SkeletalMeshEditorSubsystem; search `dir()` for the uv-count call), (2) UV1 values survive: compare a few vertices vs the Advisor's Blender report (encoded pair, no V flip; decode in Python, |n| = 1 +/- 0.01), (3) UV0 unchanged, vertex colours still present, (4) mesh paths + material slot 0 unchanged so lookup rows resolve, (5) PIE: 84/84 overlays, `UseSmoothed` ON, then user eye-checks hard edges and walk/stand. A tangent-frame mismatch (outline pointing inward/skewed) is the likely failure: the doc says only Unreal can show it, so the user's eye-check is the real test.
Plan:
- Parent material reusable: keep `M_NomadInk` (path unchanged so `MI_NomadInk`, the C++ path and old captures keep working). Params per instance: `Width`, `Ink`, plus balance params when needed (e.g. `WidthScale`/distance fade, `SmoothBlend` 0..1 = vertex normal vs smoothed).
- Instances: `MI_NomadInk` (nomads, 5 cm, existing) and later e.g. `MI_EnvInk`. C++ only knows `MI_NomadInk`; an environment user would reference its own instance (no C++ change for the material itself).
- Normal source: the channel in the Advisor's doc, fallback to `VertexNormalWS` when absent (switch via a static/lerp on a "has channel" param, or a mask the asset's data gives).
- Open point for the doc: smoothed normals stored in a UV set/vertex colour are NOT skinned by the GPU, so the material must rebuild the world normal from them (tangent-space encoding through the skinned tangent basis). Ask the Advisor which encoding (object-space vs tangent-space) the FBX uses.
- Re-import: 21 parts, same settings as `biped-art-handoff.md` step 1 (scale 1, scene conversion, imported normals + vertex colours Replace, keep bind pose, no anim/material/texture/physics asset), onto the existing shared Skeleton, `bReplaceExisting`. Material slot 0 must stay the same. Check extra UV channels import (Max UV channels / "Keep UVs"), and that mesh asset paths are unchanged so `DA_NomadBipedLookup` rows stay valid.
- Verify by readback only (user eye-checks): 21 meshes load, UV channel count >= 2, lookup rows still resolve, overlay still 84/84, `nomads.Outline 0/1` works.

## What exists
- `Content/Python/NomadsLook/__init__.py`: `zoom`, `apply`, `grey`, `outline`, `capture`. Importing changes nothing.
- `setup_ink.py`: one-off creator for `/Game/Nomads/LookDev/M_NomadInk` (not run).
- `test_offline.py`: mock-based tests, no Editor.
- Review page: `Notes/visual-review.html` (pick/drop PNGs, split slider, grey + small toggles).

## Review findings
Checked against engine source (UE 5.9) and project C++:
- **OK** `Shot -NoSuffix filename="..."`: `UGameViewportClient::HandleScreenshotCommand` parses `filename=` and `nosuffix`.
- **OK** Zoom maths: `Zoom(-far/step)` pushes the target to max, then `Zoom((far-d)/step)` lands exactly on `d`. Presets 1100/2500/4600 sit inside Min 800 / Max 6000 of `NomadsCameraPawn`.
- **OK** API names exist and are BlueprintCallable: `SetLightSourceAngle`, `GetOverlayMaterial`, `RecaptureSky`, pawn `Zoom`; `ZoomStep/MinArmLength/MaxArmLength` are UPROPERTYs.
- **Outline graph logic OK on paper:** `1 - TwoSidedSign` is 0 on front faces, 2 on back faces; the masked clip hides front faces and the backs are pushed out along the vertex normal (inverted hull).
- **Changed:** `_lighting` now calls `recapture_sky()` on the SkyLight (one line). Reason: lights become movable only in PIE, a static sky capture might not refresh. Harmless if not needed.

## Live risks (cannot be checked offline)
1. Top-level `await` + `asyncio.sleep` in `execute_python` (lessons note says it works).
2. Gym actor labels: receipt `terrain` counts must be non-zero, especially `Ground`. Zero = labels differ, fix the allowlist.
3. `Shot` must produce a file while the game is paused.
4. If a step fails mid-capture, `finally` leaves grey off and the game unpaused, but the palette/lights stay; end PIE to discard.
5. Outline overlay quality (seams, shadows) is untested until Phase 3.

## How to open the review page
Open `F:\UnrealProjects\Nomads\Notes\visual-review.html` in a browser, then load `01_baseline.png` / `02_after.png` (and 03/04) from `Saved/NomadsLook/<timestamp>_<preset>/`.

## Where to tune
| What | Where |
|---|---|
| Ground/scenery colours | `PALETTE` in `NomadsLook/__init__.py` (linear RGB) |
| Zoom distances | `ZOOM` in `__init__.py` |
| Sun / fill / softness / exposure | `look.apply(sun=, fill=, softness=, exposure=)` |
| Outline width / colour (permanent) | `MI_NomadInk` > `Width` (cm, 5 = approved) / `Ink`. Not created yet |
| Outline on/off | console `nomads.Outline 1|0`; or delete/clear the asset path |
| Outline width / colour (PIE experiment) | `look.outline(cm, (r,g,b))` |

## Outline band refinement round (2026-12-21)
User feedback: outline jitters even when still; too stark/black; too thick at max zoom.

**What changed (all in `M_OutlineBand` / its instances; no C++/level change)**
- **Jitter fix:** the band now runs at `BL_SCENE_COLOR_BEFORE_DOF` (was after tonemapper). After the tonemapper, TSR has not resolved the stencil/depth the band samples, so the edge shimmered. Measured stationary changed pixels/frame: after-tonemap 738-1708, BeforeDOF 16-42 (no-outline baseline 19-38).
- **Distance width (1080p-normalised, scales with viewport height):** 3 px @1100 cm, 2 @2500, 1 @4600, 0.75 @6000; fractional coverage = anti-aliased, no popping.
- **Colour:** warm charcoal ~#51473F at 75% opacity (default, `MI_NomadBand`); cool slate ~#3F4A55 alternative (`MI_NomadBand_CoolSlate`). Scene colour at BeforeDOF is pre-exposed, so the shader multiplies `InkColor` by `View.PreExposure`; `InkColor` values are scene-linear tuned by measurement (not literal sRGB).
- Still exterior-only, occluded by nearer geometry, per-unit stencil optional.

**Where to tune** (`/Game/Nomads/LookDev/MI_NomadBand`): WidthNear/Mid/Far/Max + DistNear/Mid/Far/Max, Bias (depth reject, cm), Opacity, InkColor. To try slate: swap the PostProcessVolume `LOOK_Grade` blendable from `MI_NomadBand` to `MI_NomadBand_CoolSlate`.

**Eye-check:** (1) stationary nomads: no shimmer; (2) walking: edge stable; (3) colour in sun, shadow, on terrain palettes; (4) max zoom: line thin, not heavy; (5) behind walls/rocks (not verified by me); (6) touching nomads / crowd. Not measured: GPU cost, 4K widths.

**Revert:** `nomads.OutlineBand=0` in DefaultEngine.ini `[SystemSettings]` = old hull outline. Or in-Editor: set `M_OutlineBand` blendable location back to After Tonemapping (brings jitter back).

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- Usage in fresh single-player Lvl_Gym PIE via execute_python (top-level await, never asyncio.run): import NomadsLook as look; await look.capture('standard', width=2.5) writes Saved/NomadsLook/<timestamp>_<preset>/ with 01_baseline, 02_after, 03_outline, 04_grey.
- Live tuning calls: look.zoom('close') (close 1100 / standard 2500 / far 4600 cm), look.apply(sun=4.0, fill=1.2, softness=3.0, exposure=0.0), look.grey(True/False), look.outline(3.5,(.025,.04,.055)), look.outline(0).
- If import NomadsLook fails because the Editor predates the folder, add Content/Python to sys.path once. setup_ink.create(confirm=True) needs PIE stopped and refuses to overwrite.
- Cautions: end PIE to discard world changes (never Keep Simulation Changes or save the map); look.apply before a capture spoils the baseline, so use fresh PIE; separate PIE starts re-randomise units, so use look.zoom in one session for identical units; exposure is compensation, allow settle=2.5.
