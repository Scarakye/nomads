# Environment interaction (interact-2, batch 3, 2026-12-22)

Items: **14** (environment assets = real game elements, white hover/select outline, RMB orders), **2b** (RMB stockpile = force delivery), **grass 2x**.
Status: **built (batch-3 build), Editor assets created + saved, PIE-script verified 2026-12-22 (see Test results). Not yet eye-checked by the user.**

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

## Code (UNBUILT; header batch, needs full build + Editor restart)
| File | Change |
|---|---|
| `Resources/NomadsHighlight.h/.cpp` (new) | `FNomadsHighlight::Apply(Actor, Level)`: stencil on visible `UMeshComponent`s (+ piles of a stockpile). Tags the components it touches. |
| `Resources/NomadsEnvProp.h/.cpp` (new) | `ANomadsEnvProp`: scenery actor (campfire). Hoverable/selectable, walk-through. `bIsLightSource` flag for item 19. |
| `Resources/NomadsResource.*` | New `DisplayMesh`, `DisplayScale`, `DisplayOffset`, `bHideBaseMesh`, `bDisplayClickable` + component `DisplayVisual`. Placeholder root keeps gameplay (footprint, collision, label, click); display art sits on its lowest point, shrinks with the resource. Label sits above the art. |
| `Resources/NomadsResourcePatch.*` | New `DiscDisplayMesh`, `DiscDisplayHeight`: dirt art replaces the disc visual (scaled to `Radius`, own vertex colours). Clearing it restores the cylinder. |
| `RTS/NomadsRTSController.*` | `IssueStockpileOrder`, `SelectEnvironmentActor`, `GetSelectedEnvironmentActor`, `GetHoveredEnvironmentActor`, `PickEnvActorUnderCursor`, hover each tick, camera post-process hookup, cvar `nomads.Highlight`. RMB/LMB now go through the pick. `GetResourceUnderCursor/GetPatchUnderCursor` kept (same names). |
No UPROPERTY removed or renamed. `NomadsHUD.*` not touched (nothing needed).

## Editor steps still to do (slot holder, after the build)
1. `import NomadsEnv.setup_highlight as h; h.create(confirm=True); h.patch_band(confirm=True); h.check()` (PIE stopped). `patch_band` edits `M_OutlineBand` so the dark nomad band ignores stencil >= 240 (else highlighted objects would also get a dark nomad outline). Script: `Content/Python/NomadsEnv/setup_highlight.py`.
2. `import NomadsEnv.env_live as e; e.plan(); e.apply(confirm=True); e.check()`: sets Display Mesh on `BP_Wood_Small/Medium/Big` (trees), `BP_Grass` (+ new `BP_Grass_Large`, Amount 6), `DiscDisplayMesh` on `BP_ResourcePatch`, creates `BP_Campfire_Small/Medium/Large` (`ANomadsEnvProp`).
3. **Grass footprint:** root placeholder scale must also be 2x (per placed instance, or `BP_Grass` Mesh scale by hand; Python CDO edit of a component's scale may not persist). `env_import.py` now places the ENVDISPLAY / ENVLIVE grass at 2x. The 60 `GYM_Grass_*` tufts and `Lvl_Gym` campfire display copies are level data (next step).
4. PIE checks (below). Then the user eye-checks outline width/softness (tune on `BP_NomadsRTSController`).
5. Water: not given a display mesh (user: "water is good"). To use the basin as the live look: `BP_Water` -> `DisplayMesh = SM_Water_Basin`, shrink axes (0,0,1) are already water's.

## Item 16 (populate level) needs, for the next step
- Spawn **`BP_Wood_*` (trees) and `BP_Grass`/`BP_Grass_Large`** as live actors, in clusters; ground Z by line trace.
- **No clipping at the base:** keep centre-to-centre >= sum of base radii + 20 cm. Trunk radius 22.5 / 30 / 40 (S/M/L tree; canopies may overlap, trunks not). Grass radius **35** (2x; tuft 70 cm wide, 70 / 118 tall).
- Grass instances: root scale 2x (item 3 above); keep `Can Ever Affect Navigation` off (BP default). Trees cut the NavMesh (trunk only).
- Cluster idea: 5-9 trees per grove, 8-15 grass tufts per patch, mixed S/L grass; leave walkways. Not implemented in code (level placement is Editor work).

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

## PIE test list (script, after build + Editor steps)
1. Controller call `SelectEnvironmentActor(tree)`: tree meshes have `bRenderCustomDepth` and stencil 251; hover (a second tree): 250; clear: off. Camera post-process blendable weight 1 while any, 0 after.
2. Selecting a nomad (`SelectUnit`) clears the env selection (stencil off, `GetSelectedEnvironmentActor` null).
3. Stockpile selected: disc and all piles outlined; deliver a load: new pile also outlined.
4. Nomad with bag 5 + `IssueStockpileOrder`: log "deliver" line; empty bag: eat/drink order as before.
5. Grass actor: 2x bounds, Amount 3 yields 3 (6 for Large); depletion shrinks the display mesh; tree label above the crown.
6. Eye-check: outline width at gameplay zoom, tree leaves hoverable, no dark nomad ring around highlighted objects (needs `patch_band`).

## Test results (PIE script, Lvl_Gym, 2026-12-22; slot released; nothing saved except assets below)
Scripts ran: `setup_highlight.create` + `patch_band` OK (band patched, readback true), `env_live.apply` OK. **Fix made:** Blueprint default edits via Python only reach NEW spawns after `compile_blueprint` (first run had spawned grass with no display mesh): `env_live.py` now compiles, and also doubles the `BP_Grass` root scale (0.35 -> 0.7; `BP_Grass_Large` inherits).
- PASS Tree (Medium): display `SM_Tree_Medium` visible, placeholder hidden; select = stencil 251 on the art, root not; selecting a nomad clears it; camera blendable weight 1 while highlighted, 0 after.
- PASS Hover by cursor (real pick): trunk, crown and crown-side all hover the tree (stencil 250); empty ground clears. Screenshot: soft white outline around the hovered tree, no dark ring.
- PASS Campfire (`BP_Campfire_Medium`, `ANomadsEnvProp`): hover via cursor = stencil 250. Grass Large hover OK. `nomads.Highlight 0` clears everything.
- PASS Orders (controller calls = what RMB calls): `IssueGatherOrder` on Wood Small/Big, Grass, Water, Rock -> "Ordered: gather ..." in each log. `IssueStockpileOrder`: bag 5 Wood -> "Heading to stockpile to deliver 5 Wood" then "Delivered 5 Wood"; empty bag -> "Ordered: eat / drink at the stockpile".
- PASS Stockpile: `SM_Stockpile_Dirt` on `Res_Patch_1` (scale 1, radius 310), select outlines the disc. Piles outline not exercised (stockpile empty).
- PASS Grass 2x: `BP_Grass` 70 x 70 x 70, Amount 3; `BP_Grass_Large` 70 x 70 x 118, Amount 6; display shrinks with depletion (z 2.0 -> 1.36 after 2 of 6).
- Not tested: a physical RMB click (same pick function as hover), piles outline, packaged build. `Lvl_Gym` shows dirty only from temporary test actors (all removed): discard, do not save.
- Level data for the vegetation step: DONE and saved 2026-12-22 15:21 UTC (grass at 2x, live campfires, new trees and grass). Details: `Notes/art-gym-vegetation-batch3.md`.
