# Campsite zone (MS4 World and zone: T4, T3, T15, T8)

Status: **T3, T4, T8 and T15 passed QA, last on build 14 (2026-12-28).** Targets: `Notes/milestones/M4-campsite.md`. Numbers marked * are to tune.
Paths are below `nomads_v1/Source/nomads_v1/`. Art slots in `DA_NomadsCamp` are bound.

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
- **Sites:** `NomadsSiteLook.cpp` handles spawning and the finished actor. `NomadsSite.cpp` handles work, fuel, and the crew.

## How it works
- **T4:** one circle per site (15 m*) plus the painted 1 m cells. Inside = in either, so touching circles are one zone by themselves. The edge is worked out once per change and laid on the ground.
  The edge is circle arcs plus cell sides, chained and traced onto the ground, worked out only when the zone changes.
- **T3:** the generator places no fire and no stockpile; the start spot is at most `StartFromMiddle` (20 m*) from the middle of every region, with a pond within 8 cells, else 11. `GetStockpile()` falls back to the first built stockpile.
- **T15:** `RemoveSite` takes away the site, its circle and its fire. Each stockpile pile becomes an `ANomadsLooseResource` (`Resources/`) where it lay, a child of `ANomadsResource`,
  so hover, orders, gathering and memory work unchanged. Look: `LooseMeshes`, else the pile's own mesh. `DropLoose(Type, Count, Location)` uses the same class; drops within 1 m of a heap add to it.
- **T8:** a map's record gets finished sites (kind, place, stock) and loose resources, instead of one stock. Zone, painted ground and unfinished sites are dropped at the map change.
  Finished sites and loose resources get thing numbers after the layout's, so memories of them come back. Files: `World/NomadsJourneySubsystem.*`, `World/NomadsMap.*`.

## Zone edge material (for Codex; slot `ZoneEdgeMaterial`) · final inputs, checked against the code
- The ribbon sits 8 cm above the lowest static hit or the pond surface, whichever is higher. Props and loose water do not lift the edge. The edge is cached until a zone change, so a drained pond can leave its old height in the cache.
- **Empty:** HUD lines (placeholder). **Set:** a ribbon on the ground, 25 cm* wide, made of one flat engine plane per edge segment (instanced static mesh, no new module needed).
- **Material:** translucent, unlit, "Apply Fogging" off, usage "Used with Instanced Static Meshes". Parameters `Color` (vector) and `Opacity` (scalar).
- **UVs:** V = the plane's UV.y (0 to 1 across). U in metres along the edge = `PerInstanceCustomData[0] + UV.x * PerInstanceCustomData[1]` (start of the segment, its length).
- One continuous mesh with U baked in would need a procedural or dynamic mesh module; not used.

## Tests
`Notes/ms4-world-tests/`: `verify_zone` (T4), `verify_start` (T3, 50 starts), `verify_no_camp` (T3, day and night), `verify_remove` (T15), `verify_move_on` (T8).
See the MS4 final regression in `Notes/qa.md`. Use legal placement points when a test relies on the Build tool; `CheatPlaceSite` bypasses placement rules.

## Settled (user and Producer, 2026-12-27)
- User's words: "A journey starts with nothing built".
- Back on an old map, finished sites are the campsite again: circles return, painted ground doesn't, fires are out until someone brings wood.
- A loose unit takes 5 s to pick up (Behaviour changes the Harvest task).
- Campfires and stockpiles that stand in the Gym make no zone, need no wood and can't be removed.

## Assumptions
- The zone lasts until the map changes, so a cancelled trip changes nothing. Painted ground alone is a zone too. Erasing the final cell with no site restores the no-zone rule (everywhere counts as inside, Q16).
- Travel through an edge enters from the opposite edge. A non-edge map change uses the central clearing, as the first spawn does. The worn earth at the start spot stays.
- A removed campfire gives nothing back. Loose resources are saved with the region; loose plants spoil like stored ones.
- Art slots are meshes and materials; the fire's low and out looks are meshes.

## Drawing fallback
- HUD lines are drawn over hills and nomads, not behind them.
