# Build menu (MS4: T1, T2, T5, site panel of T12)

Status: **built (build 2) and script-tested: 187/188** (2026-12-27). The red one: `GhostMaterial` is empty; `M_PreviewSite` is imported and gets assigned in `DA_NomadsCamp` after T2 passes QA.
**Done:** T1, T2, T5, T12 panel code · test `Notes/ms4-menu-tests/` (`bash run.sh verify_ms4_menu real "..."`). **QA:** T1+T2 passed 104/104 and T5 42/42 on build 3, no bugs. **Next:** T12 panel QA after Behaviour's T12. **Files open:** none.
Open for the user (in `Notes/qa.md`, code kept as is meanwhile): Q14 bare walked ground goes black and refuses sites · Q15 a refused click leaves the tool on · Q16 with no site and nothing painted there is no zone, so everywhere counts as inside (a first blob alone becomes the whole zone).
The menu icons need no binding (the code loads them by path, all five assets exist). No script picture shows the HUD, so their look is for the playtest.
Paths are under `nomads_v1/Source/nomads_v1/`. New code goes in a new folder `Campsite/`, shared with the other two lanes.

## Plan per target (minutes)
| Step | Write | Editor, builds | QA | Files |
|---|---|---|---|---|
| 0 · Shared headers (below) | 3 | 2 | - | new `Campsite/NomadsSite.*`, `Campsite/NomadsPaintedArea.*` |
| T1 · Button and menu | 3 | 4 | 3 | new `UI/NomadsBuildMenuWidget.*`; `UI/NomadsHudWidget.*`, `RTS/NomadsHUD.cpp`, `RTS/NomadsRTSController.*` |
| T2 · Designate | 5 | 10 | 8 | new `Campsite/NomadsBuildTool.*`, a `RTS/NomadsRTSController.*`, `Campsite/NomadsSite.*` |
| T5 · Paint the zone | 3 | 6 | 5 | `Campsite/NomadsBuildTool.*`, `UI/NomadsBuildMenuWidget.*` |
| T12 · Site panel | 3 | 5 | 5 | new `UI/NomadsSitePanelWidget.*`; `UI/NomadsHudWidget.*`, `RTS/NomadsRTSController.*` |
| **Total** | **17** | **27** | **21** | |

**Based on:** MS3's HUD lane. Its code (planned at 23 min) was all written 27 min after "go". Its Editor part (planned at 39) took about twice as long, because lanes waited
for one test copy. So the Editor column is my own running time, without waiting. **Guesses:** T2's Editor time (first see-through material on the ground) and all of the QA column.

- **T1:** button "Build" at the bottom centre (free space between log and info panel), options open upwards. A widget of its own, created by the HUD widget like the world map.
  The controller holds the active tool. While one is on, left and right mouse go to the tool and return before selecting or ordering. Esc: `ANomadsHUD::HandleEscapeKey` stops the tool first; without a tool it opens the Esc panel, as today.
- **T2:** the preview is the real mesh of the campfire or stockpile in a see-through material, green or red, moved to the ground under the cursor every frame.
  Allowed = the middle and 8 points on its rim are on the NavMesh and within 30 cm* in height (this covers water, slopes, cliffs, map edge, trees, rocks), no resource or other site
  overlaps (by their bounds: a pond's origin is at its corner), and a nomad can walk there. A click designates an `ANomadsSite`: same mesh, pale blue, see-through.
- **T5:** hold the left button and drag; a ring shows the brush (radius 4 m*). Paint and Erase are two buttons that show while the tool is on. Points between two frames are filled in, so a fast stroke has no gaps.
  The painted area is a set of 1 m cells in world coordinates: no map size needed, game speed has no effect. The zone's edge itself is drawn by the World lane.
- **T12 panel:** its own small panel at the top right, where the Character Panel is (never both: selecting a site clears the nomads). Name, state, "Missing: 1 rock, 2 wood",
  progress in %, "Nomads: 2 / 3" with - and +, and "Remove" (T15). Right-click with nomads asks `AddNomad` for each; if it says no (a finished stockpile, a fire that needs nothing), that nomad does what right-click does today.

## What the other lanes get (headers written; the header files are the reference)
- `Campsite/NomadsSite.h` (`ANomadsSite`). `NomadsSiteLook.cpp` is **this lane's** (Designate, FindFor, Finish, Remove, BeginPlay, EndPlay, the look); `NomadsSite.cpp` is Search and sites' (materials, work, fuel, who works there).
- `Campsite/NomadsPaintedArea.h`: 1 m cells. `RTS/NomadsRTSController.h`: `ENomadsBuildTool`, `IsBuildMenuOpen`, `StartBuildTool`, `UseBuildToolAt`, `CanPlaceSiteAt`, `SelectSite`.
- **Settings** (World's `Campsite/NomadsCampSettings.h`, already there): `CampfireClass`, `StockpileClass`, `GhostMaterial`, `BrushRadius`, `MaxHeightDifference`, `GetDefaultMaxNomads(Kind)`.
- **Widget names for tests:** `BuildButton`, `BuildCampfireButton`, `BuildStockpileButton`, `BuildZoneButton`, `SitePanel`, `SiteMinusButton`, `SitePlusButton`, `SiteRemoveButton`.

**Codex, T11:**
- **Icons:** the menu looks for `/Game/Nomads/UI/MS4/Build/T_Build`, `T_Campfire`, `T_Stockpile`, `T_CampsiteZone`, `T_Erase` (hard links, so they are cooked). Not imported = text only. Imported after build 2: they show after the next Editor start.
- **Preview and marked site:** `GhostMaterial` in `DA_NomadsCamp`, parameters `Color` and `Opacity`. Empty = the engine's plain material, opaque (no `M_BuildGhost` of our own). The code sends Codex's colours.
- **Brush ring:** drawn as HUD lines, no mesh or material (debug drawing would be missing from the .exe). **Edge of the zone:** the World lane.

## Calls into the World lane (`Campsite/NomadsCampsite.h`, agreed with World)
- `ANomadsSite::BeginPlay` → `AddSite(this)`, with kind and location already set, so `Designate` uses a deferred spawn.
- `EndPlay` → `ForgetSite(this)`, **not** `RemoveSite`; it also clears the site's link to its finished actor. `Remove()` and the panel → `RemoveSite(this)`, which destroys the site. `Finish()` → `NotifySiteFinished(this)`.
- Brush → `PaintZone`. Build menu open or closed → `SetZoneShown`. In `ANomadsHUD::DrawHUD`: `if (const UNomadsCampsite* Camp = UNomadsCampsite::Get(this)) { Camp->DrawZoneEdge(*this); }`
- Settings: `UNomadsCampSettings::Get(this)`. The two BP classes are empty until World makes `DA_NomadsCamp` (T4), so T2's `Finish()` needs T4. `CheatPlaceSite` is for tests.

## The user's answers (2026-12-27)
Sites only on ground the nomads see or remember · after a click that places a site the tool ends and the open menu is back · a right-click on a finished stockpile still delivers.

## How it works (for other lanes and later sessions)
- `Campsite/NomadsBuildTool` (`NomadsBuild::`): footprint, shape, tint, ground snap, `CanPlace`. Used by the preview and by `ANomadsSite`.
- Selected site = whatever `SelectEnvironmentActor` last got, through `ANomadsSite::FindFor` (the site itself, its finished fire or stockpile, or a pile on it). One source, so the panel can't disagree with the outline.
- Right-click on a site with nomads: `AddNomad(Unit, true)` each; refused nomads walk there. A finished stockpile skips this and delivers.
- `Finish()` registers a new fire with `ANomadsTimeWeather`, then calls `NotifySiteFinished`.

## Playtest list (no script can press these)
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
