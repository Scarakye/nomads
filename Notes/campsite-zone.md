# Campsite zone (MS4 World and zone: T4, T3, T15, T8)

Status: **plan and estimates, 2026-12-27. Nothing is built.** Targets: `Notes/milestones/M4-campsite.md`. Numbers marked * are placeholders to tune.
Paths are below `nomads_v1/Source/nomads_v1/`. Names under "Interface" are proposals until step 1 is built; they fit the plan in `Notes/build-menu.md`.

## 1. Targets
| Step (minutes) | My writing | My Editor and build turns | QA |
|---|---|---|---|
| 1 Interface: zone question, list of sites, settings asset | 3 | 8 | - |
| T4 zone | 4 | 8 | 8 |
| T3 empty start | 3 | 12 | 12 |
| T15 remove a site | 4 | 7 | 8 |
| T8 moving on | 5 | 12 | 10 |
| Old test scripts (section 4) | 4 | 10 | - |
| **Total** | **23** | **57** | **38** |

**Basis:** writing = expected amount of code at my own speed, plus reading. Editor = MS3's plan for the same kind of work (T20 10 / 15, T22 and T23 8 / 10 each, `world-maps.md`); a build is 5 to 8 min with its queue.
QA minutes are a guess. Not included: waiting for the lock or other lanes, and fix rounds.

- **T4:** a world subsystem holds one circle per site (15 m*) and the painted 1 m cells. Inside = in a circle or on a painted cell, so touching circles are one zone by themselves.
  The edge is worked out once per change, laid on the ground, and drawn as lines on the HUD layer: fog and night can't hide it, and it needs no material.
  Files: new `NomadsCampsite` and `NomadsCampSettings` in the new folder `Campsite`; one call in `RTS/NomadsHUD.cpp`; new asset `DA_NomadsCamp`, held by `RTS/NomadsGameMode.*`.
- **T3:** the generator places no fire and no stockpile. The start is a flat, free spot at most 20 m* from the middle, else the map is rolled again. Checked on paper (450 maps) and built (54 maps, 50 were asked for).
  Then one night without a fire and one day without a stockpile. Files: `World/NomadsMapGenerator.cpp`, `World/NomadsMapLayout.cpp`, `World/NomadsMap.*`.
- **T15:** `RemoveSite` takes away the site, its circle and its fire. Each pile becomes one loose resource of the same type, amount and look, in the same place. It is a child of `ANomadsResource`, so hover, orders, gathering and memory should work without new code.
  Files: new `NomadsLooseResource` in `Resources`; `NomadsCampsite`; `Resources/NomadsResourcePatch.*` (hands over its piles).
- **T8:** a map's record gets a list of finished sites (kind, place, stock) and loose resources, instead of one stock. Zone, painted ground and unfinished sites are dropped at the map change. Sites get thing numbers after the layout's, so memories of them come back too.
  Files: `World/NomadsJourneySubsystem.*`, `World/NomadsMap.*`. Packing at several stockpiles is in `AI/NomadsUnitStateTreeNodes.cpp` (section 3).

## 2. Interface for the other lanes (step 1, in the first small build)
```cpp
UNomadsCampsite : UWorldSubsystem                            // Get(WorldContext). Gym and journey
  bool HasZone() const;
  bool IsInside(const FVector& Point) const;                 // no zone yet = true everywhere: callers need no special case
  FVector GetClosestPointInside(const FVector& From) const;  // the way back in
  bool FindRandomPointInside(const FVector& Near, float MaxDistance, FVector& Out) const;  // on the NavMesh, for wandering
  void PaintZone(const FVector& Point, float Radius, bool bErase);  // T5; never touches the circles
  void SetZoneShown(bool);                                   // the edge is visible: Build menu open
  void GetZoneEdge(TArray<FVector>& OutLines) const;         // pairs of points on the ground, for Codex's look
  void AddSite(ANomadsSite*);  void RemoveSite(ANomadsSite*);  // joining, and T15 (finished or not)
  TArray<ANomadsSite*> GetSites() const;
  ANomadsSite* FindNearestSite(const FVector& From, ENomadsSiteKind, bool bFinished) const;
  events: OnZoneChanged() · OnSiteAdded(Site) · OnSiteFinished(Site) · OnSiteRemoved(Site)
UNomadsCampSettings (DA_NomadsCamp): SiteRadius 15 m, StartFromMiddle 20 m; other lanes add their settings
UNomadsJourneySubsystem: GetStockpiles() is new; GetStockpile() stays and returns the first finished one, or null
```

## 3. What this lane needs
- **Site class `ANomadsSite`: Build menu writes it, Behaviour owns it after the first build.** T2 needs it first, and nearly everything that changes later is building and fuel. This lane doesn't write in it: its `Remove()` only calls `RemoveSite`.
  An unfinished stockpile must not be an `ANomadsResourcePatch` (already so in their plan): then everything that looks for stockpiles or lights ignores it, with no change there.
- **Settings:** Build menu plans them on `ANomadsSite`. A plain C++ class has no Details panel to tune them in, so I propose `DA_NomadsCamp`. It also makes sure the Blueprints get into the packaged game.
- **Behaviour:** a way to restore a fire that is out; packing at the next stockpile while there is room (`FNomadsLeaveTask`, in its file); fixes in its file if T3 finds nomads stuck without a stockpile or a fire.
- **Build menu:** the painted cells (`FNomadsPaintedArea`), the Remove button, `SetZoneShown`, and its OK for one call in `RTS/NomadsHUD.cpp`. **Codex:** can replace the HUD lines later, from `GetZoneEdge`.

## 4. Old checks that turn red (searched, not run)
10 scripts expect a stockpile or a fire on a fresh generated map:
- **`Notes/world-tests/` (5):** `check_seeds`, `proof`, `remember`, `thirst_tier`, `tier_rocks`.
- **QA's (5):** `verify_world_t22`, `verify_world_t21_t23`, `verify_world_art` (its `t10_` fire checks), `verify_t22_pack`, `qa_lane_a`. Also the helper `wq.py` (`stock_set`) and `probe_api.py`.
- **Fix:** a test cheat that places a finished fire and stockpile, called first. `check_seeds` and `t10_` also get a new expected result. QA's folders need QA's OK.
- **Should stay green:** Gym scripts (the Gym's own fires and stockpiles make no zone) and `nomads.JourneyTest` (names neither).

## 5. Risks and assumptions
- **Start near the middle:** hills and ponds may leave no room, so more maps are rolled again; how many is unknown until the paper check. Every generated map changes, also the ones the user knows.
- **Full bags without a stockpile:** the delivery fails and may be retried again and again. Tested first. For a night without a light the code already has a rule.
- **HUD lines** are drawn over hills and nomads, not behind them. T8 waits if Behaviour's packing comes late.
- Assumed: the zone lasts until the map changes, so a cancelled trip changes nothing · painted ground alone is a zone too · in a new region the tribe still arrives at its edge · the worn earth at the start spot stays.
- Assumed: a removed campfire gives nothing back, finished or not · loose resources are saved with the region, loose plants spoil like stored ones · the Gym's own fires and stockpiles can't be removed; sites designated there work fully.

## Questions (★ = used if there is no answer)
1. **The tribe comes back to its old fires and stockpiles.** A ★ they are its campsite again: circles back, painted ground not, fires out until someone brings wood. B they stay remains without a zone until the player designates something new.
2. **Picking up loose resources** (gathering takes 3 min per unit). A ★ 5 s* per unit, because the work was already done (one line in Behaviour's file). B the same 3 min.
