# Campsite zone (MS4 World and zone: T4, T3, T15, T8)

Status: **T4 and T3 passed QA on build 11 (2026-12-28). `RemoveSite`/`DropLoose` (T15) is built, but QA hasn't proven it yet: its test setup broke.** Targets: `Notes/milestones/M4-campsite.md`. Numbers marked * are to tune.
Paths are below `nomads_v1/Source/nomads_v1/`. New folder `Campsite/`, shared with the other lanes.

**Done:** T4, T3, T15, T8 built and own tests green (build 5): zone 14/14, start 2/2, day without a camp 9/9, remove 8/8, move on 6/6. `GhostMaterial` bound (T2 passed QA). **Next:** QA reports; then bind `LooseMeshes` (after T15), the fires (after T13), `ZoneEdgeMaterial` (after T4). **Files open:** none.

**Waiting for a build (after build 6):** zone edge now lies on the lowest hit under each point, so it no longer climbs onto blocker boxes, fires or props (QA T4 question). Compiles and result: not checked yet.

## Interface
```cpp
UNomadsCampsite : UWorldSubsystem                       // Get(WorldContext). Gym and journey
  HasZone() · IsInside(Point)                           // no zone = true everywhere; no NavMesh search, cheap
  IsActorInside(Actor)                                  // any part counts
  GetClosestPointInside(From) · FindRandomPointInside(Near, MaxDistance, Out)
  PaintZone(Point, Radius, bErase)                      // T5; never touches the circles
  SetZoneShown(bShown) · GetZoneEdge(OutPointPairs) · DrawZoneEdge(HUD)
  AddSite(Site)        // ANomadsSite::BeginPlay, with kind and place already set
  ForgetSite(Site)     // ANomadsSite::EndPlay: only off the list, also on map unload
  RemoveSite(Site)     // ANomadsSite::Remove: T15, destroys the site
  NotifySiteFinished(Site)                              // ANomadsSite::Finish
  GetSites() · FindNearestSite(From, Kind, bFinished)
  GetPickUpSecondsPerUnit(Resource)                     // 0 = not loose, usual time
  DropLoose(Type, Count, Location)                      // null = it can't
  CheatPlaceSite(Kind, Location, bFinished)             // tests; needs Build menu's Designate
  events: OnZoneChanged · OnSiteAdded · OnSiteFinished · OnSiteRemoved
UNomadsCampSettings (DA_NomadsCamp)                     // Get(WorldContext), never null
  every lane's numbers and art slots; GetDefaultMaxNomads(Kind)
ANomadsGameMode::CampSettings                           // holds the asset (Gym and journey)
```
- **Build menu's one call** in `ANomadsHUD::DrawHUD`: `if (const UNomadsCampsite* Camp = UNomadsCampsite::Get(this)) { Camp->DrawZoneEdge(*this); }` and `SetZoneShown` when the menu opens or closes.
- **Behaviour:** the next stockpile for packing comes from `GetSites()` (no `GetStockpiles()` on the journey). Restored fires are out: `SetFuel(0)`.
- **Settings and art slots:** names in `Campsite/NomadsCampSettings.h`; asset `/Game/Nomads/Data/DA_NomadsCamp`, loaded by the game mode. An empty art slot keeps the placeholder.
- **Sites:** `ANomadsSite` is written by Build menu (`NomadsSiteLook.cpp`) and "Search and sites" (`NomadsSite.cpp`). This lane doesn't write in it.

## Plan per target
- **T4:** one circle per site (15 m*) plus the painted 1 m cells. Inside = in either, so touching circles are one zone by themselves. The edge is worked out once per change and laid on the ground.
  Built: the edge is circle arcs plus cell sides, chained and traced onto the ground, worked out only when the zone changes.
- **T3:** built: the generator places no fire and no stockpile; the start spot is at most `StartFromMiddle` (20 m*) from the middle of every region, with a pond within 8 cells, else 11. `GetStockpile()` falls back to the first built stockpile.
- **T15:** `RemoveSite` takes away the site, its circle and its fire. Each stockpile pile becomes an `ANomadsLooseResource` (`Resources/`) where it lay, a child of `ANomadsResource`,
  so hover, orders, gathering and memory work unchanged. Look: `LooseMeshes`, else the pile's own mesh. `DropLoose(Type, Count, Location)` uses the same class; drops within 1 m of a heap add to it.
- **T8:** a map's record gets finished sites (kind, place, stock) and loose resources, instead of one stock. Zone, painted ground and unfinished sites are dropped at the map change.
  Sites get thing numbers after the layout's, so memories of them come back. Files: `World/NomadsJourneySubsystem.*`, `World/NomadsMap.*`.

## Zone edge material (for Codex; slot `ZoneEdgeMaterial`) · final inputs, checked against the code
- Not yet checked in the Editor: that the engine plane's UV.x runs along the segment (usual for that mesh). Check with the first material. The ribbon sits 8 cm above the ground.
- **Empty:** HUD lines (placeholder). **Set:** a ribbon on the ground, 25 cm* wide, made of one flat engine plane per edge segment (instanced static mesh, no new module needed).
- **Material:** translucent, unlit, "Apply Fogging" off, usage "Used with Instanced Static Meshes". Parameters `Color` (vector) and `Opacity` (scalar).
- **UVs:** V = the plane's UV.y (0 to 1 across). U in metres along the edge = `PerInstanceCustomData[0] + UV.x * PerInstanceCustomData[1]` (start of the segment, its length).
- One continuous mesh with U baked in would need a procedural or dynamic mesh module; not used.

## Tests
`Notes/ms4-world-tests/`: `verify_zone` (T4), `verify_start` (T3, 50 starts), `verify_no_camp` (T3, day and night), `verify_remove` (T15), `verify_move_on` (T8).
Run with `run.ps1 <script>` (test copy), or `-Real` for the real project. All green on build 5 (2026-12-27). Not covered: nomads walking to a removed site, no drop-off at a loose heap.
Traps: a script adds its own folder to `sys.path` before `from m4 import *`; a site spot 40 m from the nomads may be refused (keep within ~15 m); "stuck" must count new log lines, since water goes from pond to own supply with an empty bag.

## Old checks changed for T3 (for the QA request; not run yet)
- `world-tests/check_seeds`: campfire and stockpile on every map → none. `ms3-world-qa-tests/verify_world_t22`: `t22_new_stockpile_is_empty` → `t22_new_region_has_no_stockpile`.
- Setup only, same checks: `world-tests/` `proof`, `remember`, `thirst_tier`, `tier_rocks`; `ms3-world-qa-tests/` `wq.py`, `probe_api`; `ms3-behaviour-tests/` `qa_lane_a`, `verify_t22_pack` place a camp with `camp_cheat.stockpile(journey)` (`ms4-world-tests/camp_cheat.py`).
- User's words: "A journey starts with nothing built". `verify_world_t21_t23` needs no edit (it goes through `wq.py`). `verify_world_art` not checked: run it.

## Settled (user and Producer, 2026-12-27)
- Back on an old map, finished sites are the campsite again: circles return, painted ground doesn't, fires are out until someone brings wood.
- A loose unit takes 5 s to pick up (Behaviour changes the Harvest task).
- Campfires and stockpiles that stand in the Gym make no zone, need no wood and can't be removed.

## Assumptions
- The zone lasts until the map changes, so a cancelled trip changes nothing. Painted ground alone is a zone too.
- In a new region the tribe still arrives at its edge; only the journey's first region starts in the middle. The worn earth at the start spot stays.
- A removed campfire gives nothing back. Loose resources are saved with the region; loose plants spoil like stored ones.
- Art slots are meshes and materials; the fire's low and out looks are meshes.

## Risks
- Hills and ponds may leave no start spot near the middle: more maps are rolled again (how many: unknown until the paper check). Every generated map changes.
- Full bags without a stockpile: the delivery may be retried again and again. `verify_no_camp` tests it.
- HUD lines are drawn over hills and nomads, not behind them.
