# Character panel portrait (session portrait-1)

Started 2026-12-21 (batch 2, batch mode).
Status: **built and verified in PIE** (2026-12-21, see Test log). No defaults changed, nothing saved. Ready for the
user's eye-check and the Producer's commit. Portrait follows the panel's nomad = LAST selected (Producer, pending the user's
call; switch to "first" = one line in `UNomadsHudWidget::GetActiveUnit`: `Selected.Last()` → `Selected[0]`).

## Brief
When a nomad is selected, the Character Panel's portrait square shows a **live 3D head-and-shoulders shot of that nomad's own
7-part biped body** (from its genes), posed **3/4, facing left**, plain backdrop, soft light. Empty when nothing is selected.

**Resources (MS1 T9):** the same studio also shows a selected resource's meshes (`ShowResource`): `Notes/hud-world.md`.

## Approach: a hidden "portrait studio"
- The HUD spawns one small actor, `ANomadsPortraitStudio`, 1 km above the map. It holds:
  a **copy of the shown nomad's body** (the same `FNomadBipedRig` assembly the units and the gen tool use, built from the
  nomad's genes, standing pose), a **plain backdrop** (unlit plane), **two soft lights** (key + fill) and a **scene capture**
  camera that renders into a **render target** (a texture redrawn live). The portrait square shows that texture.
- Why a copy, not a camera on the real nomad: the real one walks and turns (no steady 3/4 pose), stands on busy terrain
  next to other nomads, and is lit by the level. The copy gives a fixed pose and angle, own light and backdrop.
- **Kept out of the game view:** the copy and backdrop are "visible in scene captures only" (the gameplay camera never draws
  them); the capture draws only the studio's own parts; the studio lights use *view lighting channel 1*, so they only light
  the portrait view and the level's sun does not reach it. The level's sky light still adds soft ambient (sky lights ignore
  channels).
- **Outline band: not in the portrait.** The copy is not a unit, so it writes no stencil and the band (LOOK_Grade post-process)
  draws nothing there. The grade still applies, so colours match the game. Plain backdrop = silhouette already clear.
- **Fixed exposure** in the capture (manual + `Exposure` tunable). Auto-exposure would pull any backdrop colour to mid-grey
  (same cause as the gen-tool preview blow-out, `Notes/biped.md`). Lumen is off in captures by engine default.
- Re-assembles only when the shown nomad or its genes change (gene "fingerprint" text). Captures every frame while a nomad is
  shown, paused when the panel is hidden.
- Fallback: a nomad without a biped body keeps the old colour square / `PortraitTexture`.

## Files (as written)
| File | What |
|---|---|
| NEW `UI/NomadsPortraitSettings.h` | `FNomadsPortraitSettings` + `FNomadsPortraitLight`: every tunable (structs only) |
| NEW `UI/NomadsPortraitStudio.h/.cpp` | `ANomadsPortraitStudio`: the hidden studio (copy, backdrop, 2 lights, capture, render target) |
| `UI/NomadsHudWidget.h/.cpp` | New `Portrait` settings (HUD\|Portrait); `RefreshPortrait` (spawns the studio on first use, shows its picture, falls back to the old square); `NativeDestruct` destroys the studio. Removed unused `bPortraitHasTexture`. **Header change** |
No new assets. No change to `NomadsUnit.*`, `Appearance/`, `Build.cs`. No hooks needed.

## Engine facts this relies on (checked in UE 5.9 source)
- Read in source: the tonemapper writes **alpha 0** (desktop, `PostProcessTonemap.usf`), which would draw a HUD image
  invisible. So the render target uses a float format **without alpha** (`PF_FloatR11G11B10`), which reads as opaque.
  *PIE test 2026-12-21: an RGBA8 capture of the studio came out alpha 255, so the risk didn't show up in practice; the
  no-alpha format stays anyway (no alpha needed, half the memory of the default RGBA16f).*
- A linear float target gets linear colour from the capture (tonemapper "gamma" step, `InverseGamma.y = 2.2 / DisplayGamma`),
  and Slate gamma-corrects linear textures. **Confirmed by screenshot:** HUD colours match the exported picture.
- Testing tip: `ExportRenderTarget` writes **EXR** for this target (it goes by `RenderTargetFormat`, not the real pixel
  format) and `ReadRenderTarget` doesn't support R11G11B10. To get a PNG, point the capture at a temporary
  `RTF_RGBA8_SRGB` target in PIE, `capture_scene()`, export, point it back (see Test log).
- Scene captures turn Lumen off by default (`SceneCaptureRendering.cpp`); world post-process volumes still apply.
- `ViewLightingChannels` on the capture and on lights decide which lights a view renders (`FLightSceneInfo::ShouldRenderLight`).
  Sky lights are not in that list, so the level's sky still reaches the portrait.
- Backdrop default = engine unlit material `/Engine/EngineDebugMaterials/LevelColorationUnlitMaterial` (one vector parameter
  `Color`, **confirmed in the Editor** 2026-12-21).

## Decisions / assumptions (for the user to review)
- **A1 (QUESTION) which nomad:** spec says "first selected", but the panel (name, task, bars) shows the **last** selected
  (`GetActiveUnit`). Portrait follows the panel so face and name always match. Want "first" instead? One line in
  `GetActiveUnit` (moves the whole panel to the first).
- A2 Pose = held standing frame (the copy does not walk). Mirroring the nomad's walk would be a small change.
- A3 No outline in the portrait (see above).
- A4 The copy uses the lookup asset at the same fixed path as the gen tool (`NomadBiped::LookupPath` = `DA_NomadBipedLookup`,
  also what `BP_NomadsUnit` uses). If units ever get a different lookup, add a `GetLookup()` getter on the appearance component.
- A5 Level sky light = ambient fill in the portrait (cannot be excluded per view).
- A6 Capture: temporal AA off (FXAA), no fog/atmosphere/clouds/AO/shadows (static pose, small picture; cheaper, no ghosting).
- A7 Render target 256 px, shown at 96 px (Portrait Size). Captured every frame only while a nomad is shown.
- A9 Backdrop = engine unlit colour material (no new asset). Lights = 2 point lights 2 m from the head, 6 m reach, no shadows.
- A10 Lookup missing / nomad without genes or torso: the old colour square (or `PortraitTexture`) shows, as before.
- A8 Live tuning: in PIE select `NomadsPortraitStudio` in the Outliner and edit its Settings (applies at once); copy good values
  into `WBP_NomadsHud`. Values on `WBP_NomadsHud` apply at the next PIE start.

## Where to tune
`WBP_NomadsHud` (Content Browser → Nomads/UI) → Class Defaults → **HUD|Portrait → Portrait**. Restart PIE to see changes
(or live: PIE Outliner → `NomadsPortraitStudio` → Settings).
| What | Field | Default |
|---|---|---|
| Picture resolution (px, square) | Resolution | 256 |
| Lens zoom (degrees, smaller = closer) | Field Of View | 30 |
| Camera distance from the head area (cm) | Camera Distance | 200 |
| Height of the picture centre above the feet (cm) | Focus Height | 150 |
| Camera tilt (negative = looks down) | Camera Pitch | -8 |
| Nomad turn (0 = faces camera, 45 = 3/4 facing left, 90 = left profile, negative = faces right) | Turn | 45 |
| Backdrop colour (unlit) | Backdrop Color | warm grey |
| Key light: direction (Yaw: 0 = from camera, negative = from picture-left; Pitch: up), brightness (cd), colour | Key Light | -45 / 35 / 12 / warm white |
| Fill light: same | Fill Light | 60 / 5 / 4 / cool white |
| Brightness of the whole picture (stops, + = brighter) | Exposure | -1 |
| Backdrop material (needs a `Color` parameter; advanced) | Backdrop Material | engine `LevelColorationUnlitMaterial` |
| Where the hidden studio sits (advanced) | Studio Location | (0, 0, 100000) |
Portrait square size on screen: HUD|Layout → Portrait Size (96 px, existing).

## Verification plan (after the batch build; Editor slot via the Producer)
1. Readback: `LevelColorationUnlitMaterial` has a vector parameter `Color`.
2. PIE Lvl_Gym, script selects a nomad: studio exists once; copy shows 7 meshes = the unit's; capture on; Leader in the Stand
   pose.
3. Select none: capture off. Select 3: portrait = the panel's nomad. Re-roll that nomad's genes: portrait updates.
4. Gameplay view: no studio visible, lighting unchanged; log clean; rough frame time with/without a selection.
5. Picture check: 256 px PNG via a temporary RGBA8 target (see "Testing tip" above), plus one small game-viewport
   screenshot (scale ≤ 0.5) to confirm the HUD draws it with the right colours. Done 2026-12-21: see Test log.

## Test log
**2026-12-21, PIE Lvl_Gym (12 nomads), Python readbacks + 1 viewport screenshot. Nothing saved.**
| Check | Result |
|---|---|
| Backdrop material parameter `Color`; `WBP_NomadsHud` has the C++ defaults (256 px, FOV 30, 200 cm, 150 cm, -8°, turn 45, exposure -1) | ✔ |
| Studio before any selection | none (spawned on first selection) ✔ |
| 1 selected: 1 studio, at Z 1 km, capture on, render target 256×256, 7 parts = the nomad's 7 meshes | ✔ |
| Copy's leader plays `A_Biped_Stand` (standing pose) | ✔ |
| Studio parts visible in scene capture only | ✔ (the only exceptions are the capture's own editor helpers: camera mesh + frustum, hidden in game) |
| HUD `PortraitImage` brush = the studio's render target, white tint, visible | ✔ |
| 3 selected: portrait = LAST selected (panel's nomad), not the first | ✔ |
| Re-roll genes of the shown nomad: unit changed, portrait matches the new body | ✔ |
| Nothing selected: studio kept, capture off (panel collapsed) | ✔ |
| Picture (PNG via temp RGBA8 target, 2 nomads): head-and-shoulders, 3/4 facing left, plain warm-grey backdrop, soft light, no outline, each nomad's own parts/colours | ✔ (eye-check: long rabbit ears are cropped at the top) |
| HUD screenshot: portrait drawn with correct colours/brightness; gameplay view normal | ✔ |
| Rough frame time (Editor PIE): ~10.7 ms nothing selected vs ~11.5 ms with live portrait = **~0.8 ms** | noted |
| Log: no `Portrait:` warnings, no new errors (2 "CaptureScene… inefficiency" warnings came from the test script's forced captures) | ✔ |

Test scripts (throwaway, not in the repo): preflight readback, PIE run (select 1 → export PNG → select 3 → re-roll →
clear → frame time), and a stdlib PNG alpha-strip helper.

Open for the user (eye-check, no change made): framing (tall ears cropped → `Camera Distance` up or `Focus Height` up),
backdrop colour, light warmth, brightness (`Exposure`). If the ~0.8 ms ever matters, a lower capture rate is the lever
(not built: no unrequested features).

- 2026-12-22 · Decision (user): portrait follows the LAST selected nomad (spec said first; user chose last). No code change needed.
