# Nomad generation tool

In the Unreal Content Browser, right-click `/Game/Nomads/Tools/EUW_NomadGenTool` and choose **Run Editor Utility Widget**. The window previews one modular biped. Its rule edits affect the shared genetics config. There is no command to save the individual preview as a unit.

**Check the asset before saving.** The widget loads `/Game/Nomads/Data/DA_NomadGeneticsProof`, the current [biped](biped.md) config. The save message always says `DA_NomadGenetics`, even when the session writes the proof asset. A null config passed to `Initialize` (including a failed proof load) opens the separate `DA_NomadGenetics` dummy asset.

## Nomad

- Type a name or use **Random name** for a placeholder. **Randomise All** rolls a name, body, morph and head set. **Clear All** clears genes, including the head request, while keeping the name and preview morph.
- Select a slot to see its pool, weights and blocked choices. Click a trait to replace the occupant or use **Clear this slot**. Slot numbers start at 1. `[D]` marks a default slot. Extra slots show their fill chance. The proof starts with one default slot each on Head, Torso, four limbs and Tail, plus one optional Wings slot (Fan, 20 %).
- Drag to orbit, middle-drag to pan, use the wheel or W/S to zoom and A/D or Q/E to turn. F or **Reset camera** resets the view. The preview uses the shared rig and lookup. A missing mesh is reported in the message line.
- A manual pick needs a known trait in the part's pool. The other slots on that part cannot repeat it or hold a second exclusive. Weight zero is allowed by hand. Default slots block additives whenever the pool has a positive-weight exclusive. With multiple defaults this is stricter than generation, which can use an additive once the exclusive has been taken.
- The warning shows the first problem and total count. `ValidateNomad` checks slots, default flags, duplicates, exclusivity, pool membership and missing traits. Its empty-default check uses pool size. A clean result alone cannot prove that a build can roll or that its meshes fit.

### Ears / horns

Ears / horns is one fixed slot under Default parts (1 slot, 1 default). Pick a head first. Its list always offers **Legacy** on an existing head. With a compatible torso and lookup, it also offers **Bare**, that family's **Native** set, **Crescent** and **LeafCrescent**. These are mutually exclusive choices. The shared sets fit Cat, Dog and Rabbit. See [stored IDs and fit rules](nomad-genetics.md#ears-and-horns).

Choosing a set updates the primary head gene and refreshes the preview. Replacing the head in the same slot preserves its request. A Cat with `Cat_Native` switched to Dog reads `Cat_Native (showing Legacy)`. Returning to Cat restores the original request. **Reset to Legacy** (or clearing the head slot) removes the request. Selecting Legacy stores an unset ID. Slot Chances shows a fixed, read-only row for it; All Traits has none.

### Morph

Choose a palette and marking, then read the effective appearance in the preview. Original uses the original materials. Plain means no marking. **Use as morph default** copies the selection into the config. **Morph roll weights** sets relative chances. An ordinary preview selection alone leaves the config unchanged.

The tool picks a palette, then filters markings against the base body meshes and atlas. Plain is eligible. Original clears the marking. With no eligible positive weights the tool falls back to the configured default where valid, otherwise Original or Plain. In game, empty weight maps give equal chances and an empty palette map excludes Original. This explains why a new game can show colours while the tool keeps rolling Original. See [morph behaviour](morph-pilot.md).

## Editing the rules

| Tab | Controls and limits |
|---|---|
| Slot Chances | The Default parts and Extra parts columns show parts with rules. Set total slots (0 to 20) and default slots (clamped to total). Committing counts drops genes beyond the end and updates the remaining flags. It leaves new slots empty. |
| Slot Chances | Edit one percentage per extra slot (0 to 100). The session merges equal neighbours into tiers. The final tier continues into higher slots. Default slots always attempt a pick. An exhausted pool can still leave one empty. |
| All Traits | Filter by body part and exclusive or additive. There is one row per pool entry, so Cat appears in several rows. Display name and kind affect every use of the same ID. The ID stays fixed. |
| All Traits | Weight applies only to that pool entry (0 to 1000 in the box). Slot type moves the entry with its weight to another existing pool. An existing copy there blocks the move. Add new trait definitions, part rules or pool entries in the data asset. |

Rule edits modify the loaded config immediately. Other users of that object in the Editor can see unsaved changes. **Save to asset** writes the session's config package and updates the snapshot on success. The unsaved marker compares part rules, traits, morph defaults and weights against that snapshot.

**Reset to saved** restores the snapshot from initialization or the last successful session save. It does not reread disk or recover discarded genes. It drops slots outside the restored range and keeps a valid preview morph. Check warnings and reroll after changing rules. Neither save nor reset stores a preview name, genes or chosen head set in the config.

## Seeded replay

Use the Editor Python console with the proof asset supplied explicitly. This example only inspects session data.

```python
import unreal
cfg = unreal.load_asset("/Game/Nomads/Data/DA_NomadGeneticsProof")
s = unreal.new_object(unreal.NomadGenSession)
assert cfg and s.initialize(cfg)
print(s.get_config().get_path_name())
s.randomise_genes_seeded(42)
print(s.describe_nomad(), s.validate_nomad())
print(s.get_editor_property("genes"), s.get_editor_property("morph"))
```

For the same config and lookup, the body uses the given seed, the coat uses `Seed ^ 0x4D4F5250`, and the head set uses `Seed ^ 0x54313901`. Adding head sets leaves the body and coat sequences intact. The name is untouched. Normal game generation uses an independent fresh head-set seed.

Python uses zero-based slots. Inspect `get_slot_views()`, `get_pool_views(part, slot)` and `get_trait_rows(-1, -1)` before editing. `try_pick_trait` replaces a body trait, and on the `HeadAccessory` part picks an ears / horns set. `set_slot_counts` and `set_extra_slot_chance` edit the config. `get_extra_chance_percent` takes the index after the default slots. `SetHeadSet` and `GetHeadSetOptions` are plain C++; from Python use the `HeadAccessory` slot.

## Implementation and coverage

- `Source/nomads_v1/Tools/NomadGenSession.*` holds the preview and config snapshot. It shares `Genetics/NomadGeneticsGenerator.*` with gameplay. Saving requires the Editor. The Slate window lives in `Source/nomads_v1Editor/Private/NomadGenToolWidget.*`. A class redirect in `Config/DefaultEngine.ini` resolves the widget asset's old parent.
- [Pool and slot checks](../nomads_v1/Content/Nomads/Tools/test_gen_round2.py) cover the dummy setup. [Morph session checks](morph-gen-tests/check_session.py) use transient data for seeded parity, pool order, reset and invalid selections.
- [Build 3 QA](qa.md) passed 91/91 [T19 checks](ms2-anatomy-tests/verify_t19.py). All 256 weighted preview seeds reproduced the pre-head-set body and coat hashes, and all 12 family/set combinations appeared. Coverage alone cannot establish equal frequency.
- Manual checks remain for clicking the Ears / horns slot and reading its label, inspecting crown joins, outlines and colours at game and close distances, and checking tall LeafCrescent framing in the portrait. Headless session tests do not exercise these interactions.
