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

## Round 2 (2026-12-20) — built OK (full build), BP_NomadsUnit Show State Label unticked + saved, NOT playtested
User asked: 1) status effects as progress bars; 2) stamina bar in the status widget; 3) replace the overhead debug text with
bars + label; 4) swap Knowledge/Genetics panel and status widget. The status widget is now called the **Character Panel**.
Done = code written and compiled; user playtests (Claude does not run PIE this round).
Answers: overhead = name + task text + stamina bar + one bar per active effect (amount > 0), on ALL nomads.
Old debug text hidden via the existing `bShowStateLabel` tick box on `BP_NomadsUnit` (not HUD-owned: user/Producer unticks it).
Layout: Character Panel top-right, Knowledge + Genetics bottom-right.

Plan:
- New `UI/NomadsOverheadWidget.*`: small UMG widget (name, task, stamina bar, effect bars) for ONE nomad.
- HUD adds a screen-space `UWidgetComponent` to each nomad at runtime (no change to `NomadsUnit.*`); it follows the nomad smoothly.
- Character Panel: `EffectsText` replaced by a bar list (stamina first, then active effects), reusing a fixed pool of bars.
- Swap anchors: Character Panel top-right, info panel bottom-right (grows upward).
- Data used (no new unit getters): `GetStamina/GetMaxStamina`, `GetNomadName`, `GetTaskText`, `Status->GetAmount/GetEffectName` over `TEnumRange<ENomadsStatusEffect>`.
- Header changes (new members + new class) => one full rebuild with the Editor closed.

### Round 2 as built (changed from plan: no WidgetComponent)
- Overhead bars use the HUD canvas, not a `UWidgetComponent`: `UNomadsHudWidget` keeps an `OverheadLayer` (full-screen, click-through)
  and projects each nomad's head to the screen every frame (`UpdateOverheadPositions`, `ProjectWorldLocationToWidgetPosition`).
  Reason: simpler, no per-nomad component, no unit change. Nomads are found each refresh (0.1 s) by actor iteration.
- New `UI/NomadsBarsWidget.*` (`UNomadsBarsWidget`): optional header (name, task) + Stamina bar + 8 effect bars (shown only while
  `HasEffect`). `Setup(bHeader, BarW, BarH, Font)` once after CreateWidget, then `SetUnit` / `Refresh`. Used overhead (header on) and
  in the Character Panel (header off). Colours per effect: `EffectColor()` in the .cpp (placeholders).
- Character Panel = old status widget, now TOP-right; info panel (Knowledge + Genetics) now BOTTOM-right (grows upward, may overlap the
  Character Panel on small screens with many lines). `EffectsText` member removed (replaced by `PanelBars`).
- New tuning on the HUD widget: `OverheadHeight/BarWidth/BarHeight/FontSize`, `PanelBarWidth/Height`.
- Header changes: NEW `UI/NomadsBarsWidget.h`; `UI/NomadsHudWidget.h` (EffectsText removed, new members/functions). Full rebuild needed.
- Old overhead debug text: untick `bShowStateLabel` on `BP_NomadsUnit` (behaviour session / Producer; not touched here).
- To verify after build (user): bars above all nomads follow them; Stamina drops while walking; effect bars appear at >= MinShownAmount;
  panel layout swap; bars don't block clicks; the overhead bars vs the old debug text if still on (overlap).

## Fixes 1 (2026-12-20) — code written, NOT compiled (gen-tool holds the Editor; Producer batches the rebuild)
User feedback after the round 2 playtest. Plan:
- Character Panel: each bar gets a "45%/100%" text at its end (`UNomadsBarsWidget::Setup(..., bShowPercent)`); text column widened by `PanelPercentWidth` (80 px).
- Activity log: NEW UMG panel bottom-left in `UNomadsHudWidget` (`BuildLogPanel/RefreshLog`): scroll box (scroll bar), newest line at the BOTTOM,
  auto-follows the newest line unless the user scrolled up, "Activity log" toggle button. Reads `Unit->GetActivityLog()->GetLines()` (reversed). Size `LogWidth/LogHeight`.
- Cheat panel centre-left with a "Cheats" toggle button: Min/Max Stamina, Min/Max Hungry, Min/Max Thirsty, "Bar labels: ON/OFF" (hides the "Stamina/Hungry" text in front of the OVERHEAD bars via `UNomadsBarsWidget::SetLabelsVisible`).
Decisions / assumptions:
- "X%/Y%" read as current%/100% (e.g. "45%/100%"). Effect bars only show while active (>= MinShownAmount), so Min Hungry/Thirsty hides them.
- Cheats apply to ALL selected nomads. Stamina uses `AddStamina(+-Max)` (clamps). Hungry/Thirsty use the existing `UNomadsStatusComponent::SetAmount(Effect, 0 or 100)`: no new behaviour setters needed.
- Log is one multi-line text block (not a row pool); wraps at `LogWidth`. Shows the shown nomad's log (empty with no selection); capacity (40) and content are behaviour's.
- Old Slate log panel (centre-right, `NomadsRTSController`) is removed by behaviour, not here: until then two logs show.
- Buttons use one UFUNCTION each (UMG button delegates have no parameters).
- Header changes: `UI/NomadsHudWidget.h` (new members/functions, includes `Status/NomadsStatusTypes.h`), `UI/NomadsBarsWidget.h` (Setup param, SetLabelsVisible, FBarRow fields). Full rebuild.
- To verify (user): percent labels, widened panel; log bottom-left newest at bottom + scroll + toggle; cheat buttons change bars; label toggle; buttons don't leak clicks to the world.

## Fixes 2 (2026-12-20) — `.cpp`-only (Live Coding OK), NOT compiled
- Activity log: now ALWAYS scrolls to the bottom on a new line. Cause of the old miss: `ScrollToEnd()` ran before the scroll box measured the new text. Now called on the new line and again on the next refresh (reuses `bLogScrollPending`). The "stay put if user scrolled up" rule is gone (user asked for always-down).
- Cheat panel moved top-left, right of the Nomads list: x = `EdgeMargin + ListMinWidth + 28`. Fixed offset, so if a name makes the list wider than `ListMinWidth` they could touch (simplest option; a shared horizontal box would fix it).
- To verify (user): log stays pinned to bottom as events arrive; both panels open = side by side, no overlap.

### Fixes 2b — log width/font (`.cpp`-only, not compiled)
User: log lines overran. Width now `max(LogWidth, 600)` (was 380); log font = `FontSize - 3` (min 8). Wrapping stays on, so longer lines wrap instead of overrunning.
Chose not to add new UPROPERTYs (header = full rebuild): `LogWidth` already editable and works as a floor. Constants `LogMinWidth`/`LogFontShrink` are in `BuildLogPanel`; promote to UPROPERTYs at the next header batch.

### Fixes 2c — log tuning as properties (HEADER change: `UI/NomadsHudWidget.h`, full rebuild)
`LogWidth` default now 600 (the 600 floor in the .cpp is gone). New `LogFontOffset` (default -3): log font = `FontSize + LogFontOffset` (min 6).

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
| Time scale cheat panel (speed spin bar default/range/step/shape, position, starts open) | HUD\|Time Scale (details: `Notes/timescale-cheat.md`) | see that note |
| Nomads list / log / cheat panels start open | HUD → List Starts Open; HUD\|Log → Log Starts Open; HUD\|Cheats → Cheats Start Open | true / true / true |
| Cheat panel position (right of Nomads list) | not a property: `BuildCheatPanel` in `NomadsHudWidget.cpp` (x = Edge Margin + List Min Width + 28) | — |
| Effect bar colours | not a property: `EffectColor()` in `NomadsBarsWidget.cpp` | placeholders |
| Camera glide time | `BP_NomadsRTSController` (or its class defaults) → Focus Duration | 0.5 s |
