# HUD features (session hud-features)

Started 2026-12-20. Status: C++ written, NOT yet compiled or tested. Working proof, no polish.
Terms: "nomads" = player units, "resources" = gatherables.

## User brief (summary)
- All info panels on the RIGHT edge; Knowledge before Genetic Traits; only the LAST selected nomad is shown.
- Top-left "Nomads" button toggles a Nomads list (left edge, scrolls, updates, highlights the shown nomad). Click a name = select
  (ring, orders work, info shows) + smooth camera glide (~0.5 s, keep zoom/height, no follow).
- Bottom-right status widget: portrait (placeholder square + name), current task, status effects + %.
- UMG widgets (not Canvas). HUD clicks must not reach the world. Info panel line cap.

## What exists (`Source/nomads_v1/`)
| File | What |
|---|---|
| `UI/NomadsHudWidget.*` | `UNomadsHudWidget`: whole HUD. Default layout built in code; polls every `RefreshInterval` (0.1 s). |
| `UI/NomadsListRowWidget.*` | `UNomadsListRowWidget`: one list row (button + name). |
| `RTS/NomadsHUD.*` | Creates the widget at BeginPlay (`HudWidgetClass`, empty = plain C++ class). Canvas side panel removed; drag box kept. |
| `RTS/NomadsRTSController.*` | `SelectAndFocusUnit(Unit)` (select only that nomad + camera glide), `FocusDuration` (0.5 s). |
| `RTS/NomadsCameraPawn.*` | `FocusOnLocation(Point, Duration)`: smooth sideways glide that puts the point at screen centre; any manual pan cancels it. |
| `RTS/NomadsUnit.*` | Getters below. |
| `nomads_v1.Build.cs` | Modules `UMG`, `Slate`, `SlateCore` (user approved 2026-12-20) + include path `nomads_v1/UI`. |

## For other features (name generation tool etc.)
On `ANomadsUnit` (all Blueprint-readable):
- `GetNomadName()` is THE name getter (HUD reads only this). Set a real name with `SetNomadName(FText)` or the `NomadName` property. Empty = placeholder "Nomad N".
- `NomadNumber` / `GetNomadNumber()`: 1, 2, 3... in BeginPlay order. Also the list order.
- `PortraitTexture` (`GetPortraitTexture()`): set a texture and the status widget shows it. Else a coloured square: `PortraitColor` (alpha 0 = automatic colour from the number).
- `GetTaskText()`: "Idle", "Resting", "Gathering (tired)"...
Info-panel sections: unchanged interface `INomadsSidePanelSource`. Order is now **Knowledge 100, Genetics 200** (edited in both component headers).

## Inventory in the status widget (added 2026-12-20, code only, uncompiled)
New optional widget `InventoryText` under the status effects: "Hauling: ..." and "Supply: ..." (from `ANomadsUnit::GetHauledText()` / `GetSupplyText()`, nomad-survival; "-" when empty). Header changed (new member): needs the next full rebuild.

## Restyling later
Make `WBP_NomadsHud` (child of `UNomadsHudWidget`), add widgets named `NomadsButton`, `NomadListPanel`, `NomadListBox`, `InfoPanel`,
`InfoLinesBox`, `StatusPanel`, `PortraitImage`, `PortraitNameText`, `TaskText`, `EffectsText`: the code fills them and skips the default layout.
Blocking panels need visibility Visible; empty containers SelfHitTestInvisible (that is what keeps clicks passing to the world).
Set `HudWidgetClass` on a `BP_NomadsHUD` child and that HUD class on the game mode.

## Decisions / assumptions
- Polling instead of events (simplest; no controller delegate needed). "Last selected" = last entry of `GetSelectedUnits()` (box-select order = actor iteration order).
- Camera glide keeps height: pawn XY is solved so the screen-centre ray hits the nomad's height. The spring arm's own camera lag adds a short tail on top of the 0.5 s.
- List starts open (`bListStartsOpen`). Highlight = the nomad shown in the info panel.
- Placeholder numbering assigned at BeginPlay; deleted nomads leave gaps, new ones continue from the highest number.
- Info panel cap: `MaxInfoLines` (30), the rest becomes "+N more lines".
- Known: screen-edge camera pan still triggers when the cursor sits over the right-edge panels (existing edge-pan rule).

## Test log (2026-12-20, PIE in Lvl_Gym, 12 nomads, screenshot of the Editor window)
- Build OK (2 compile errors fixed first: `Slot` name clash, missing `HorizontalBoxSlot.h`).
- Assets made via Python: `/Game/Nomads/UI/WBP_NomadsHud` (child of `UNomadsHudWidget`), `/Game/Nomads/UI/BP_NomadsHUD` (`HudWidgetClass` = WBP); `BP_NomadsGameMode` HUD class = `BP_NomadsHUD`.
- Verified: Nomads button + list top-left (12 rows "Nomad 1..12", picked nomad highlighted green); info panel on the right edge, Knowledge before Genetics;
  status widget bottom-right (portrait square, name, "Task: Wandering", "Hungry 2% / Thirsty 4%");
  `SelectAndFocusUnit(Nomad 3)`: nomad selected (ring shown), camera ended on it (within a few cm, nomad kept moving).
- BUG found: info panel stacked old copies of the block (grew every refresh, ran into the status widget). Cause: dynamic text lines were all
  created with the SAME widget name ("InfoLine"), so Unreal re-used the old objects. Fix written in `UI/NomadsHudWidget.cpp` (`MakeText`: empty name = unique). NOT yet compiled/verified.
- Live Coding failed (headers of other sessions changed on disk after my build: Genetics, Tools/), so the fix needs a full rebuild with the Editor closed.
- 2nd PIE run after full rebuild (includes gen-tool + survival files on disk, build OK): the duplicate-name fix alone made the lines draw on top of each other
  (fresh widgets every change). Final fix: a fixed pool of `MaxInfoLines` text blocks, reused (text/colour set, unused ones collapsed). Panel now renders correctly.
- Verified (script-driven): 3 nomads selected (1, 2, 7) -> panel + status widget + list highlight show only Nomad 7 (the last). Panel shrinks to fit.
- Lesson: never create a UMG widget with a repeated explicit name; use NAME_None or reuse widgets.
- NOT verified: real mouse clicks on the list/toggle button, click-through blocking, box-select showing the last nomad, the 0.5 s glide look, 30-line cap.
