# Visual pass | Producer handoff

**2026-12-21 · Files ready, live checks pending.** No Editor use, saves, asset generation, C++ or rebuild by technical art. The Producer owns the Editor queue and visual comparison. This is an exploration of cool shadows, warm sunlight, quiet grass and darker silhouettes. No art direction is locked.

## First comparison

Wait for the Producer slot and PIE approval. Use a fresh, single-player in-editor Lvl_Gym session, normal SDR viewport, game running. Frame a group against grass with a resource nearby. Keep the pointer away from the viewport edges. Use PythonScriptingTools execute_python with top-level await.

~~~python
import NomadsLook as look
await look.capture("standard")
~~~

The package lives under nomads_v1/Content/Python. If the running Editor predates that directory and import fails, add the existing project path once in the same Python session, then retry.

~~~python
import sys, unreal
sys.path.insert(0, unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_content_dir()) + "/Python")
~~~

Capture sets zoom, waits for interpolation, freezes the world (time dilation 0.0001, NOT a pause: a paused game skips the camera manager update, so camera grading never reaches the screen), then requests a viewport shot for each state. It waits for each file before proceeding. The receipt lists the folder and affected component counts. Check Saved/NomadsLook/<timestamp>_<preset>/ for 01_baseline.png, 02_after.png, optional 03_outline.png and 04_grey.png. Load pairs into [visual review](visual-review.html). Shot omits Slate UI. Canvas labels or a pause indicator can remain. Grey affects the 3D scene, so use the comparison page to desaturate the whole image if needed.

After the grey shot the receipt carries `grey_check` and `warnings` (measured from the PNG; warns if more than 2% of sampled pixels are coloured). Capture restores colour and time speed in the same PIE world in a finally block. The palette, lights, zoom and requested outline remain for tuning. End PIE to discard world changes. Do not Keep Simulation Changes or save the map. Repeat in fresh PIE for close and far. Each set compares the same paused group, but separate starts randomise the units. For identical units across zooms use manual look.zoom calls in one session.

## Optional ink proof

Only with Editor asset approval and PIE stopped, run this separate command once. It creates and saves only /Game/Nomads/LookDev/M_NomadInk, refuses to overwrite and is never called by the runtime module. Wait for shaders to finish. If setup fails, inspect the new graph before retrying. Do not save unrelated packages.

~~~python
from NomadsLook import setup_ink
setup_ink.create(confirm=True)
~~~

In fresh PIE run the following instead of the basic comparison.

~~~python
import NomadsLook as look
await look.capture("standard", width=2.5)
~~~

The two-sided masked overlay expands along vertex normals and masks front faces. It rides the existing skeletal components without extra actors. Width is world-space cm, so lines will thin at distance. Inspect seams around ears, shoulders and hard edges, shadow artefacts and any existing overlays. Skip unrelated overlays. Reapply for newly spawned units. This test covers nomads only. There is no resource outline or shared asset modification.

## Live tuning in PIE

~~~python
import NomadsLook as look
look.zoom("close")    # 1100 cm, standard 2500, far 4600
look.apply(sun=4.0, fill=1.2, softness=3.0, exposure=0.0)
look.grey(True)
look.grey(False)
look.outline(3.5, (.025, .04, .055))   # optional material required
look.outline(0)
~~~

- Zoom uses the pawn's own clamp and interpolation. Preserve the current pitch and yaw. Start near the normal 55 degree tilt.
- Sun intensity and skylight intensity are absolute starting values. Softness is the directional source angle in degrees. The gym's lights become movable only in PIE. Exposure is compensation in stops, not a locked exposure. Try +/-0.5 and allow adaptation time with settle=2.5. The camera adds slight warmth, 0.96 contrast and 1.04 saturation. No global console variables.
- Edit PALETTE in NomadsLook/__init__.py for linear RGB. It replaces known GYM_ static mesh surfaces with transient BasicShapeMaterial instances using Color. Prototype grid detail is intentionally suppressed. POIs, trees, resources and gameplay actors keep their materials. Check the returned counts, especially Ground. If zero, inspect PIE labels and actor classes before changing the allowlist.
- Starting with look.apply or custom camera colour gain can invalidate baseline capture. Use fresh PIE. If a screenshot times out check focus, viewport, HDR and the output folder before retrying. Do not use asyncio.run in the Editor.

## Verification

Seven offline mock tests pass with python -B nomads_v1/Content/Python/NomadsLook/test_offline.py. They cover world and setup guards, zoom targets, terrain exclusions, shot ordering, timeout cleanup and changed worlds. Reviewed local UE 5.9 source for game-world selection, camera, materials, lights and Shot arguments. No local generated unreal.py stub was found. Engine Python bindings, graph compilation, actual lighting, outline quality, PIE screenshot delivery and frame cost remain unverified. No restart or compilation is expected for the Python changes.
