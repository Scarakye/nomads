# Discovery and Memory (T18, T19 · session discovery-1, MS1 lane B)

Status (2026-12-23): **in the game and switched on; tested by hud-world-1 (build 8, passed, no bugs: `Notes/hud-world.md`); committed (`0378ebc`), closed with MS1.**
Terms: "nomads" = player units, "resources" = gatherables.

## Progress
- **Done:** plan; code; lines in `RTS/` and `UI/`; fog material `/Game/Nomads/Discovery/M_FogOfWar` (the only asset); T18 + T19 test.
- **Files open:** none. This feature owns `Source/nomads_v1/Discovery/`, `Source/nomads_v1/Memory/`, `Content/Python/NomadsDiscovery/`,
  `Content/Nomads/Discovery/`.

## What the user asked
- T18: "Places and resources stay hidden until a nomad has seen them. Fog of war is applied across the whole map, but a small radius around
  each nomad acts as their vision area. Weather effects can affect vision, e.g. all nomads' vision area reduces significantly at nighttime if they
  are not within a source of light. A cheat shows everything."
- T19: "Nomads remember points of interest (e.g. resources, terrain features) they have seen before. [...] In the meantime, memories are
  logged and displayed in the Memory section of the UI panel."
- Fog after leaving: fully dark again, "unless the fog is in memory".

## How it works
1. **Circles.** `ANomadsDiscovery` (spawned at play start on maps that use the Nomads game mode, like the time/weather actor) makes a list 10 times a
   second: one *seen* circle per living nomad (15 m; 4 m when `IsDark()` and not `IsLit()`), one *remembered* circle per remembered place.
2. **States.** Inside a seen circle = seen now. Only inside a remembered circle = remembered. Neither = unseen. Nothing else is stored:
   the circle list is the truth for clicks, and the memories live on each nomad.
3. **Drawing.** The circles are painted into a small brightness picture of the map (one pixel = 50 cm, 260 x 196 for the Gym): 1 seen, 0.35
   remembered, 0 unseen, with soft edges and a 0.4 s fade. A post-process material on the player's camera looks up each pixel's ground position in it.
   It runs after the tonemapper: exposure is already measured by then, so dark areas don't make the lit ones too bright.
4. **Hiding resources** = the black picture plus one check in the cursor pick. Nothing is switched off, so nomads keep behaving as before.
5. **Memory.** `UNomadsMemoryComponent` on each nomad. In the same pass, every point of interest touching a nomad's seen circle is added or updated.
   A remembered thing that no longer exists is removed once the nomad sees its place. A dead nomad's memories are wiped.
6. **Points of interest:** resources, work sites, stockpiles, campfires, and status areas (the "terrain features" that exist now).

**Cost:** measured on 12 nomads: too small to see in the frame time (fog on 11.79 ms, off 11.74 ms at 1920x1080). On the graphics card:
one texture lookup per pixel. A 48 KB picture is uploaded while something fades.
**Replaceable:** the map size comes from the NavMesh bounds, so generated maps need no change. Another fog look = another material.

## Usable by others
| What | Where |
|---|---|
| `CanSeePoint(World, Point)`, `CanSeeActor(World, Actor)` | static on `ANomadsDiscovery`: seen now or remembered. No discovery on the map = always true |
| `IsSeenNow(Point)`, `GetVisionRadius(Nomad)`, `SetRevealAll(bool)`, `IsRevealAll()` | `ANomadsDiscovery::Get(World)` |
| `GetMemories()` (newest first), `Remembers(Actor)`, `ForgetEverything()` | `UNomadsMemoryComponent` on the nomad |

## Lines for other files
All in since build 2. Kept here as the list of what this feature touches outside its own folders.

**1. `RTS/NomadsUnit.h`**
- With the forward declarations: `class UNomadsMemoryComponent;`
- Below `GetActivityLog()`:
```cpp
	/** The places and resources this nomad has seen itself (see Notes/discovery-memory.md). */
	UFUNCTION(BlueprintPure, Category = "Unit|Memory")
	UNomadsMemoryComponent* GetMemory() const { return Memory; }
```
- Below the `ActivityLog` property:
```cpp
	/** What this nomad remembers seeing (Notes/discovery-memory.md). Filled by ANomadsDiscovery. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Unit|Memory")
	TObjectPtr<UNomadsMemoryComponent> Memory;
```

**2. `RTS/NomadsUnit.cpp`**
- Include: `#include "Memory/NomadsMemoryComponent.h"`
- Constructor, below the `ActivityLog = CreateDefaultSubobject...` line:
```cpp
	Memory = CreateDefaultSubobject<UNomadsMemoryComponent>(TEXT("Memory"));
```

**3. `RTS/NomadsRTSController.cpp`** (hover, left-click and right-click all go through this one pick)
- Include: `#include "Discovery/NomadsDiscovery.h"`
- `PickEnvActorUnderCursor()`, directly after the declaration `FHitResult Hit;`:
```cpp
	// Fog of war: what the player can't see can't be hovered, selected or ordered (Notes/discovery-memory.md).
	auto Visible = [this, &Hit](AActor* Found) { return Found && ANomadsDiscovery::CanSeePoint(this, Hit.ImpactPoint) ? Found : nullptr; };
```
- Same function: `if (AActor* Found = ResolveEnvTarget(Hit.GetActor()))` → `if (AActor* Found = Visible(ResolveEnvTarget(Hit.GetActor())))`
  and `return ResolveEnvTarget(Hit.GetActor());` → `return Visible(ResolveEnvTarget(Hit.GetActor()));`
- `UpdateHover()`, as its first lines:
```cpp
	// A selected object that went dark lets go (its last witness died).
	if (SelectedEnvActor.IsValid() && !ANomadsDiscovery::CanSeeActor(this, SelectedEnvActor.Get()))
	{
		InspectResource(nullptr);
		SelectEnvironmentActor(nullptr);
	}
```

**4. `UI/NomadsHudWidget.h`** below `UFUNCTION() void HandleLabelsToggle();`: `UFUNCTION() void HandleRevealToggle();`

**5. `UI/NomadsHudWidget.cpp`**
- Include: `#include "Discovery/NomadsDiscovery.h"`
- `BuildCheatPanel()`, above `TimePanelToggleButton = MakeCheatButton(...)`:
```cpp
	UButton* RevealButton = MakeCheatButton(Buttons, TEXT("Show whole map: OFF"));
	RevealButton->Rename(TEXT("RevealMapButton"), WidgetTree); // named so RefreshToggleButtons and scripts can find it
	RevealButton->OnClicked.AddDynamic(this, &UNomadsHudWidget::HandleRevealToggle);
```
- `RefreshToggleButtons()`, at the end (it runs with every HUD refresh, so the caption always tells the truth):
```cpp
	const ANomadsDiscovery* Discovery = ANomadsDiscovery::Get(Tree);
	StyleToggleButton(Tree->FindWidget<UButton>(TEXT("RevealMapButton")), TEXT("Show whole map"), !Discovery || Discovery->IsRevealAll());
```
- Below `HandleLabelsToggle()`:
```cpp
void UNomadsHudWidget::HandleRevealToggle()
{
	if (ANomadsDiscovery* Discovery = ANomadsDiscovery::Get(this))
	{
		Discovery->SetRevealAll(!Discovery->IsRevealAll());
	}
}
```

## Fog material
Made 2026-12-23 by `Content/Python/NomadsDiscovery/setup_fog.py` (run it with `Notes/qa-harness/run_headless.ps1`). It never overwrites: to
rebuild the material, delete it in the Editor first. Without the material the whole map is visible and one warning is logged.

**Own check, headless on build 8** (screenshots in `nomads_v1/Saved/Discovery/`, not in git): 11/11.
- Start, 12 nomads: 20 of 141 resources visible, 23 or 24 memories each. `fog.png`: clear circles, black outside.
- All nomads moved away: the 19 resources left behind were no longer seen but still visible. `fog_remembered.png`: dimmed and greyer.
- Cheat on: everything visible; off: hidden again. Memories wiped: all 19 hidden. `fog_forgotten.png`: black.
- Night radius, cursor hover, log and tab texts, death and frame cost: checked later by hud-world-1 (passed). Right-click can't be faked
  headless; it uses the same pick as hover.

## Where to tune
The actor `NomadsDiscovery` is spawned at play start: change it live in the Outliner. To keep a value: `Config/DefaultGame.ini`,
`[/Script/nomads_v1.NomadsDiscovery]`, or the C++ default.
| What | Where | Default |
|---|---|---|
| Vision by day and in light | Vision > Vision Radius | 1500 cm |
| Vision at night outside light | Vision > Night Vision Radius | 400 cm |
| Circle kept visible around a remembered place | Vision > Memory Radius (bigger things: their own size) | 500 cm |
| How bright remembered places are | Fog > Remembered Brightness | 0.35 |
| How grey remembered places are | Fog > Remembered Grey | 0.6 |
| Soft edge of the circles | Fog > Edge Softness | 200 cm |
| Fade time | Fog > Fade Seconds | 0.4 s |
| Start with everything visible | Cheat > Reveal All | off |
| Shortest time between two "Remembers ..." log lines | `BP_NomadsUnit` > Memory > Log Pause Seconds | 5 s |

## What QA can check headless (`-RenderOffscreen`)
Existing test scripts that hover or click by cursor need `SetRevealAll(true)` first. Direct calls (`issue_gather_order`...) aren't limited by the fog.
- Resource 30 m from every nomad: `CanSeeActor` false, cursor hover gives nothing. A nomad comes near: true, hover works.
- Nomad moves away: still true (remembered), `IsSeenNow` false. Then `ForgetEverything()` on it: false.
- Hour 0: `GetVisionRadius` 400 away from the campfire, 1500 beside it; noon: 1500.
- `SetRevealAll(true)` / `(false)` and the button `RevealMapButton`: everything visible, then hidden again.
- Memory: one entry per resource, none doubled after a second visit; another nomad far away has none; amount goes down after gathering;
  resource removed while the nomad is there: entry gone; removed while it is away: entry stays until it comes back.
- Memories tab lists them; the activity log got a "Remembers ..." line. Dead nomad (after T4): no memories, no vision.
- Screenshot: dark map, lit circles, dimmed remembered spots.

## Assumptions / decisions (to review)
- D1 Remembered things can be hovered, selected and ordered: they are visible, so not hidden.
- D2 Height and walls don't block vision: a circle counts at every level.
- D3 A remembered place shows the world as it is now, not a stored picture. If another nomad took the resource, the spot stays dimmed but empty.
- D4 Things seen for the first time at the same moment share one log line ("Remembers Wood x3, Stockpile"), at most one line per 5 s. Otherwise
  the start of play would fill the log. The Memories tab has one line per thing: in view first, newest discovery on top; past 30 lines the oldest are cut.
- D5 "Terrain features" = the status areas for now.
- D6 Large things (pond, status areas) are remembered whole: their dimmed circle is as large as they are.
- D7 The start isn't special: nomads know only what is around them at the start.
- D8 The nomads' own choices ignore fog and memory, as briefed.
- D9 The Memories tab shows distance from the nomad, not a compass direction: the game has no compass.

## Known limits
- Order markers (debug spheres) are drawn in the world, so the fog hides them in the dark.
- Right-clicking hidden water does nothing, as with visible unreachable water.

## Eye-check (user)
- Are the circle edges, the fade and the brightness of remembered places right, by day and at night?
- Rain and snow at the edge of a circle: do floating drops look odd?
- Is 15 m the right size at the normal camera height?
