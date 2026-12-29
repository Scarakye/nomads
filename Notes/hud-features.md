# HUD features

How the in-game HUD is built, through MS4. Newer parts (tabs, memories, resource portraits, what shows above a nomad, dead nomads, moonlight, camera, menus, world map) are
described in `Notes/hud-world.md`. Terms: "nomads" = player units, "resources" = gatherables.

## What exists (`Source/nomads_v1/`)
| File | What |
|---|---|
| `UI/NomadsHudWidget.*` | `UNomadsHudWidget`: the whole HUD. Default layout built in code; polls every `RefreshInterval` (0.1 s). |
| `UI/NomadsListRowWidget.*` | One row of the Nomads list (button + name; "· Dead" in grey). |
| `UI/NomadsBarsWidget.*` | Stamina bar plus one bar per active effect. With name and task above a nomad, without them in the Character Panel. |
| `UI/NomadsFlowWidgets.*`, `UI/NomadsWorldMapWidget.*` | Journey screens (main menu, black screen, game over, Esc panel) and the world map (MS3; `Notes/hud-world.md`). |
| `UI/NomadsBuildMenuWidget.*`, `UI/NomadsSitePanelWidget.*` | Build tools and selected site controls, at viewport layer 5 in Gym and journey (`Notes/build-menu.md`). |
| `UI/NomadsIdButton.*` | `UNomadsIdButton`: a button that reports its own number (action cheats, map cells). |
| `RTS/NomadsHUD.*` | Creates the widget at BeginPlay (`HudWidgetClass`, empty = plain C++ class); draws the drag box. |
| `RTS/NomadsRTSController.*` | `SelectAndFocusUnit(Unit)`: select only that nomad and glide the camera to it (`FocusDuration`, 0.5 s). |
| `RTS/NomadsCameraPawn.*` | `FocusOnLocation(Point, Duration)`: the glide; panning by hand cancels it. The spring arm's camera lag adds a short tail. |

Assets: `/Game/Nomads/UI/WBP_NomadsHud` (child of `UNomadsHudWidget`), `/Game/Nomads/UI/BP_NomadsHUD` (uses it), set as HUD class in `BP_NomadsGameMode`.

## Layout
- **Top left:** "Nomads" button and list (living nomads in number order, then the dead). A click on a name selects and glides; on a dead one it only glides. Green = the nomad shown.
- **Next to it:** cheat buttons (F12 hides them): Min/Max Stamina, Hungry, Thirsty · Hold still · Freeze status · Random morph · Bar labels · All bars · Show whole map · Moonlight · Time
  scale panel · Time & weather panel · Camera speed slider. They act on all selected nomads. A second column "Actions" has one button per `ENomadsCheat`
  (`RTS/NomadsCheats.h`; `ANomadsUnit::DoCheat`), with a note when one is not possible now.
- **Top right:** Character Panel: live portrait, name, task, bars with "45%/100%", "Hauling" and "Supply" (`InventoryText`).
- **Bottom right:** info panel with tabs, grows upward, at most `MaxInfoLines` lines, then "+N more lines". Each line keeps its own colour; a line with `Columns`
  set (`INomadsSidePanelSource`) is lined up in columns.
- **Bottom centre:** Build menu. A selected site uses the top-right site panel in place of character details.
- **Bottom left:** activity log of the shown nomad, newest at the bottom, always scrolls down on a new line.
- Only the last selected nomad is shown. With a resource selected, the Character Panel shows that.

## For other features (name generation tool etc.)
On `ANomadsUnit` (all Blueprint-readable):
- `GetNomadName()` is THE name getter (HUD reads only this). Set a real name with `SetNomadName(FText)` or the `NomadName` property. Empty = a random nature word from `NameWords` picked at level start (MS1 T13); "Nomad N" only if that list is empty too.
- `NomadNumber` / `GetNomadNumber()`: 1, 2, 3... in BeginPlay order. Also the list order.
- Portrait: the Character Panel shows a live 3D picture (`Notes/portrait.md`). Fallback: `PortraitTexture` (`GetPortraitTexture()`), else a coloured square: `PortraitColor` (alpha 0 = automatic colour from the number).
- `GetTaskText()`: "Idle", "Resting", "Gathering (tired)", "Searching", "Sleeping", "Feeding the fire" (finished fire job).
Info-panel sections: unchanged interface `INomadsSidePanelSource`. Order is **Knowledge 100, Genetics 200**; since MS1 T11 the panel has tabs Memories · Knowledge · Personality · Genetics (`Notes/hud-world.md`).

## Restyling later
Give `WBP_NomadsHud` widgets named `NomadsButton`, `NomadListPanel`, `NomadListBox`, `InfoPanel`, `InfoLinesBox`, `StatusPanel`, `PortraitImage`, `PortraitNameText`, `TaskText`:
the code fills them and skips its own layout. Panels that block clicks need visibility Visible; empty containers SelfHitTestInvisible (clicks then reach the world).

## Good to know
- Polling instead of events: simplest. "Last selected" = last entry of `GetSelectedUnits()`.
- What floats above a nomad is drawn on the HUD's own canvas (`OverheadLayer`), placed every frame: no component on the nomad.
- Never create a widget twice with the same explicit name: Unreal re-uses the old one and lines stack up. The info panel re-uses a fixed set of text lines.
- The camera also pans at the screen edge when the cursor is over the right-hand panels.
- Random morphs at the start: `ANomadsGameMode::RandomiseMorphs()` (`Notes/morph-pilot.md`). Time bar: `Notes/timescale-cheat.md`. Poses: `Notes/nomad-behaviour.md`; don't call
  `SetAnimationMode` or `PlayAnimation` on the torso.
- Tests: `Notes/ms1-lane-b-tests/verify_lane_b.py`, `Notes/ms2-world-hud-tests/verify_ms2_hud.py`, `Notes/hud-morph-tests/verify_random_morph_headless.py`.

## Where to tune
All on the HUD widget class `UNomadsHudWidget`: open `/Game/Nomads/UI/WBP_NomadsHud` (Content Browser → Nomads/UI) → Class Defaults → Details, category shown below. (Bars widgets take their sizes from these values.) Values in the Details panel override the defaults here.
| What | Where in the Editor | Current value |
|---|---|---|
| HUD default font size | WBP_NomadsHud → HUD\|Look → Font Size | 14 |
| Panel background colour | HUD\|Look → Panel Color | black, alpha 0.6 |
| Section title colour (info panel) | HUD\|Look → Section Title Color | 255,210,90 |
| Nomad name colour | HUD\|Look → Nomad Name Color | 140,200,255 |
| Character Panel bar width / height | HUD\|Look → Panel Bar Width / Panel Bar Height | 120 / 12 px |
| Character Panel % label column | HUD\|Look → Panel Percent Width | 80 px |
| Distance of panels from screen edges | HUD\|Layout → Edge Margin | 16 px |
| Nomads list max height (then scrolls) / min width | HUD\|Layout → List Max Height / List Min Width | 420 / 150 px |
| Info panel min width / max lines | HUD\|Layout → Info Panel Min Width / Max Info Lines | 240 px / 30 |
| Portrait square size | HUD\|Layout → Portrait Size | 96 px |
| Live 3D portrait (camera, turn, lights, backdrop, exposure) | HUD\|Portrait → Portrait (details: `Notes/portrait.md`) | see that note |
| Overhead bars: height above nomad | HUD\|Overhead → Overhead Height | 25 cm |
| Overhead bars: width / height / font | HUD\|Overhead → Overhead Bar Width / Overhead Bar Height / Overhead Font Size | 70 / 7 px / 11 |
| Activity log width / height | HUD\|Log → Log Width / Log Height | 600 / 260 px |
| Activity log font (relative to Font Size) | HUD\|Log → Log Font Offset | -3 (= 11) |
| Time scale bar: steps list, default step, cell width, panel position, starts open | HUD\|Time Scale → Time Scale Steps / Time Scale Default / Time Bar Cell Width / Time Panel Offset / Time Panel Starts Open (details: `Notes/timescale-cheat.md`) | 0.25, 0.5, 1, 1.5, 2, 4, 8, 16 / 1 / 52 px / (16, 0) / false |
| Random morphs at map start: on/off, repeatable seed | `BP_NomadsGameMode` → Random Morphs → Random Morphs On Start / Morph Seed (chances: `DA_NomadGenetics` Morph pools, see `Notes/morph-pilot.md`) | on / 0 (random) |
| Cheat "Random morph" button | code only: `BuildCheatPanel` in `NomadsHudWidget.cpp` | — |
| Nomads list / log panels start open; cheat area visible at start | HUD → List Starts Open; HUD\|Log → Log Starts Open; HUD\|Cheats → Cheats Start Open | true / true / true in the Editor, false in a packaged build |
| Cheat panel position (right of Nomads list) | not a property: `BuildCheatPanel` in `NomadsHudWidget.cpp` (x = Edge Margin + List Min Width + 28) | — |
| Effect bar colours | not a property: `EffectColor()` in `NomadsBarsWidget.cpp` | placeholders |
| Camera glide time | `BP_NomadsRTSController` (or its class defaults) → Focus Duration | 0.5 s |

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- Hold still (per nomad): stops its StateTree (StopLogic) and walk, state Idle; needs and status still change. ANY player order (MoveToLocation, GatherResource, MeetNomad, ConsumeAtPatch) releases it via ReleaseHold(), which restarts the tree before the order event. Fallback if restart misbehaves: PauseLogic/ResumeLogic. Getters IsHeldStill()/IsFrozen() are Blueprint-readable.
- Freeze status (user decision 2026-12-21): freezes ALL bars incl. stamina (passive change only). Min/Max stamina and status cheats and eating/drinking still change bars (AddStamina bIgnoreFreeze).
- Toggle buttons: new value = opposite of the last-selected nomad's, applied to all selected; captions 'Hold still: ON/OFF', 'Freeze status: ON/OFF', 'Bar labels: ON/OFF'; ON green, OFF red; button shows the last-selected nomad's state (OFF if none).
- User asked: overhead bar labels start OFF. Panel/overhead task text gets ' [cheat]' when held or frozen ('Held [cheat]', 'Idle [cheat]'); '(frozen)' text removed, '(tired)' stays. Hold is a runtime flag, not saved.
- Eye-check of button colours/captions was still pending in the note; script PIE test (2026-12-21) only covered numbers/task text.
- Unchecked then and still unverified by eye: label overlap above clustered nomads; panel at real 1080p. Pre-existing log spam 'gave up on BP_Rock_Medium_C_0 after 4 tries' (37x in 5 min) had no owner.
