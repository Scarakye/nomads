# World maps (MS3 lane D: T20, T21, T22, T23)

Status: **planned, nothing built** (2026-12-23). Building starts at the user's "go". Targets and the user's words: `Notes/milestones/M3-third-milestone.md`.
Numbers marked * are placeholders to tune.

## Approach
1. **One level for the whole journey:** new `Lvl_World`, a copy of the Gym's light, look, NavMesh bounds and player start, without its ground and things. The Gym stays the test map.
2. **A map is data first.** `FNomadsMapGenerator` turns (world seed, map x/y) into a layout: 32 x 24 cells of 4 m, each with a tier (0 to 2) and a ground kind, plus a list
   of things (what, where, how many). Plain C++ without a level, so 50 seeds can be checked in one go. Same seed = same layout.
3. **Building it:** `ANomadsMap` places boxes and ramps (the Gym's `SM_Cube`, `SM_Ramp`; neighbouring cells of one height become one box) and spawns the existing Blueprints.
   Ordinary mesh components, no instancing and no plugin. Ponds are the 4 x 3 cell `BP_Water`, turned in steps of 90°.
4. **Changing map = swapping the ground under the tribe, in the same level.** Screen black, old map removed, new one built, NavMesh rebuilt, screen back.
   - The nomads are never destroyed. Looks, name, needs, knowledge, log and bags stay by themselves, also anything lane A adds (T5). HUD, clock and weather run on.
   - A new journey = opening `Lvl_World` again, so nothing can be left over from the last one.
   - Not chosen: loading a level per map. Every nomad would have to be saved and rebuilt field by field, and each new field could be forgotten. It is the fallback if the proof fails (about +40 min).
5. **Where the state lives:** `UNomadsJourneySubsystem`, which belongs to the level. It holds the seed and one record per visited map: amounts left, stockpile, bodies, each nomad's memories, the day the tribe left.
6. **NavMesh:** `RuntimeGeneration=Dynamic` is already set, and the Gym already uses it when a resource disappears. New: rebuilding everything at once. Nomads are held still until it is done.
   Water: a box that blocks walking and cuts the NavMesh. The outer ring of cells (4 m*) is the same: ground to look at, but walled off and without NavMesh. Nobody can wander off,
   and no nomad stands in a corner the camera can't show. Nothing to gather is placed in the ring; the tribe leaves and arrives just inside it.

## Interface (all in the first small build)
New folder `Source/nomads_v1/World/`. Until a lane fills in its part, a simple stand-in works.
```cpp
enum class ENomadsMapEdge : uint8 { North, East, South, West };               // North = +X, East = +Y
enum class ENomadsJourneyPhase : uint8 { Loading, OnMap, Packing, Walking, ChangingMap, Over };

UNomadsJourneySubsystem : UWorldSubsystem                                     // Get(WorldContext); null in the menu
  static void StartJourney(WorldContext, int32 Seed = 0);                     // T24. 0 = random. Opens Lvl_World
  static void ReturnToMenu(WorldContext);                                     // T25. Opens Lvl_Menu
  bool IsJourney() const;                                                     // false in the Gym
  ENomadsJourneyPhase GetPhase() const;      int32 GetWorldSeed() const;
  FIntPoint GetWorldSize() const;            FIntPoint GetCurrentMap() const; // 3 x 3; (0,0) = south-west
  FNomadsMapInfo GetMapInfo(FIntPoint Map) const;                             // bVisited, bCurrent, bCanTravel, WhyNot (text), Edge, DaysAway
  bool RequestTravel(FIntPoint Map, FText& OutWhyNot);                        // T22. false = refused, with the reason to show
  bool CancelTravel();                                                        // until the map changes
  void GetReadyCount(int32& OutReady, int32& OutAlive) const;                 // "Packing 4/6"
  FVector GetArrivalPoint() const;                                            // camera, after OnMapReady (first map: the camp)
  bool IsOnThisMap(const ANomadsUnit*) const;                                 // false = its body is on another map
  FNomadsJourneyStats GetStats() const;                                       // T25, below
  FBox GetMapBounds() const;                                                  // T8 camera; the same on every map
  events: OnPhaseChanged(Old, New) · OnMapReady(Map) · OnTribeDied()
  // for lane A
  ANomadsResourcePatch* GetStockpile() const;
  FVector GetLeaveSpot(const ANomadsUnit*) const;                             // own spot at the edge, on the NavMesh
  bool IsAtLeaveEdge(const ANomadsUnit*) const;
  ENomadsPackMode GetPackMode() const;                                        // AsMuchAsPossible (now), SupplyOnly
  void NotifyGathered(ENomadsResourceType, int32);  void NotifyDied(ANomadsUnit*, const FText& Cause);  // do nothing in the Gym

FNomadsJourneyStats { int32 Days; int32 MapsVisited; TMap<ENomadsResourceType, int32> Gathered; TArray<FNomadsJourneyNomad> Nomads; }
FNomadsJourneyNomad { FText Name; bool bDead; FText Cause; int32 DeathDay; }  // written down at the death. DeathDay counts like Days: 0 = first day, -1 = alive
```
- **Travel is refused, with a reason,** when it is the current map, not a straight neighbour, the tribe is already leaving or changing map, or everyone is dead. A collapsed nomad is no reason: it is rescued first.
- **`GetMapBounds()`:** X and Y are all the ground, 128 x 96 m, with the walls 4 m* inside. Lowest Z = the lowest ground at the edge (0 on every map, because corners stay flat); a pond's floor is lower, but never at the edge. Highest Z = highest ground.
- **`OnMapReady` always comes:** if the NavMesh isn't done after 20 s*, it fires anyway, with an error in the log.
- **Who decides when to leave:** the subsystem, once a second: everyone alive is ready and nobody is collapsed.
- **Stuck nomad:** the 60 s* run only while `IsWalkingToLeave()` is true and the nomad gets no closer to its spot. They pause while it rests, eats, packs, helps or follows an order, and start again when it gets 1 m closer.

### Lane A writes these lines for lane D (first build)
The simple versions below are enough for the proof. Lane A replaces them for T22; names and meaning stay.
```cpp
// NomadsUnit.h, public. All four: UFUNCTION(BlueprintCallable, Category = "Unit|Journey")
void BeginJourney();             // called once per living nomad, also a collapsed one: it must go on by itself after it gets up
bool IsReadyToLeave() const;     // packed and at the edge
bool IsWalkingToLeave() const;   // packed and walking to its spot right now. false while it rests, eats, packs, helps, follows an order or is down
void EndJourney(bool bArrived);  // false = cancelled. true = called while the screen is black and it is held still, before its brain starts again
void SetHeldStill(bool bHeld, bool bLog = true);   // existing. New: bLog false = no "Cheat: held still" / release line. Lane D uses it during the change
// private
bool bLeaving = false;

// NomadsUnit.cpp
#include "World/NomadsJourneySubsystem.h"
void ANomadsUnit::BeginJourney()
{
	UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	if (!Journey || IsDead()) { return; }
	bLeaving = true;
	if (!IsDown()) { MoveToLocation(Journey->GetLeaveSpot(this)); }
}
bool ANomadsUnit::IsReadyToLeave() const
{
	const UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this);
	return Journey && bLeaving && !IsDown() && Journey->IsAtLeaveEdge(this);
}
bool ANomadsUnit::IsWalkingToLeave() const { return bLeaving && !IsDown() && !IsReadyToLeave(); }
void ANomadsUnit::EndJourney(bool bArrived)
{
	bLeaving = false;
	ClearGatherTarget(); ClearMeetTarget(); ClearWatchTarget(); ClearDeliveryOrder();
	ActiveOrderKind = QueuedOrderKind = SuspendedOrderKind = ENomadsOrderKind::None;
	StopMove();
}
```
| Call | Where exactly |
|---|---|
| `if (UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(this)) { Journey->NotifyDied(this, Cause); }` | `ANomadsUnit::Die`, after `SetActorTickEnabled(false)`, **before** the loop that looks for living nomads (it returns early). `bDead` must already be true. `Cause` = "Died of thirst", "Died of hunger" or "Killed (cheat)" |
| `if (UNomadsJourneySubsystem* Journey = UNomadsJourneySubsystem::Get(Unit)) { Journey->NotifyGathered(Type, Taken); }` | `NomadsUnitStateTreeNodes.cpp`, gathering task, right after `Unit->AddCarried(Type, Taken);`. Nowhere else: eating from a plant and the quick grab of a rescue don't count as gathered |

**Lane B:** `Lvl_Menu` and its game mode, world map screen, game over screen, the black screen (from `OnPhaseChanged` ChangingMap to `OnMapReady`), which also swallows clicks: an order would wake a held nomad. A dead nomad's list row must not move the camera when its body is on another map.

**Lane C (Codex):** all slots are in the data asset `/Game/Nomads/Data/DA_NomadsWorld`. It holds hard references, so everything in it gets cooked. An empty slot = stand-in, never an error.
| Slot | What the generator gives |
|---|---|
| `GroundMaterial` | On every top surface and ramp, as its own mesh part. Gets `GroundMask` (one linear texture per map, soft edges, 1 m per pixel: R forest, G dirt, neither = grass, B = nearness to water, 1 at the shore to 0 at 4 m*), `MapMin`, `MapSize` (cm) |
| `CliffMaterial` | On the box below each top, a separate part with its own slot |
| `SkeletonMesh`, `DustMesh` | `SM_Skeleton`, `SM_Dust`. Placed on the body's ground point and yaw, swapped by age |
| `ReedsClass` | `BP_Reeds`. Spots on reachable banks are rolled even while it is empty, so adding it changes nothing else on a map |
| Class lists for trees, plants, rocks, water, campfire | The existing `BP_Wood_*`, `BP_Grass*`, `BP_Rock_*`, `BP_Water`, `BP_Campfire_Medium` |
- **Agreed with Codex:** one ground material with the mask, not a ground kind per piece (that would give hard 4 m squares).
- **`DA_NomadsWorld`:** lane D creates it after build 1 and says so. After that Codex fills and saves its own slots; only one Editor saves it at a time.
- World XY is continuous: every map sits around the world origin and no piece has its own UVs.
- Wet and snowy ground: `GroundMaterial` reads `Wetness` and `SettledSnow` from `MPC_FireTrial`. The old way only knows `M_TerrainProof`.
- **`NomadsDiscovery.*`: lane D doesn't touch it.** Explored areas come from the nomads' memories, which lane D stores per map in `NomadsMemoryComponent.*`. T9 must keep drawing from those memories; if it stores a picture of its own, clear it on `OnMapReady`.

## Targets, steps, estimates
Tests run in the test copy (`Notes/producer/locks.md`), also during a build. Assets are made and saved in the real project.
Offline = own writing. Editor = own scripts and checks. Not included, as in the MS3 file: builds (3 for this lane, 5 to 8 min each, shared with other lanes), QA, waiting.
| Target | Steps | Offline / Editor | Biggest risk |
|---|---|---|---|
| **First: interface + proof** | Headers and stand-ins above · two hand-made layouts · 6 nomads swap map 4 times | 5 / 8 | See "Proof" |
| **T20** | Generator: tiers, ramps, ponds, camp, groves, rocks, status areas · repair or re-roll until valid · `ANomadsMap` · script makes `Lvl_World`, `DA_NomadsWorld`, `BP_NomadsWorldGameMode` · check on 50 seeds | 10 / 15 | A map that passes the check on paper but not on the NavMesh (narrow gaps between trees) |
| **T21** | World seed to 9 maps · edges come from the pair of maps, so both sides get the same heights · walled ring | 3 / 3 | Matching edges can close off a corner: corners stay flat |
| **T22** | Phases, leaving check, swap, arrival at the opposite edge · joining lane A's packing and lane B's screen | 8 / 10 | One nomad that never gets ready holds up everyone |
| **T23** | Save and restore amounts, stock, memories · regrowth and spoiling · `ANomadsRemains` (body, skeleton, dust) | 8 / 10 | Memories point at things that get rebuilt: matched by their number in the layout |
| **Total** | | **34 / 46** | |

**T20 check on 50 seeds:** (a) layout only, 50 worlds = 450 maps: same seed twice gives the same map, water, plants, wood and rock present, camp flat and near water, every thing and every used edge reachable. (b) 50 maps really built in a headless Editor: NavMesh path from the camp to every resource and edge.

## Proof first: yes, together with the interface build
**Question:** does swapping the ground under living nomads work, with a full NavMesh rebuild? Everything else stands on it.
**Pass:** 4 swaps in play mode and 4 in a headless `-game` run: NavMesh ready within 5 s*, all 6 nomads walk afterwards, a path over a ramp exists, none across water, no errors in the log.
**Fail:** fall back to a level load per map before any generator work starts.

## In the packaged .exe (T27)
- Cook `Lvl_Menu`, `Lvl_World` and `Lvl_Gym`: `Tools/Build/Make-Build.ps1` cooks only the map it is given (Build Manager).
- Nothing from Python or found by name at run time: classes, meshes and materials only through `DA_NomadsWorld`.
- The `.exe` starts in `Lvl_Menu` (`GameDefaultMap`, lane B). Test scripts that rely on the default map must then name `Lvl_Gym`.
- Only a cooked build can show: full NavMesh rebuild, missing assets, grey materials.

## Files
| Files | Who else | What lane D changes |
|---|---|---|
| `World/*` (new), `Lvl_World`, `DA_NomadsWorld`, `BP_NomadsWorldGameMode` | Codex fills slots in `DA_NomadsWorld` | Everything |
| `RTS/NomadsUnit.*`, `AI/NomadsUnitStateTreeNodes.*` | **Lane A writes** | Nothing. Lane A adds the lines above |
| `RTS/NomadsGameMode.*` | nobody | First build: spawning takes a count and a place. Journeys use the new child class `ANomadsWorldGameMode` |
| `Environment/NomadsTimeWeather.*` | **Codex** after the first build (T9 moon) | First build: `GetDaysElapsed()` |
| `Resources/NomadsResource.*` | nobody | First build: `SetAmountLeft(int32)` |
| `Status/NomadsStatusArea.*` | nobody | First build: `Setup(Effect, HalfSize)` |
| `Memory/NomadsMemoryComponent.*` | **Lane B** after the first build (T7, text only) | First build: `TakeMemories` / `RestoreMemories` |
| `nomads_v1.Build.cs` | nobody | Nothing |
| `Config/DefaultEngine.ini` | **Lane B** | Nothing; lane B sets the start map |

## Assumptions
- Only straight neighbours can be reached (north, east, south, west), because the tribe walks to an edge. The world has an outer border.
- The player can cancel until the map changes. Travel takes no game time beyond the walk.
- A nomad that is stuck for 60 s* on its way (rule: "Stuck nomad" above) is put at the edge, with a line in the log: nobody is left behind.
- Things grow back only while the tribe is away. Share of the full amount per day away*: plants 100 %, trees 10 %, rocks 0. Stored plants spoil 10 % per day; stored water, wood and rock keep.
- "Explored areas stay" = what living nomads remember of that map (design bible: the player sees only what living nomads see or remember). A nomad forgets things that were already used up when it left.
- Days are counted by the game clock, so the time cheats also speed up regrowth and decay.
- One skeleton for all families. A dead nomad's record (name, cause, day) stays for the game over screen after its body is dust.
- Each map has about half as many resources as the Gym*.

## Open questions for the user (★ = recommended, used if there is no answer)
1. Where does the tribe start? ★ In the middle map, with all four neighbours to choose from · in a corner, so that the world opens up slowly.
2. What does the world map show of a map nobody has visited? ★ Nothing, only that it is there · a hint (e.g. "much water").
3. Do ponds fill up again while the tribe is away? ★ Yes, as quickly as plants · slowly · never.
4. May one early test .exe be cooked once T22 works? ★ Yes: faults that only show in an .exe then turn up early, not at the very end · no, only the one at the end.
