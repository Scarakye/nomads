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
| Outline width / colour | `look.outline(cm, (r,g,b))`, `Width`/`Ink` params on `M_NomadInk` |
