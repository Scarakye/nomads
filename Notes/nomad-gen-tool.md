# Nomad generation tool (session nomad-gen-tool)

Started 2026-12-20. Status: **C++ written, NOT yet compiled or tested. Widget asset not yet created.** Working proof, no polish.
Goal: an Editor window to see, hand-build and randomise nomads, and edit the bonus-slot chances, so the user can make design decisions
(slot counts, pool sizes, compatibility). Claude uses the same logic from Python for tests.

## What exists (`Source/nomads_v1/`)
| File | What |
|---|---|
| `Genetics/NomadGeneticsGenerator.*` | THE generation rules as pure functions: `GenerateGenes`, `PickTrait`, `CanPlaceTrait` (validation for manual picks), `GenerateName` (placeholder syllables: the ONE name function). |
| `Genetics/NomadGeneticsComponent.*` | Edited minimally: `GenerateGenes()` now calls the generator (passes its own `GetSlotCount` etc. as hooks, so modifiers still work). `PickTrait` moved out. Behaviour unchanged. |
| `Tools/NomadGenSession.*` | `UNomadGenSession`: the nomad being designed (name + genes), randomise, manual pick + validation, slot/pool views, chance editing, unsaved marker, reset, save. Python-callable. Not Editor-only except `SaveConfig`. |
| `Tools/NomadGenToolWidget.*` | `UNomadGenToolWidget` (Editor Utility Widget base, `#if WITH_EDITOR`): whole layout built in code with Slate. Includes `SNomadPreviewViewport` (3D preview: cylinder + nose sized from `BP_NomadsUnit`'s capsule). |
| `nomads_v1.Build.cs` | Include path `nomads_v1/Tools`; Editor-only modules `Blutility`, `UMGEditor`, `UnrealEd` (user approved 2026-12-20). |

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
- `NomadGenSession` is compiled into the game too (tiny, no Editor deps except `SaveConfig`); the widget file is fully `#if WITH_EDITOR`.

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
