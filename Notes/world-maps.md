# World maps (MS3 lane D: T20, T21, T22, T23)

Status (2026-12-24, 04:55 UTC): **T20 to T23 green in own tests on build 10, and the self-test `nomads.JourneyTest` 5/5 on build 11.** Targets and the user's words: `Notes/milestones/M3-third-milestone.md`.
- **Own tests:** build 11 (test copy): `nomads.JourneyTest` 5/5 (see "In the packaged .exe"). Build 10 (real project): `tier_rocks` 6/6, `thirst_tier` 4/4. Test copy, build 9: `check_seeds` 5/5 (450 maps on paper, 54 built), rocks on another height work. Build 8: `proof` 51/51, `swap_busy -Game` 21/21. Build 7, by Codex: `remember` 53/53 and a [longer check](../nomads_v1/Saved/handover/T23-build7/supplement.json) 66/66.
- **Next:** QA, request below.
- `run` = `powershell -ExecutionPolicy Bypass -File Notes/world-tests/run.ps1`; it takes and releases the test copy's lock itself.

Numbers marked * are placeholders to tune.

## Things on another height than the nomad
- **Was wrong (up to build 8 for rocks, up to build 9 for ponds):** the nomad said "Couldn't reach Rock / Water: no spot to stand on" and did something else.
- **Cause:** `StartMoveToFreeSpot` in `AI/NomadsUnitStateTreeNodes.cpp` looked only for ground at the nomad's feet, then at the thing's middle, each +-60 cm. The middle of a medium rock is 80 cm above its ground, of a big one
  130 cm; a pond's zero point is its floor, 100 cm below the shore.
- **Fix:** feet, then the thing's underside (`ANomadsResource::GetGroundZ()`, build 9), each +-60 cm, then the middle +-160 cm (build 10). Two tiers are 400 cm apart, so it can't land on the wrong one.
- **Proven on build 10:** by orders, with the nomad arriving: rocks up and down, a pond from the plateau. The search finds a place at each of the 1799 things on 54 maps.
- **Drinking uses the same search, also proven:** a nomad on a plateau with 78 % thirst, no water carried or stored anywhere and no order walks down to a pond and drinks (`thirst_tier`: thirst 78 to 3, the pond has 1 unit less).
- **For test scripts:** the state "Gathering" already counts on the way there, also to something the nomad chose itself. Arrived = `get_working_resource()` is the thing that was ordered.

## Request to QA: T20 to T23 (written 2026-12-24, not sent: the Producer says when)
```
Read .claude/skills/qa/SKILL.md and follow it.
from: MS3 D World maps · thread: see Notes/agents/roster.md · request: test
Feature: MS3 T20 generated maps, T21 stitched maps, T22 moving the tribe, T23 a map remembers · note: Notes/world-maps.md · what changed: all new
The user asked for: the "Player sees" and "Done when" lines of T20 to T23 in Notes/milestones/M3-third-milestone.md
Build: 11 (2026-12-24 04:41 UTC). Against build 10 only the self-test nomads.JourneyTest changed, not the game
Files: World/*, RTS/NomadsGameMode.*, Resources/NomadsResource.*, Environment/NomadsTimeWeather.*, Memory/NomadsMemoryComponent.*; packing is lane A's (RTS/NomadsUnit.*, AI/NomadsUnitStateTreeNodes.*)
```
- **Most useful to test, because lane D's own scripts don't:**
  - T22 with things going wrong: a nomad collapses while packing or walking (rescued first, or dies) · cancel while packing and while walking · empty stockpile · the last nomad dies on the way · a stuck nomad is put at the edge after 60 s*.
  - T22: name, looks, needs, knowledge, log and bag are the same before and after, field by field.
  - T21: over a longer stay on a map, no nomad ends up in the outer ring or off the map.
  - T23 as the player sees it: walk away and back on foot (own scripts change map by cheat), explored areas are back in the fog, a body turns into a skeleton and dust while the tribe is there.
  - The Gym still works as before: no journey there, resources and spawning unchanged.
- **Can be reused:** `Notes/world-tests/`, `CheatGoToMap`, `CheatNewWorld`, `SkipDays`. Give every nomad its own goal and set the 4 boredom chances to 0, or a move check fails without a bug.
- **Not testable by script:** whether the maps look good and different, and whether the black screen feels right.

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

UNomadsJourneySubsystem : UTickableWorldSubsystem                             // Get(WorldContext); null in the menu
  static void StartJourney(WorldContext, int32 Seed = 0);                     // T24. 0 = random. Opens Lvl_World
  static void ReturnToMenu(WorldContext);                                     // T25. Opens Lvl_Menu
  bool IsJourney() const;                                                     // false in the Gym
  ENomadsJourneyPhase GetPhase() const;      int32 GetWorldSeed() const;
  FIntPoint GetWorldSize() const;            FIntPoint GetCurrentMap() const; // 3 x 3; (0,0) = south-west. X counts north, Y counts east, like the ground's axes
  FNomadsMapInfo GetMapInfo(FIntPoint Map) const;                             // bVisited, bCurrent, bCanTravel, WhyNot (text), Edge, DaysAway
  bool RequestTravel(FIntPoint Map, FText& OutWhyNot);                        // T22. false = refused, with the reason to show
  bool CancelTravel();                                                        // until the map changes
  FIntPoint GetTravelTarget() const;                                          // only while packing, walking or changing map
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
  // for tests
  bool CheatGoToMap(FIntPoint Map);                                           // any map, at once. Console: nomads.Map <north> <east>
  void GetLastChangeSeconds(float& OutTotal, float& OutNavMesh) const;

FNomadsJourneyStats { int32 Days; int32 MapsVisited; TMap<ENomadsResourceType, int32> Gathered; TArray<FNomadsJourneyNomad> Nomads; }
FNomadsJourneyNomad { FText Name; bool bDead; FText Cause; int32 DeathDay; }  // written down at the death. DeathDay counts like Days: 0 = first day, -1 = alive
```
- **Travel is refused, with a reason,** when it is the current map, not a straight neighbour, the tribe is already leaving or changing map, or everyone is dead. A collapsed nomad is no reason: it is rescued first.
- **`GetMapBounds()`:** X and Y are all the ground, 128 x 96 m, with the walls 4 m* inside. Lowest Z = the lowest ground at the edge (0 on every map, because corners stay flat); a pond's floor is lower, but never at the edge. Highest Z = highest ground.
- **`OnMapReady` always comes:** if the NavMesh isn't done after 20 s*, it fires anyway, with an error in the log.
- **Phases at the start:** Loading is already set before any actor or widget starts. Loading and ChangingMap both end with OnMap, then `OnMapReady`.
- **Tribe dies during a map change:** `OnMapReady` comes first, then Over and `OnTribeDied`.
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

**Lane C (Codex):** all slots are in the data asset `/Game/Nomads/Data/DA_NomadsWorld`. It holds hard references, so everything in it gets cooked. An empty slot is left out of the map, with a line in the log, never an error.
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

## Proof: passed (2026-12-24, build 2)
Swapping the ground under living nomads works, so the tribe changes map inside one level.
| | NavMesh ready after | Whole change, black screen included |
|---|---|---|
| Editor, 4 swaps | 0.05 to 0.06 s | 0.61 to 0.68 s |
| The game itself (`-game`), 4 swaps | 0.06 to 0.12 s | 0.69 to 0.82 s |

After every swap: the same 6 nomads on the ground and walking, a path up the ramps, none across water, nobody in the outer ring, no errors from it in the log. Allowed were 5 s.
On generated maps, 54 in the Editor: NavMesh at most 0.17 s.
**In the middle of something (`swap_busy`, `-game`, 3 swaps on generated maps):** nomads gathering, resting, delivering, wandering, helping and collapsed were swapped. No crash, nobody falls, no target left over from the old map, they gather on the new one, HUD unharmed. A body stays behind on its map and is back when the tribe is.

## Check of the generated maps (T20, T21)
- **On paper: 450 maps (50 worlds), 0 problems.** Same seed twice = same map, neighbours' edges match, a way to everything. 1.6 rolls per map on average, 8 at most.
- **Really built: 54 maps (6 worlds), 0 problems (build 8).** A NavMesh path to every edge and every thing. That is about the map; whether a nomad accepts the order is another matter: `tier_rocks`.
- Pictures from above: `run look_maps -Game` (four neighbouring maps, in `Saved/WorldTests` of the test copy).

## In the packaged .exe (T27)
- Cook `Lvl_Menu`, `Lvl_World` and `Lvl_Gym`: `Tools/Build/Make-Build.ps1` cooks only the map it is given (Build Manager).
- Nothing from Python or found by name at run time: classes, meshes and materials only through `DA_NomadsWorld`.
- The `.exe` starts in `Lvl_Menu` (`GameDefaultMap`, lane B). Test scripts that rely on the default map must then name `Lvl_Gym`.
- Only a cooked build can show: full NavMesh rebuild, missing assets, grey materials.
- **The game tests itself: `nomads.JourneyTest`** (`World/NomadsJourneySelfTest.cpp`). Start: `nomads_v1.exe -ExecCmds="nomads.JourneyTest"`, from `Lvl_Menu`. Not in a Shipping build. `Notes/build-tests/Test-Build.ps1` runs and judges it.
  - **Build 11: 5/5** (test copy, no cook, 31 s; no errors from the game in the log). On foot at 8x to map (2, 1): 6 arrived, 0 died, map change 0.67 s. The packaged .exe has not run it yet.
  - **Pictures, all five looked at:** menu and game over screen readable, all 6 nomads in view in 2, 3 and 5.
  - **An off-centre tribe is not a fault:** the camera never shows ground past the edge of the map (T8). World 3886 starts at 80 % of the screen width, world 6234 at 56 %, measured with `start_view`: the view touches the east edge.
    After a trip the tribe stands right at an edge, so the camera also zooms in (`FocusOnLocation`), and it stays that close afterwards. That part is read from the code, not measured. For the user to judge in play.
  - Without a window the mouse sits in a corner and would pan the camera: the test keeps it in the middle, only with `-RenderOffscreen`. It also skips the edge the tribe came in by, because Unreal calls a path to the same spot invalid.

  | Step | Passes when | Time limit |
  |---|---|---|
  | `menu` | `Lvl_Menu` shows Start Journey and Quit | 60 s |
  | `start` | After the button's own click: map ready, 6 living nomads, clean statistics, NavMesh under everyone and a path to every edge with a neighbour | 90 s |
  | `travel` | The real trip, ordered through the world map's cell, at 8x speed: everyone who was still alive stands at the edge of the new map, same NavMesh check | 220 s |
  | `gameover` | All killed by the Kill cheat: the game over screen is up | 20 s |
  | `back` | Main menu button, menu, Start Journey again: same checks as `start` | 120 s |
  - Each step logs `JourneyTest: PASS|FAIL <step> <text>` and takes a picture `JourneyTest_<n>_<step>.png` in the screenshot folder. The first FAIL ends the test: a picture, `JourneyTest: DONE <passed>/5`, and the game quits. All limits together stay under the 600 s of `Test-Build.ps1`.
  - Limits run in real time. They can't catch a frozen game (nothing in it runs then): `Test-Build.ps1` closes that.
  - Without a cook: `powershell -ExecutionPolicy Bypass -File Notes/world-tests/run_journey.ps1` (`-Real` = in the real project). It takes the lock, then prints the steps, the errors and where the pictures are. In Play mode in the Editor it logs everything but doesn't quit.
  - It uses the names `StartJourneyButton`, `QuitButton`, `GameOverMenuButton`, `GameOverScreen`, `BlackScreen` (lane B's widgets): renaming one makes a step fail.

## Files
| Files | Who else | What lane D changes |
|---|---|---|
| `World/*` (new), `Lvl_World`, `DA_NomadsWorld`, `BP_NomadsWorldGameMode` | Codex fills slots in `DA_NomadsWorld` | Everything |
| `RTS/NomadsUnit.*`, `AI/NomadsUnitStateTreeNodes.*` | **Lane A writes** | Nothing. Lane A adds the lines above |
| `RTS/NomadsGameMode.*` | nobody | First build: spawning takes a count and a place. Journeys use the new child class `ANomadsWorldGameMode` |
| `Environment/NomadsTimeWeather.*` | **Codex** after the first build (T9 moon) | First build: `GetDaysElapsed()` (float), `SkipDays(Days)` for tests |
| `Resources/NomadsResource.*` | nobody | First build: `SetAmountLeft(int32)`, `GetFullAmount()` |
| `Status/NomadsStatusArea.*` | lane A | Nothing. The child class `ANomadsMapStatusArea` in `World/` has `Setup(Effect, HalfSize)` |
| `Memory/NomadsMemoryComponent.*` | **Lane B** after the first build (T7, text only) | First build: `TakeMemories` / `RestoreMemories` |
| `nomads_v1.Build.cs` | nobody | Nothing |
| `Config/DefaultEngine.ini` | **Lane B** | Nothing; lane B sets the start map |

### How a map is rolled
Order: edges · 1 to 2 hills with up to 2 ramps, sometimes a second step on top · 2 to 3 ponds · camp on flat ground within 32 m of a pond · 1 to 2 places with effects (Wet, Cold, Hot, Poisoned) · 2 to 3 groves of 4 to 6 trees · 3 to 4 patches of 3 to 4 plants, the first near the camp · 3 to 5 rocks, rather below cliffs · 2 to 4 spots for reeds. All numbers*.
- **Always the same map:** every random number comes from the world seed, the map's place and the number of the try. Changing the order or the number of rolls in the code changes all maps.
- **Edges (T21):** raised stretches and forest along a border are rolled from the border's own name (the map south or west of it), so both neighbours get the same. 5 cells at every corner and 5 around every gate stay flat.
- **Checked before use:** flat camp, one fire, one stockpile, enough of everything, water within 48 m, plants within 52 m, and a way to every thing and all four edges. Not good = rolled again, up to 60 times, from the 41st try on without hills and with a fixed first pond. Still not good = an Error in the log, and the last one is used.
- Trees and rocks never stand next to each other and never close off a part of the map.

### Where to tune (all in `DA_NomadsWorld`)
| Category | What |
|---|---|
| Amounts | Hills, ponds, places with effects, groves and their trees, patches and their plants, rocks, spots for reeds: Min and Max per map. Any change here changes every map |
| Things | Which Blueprints are used, from small to large |
| Away (T23) | Growth of plants and trees per day, spoiling of stored plants |
| Remains (T23) | Days until skeleton and dust, and their meshes |
| Journey | World size, start map, pack mode, room at the edge, stuck limit, black screen, NavMesh limit |
| Ground | Meshes, the two materials, width of the shore |

### Code
| File in `World/` | What it is |
|---|---|
| `NomadsWorldTypes.h` | The enums and structs all lanes share |
| `NomadsMapLayout.*` | A map as plain data, and the check that walks over it on paper (`FindReachable`, `FindProblem`) |
| `NomadsMapGenerator.cpp` | Rolls a map from the world seed (T20, T21): "How a map is rolled" |
| `NomadsMap.*` | Builds a layout: ground, ramps, walls, ponds, ground mask, things. Destroying it takes everything along |
| `NomadsMapStatusArea.*` | Status area that gets its effect and size from the layout |
| `NomadsWorldData.*` | The class of `DA_NomadsWorld` |
| `NomadsJourneySubsystem.*` | The journey: phases, leaving check, stuck nomads, map change, statistics |
| `NomadsJourneySelfTest.cpp` | `nomads.JourneyTest`: the game plays and judges a whole journey (T27) |
| `NomadsWorldGameMode.*` | Game mode of `Lvl_World`: map first, then 6 nomads at the camp |

Changed outside `World/`: `RTS/NomadsGameMode.*` (spawning split up, meant to leave the Gym as it was), `Resources/NomadsResource.*`, `Environment/NomadsTimeWeather.*`, `Memory/NomadsMemoryComponent.*`.
**What a map remembers (T23):** `SaveMap` writes down amounts, stock and each living nomad's memories by the thing's number in the layout; `RestoreMap` puts them back and works out the days away in one step; `UpdateBodies` swaps body, skeleton and dust once a second.
- **Short absences add up:** things and stored plants change in whole units only. The part of a unit that is left over (`Owed`, `SpoilOwed` in `FMapRecord`) is kept until the next absence. A stored plant goes only once all of it has spoiled.
- **`CheatNewWorld`** moves old deaths to map (-1, -1): the bodies are on no map of the new world, the statistics keep them.
- **`remember`** also checks five absences of 0.3 days each, and that an old body doesn't show up in a new world. The [supplement](../nomads_v1/Saved/handover/T23-build7/supplement.py) verified distant memories for all six nomads after short and 12-day absences, short absences during body and skeleton stages, and dust appearing during a stay. An initial probe used an unavailable Python property. The successful test checked remembered resources beyond 35 m to distinguish recall from a new sighting. Visual fog transitions and independent QA remain to check.

**Copying a file into Source:** never keep its old time (`cp -p`, `copy2`), and `touch` it afterwards. The build recompiles only what looks newer; build 5 crashed because `NomadsWorldData.h` had new content but an old time.

Scripts: `Notes/world-tests/` (`run.ps1 <name>` runs one in the test copy, with its lock). `tier_rocks` = orders to things on another height, `thirst_tier` = drinking from a plateau without an order, `start_view -Game -Level "/Game/Maps/Lvl_World?Seed=<n>"` = where the tribe is on screen at the start, `run_journey.ps1` = the self-test.
Building kit, measured: `SM_Cube` and `SM_Ramp` are 1 m with the pivot in a corner, `SM_Ramp` climbs towards its own -Y. The code fits any pivot and size.

## Assumptions
- Setting the hour by cheat stays on the same day. `SkipDays` is there to let days pass.
- Only straight neighbours can be reached (north, east, south, west), because the tribe walks to an edge. The world has an outer border.
- The player can cancel until the map changes. Travel takes no game time beyond the walk.
- A nomad that is stuck for 60 s* on its way (rule: "Stuck nomad" above) is put at the edge, with a line in the log: nobody is left behind.
- Things grow back only while the tribe is away. Share of the full amount per day away*: plants 100 %, trees 10 %, rocks 0. Stored plants spoil 10 % per day; stored water, wood and rock keep.
- "Explored areas stay" = what living nomads remember of that map (design bible: the player sees only what living nomads see or remember). A nomad forgets things that were already used up when it left.
- Days are counted by the game clock, so the time cheats also speed up regrowth and decay.
- One skeleton for all families. A dead nomad's record (name, cause, day) stays for the game over screen after its body is dust.
- Each map has about half as many resources as the Gym*.
- Raised ground along a border may have no ramp: then it is only a cliff to look at, and nothing to gather is up there.

## Answered by the user (2026-12-24)
The tribe starts on the middle map · the world map shows nothing of an unvisited map, only that it is there · ponds fill up as quickly as plants (later other mechanics decide) · an early test .exe after T22, tested by agents only.
