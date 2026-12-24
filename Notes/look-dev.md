# Look-dev (visual comparison tooling)

`Lvl_Gym` uses a screen-space outline around the outside of each visible group of nomads. The earlier mesh outlines left rings on faces and gaps between parts. The default band removes those seams. The older hull is still available for comparison. Neither setting controls the highlight on a resource under the cursor.

## What produces the line

- `Config/DefaultEngine.ini` enables `r.CustomDepth=3` and `nomads.OutlineBand=1`. The unbound `LOOK_Grade` post-process volume in the Gym uses `/Game/Nomads/LookDev/MI_NomadBand`, an instance of `M_OutlineBand`. Another map needs the blendable as well as the stencil settings.
- `Appearance/NomadBipedRig.cpp` calls `SyncOutline` when applying the appearance and updating motion. The seven base pieces, fitted `HeadAccessory` and genetic Fan wings use the nomad's custom-depth stencil. Removing an accessory or wings clears its stencil contribution. The accessory follows Head and the folded Fan follows Chest. The separate MS2 DogFan study and noninteractive Compact Cat displays stay outside this path. [MS3 reload checks](../nomads_v1/Saved/MS3Wings/reload/result.json) cover the map stencil and cleanup. The older hull overlay needs its own visual check.
- The shader expands the silhouette outwards and rejects pixels obscured by nearer geometry. The default shared stencil makes touching nomads merge visually. Per-unit mode can separate them, but `1 + UniqueID % 200` can give two nomads the same value.
- For pose comparisons, let `UNomadBipedAnimInstance` control the torso and its crossfades. Calling `PlayAnimation` or changing animation mode on that leader breaks the normal playback path. See [biped](biped.md).

## Jitter fix

The designer reported shimmer at rest, harsh black ink and a heavy line at maximum zoom. `M_OutlineBand` now runs at `BL_SCENE_COLOR_BEFORE_DOF` so temporal upscaling can resolve the edge. On stationary views, 16–42 pixels changed per frame compared with 738–1708 after tone mapping and 19–38 with outlines off. Fractional widths smooth the transition between zoom distances. Game and Editor VSync are enabled separately.

MS2 T1 addressed a full-screen flash on resource hover by disabling Pre Exposure Scale on `M_ResourceHighlight`. See [HUD and world](hud-world.md) for the resource fix. MS3 T19 [verified](../nomads_v1/Saved/MS3Outline/verify_cap.json) Disable Pre Exposure Scale on `M_OutlineBand` and capped the ink so the line cannot brighten a darker background. A line can disappear in deep shadow. Review the [dawn and noon captures](art-ms3.md) because the whole picture's brightness changed. Camera exposure settings stayed the same.

## Where to tune

| Control | Setting and effect |
|---|---|
| Band thickness | `MI_NomadBand` → `WidthNear/Mid/Far/Max` gives 3, 2, 1 and 0.75 px at 1080p. `DistNear/Mid/Far/Max` sets 1100, 2500, 4600 and 6000 cm. Width scales with viewport height. |
| Colour and depth | `InkColor` and `Opacity` give warm charcoal (about #51473F at 75%). `Bias` allows 20 cm depth difference. Use `MI_NomadBand_CoolSlate` in `LOOK_Grade` to compare cool slate (about #3F4A55). Hex values describe appearance, not material input. |
| Touching nomads | `nomads.OutlineBandShared 1` shares stencil 1. Set to `0` for per-unit edges. |
| Outline method | `nomads.OutlineBand 1` suppresses the hull. For the hull set `nomads.OutlineBand 0` and `nomads.Outline 1`. Set both to `0` for neither. |
| Hull | `MI_NomadInk` → `Width` 5 cm, `Ink` (0.032, 0.043, 0.052), `UseSmoothed` on. |
| Capture experiments | `Content/Python/NomadsLook/__init__.py` defines `PALETTE` in linear RGB and `ZOOM` in cm. `look.outline` changes the experimental hull width in cm. Use the band instance to change screen pixels. |

## Matched captures

With an assigned Editor slot, start fresh single-player Gym PIE. Run these lines through `execute_python` with top-level await.

```python
import NomadsLook as look
await look.capture("standard", width=2.5)
```

1. Open [visual-review.html](visual-review.html) and load `01_baseline.png`, `02_after.png`, `03_outline.png` and `04_grey.png` from `nomads_v1/Saved/NomadsLook/<timestamp>_<preset>/`. Check `grey_check` and `warnings`. The capture slows time to 0.0001 so camera grading updates, then restores time dilation and greyscale in its cleanup.
2. Take the baseline before `look.apply`. Keep comparisons in one PIE session so the random nomads match. Use `look.zoom("close")`, `"standard"` and `"far"` at 1100, 2500 and 4600 cm. Record pitch, yaw, time and weather. Match 55° and 2500 cm, then check 800 and 6000 cm, panning and rotation. Allow the grade to settle.
3. End PIE without saving simulation changes. The old `gym_preset.py` snapshot predates terrain changes. Do not restore it over the live Gym.

## Hull and mesh reimport

`M_NomadInk` is a masked back-face overlay. It preserves the base material slots. With smoothing enabled it decodes the octahedral normal in UV1, transforms it through the skinned tangent basis and offsets vertices in world space. Switch smoothing off for meshes without this data. A different outline instance can tune scenery independently.

Keep triangle charts in UV0 and `OutlineOct` in UV1. Preserve `CoatUV` and `LockCode` in UV2 and UV3 on morph assets, plus vertex colours, material slots and the skeleton. Import normals and tangents via the legacy FBX path. Reapply `set_tangent_build` in `NomadsLook/biped_import.py` after reimport. Disable both recompute flags and per-section skin-cache tangent recomputation. Enable High Precision Tangent Basis. Verify UV values and a moving silhouette after reload.

## Evidence and limits

Local examples under `nomads_v1/Saved/NomadsLook/` include `band_test/` for face seams, `cp3_dog_head/` for smoothed hull parity and `20261221_181713_580349_standard/` for the grey check (0% coloured pixels). These are earlier comparisons. Check current crowds, wings, wall occlusion, dawn colour and 4K line weight in play. GPU cost is unmeasured. If console variables disappear after a restart, check the loaded build before editing materials. Live Coding changes can disappear on restart.
