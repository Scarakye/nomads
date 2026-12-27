# Campsite zone (MS4 World and zone: T4, T3, T15, T8)

Status: **step 1 written (2026-12-27): headers and empty functions, not built yet.** Targets: `Notes/milestones/M4-campsite.md`. Numbers marked * are to tune.
Paths are below `nomads_v1/Source/nomads_v1/`. New folder `Campsite/`, shared with the other lanes.

**Done:** headers, stubs, settings slot on the game mode, test scripts. **Next:** after "build 1 is ready": T4, T3, T15, T8. **Files open:** none.

## Interface (in build 1; stubs return harmless values until their target)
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
  CheatPlaceSite(Kind, Location, bFinished)             // tests
  events: OnZoneChanged · OnSiteAdded · OnSiteFinished · OnSiteRemoved
UNomadsCampSettings (DA_NomadsCamp)                     // Get(WorldContext), never null
  every lane's numbers and art slots; GetDefaultMaxNomads(Kind)
ANomadsGameMode::CampSettings                           // holds the asset (Gym and journey)
```
- **Next header build (not in build 1), asked by Behaviour:** `ANomadsResource* DropLoose(Type, Count, Location)` on `UNomadsCampsite`: puts units on the ground as a loose resource, null if it can't. Built with T15, which uses the same step.
- **Build menu's one call** in `ANomadsHUD::DrawHUD`: `if (const UNomadsCampsite* Camp = UNomadsCampsite::Get(this)) { Camp->DrawZoneEdge(*this); }` and `SetZoneShown` when the menu opens or closes.
- **Behaviour:** the next stockpile for packing comes from `GetSites()` (no `GetStockpiles()` on the journey). Restored fires are out: `SetFuel(0)`.
- **Settings and art slots:** names in `Campsite/NomadsCampSettings.h`. An empty art slot keeps the placeholder. `CampfireClass` and `StockpileClass` are filled when the asset is made (my T4 turn): until then they are null.
- **Sites:** `ANomadsSite` is written by Build menu (`NomadsSiteLook.cpp`) and "Search and sites" (`NomadsSite.cpp`). This lane doesn't write in it.

## Plan per target
- **T4:** one circle per site (15 m*) plus the painted 1 m cells. Inside = in either, so touching circles are one zone by themselves. The edge is worked out once per change and laid on the ground.
  Also: make `DA_NomadsCamp` and have the game mode load it; fill the two BP classes.
- **T3:** the generator places no fire and no stockpile. Start: a flat, free spot at most 20 m* from the middle, else roll again. Files: `World/NomadsMapGenerator.cpp`, `World/NomadsMapLayout.cpp`, `World/NomadsMap.*`.
  Then one night without a fire and one day without a stockpile.
- **T15:** `RemoveSite` takes away the site, its circle and its fire. Each pile becomes one loose resource of the same type, amount and place: new `Resources/NomadsLooseResource`, a child of `ANomadsResource`,
  so hover, orders, gathering and memory work unchanged. Mesh from `LooseMeshes`, else the pile's look. `Resources/NomadsResourcePatch.*` hands over its piles.
- **T8:** a map's record gets finished sites (kind, place, stock) and loose resources, instead of one stock. Zone, painted ground and unfinished sites are dropped at the map change.
  Sites get thing numbers after the layout's, so memories of them come back. Files: `World/NomadsJourneySubsystem.*`, `World/NomadsMap.*`.

## Zone edge material (for Codex; slot `ZoneEdgeMaterial`)
- **Empty:** HUD lines (placeholder). **Set:** a ribbon on the ground, 25 cm* wide, made of one flat engine plane per edge segment (instanced static mesh, no new module needed).
- **Material:** translucent, unlit, "Apply Fogging" off, usage "Used with Instanced Static Meshes". Parameters `Color` (vector) and `Opacity` (scalar).
- **UVs:** V = the plane's UV.y (0 to 1 across). U in metres along the edge = `PerInstanceCustomData[0] + UV.x * PerInstanceCustomData[1]` (start of the segment, its length).
- One continuous mesh with U baked in would need a procedural or dynamic mesh module; not used.

## Tests
`Notes/ms4-world-tests/`: `verify_zone` (T4), `verify_start` (T3, 50 starts), `verify_no_camp` (T3, day and night), `verify_remove` (T15), `verify_move_on` (T8).
Run in the test copy: `run.ps1 <script>`. Written against build 1's names, not run yet. `CheatPlaceSite` is the cheat they use.

## Old checks that turn red with T3 (searched, not run)
10 scripts expect a stockpile or a fire on a fresh generated map: `Notes/world-tests/` `check_seeds`, `proof`, `remember`, `thirst_tier`, `tier_rocks`; QA's `verify_world_t22`, `verify_world_t21_t23`, `verify_world_art`
(its `t10_` fire checks), `verify_t22_pack`, `qa_lane_a`; also `wq.py` (`stock_set`) and `probe_api.py`.
Fix: each calls `CheatPlaceSite(..., true)` for a fire and a stockpile first; `check_seeds` and `t10_` get a new expected result. List them in the QA request.
Stay green: Gym scripts and `nomads.JourneyTest`.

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
