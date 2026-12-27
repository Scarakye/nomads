# Build menu (MS4: T1, T2, T5, site panel of T12)

Status: **plan, written 2026-12-27. Nothing built; waits for the user's "go".** Targets and "done when": `Notes/milestones/M4-campsite.md`.
Paths are under `nomads_v1/Source/nomads_v1/`. New code goes in a new folder `Campsite/`, shared with the other two lanes.

## Plan per target (minutes)
| Step | Write | Editor, builds | QA | Files |
|---|---|---|---|---|
| 0 · Shared headers (below) | 3 | 2 | - | new `Campsite/NomadsSite.*`, `Campsite/NomadsPaintedArea.*` |
| T1 · Button and menu | 3 | 4 | 3 | new `UI/NomadsBuildMenuWidget.*`; `UI/NomadsHudWidget.*`, `RTS/NomadsHUD.cpp`, `RTS/NomadsRTSController.*` |
| T2 · Designate | 5 | 10 | 8 | new `Campsite/NomadsBuildTool.*`, a small Python script in `NomadsEnv` (makes `M_BuildGhost`); `RTS/NomadsRTSController.*`, `Campsite/NomadsSite.*` |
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

## What the other lanes get: one small first build
Written by this lane in step 0, compiled before anyone builds on it. A function nobody has filled in yet returns a harmless value.
```
enum ENomadsSiteKind { Campfire, Stockpile }
ANomadsSite                              one actor per site, from the click until its removal
  static Designate(World, Kind, Location)   creates it                                  Menu
  static FindFor(Actor)                     site of its patch, pile or fire, else null   Menu
  GetKind() · IsFinished() · GetFinishedActor() · GetSiteRadius()                        Menu
  Finish()                                  spawns the real BP and hides the ghost       Menu
  GetMissing() -> type and count · GetProgress() 0..1                                    Behaviour
  GetNomadCount() · GetMaxNomads() · SetMaxNomads(n) · AddNomad(Unit) -> bool            Behaviour
  Remove()                                                                              World (T15)
FNomadsPaintedArea                       plain struct: Paint(Point, Radius) · Erase(Point, Radius) · Contains(Point) · Clear() · GetCells()
ANomadsRTSController                     IsBuildMenuOpen() (T4's edge shows while true) · StartBuildTool(Tool) · UseBuildToolAt(Point) · StopBuildTool()
```
Settings on `ANomadsSite`: `DefaultMaxNomads` per kind (3*), the BP per kind (`BP_Campfire_Medium`, `BP_ResourcePatch`), `GhostMaterial`. Build tool: `BrushRadius` 400, `MaxHeightDifference` 30.
Selecting a finished site still gives the stockpile or fire as `GetSelectedEnvironmentActor()`, so outlines and old scripts keep working.

**Codex, T11:**
- **Icons:** 5, white on transparent, 64 x 64 px, readable at 32: Build, Campfire, Stockpile, Campsite zone, Erase. Slots: `UNomadsBuildMenuWidget` > Look. An empty slot shows the text only.
- **Preview and marked site:** one material for `GhostMaterial` with the parameters `Color` and `Opacity`. Must be translucent and unlit, with "Allow Custom Depth Writes" ticked (else no outline), and readable at noon and at night (fixed exposure). My placeholder `M_BuildGhost` has the same parameters.
- **Brush ring:** same material on a flat ring mesh. **Edge of the zone:** its slot belongs to the World lane.

## What this lane needs
- **World:** `UNomadsCampsite` (world subsystem) with `IsInside(Point)`, a list of sites that `ANomadsSite` joins and leaves by itself, and one `FNomadsPaintedArea` that my brush writes to
  through `PaintZone(Point, Radius, bErase)`. It redraws the edge while painting. T8 brings finished sites back as `ANomadsSite` too, or their panel is missing.
- **`ANomadsSite`: I write it, Behaviour owns it after the first build.** T2 is the first to need it, but nearly everything that changes later is building: wood, progress, who works there, fuel. Until then my panel shows made-up numbers.
  World only adds `Remove()`. One writer at a time; I ask Behaviour for changes after that.
- **One writer for `RTS/NomadsRTSController.*` and `UI/NomadsHudWidget.*`:** this lane, for all of MS4.

## Old checks that turn red
**0 expected** (read, not run). The Gym's own stockpile and fires have no `ANomadsSite`, so clicking and ordering them stays as it is. Closest calls:
- `t9_patch_selected_no_stale_resource` (`ms1-lane-b-tests/verify_lane_b.py`): stays green because sites get their own panel.
- `esc_*` in `ms3-hud-tests/verify_ms3_flow.py` and `qa_lane_b_flow.py`: they call the Esc panel directly, not through the key. Journey checks that expect a campfire and a stockpile on a new map belong to T3 (World lane).

## Risks
1. **Mouse shared with selecting and ordering.** A right-click that stops a tool must not send nomads anywhere, and a left button still held at that moment must not select. One check at the top of the three mouse functions.
   Scripts can't press real mouse buttons: they call the same functions, and the real clicks stay on the user's playtest list.
2. **Brightness:** an unlit material can be too bright or invisible at night. Pictures at 12:00 and 00:00 before Codex starts on it.
3. **A finished fire cuts a hole in the NavMesh** while its builders stand beside it. Behaviour tests it.
4. **NavMesh and slopes:** ramps are walkable, so the height check decides there. Tested on 20 generated regions: no allowed spot on water, a ramp or a resource.

## Question for the user (1)
**Can a site be placed on ground nobody has discovered?** ★ A: no, only where the player can see (seen now or remembered). Otherwise a red preview gives away hidden rocks and water. At night that is a small area. B: yes, anywhere.
Painting the zone works everywhere in both cases ("the whole region can be marked").

## Assumptions
- A tool stays on after a click, so several sites can follow. Right-click or Esc stops it; choosing another option switches.
- Esc without a tool opens the Esc panel, also while the menu is open. The Build button closes the menu, which also stops the tool.
- Only the medium campfire, no turning of the preview. Nomads standing on the spot don't block it.
- The panel shows "Nomads: 0 / 3" on a finished stockpile too, because the user asked for it on every site.
- One fixed brush size; the mouse wheel keeps zooming. In the packing phase before a move, Build is greyed out.
