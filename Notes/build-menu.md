# Build menu (MS4: T1, T2, T5, site panel of T12)

Status: **built and through MS4 QA on build 14.** See `Notes/qa.md` for the final regression and Q14 to Q16.
Paths are under `nomads_v1/Source/nomads_v1/`.

## Tools and site panel
- **T1:** button "Build" at the bottom centre (free space between log and info panel), options open upwards. A widget of its own, created by the HUD widget like the world map.
  The controller holds the active tool. While one is on, left and right mouse go to the tool and return before selecting or ordering. Esc: `ANomadsHUD::HandleEscapeKey` stops the tool first; without a tool it opens the Esc panel, as today.
- **T2:** the preview is the real mesh of the campfire or stockpile in a see-through material, green or red, moved to the ground under the cursor every frame.
  Allowed = the middle and 8 points on its rim are on the NavMesh and within 30 cm* in height (this covers water, slopes, cliffs, map edge, trees, rocks), no resource or other site
  overlaps (by their bounds: a pond's origin is at its corner), and a nomad can walk there. The projected centre must pass `ANomadsDiscovery::CanSeePoint`: live sight or a remembered thing's circle. Bare walked ground outside both is refused (Q14). A refused click keeps the tool active (Q15). A click designates an `ANomadsSite`: same mesh, pale blue, see-through.
- **T5:** hold the left button and drag; a ring shows the brush (radius 4 m*). Paint and Erase are two buttons that show while the tool is on. Points between two frames are filled in, so a fast stroke has no gaps.
  The painted area is a set of 1 m cells in world coordinates: no map size needed, game speed has no effect. The zone's edge itself is drawn by the World lane.
- **T12 panel:** its own small panel at the top right, where the Character Panel is (never both: selecting a site clears the nomads). Name, state, "Missing: 1 rock, 2 wood",
  work progress in % or remaining fire fuel in days, "Nomads: 2 / 3" with - and +, and "Remove" (T15). Manual assignments can raise the displayed maximum. Right-click with nomads asks `AddNomad` for each; refused nomads get a move order to the site. Finished stockpiles use the stockpile order instead.

## What the other lanes get
- `Campsite/NomadsSite.h` (`ANomadsSite`). `NomadsSiteLook.cpp` handles the look and lifecycle (Designate, FindFor, Finish, Remove, BeginPlay, EndPlay, the look); `NomadsSite.cpp` handles site logic (materials, work, fuel, who works there).
- `Campsite/NomadsPaintedArea.h`: 1 m cells. `RTS/NomadsRTSController.h`: `ENomadsBuildTool`, `IsBuildMenuOpen`, `StartBuildTool`, `UseBuildToolAt`, `CanPlaceSiteAt`, `SelectSite`.
- **Settings** (`Campsite/NomadsCampSettings.h`): `CampfireClass`, `StockpileClass`, `GhostMaterial`, `BrushRadius`, `MaxHeightDifference`, `GetDefaultMaxNomads(Kind)`.
- **Widget names for tests:** `BuildButton`, `BuildCampfireButton`, `BuildStockpileButton`, `BuildZoneButton`, `BuildPaintButton`, `BuildEraseButton`, `SitePanel`, `SiteMinusButton`, `SitePlusButton`, `SiteRemoveButton`.

**Art (T11):**
- **Icons:** the menu looks for `/Game/Nomads/UI/MS4/Build/T_Build`, `T_Campfire`, `T_Stockpile`, `T_CampsiteZone`, `T_Erase` (hard links, so they are cooked). Not imported = text only.
- **Preview and marked site:** `GhostMaterial` in `DA_NomadsCamp`, parameters `Color` and `Opacity`. Empty = the engine's plain material, opaque (no `M_BuildGhost` of our own). Build 14 uses the bound preview material.
- **Brush ring:** drawn as HUD lines, no mesh or material (debug drawing would be missing from the .exe). **Edge of the zone:** the World lane.

## Calls into the World lane (`Campsite/NomadsCampsite.h`, agreed with World)
- `ANomadsSite::BeginPlay` → `AddSite(this)`, with kind and location already set, so `Designate` uses a deferred spawn.
- `EndPlay` → `ForgetSite(this)`, **not** `RemoveSite`; it also clears the site's link to its finished actor. `Remove()` and the panel → `RemoveSite(this)`, which destroys the site. `Finish()` → `NotifySiteFinished(this)`.
- Brush → `PaintZone`. Build menu open or closed → `SetZoneShown`. In `ANomadsHUD::DrawHUD`: `if (const UNomadsCampsite* Camp = UNomadsCampsite::Get(this)) { Camp->DrawZoneEdge(*this); }`
- Settings: `UNomadsCampSettings::Get(this)`. The finished actor classes come from `DA_NomadsCamp`. `CheatPlaceSite` is for tests.

## The user's answers (2026-12-27)
Sites only on ground the nomads see or remember · after a click that places a site the tool ends and the open menu is back · a right-click on a finished stockpile still delivers.

## How it works (for other lanes and later sessions)
- `Campsite/NomadsBuildTool` (`NomadsBuild::`): footprint, shape, tint, ground snap, `CanPlace`. Used by the preview and by `ANomadsSite`.
- Selected site = whatever `SelectEnvironmentActor` last got, through `ANomadsSite::FindFor` (the site itself, its finished fire or stockpile, or a pile on it). One source, so the panel can't disagree with the outline.
- Right-click on a site with nomads: `AddNomad(Unit, true)` each; refused nomads walk there. A finished stockpile skips this and uses the stockpile order: deliver a load, or eat/drink with an empty bag.
- `Finish()` registers a new fire with `ANomadsTimeWeather`, then calls `NotifySiteFinished`.

## Playtest list
- Build button: opens and closes the menu; the options unroll upwards; it fits the HUD and the icons read clearly.
- Campfire / Stockpile: the preview follows the mouse, green = allowed, red = not. A left click places one and the open menu is back.
- Right-click and Esc (Esc in the .exe) put a tool away and give nomads no order. Esc without a tool opens the Esc panel.
- Campsite zone: hold and drag to paint; a fast stroke has no gaps; Erase does the reverse; the ring shows the brush.
- Left-click a marked or finished site: its panel shows. - and + change the maximum.
- With nomads selected, right-click a marked site: they join. Right-click a finished stockpile: they deliver.
- Clicking any menu button or panel never orders or deselects nomads behind it.

## Assumptions
- Paint and erase stay on until right-click, Esc or another choice.
- Esc without a tool opens the Esc panel, also while the menu is open. The Build button closes the menu, which also stops the tool.
- Only the medium campfire, no turning of the preview. Nomads standing on the spot don't block it.
- The panel shows "Nomads: 0 / 3" on a finished stockpile too, because the user asked for it on every site.
- Trees block their whole leaf width (mesh bounds), not only the trunk.
- Without the Blueprints in `DA_NomadsCamp` the preview is a flat disc and `Finish()` only logs a warning.
- One fixed brush size; the mouse wheel keeps zooming. In the packing phase before a move, Build is greyed out.
