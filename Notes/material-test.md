# Material test (material-test-1)

Matched PIE captures of the material options listed in `Notes/material-test/mt_plan.py` (chosen by the Codex Advisor), on the real
placed Gym assets. Run 2026-12-21. Material tests only: no gameplay changes, nothing saved in `Lvl_Gym`.
Status: **captures + manifest done, waiting for the Advisor's HTML and the designer's pick.** Nothing installed globally.

## What exists
- **Run folder:** `nomads_v1/Saved/NomadsLook/material_tests/20261221_232942/`
  - 143 captures `group__frame__option[__grey].png`, `manifest.json` (source of truth) + `manifest.md`
  - `contact/<group>.png` (one sheet per group: rows = views, columns = options), `_calib/` (exposure ladder),
    `_debug/water_basin__gameplay__masks.png`, `gpu/*.txt` (raw ProfileGPU), `stats.json`, `observations.json`
- **Manifest:** `manifest.json` in the capture folder; `mt_run.py` can write a readable copy
- **Scripts** (`Notes/material-test/`): `mt_plan.py` (options, frames, manifest, offline maths), `mt_build.py`
  (builds the test parents, PIE stopped), `mt_run.py` (PIE captures), `mt_images.ps1` (pixel maths + contact sheets),
  `test_mt.py` (offline checks: `python -I -B test_mt.py` → 25 pass), `build_receipt.json`
- **Test assets (saved, used by nothing):** `/Game/Nomads/MaterialTest/` — `M_MT_VC`, `M_MT_Foliage`, `M_MT_Ground`,
  `M_MT_WaterTranslucent`, `M_MT_NomadWrap`, `M_MT_NomadTwoTone`, `TP_MT_Wrap`, `TP_MT_TwoTone`.
  Options are runtime instances of these (never saved). **Revert:** delete the folder in the Editor.

## Fixed conditions (every capture)
- `Lvl_Gym` single-player PIE, approved Gym look untouched (sun 4 lux / 3°, sky 1.2, `LOOK_Grade`, outline band).
- **Exposure locked at EV100 0.31** (camera post-process Min = Max brightness), matched to the auto-exposed look on
  the ground gameplay view (luma 118.3 auto vs 122.3 locked).
- Viewport 1093×595, FOV 90. World frozen (time dilation 0.0001) per view, nomads held still and placed per group.
- Views: matched **gameplay** (55°, 2500 cm, yaw 0) + **close** for every group; alternates where view direction
  matters: **alt_into_sun** (yaw 169.7°, faces the sun), **alt_side_lit** (yaw −100.3°, nomads), **alt_low**
  (lower pitch, resources/water), **far** (4600 cm, ground). Greyscale at gameplay for resources and nomads.
- Restore: every material/pose change undone after each option and group; `finish()` verified camera, time, sun and
  nomad holds back to the start values; PIE ended (discards the rest).

## Results in brief
| Group | Finding |
|---|---|
| Ground | Plain vs proposed all read; grassland patches and forest litter visible at 25 m; world-space patterns continue across slab seams. Forest is darkest (luma ~96) and costs trunk contrast. |
| Rock | A ≈ current (already matte); B mottle .07 too faint, needs ~.15–.2. Rotated/scaled copies keep the same pattern size. |
| Grass | A = current; B root/tip gradient visible only on large tufts; backlight faint. |
| Tree | B canopy gradient adds volume (max diff 55/255) and backlight shows facing the sun (98/255). Best resource result. |
| Water | B translucent = more uniform teal, foam ring holds; **deep ramp saturates in the first band** (spread ShoreG/DeepG ≈ .95/.55). Both options glare facing the sun at roughness .3–.45: use ≥ .6. **+0.6 ms/frame** (10.02 vs 9.36 ms). |
| Nomad | B two-tone = strongest toon read (max diff 92/255), hard step side-lit; A wrap softer. Same as current at 25 m. Toon cost within noise. |
| Wetlands | Proposed damp halo (~3.5 m) reads at the shore in all views; plain reads as a biome. |
| Relief | A: walkable vs blocker values too close. B: bands on cliffs read well. C: ramp stays ground-coloured but faces barely greyer: needs stronger SlopeColor. |

## Decisions and assumptions (for review)
1. Test parents live in a new folder `/Game/Nomads/MaterialTest/` (LookDev belongs to look-dev); 8 saved assets.
2. Nomad options use the engine's experimental **Substrate Toon BSDF** with two toon profiles (wrap 0.5 ramp; restrained
   two-tone .2–.25 / .75–.95). No fallback was needed.
3. Translucent water opacity comes from the baked shore bands in the vertex colours (raw G channel), foam opaque.
4. Rock repeatability: two existing PIE rocks (Res_Rock_1/3) turned into SM_Rock_Medium copies (×1.0 and ×2.4 rotated
   200°) beside Res_Rock_2. Python can't spawn actors in PIE. Re-shot in a second PIE session after the first
   placement put a copy over the pond.
5. Ground repeatability = world-space continuity across the Ground_00/02 seam (no extra fixtures).
6. Water ripples are static, so the matrix's motion comparison does not apply (listed as untested).
7. Exposure locked once for the whole run; local exposure left at the project default.
8. GPU = Editor PIE ProfileGPU, median of 3 single frames at the small viewport: relative, not a packaged-build budget.

## Untested (also in the manifest)
Animated ripples; wetlands on free shorelines (mask is the basin box); exhaustive view sweeps, 4K, packaged look;
alt pitch for flat ground beyond far zoom + wetlands sheen; one parent for matte + foliage; outline band on
environment assets.

## Where to tune (values are placeholders)
| What | Where |
|---|---|
| Option values (mottle, gradients, backlight, water opacity, ground colours) | `mt_plan.py` `OPTIONS`, `GROUND_TYPES`, `RELIEF_OPTIONS` |
| Toon ramps | `mt_plan.py` `RAMPS` → rebuild with `mt_build.build(confirm=True, only=["toon", "nomad_wrap", "nomad_twotone"])` |
| Views | `mt_plan.py` `FRAMES`, `GROUP_FOCUS` |

## How to re-run
Editor on `Lvl_Gym`, PIE stopped, Editor slot held. In the Editor Python (one step per call):
```python
import sys; sys.path.insert(0, r"F:/UnrealProjects/Nomads/Notes/material-test")
import importlib, mt_plan, mt_build, mt_run; [importlib.reload(x) for x in (mt_plan, mt_build, mt_run)]
mt_build.build(confirm=True)              # only if parents changed
await mt_run.start_pie(); await mt_run.begin()   # calibration shots → offline: mt_images.ps1 -Dir <run>/_calib;
                                          # python mt_plan.py calib <run>/_calib → mt_run.set_ev(ev, calibration)
await mt_run.capture(["ground"])          # one or two groups per call (mt_plan.ORDER)
mt_run.finish(); mt_run.stop_pie()
```
Then offline: `mt_plan.py prep <run>` → `mt_images.ps1 -Dir <run> -Sheets` → `mt_plan.py merge <run>` →
`mt_plan.py regpu <run>` → `mt_plan.py observe <run> <observations.json>`.
Re-shooting single rows into an existing run: `begin(ev=<run's ev>, into=<run folder>)`.

## Engine facts found (candidates for `Notes/unreal-mcp-lessons.md`, owned by the Producer)
- `EditorAssetLibrary` calls (e.g. `does_asset_exist`) return False during PIE; use `unreal.load_asset`.
- 5.9 Noise node input pin is named `World Position` for `connect_material_expressions`.
- `MaterialEditingLibrary.recompile_material` waits for the shaders (FinishCompilation): no grey default-material frames.
- Unreal screenshots use adaptive PNG filters: decoding in pure Python takes ~20 s per image; measure offline (.NET).
- 5.9 `ProfileGPU` prints a table (exclusive | inclusive | name, `┃` separators): match pass names exactly.
- Python can't spawn actors or add components in PIE (deferred spawn / AddComponentByClass not exported).
