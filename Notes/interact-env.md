# Environment interaction (interact-2, batch 3, 2026-12-22)

Items: **14** (environment assets = real game elements, white hover/select outline, RMB orders), **2b** (RMB stockpile = force delivery), **grass 2x**.
Status: **built, approved by the user 2026-12-23, level populated (see "Level vegetation").**

## What the player gets
- **Hover** a tree, grass, rock, water, stockpile or campfire: soft white outline while the cursor is over it. Nomads under the cursor are not outlined (nomad wins, as for clicks).
- **LMB** on one: outline sticks (stronger than hover). Resources are also inspected (label), as before.
- **Cleared** by: LMB on another object, LMB on empty ground, any nomad selection (click, box, list), box-select. Nomad selection behaviour is unchanged.
- **RMB with a nomad selected:** resource = gather (as before, now also the new art); **stockpile = force delivery** (`OrderDeliverToStockpile`; empty bag = eat/drink there as before); campfire/prop/ground = move.
- **Grass is 2x** (visual and footprint) at every place grass is defined; yields unchanged (3 / 3 / 6).

## How it works (3 pieces)
1. **Outline = the existing band trick** (`Notes/look-dev.md`): `FNomadsHighlight` (`Resources/NomadsHighlight.*`) writes **custom stencil 250 (hover) / 251 (selected)** on the object's visible meshes. Nomads use 1..200, so they never mix.
2. **Material** `M_ResourceHighlight` (post-process, before DOF, like the nomad band) (with "Disable Pre Exposure Scale" ticked, else the whole picture flashes on hover) inks pixels just outside those stencils: solid `WidthPx`, then fades over `Softness`. The controller adds it to the camera's post-process **only while something is highlighted** (weight 0 otherwise = no cost) and pushes colour/width/softness/opacity from its UPROPERTIES.
3. **Pick** = `PickEnvActorUnderCursor()`: complex trace first (finds a tree's leaves and campfires, which have no simple collision), then the old simple trace. A stockpile pile resolves to its stockpile.

## Code
| File | Change |
|---|---|
| `Resources/NomadsHighlight.h/.cpp` (new) | `FNomadsHighlight::Apply(Actor, Level)`: stencil on visible `UMeshComponent`s (+ piles of a stockpile). Tags the components it touches. |
| `Resources/NomadsEnvProp.h/.cpp` (new) | `ANomadsEnvProp`: scenery actor (campfire). Hoverable/selectable, walk-through. `bIsLightSource` flag for item 19. |
| `Resources/NomadsResource.*` | New `DisplayMesh`, `DisplayScale`, `DisplayOffset`, `bHideBaseMesh`, `bDisplayClickable` + component `DisplayVisual`. Placeholder root keeps gameplay (footprint, collision, label, click); display art sits on its lowest point, shrinks with the resource. Label sits above the art. |
| `Resources/NomadsResourcePatch.*` | New `DiscDisplayMesh`, `DiscDisplayHeight`: dirt art replaces the disc visual (scaled to `Radius`, own vertex colours). Clearing it restores the cylinder. |
| `RTS/NomadsRTSController.*` | `IssueStockpileOrder`, `SelectEnvironmentActor`, `GetSelectedEnvironmentActor`, `GetHoveredEnvironmentActor`, `PickEnvActorUnderCursor`, hover each tick, camera post-process hookup, cvar `nomads.Highlight`. RMB/LMB now go through the pick. `GetResourceUnderCursor/GetPatchUnderCursor` kept (same names). |
No UPROPERTY removed or renamed. `NomadsHUD.*` not touched (nothing needed).

## Level vegetation (Lvl_Gym, saved 2026-12-22)
- Live resources in the Gym: 15 trees + 26 grass in clusters `B3_CampEdge_*`, `B3_Woodland_*`, `B3_Terrace_*`; the 60 `GYM_Grass_*` tufts are at 2x footprint (X/Y 0.70); campfires are `B3_Campfire_Small/Medium/Large` (`ANomadsEnvProp`).
- Rules used (reuse for new placements): trace the ground at the centre and four base edges (must be flat); centre-to-centre >= sum of base radii + 20 cm; canopies may overlap, trunks not. Base radii: trunk 22.5 / 30 / 40 (S/M/L tree), grass 35 (70 cm wide, 70 / 118 tall).
- Grass: root scale 2x (`BP_Grass` 0.7; `BP_Grass_Large` inherits), `Can Ever Affect Navigation` off (walk-through). Trees cut the NavMesh (trunk only).
- Blueprint default edits made from Python only reach new spawns after `compile_blueprint` (`env_live.py` does it).
- Water has no display mesh (user: "water is good"); to use the basin: `BP_Water` `DisplayMesh = SM_Water_Basin`.
- Not eye-checked then: physical click gather on the placed actors, stockpile pile outline.

## Where to tune
| What | Where |
|---|---|
| Outline colour / width / softness / hover + selected strength | `BP_NomadsRTSController` > Details > category **Highlight** (`HighlightColor`, `HighlightWidthPx` 2, `HighlightSoftnessPx` 3, `HoverOpacity` 0.55, `SelectedOpacity` 0.9). Editable live in PIE. |
| Outline on / off | console `nomads.Highlight 1|0` |
| Pick leaves / campfire (complex) or trunk only | controller `bPickWithComplexCollision` (default on) |
| Which material draws it | controller `HighlightMaterial` (default `/Game/Nomads/LookDev/MI_ResourceHighlight`) |
| Stencil numbers (250 / 251) | `FNomadsHighlight` in `NomadsHighlight.h` + `HoverStencil` / `SelectedStencil` on the material |
| Display art, size, offset per resource | resource BP > Details > **Resource\|Look**: `DisplayMesh`, `DisplayScale` (grass 2), `DisplayOffset`, `bHideBaseMesh`, `bDisplayClickable` |
| Stockpile art | `BP_ResourcePatch` > **Patch\|Look**: `DiscDisplayMesh`, `DiscDisplayHeight` |
| Campfire is a light source | `ANomadsEnvProp.bIsLightSource` (item 19 reads it) |

## Hooks for others
- **Item 19 (time/weather):** campfires are `ANomadsEnvProp` with `IsLightSource()`; `ANomadsTimeWeather::RegisterCampfire(AActor*)` can take them (BeginPlay of the prop would be the place; not wired by me).
- Controller exposes `GetSelectedEnvironmentActor()` / `GetHoveredEnvironmentActor()` for HUD use.

## Assumptions (autonomous mode; tie-break = simpler option)
- **A1** RMB on stockpile: nomad **with a non-empty bag** = force delivery; **empty bag** = old eat/drink order (as behaviour-2 suggested). `IssueConsumeOrder` kept.
- **A2** Hover/selected look = same white, selected stronger (0.9 vs 0.55). Soft = 2 px solid + 3 px fade at 1080p. Placeholder numbers.
- **A3** Complex-collision pick on by default so tree leaves/campfires are hoverable. Side effect: RMB on the leaves of a tree = gather (as you would expect), ground behind leaves is not clickable.
- **A4** Campfire = new tiny `ANomadsEnvProp` (not a resource, no gather); RMB on it = plain move.
- **A5** Hover is not suppressed over HUD panels (a resource behind a panel can be outlined). Same as clicks today.
- **A6** `OrderDeliverToStockpile` exists in `NomadsUnit.h` (behaviour-2, line ~243); coded against it as published.
- **A7** Water and rocks keep their current look; they are already `ANomadsResource` so they get hover/select/orders with no change.
- **A8** Highlight material path is a soft default on the controller (no Blueprint edit needed). Missing material = no outline + one log warning, nothing else breaks.
