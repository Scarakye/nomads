# Nomad generation tool (session nomad-gen-tool)

Started 2026-12-20. Status: **C++ written, NOT yet compiled or tested. Widget asset not yet created.** Working proof, no polish.
Goal: an Editor window to see, hand-build and randomise nomads, and edit the bonus-slot chances, so the user can make design decisions
(slot counts, pool sizes, compatibility). Claude uses the same logic from Python for tests.

## What exists under `Source/`

Paths for runtime files are relative to `Source/nomads_v1/`.
| File | What |
|---|---|
| `Genetics/NomadGeneticsGenerator.*` | THE generation rules as pure functions: `GenerateGenes`, `PickTrait`, `CanPlaceTrait` (validation for manual picks), `GenerateName` (placeholder syllables: the ONE name function). |
| `Genetics/NomadGeneticsComponent.*` | Edited minimally: `GenerateGenes()` now calls the generator (passes its own `GetSlotCount` etc. as hooks, so modifiers still work). `PickTrait` moved out. Behaviour unchanged. |
| `Tools/NomadGenSession.*` | `UNomadGenSession`: the nomad being designed (name + genes), randomise, manual pick + validation, slot/pool views, chance editing, unsaved marker, reset, save. Python-callable. Not Editor-only except `SaveConfig`. |
| `nomads_v1Editor/Private/NomadGenToolWidget.*` | `UNomadGenToolWidget` (Editor Utility Widget base in the Editor module): whole layout built in code with Slate. Includes `SNomadPreviewViewport` (3D preview: cylinder + nose sized from `BP_NomadsUnit`'s capsule). |
| `nomads_v1Editor/nomads_v1Editor.Build.cs` | Builds the window with the Editor modules `Blutility` and `UnrealEd`, using the runtime generation code. |

## Rules the tool enforces (manual picks; `CanPlaceTrait`)
Trait must be in the slot's pool; no duplicate on a body part; max one exclusive per body part; a mandatory slot must hold an exclusive trait
if its pool has one (same as the real roll, so a hand-built nomad could occur in game). Replacing the slot's own trait is allowed.
Weight-0 pool entries can be picked by hand (the real roll never picks them): shown with their weight.

## Window
Left: 3D preview, name + "Random name", "Randomise All", "Clear All", message line. Middle: every slot (`[M]` = mandatory, fill chance shown for
bonus slots). Right: pool of the clicked slot (blocked picks show the reason inline and in the message line) and the chance editor
(tiers: from-bonus-slot + chance %, "* UNSAVED", Save to asset, Reset to saved). Orange = exclusive, cyan = additive.
Chance edits change `DA_NomadGenetics` in memory at once; the game only sees them after **Save to asset**.

## How to open it (after the one-time asset creation)
Content Browser > `/Game/Nomads/Tools/EUW_NomadGenTool` > right-click > Run Editor Utility Widget. (Asset is created via the Editor tools; see Status.)

## Python (Claude)
```python
import unreal
s = unreal.new_object(unreal.NomadGenSession)
s.initialize(None)                 # loads DA_NomadGenetics
s.randomise_all()                  # name + genes, same code as the game
s.genes, s.nomad_name, s.describe_nomad(), s.validate_nomad()   # validate = [] means every rule holds
s.randomise_genes_seeded(42)       # repeatable
ok, reason = s.try_pick_trait(unreal.NomadBodyPart.HEAD, 0, 'Cat')   # manual pick (C++ out-param comes back in the return)
s.get_pool_views(part, slot); s.get_slot_views()
s.get_tier(part, i); s.set_tier(part, i, from_slot, chance); s.has_unsaved_changes(); s.reset_to_saved(); s.save_config()
```
Fill-rate check: roll N times, for each bonus slot count how often it is filled, compare with `s.get_bonus_chance_percent(part, bonus_slot)`.

## Decisions / assumptions
- Whole UI in Slate inside `RebuildWidget` (not UMG designer): the viewport needs Slate anyway and a code layout is easy to read/diff. The EUW asset is an empty child.
- Slots/pools are view-only; `UNomadGenSession` reads them through `Config->FindRules`, so add/remove editing can be added there later.
- Only chance tiers are editable now (tiers can't be added/removed yet). Spin boxes edit live; slot list redraws on commit.
- Name field: random or typed; the typed name lives only in the session (not on any unit yet).
- `NomadGenSession` stays in the runtime module, with its save implementation guarded for the Editor. The widget lives at `/Script/nomads_v1Editor.NomadGenToolWidget`. A class redirect resolves the former parent path stored by the existing widget asset.

## Status (2026-12-20)
- [x] Generator extracted, component uses it
- [x] Session, widget, viewport, Build.cs written
- [x] Compiled (hud-features' full rebuild; fixes: UPROPERTY inside WITH_EDITOR -> `TStrongObjectPtr`, `Slot` name clash, `SavePackage` returns bool)
- [x] Asset `/Game/Nomads/Tools/EUW_NomadGenTool` created via Python (EditorUtilityWidgetBlueprintFactory, parent `UNomadGenToolWidget`), saved, tab spawned without errors in the log
- [x] Python proof (below)
- [ ] NOT verified by a human eye: window look/layout, 3D preview picture, clicking slots/picks, Save to asset button, spin-box editing (nobody has looked at the window yet)

## How to open
Content Browser > `Content/Nomads/Tools/EUW_NomadGenTool` > right-click > **Run Editor Utility Widget**. Or from Python:
`unreal.get_editor_subsystem(unreal.EditorUtilitySubsystem).spawn_and_register_tab(unreal.EditorAssetLibrary.load_asset('/Game/Nomads/Tools/EUW_NomadGenTool'))`.

## Test log
2026-12-20, Python in the Editor, `DA_NomadGenetics` as saved, 1000 x `randomise_all()`:
- `validate_nomad()` returned no problems for all 1000 nomads (no duplicate trait, never 2 exclusive on a part, mandatory slots filled, traits in pool).
- Bonus-slot fill rates vs configured chance, max deviation 2.6 points (1000 rolls: ~1.6 pt is one standard deviation). Examples: Head slot 2 expected 70 % got 71.2; Head slot 3 35 / 34.9; Passives 60 / 61.2, 30 / 29.3, 15 / 14.6; Extra Limbs 25 / 25.5, 25 / 23.6, 10 / 10.6, 10 / 11.5; Wings 20 / 21.4; Tail 50 / 52.6; arms and legs 50 / 49-51.
- `randomise_genes_seeded(42)` twice gave identical nomads.
- Python gotchas: `execute_python` takes `script` as `{"language": "Python", "content": "..."}`; bodypart enum values are upper-case (`unreal.NomadBodyPart.HEAD`); the factory's parent class is set through `parent_class` on `EditorUtilityWidgetBlueprintFactory` (reading `parent_class` back from the blueprint fails: use `load_blueprint_class`).

## Round 2 (2026-12-20): three tabs. STATUS: built (full build OK, first try) + Python test 18/18 PASS; window opens with no log errors. NOT yet checked by a human eye
Approved by the user via the Producer ("Approve the plan"). Asked and answered: Slot Chances edits counts + per-slot %; trait type filter = Exclusive/Additive; All Traits = one row per pool entry.

**Plan**
1. Session logic (`Tools/NomadGenSession.*`, Python-testable): `SetSlotCounts`, `SetBonusSlotChance`, `GetTraitRows(partFilter, kindFilter)`, `SetTraitDisplayName`, `SetTraitKind`, `SetPoolWeight`, `MovePoolEntry`. Unsaved marker + Reset now cover the whole config (traits, slots, chances, pools).
2. Window (`nomads_v1Editor/Private/NomadGenToolWidget.*`): tab bar. **Nomad** (preview, slots, pool; warning line if the nomad breaks rules after a config edit) · **Slot Chances** (per body part: total + mandatory spin boxes, every slot listed, mandatory = locked 100 %, bonus = editable %) · **All Traits** (filter by slot type and Exclusive/Additive; per row: name, slot-type dropdown that moves the entry, kind toggle, weight). Save/Reset/unsaved marker on tabs 2 and 3.
3. Test with `Content/Nomads/Tools/test_gen_round2.py` (run in the Editor; never saves, undoes with `reset_to_saved`), then the user looks at the window.

**Calls made (tie-break: simpler option)**
- Per-slot % is stored as tiers: setting one slot expands the tiers to one value per slot, changes one, merges equal neighbours. Game roll code and asset format unchanged. The last tier still applies to every higher slot.
- Rename = display name only (Id stays: pools/genes use it). Name and kind edits apply to the trait everywhere; weight and slot type are per pool entry.
- A config edit can break the current nomad (e.g. kind change): Nomad tab shows a warning, nomad is not changed. Lowering slot counts DOES drop genes in removed slots and refreshes their mandatory flag.
- Moving an entry into a pool that already has the trait is refused with a message. No add/delete trait or slot-pool editing yet.
- Mandatory slots stay 100 % (not editable).
- Slot-type dropdown = SComboButton + FMenuBuilder.

**Header changes (need full build + Editor restart):** `NomadGenSession.h` (new struct `FNomadGenTraitRow`, 7 new UFUNCTIONs, `SavedTraits`, `SameRules`/`SameTraits`/`FindRulesMutable`; `SameTiers` removed), `NomadGenToolWidget.h` (tab state, filters, `TraitsBox`, 3 builders). No change to Generator, Component, Build.cs or any shared header.

**Test log round 2 (2026-12-20):** `test_gen_round2.py` 18/18 PASS (per-slot % changes only that slot; counts clamp + drop genes; filters; rename/kind/weight; move; reset restores everything incl. unsaved marker; 300 nomads valid after edits). Nothing saved to the asset.
Python gotcha: a UFUNCTION with a bool return AND an `FString&` out-param returns ONLY the out string to Python (`""` = success), not a tuple; enums need `.value`, not `int()`.
**User window checklist (tab by tab):** see report. Open: Content/Nomads/Tools/EUW_NomadGenTool > Run Editor Utility Widget (a tab is already open from the test).

## Fixes 1 (2026-12-20): Default vs Bonus slots. STATUS: BUILT in code, NOT compiled/tested (full rebuild needed: `NomadGeneticsTypes.h` changed)
User: Default = Head, Left/Right Arm, Left/Right Leg (left column in Slot Chances); Bonus = Tail, Wings, Passives, Extra Limbs (right column). Must be in game code too.
Mapping: "Default/Bonus" = a group of each **body part**. Today's mandatory/bonus split is *inside* a part (Head: 1 mandatory + 2 chance slots) and stays.
**Plan** (recommended answers assumed)
1. `Genetics/NomadGeneticsTypes.h`: new enum `ENomadSlotGroup { Default, Bonus }` + `GetSlotGroup(Part)` (fixed in code: the 5 parts above = Default). No asset/save change; genes untouched.
2. `Genetics/NomadGeneticsComponent.cpp`: Genetics panel lists "Default" parts, then "Bonus" parts (two sub-headings). Lines are built here, so **no HUD file changes**.
3. `nomads_v1Editor/Private/NomadGenToolWidget.*`: Slot Chances tab = two columns by group. Nomad tab slot list and All Traits filter grouped the same way.
4. On-screen words only: inner "mandatory"/"bonus slot" → "Guaranteed"/"Chance" (avoids two meanings of "Bonus"). Asset fields `MandatorySlots`/`BonusChanceTiers` keep their names (UPROPERTY data kept).
5. Test: extend `test_gen_round2.py` (group per part, 300 valid nomads); full build (header change = Editor restart). Files outside my claims: none.

**Final calls (user said "Call them Default and Extra"; Producer relayed):**
- Groups are **Default** / **Extra** (not "Bonus"). Fixed in code: `ENomadSlotGroup` + inline `GetSlotGroup(Part)` in `Genetics/NomadGeneticsTypes.h`. No asset or gene change.
- Grouping only, no new rule. Inner words "mandatory"/"bonus slot" kept (assumption: no clash now; user can still ask for the rename).
- Done: Slot Chances tab = 2 columns (Default left, Extra right); Nomad tab slot list has DEFAULT/EXTRA SLOTS headings; Genetics side panel lists Default parts then Extra under "-- Default --" / "-- Extra --" lines (built in the component, no HUD edit; headings only appear if the group has genes).
- Not done: All Traits filter buttons not grouped; Python test not extended (`GetSlotGroup` is not Python-exposed).
**User check:** open Slot Chances (left = Head/arms/legs, right = Tail/Wings/Passives/Extra Limbs); Nomad tab headings; in PIE select a nomad and read the right-edge Genetics panel.

## Fixes 2 (2026-12-20): rename slots "mandatory"→"default", "bonus"→"extra". STATUS: BUILT in code (approved), NOT compiled. Full rebuild needed; then re-save `DA_NomadGenetics`
User: "mandatory" slots = **default** slots, "bonus" slots = **extra** slots, internally and going forward.
**Plan**
1. **Saved data (needs a file outside my claims):** add Core Redirects to `Config/DefaultEngine.ini` `[CoreRedirects]`: properties `MandatorySlots→DefaultSlots`, `BonusChanceTiers→ExtraChanceTiers`, `FromBonusSlot→FromExtraSlot`, `bMandatory→bDefault`; struct `NomadBonusChanceTier→NomadExtraChanceTier`. Old values load into the new names. Genes are runtime-only (rolled at BeginPlay), so only `DA_NomadGenetics` matters.
2. **Name clash:** rename my new enum `ENomadSlotGroup`→`ENomadPartGroup` (code-only, never saved): body parts are "Default parts / Extra parts", slots inside a part are "default slots / extra slots". On screen: "DEFAULT PARTS"/"EXTRA PARTS" headings; "default"/"extra" for slots. (Recommended; alternative = rename the slots only and keep the enum.)
3. **Scope (all inside my claims):** `Genetics/` (Types, Config, Component, Generator), `Tools/` (Session, Widget), `Content/Nomads/Tools/test_gen_round2.py`, `Notes/nomad-genetics.md` + `nomad-gen-tool.md`. Function names follow (`GetMandatorySlotCount`→`GetDefaultSlotCount`, `SetBonusSlotChance`→`SetExtraSlotChance` …, Python names change too). Checked: no use outside `Genetics/`/`Tools/` (Status/Resources "bonus" is an unrelated status-effect word; HUD untouched).
4. **Build cost:** full rebuild + Editor restart (headers). After the first launch, open `DA_NomadGenetics` once and **re-save it in the Editor** so the redirect is baked in (then the ini lines are optional). Side check: `EUW_NomadGenTool` has no saved fields to migrate.

**Built (Fixes 2):** blind rename over `Genetics/`, `Tools/`, `test_gen_round2.py` (identifiers, UI text, Python names: `get_default_count`, `set_extra_slot_chance`, `get_extra_chance_percent`). Group enum is now `ENomadPartGroup` / `GetPartGroup`; headings "DEFAULT PARTS"/"EXTRA PARTS"; slot tag `[D]`. Core Redirects added to `Config/DefaultEngine.ini` `[CoreRedirects]` (struct `NomadBonusChanceTier`→`NomadExtraChanceTier`; `MandatorySlots`→`DefaultSlots`, `BonusChanceTiers`→`ExtraChanceTiers`, `FromBonusSlot`→`FromExtraSlot`, `bMandatory`→`bDefault`). Earlier sections of this note still use the old words (history).
**Risk:** the redirect for the renamed struct's inner field is listed under both old and new struct names; if `DA_NomadGenetics` loads with empty chance tiers, the redirect did not bite: restore via `PopulateDummyData` or re-enter the % in the tool.
**User check:** after the rebuild, open `DA_NomadGenetics` > chance tiers still filled? Then **re-save it** (Content Browser > right-click > Save, or Ctrl+S in the asset). Open the tool: Slot Chances columns "DEFAULT PARTS"/"EXTRA PARTS", `default` spin box per part, `[D]` tags.

## Where to tune
| What | Where in the Editor | Current value |
|---|---|---|
| Slots per body part (total) | `Content/Nomads/Data/DA_NomadGenetics` > Body Parts > [part] > Body Part > Slot Count; or tool: Slot Chances > "slots" | Head 3, arms/legs 2, Tail 1, Wings 1, Passives 3, Extra Limbs 4 |
| Default slots per part (always filled) | `DA_NomadGenetics` > Body Parts > [part] > Default Slots; or tool: Slot Chances > "default" | Head/arms/legs 1, others 0 |
| Extra slot fill chance (%) | `DA_NomadGenetics` > Body Parts > [part] > Extra Chance Tiers (From Extra Slot + Chance Percent); or tool: Slot Chances, one % per extra slot | Head 70, 35; arms/legs 50; Tail 50; Wings 20; Passives 60/30/15; Extra Limbs 25/25/10/10 |
| Trait pool + weights per part | `DA_NomadGenetics` > Body Parts > [part] > Pool (Trait Id, Weight); or tool: All Traits > Weight / slot-type dropdown | all weights 1 (dummy animal pools) |
| Trait name / Exclusive vs Additive | `DA_NomadGenetics` > Traits (Id, Display Name, Kind); or tool: All Traits | dummy list |
| Which parts are Default / Extra parts | Code only: `GetPartGroup` in `Genetics/NomadGeneticsTypes.h` | Default = Head, arms, legs |
| Chance edits take effect in game | Tool: **Save to asset** (the game reads the saved asset) | - |
Values marked as the dummy set are from `PopulateDummyData`; the asset may differ if edited since (the tool shows the live numbers).

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- Gen Tool morph work: NomadGeneticsConfig has palette + marking weights and default IDs (old configs: empty pools, Original defaults); NomadGenSession holds one preview appearance, deterministic morph rolls on a SEPARATE random stream (body seed unchanged), compatibility filtering, snapshot/dirty tracking; the preview choice is not saved with the config; NomadGenToolWidget has palette/marking selectors, effective-status line, roll weights, default controls.
- Test script Notes/morph-gen-tests/check_session.py (transient config): body-seed parity morphs on/off, pool-order independence, randomise, resets, invalid picks. Run in Editor console: exec(open(r"F:/UnrealProjects/Nomads/Notes/morph-gen-tests/check_session.py", encoding="utf-8").read()) or import and call run(). Avoids save tests on shared assets.
- Eye-check: pick Lagoon + Star on a mixed build, colour reaches all parts, Reset Camera keeps morph; Randomise All needs non-zero weights in a scratch config; then Save to asset / Reset to saved keeps the preview choice if IDs stay valid. Not wired: runtime random morph generation (since done in game mode), breeding, save-game.
