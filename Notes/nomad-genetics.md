# Nomad genetics

The current [biped](biped.md) rolls seven body genes, an optional wing gene (Fan, 20 %), one ears / horns choice on the head, and a separate coat. The animal traits determine appearance. The final trait list, stat effects and inheritance are still open. A [morph](morph-pilot.md) counts as a genetic trait in the design and lives in its own appearance record for now.

## Where to tune

| Setting | Current source |
|---|---|
| Which rules a unit uses | `BP_NomadsUnit` > Genetics > Config points to `/Game/Nomads/Data/DA_NomadGeneticsProof`. The [Gen Tool](nomad-gen-tool.md) opens the same asset. |
| Parts, slots and traits | The proof gives Head, Torso, each arm, each leg and Tail one default slot each. Cat, Dog and Rabbit are exclusive, each with weight 1. Left and right roll independently. |
| Alternative data | `DA_NomadGenetics` holds the separate dummy setup. An unassigned component creates a transient dummy config. The Populate buttons on a config replace its traits and part rules. |
| Meshes and fit | Appearance > Lookup uses `/Game/Nomads/Data/DA_NomadBipedLookup`. Its 21 body rows map each part and animal to a mesh. `WingSets` maps a wing trait to its pair mesh and torso mounts. The lowest filled slot on each part decides the mesh. |
| Coat | The unit's config holds weights. `/Game/Nomads/Biped/Morph/DA_NomadMorphs` holds palettes, markings and mesh profiles. Game Mode > Random Morphs On Start enables the separate starting coat roll. |

## How a slot fills

**Default parts** are Head, Torso, both arms and both legs. **Extra parts** are Tail, Wings, Passives and Extra Limbs. These ten parts are fixed in `GetPartGroup`. A part's group and its slot rules are independent. Tail is an extra part with a default slot in the proof. Wings have one optional slot in the proof, filled in 20 % of nomads (looks only). Passives and Extra Limbs have no proof rules.

1. Generation clears the old genes and skips parts without rules. On each part the first `DefaultSlots` slots always attempt a pick. A default slot prefers an eligible exclusive trait.
2. Each extra slot rolls independently, so a gap is valid. Extra index 0 is the first slot after the defaults. The tier with the highest `FromExtraSlot` at or below that index supplies the chance (0 to 100%). No matching tier means 0%.
3. A pick uses relative pool weights. Unknown traits, nonpositive weights, duplicates on that part and a second exclusive are excluded. Any number of distinct additives can fit. An exhausted pool leaves the slot empty, even at 100%.

## Ears and horns

The primary Head gene stores two stable names. `TraitId` stays Cat, Dog or Rabbit. `HeadAccessoryId` requests **one complete set**. Display names can change without changing those IDs. `ENomadBodyPart::HeadAccessory` is a mesh and morph profile key outside the Head-through-Torso gene loop. It has no gene, chance tier or trait pool of its own; the Gen Tool shows it as one fixed default slot that edits the head gene.

| Stored request | What appears |
|---|---|
| Unset (`None`) or `Legacy` | The original head with its ears built in. This preserves older gene data. |
| `Bare` | The family's clean head alone. |
| `Cat_Native`, `Dog_Native`, `Rabbit_Native` | The clean head with its own detachable ears. Each ID fits only the named family. |
| `Crescent` or `LeafCrescent` | The clean head with one of the two shared sets. Each set works across all three families. |

The three lookup rows use meshes under `/Game/Nomads/Biped/HeadSets`: three clean heads, three native sets, and each family's own version of the two shared sets (MS3 T17; the stored ID stays `Crescent` / `LeafCrescent`). Matching profiles use `<family>_Bare` for the clean head, the set ID for a native set, and `<family>_<set ID>` for a family version (older lookups keep the shared profile). The original 21 body profiles remain intact.

New rolls choose uniformly from valid options in the order Bare, family Native, Crescent, LeafCrescent. Legacy is the manual and compatibility path. With no valid options the request stays unset. The lookup checks the current head and torso, shared skeleton, Head bone and required meshes. A missing fit or wrong-family request keeps its ID and falls back to the original head where available, with no leftover accessory. For example, replacing Cat with Dog in the same slot keeps `Cat_Native` and shows Legacy. Switching back restores the Cat ears. A shared set can follow the swap directly.

The unit, tool preview and portrait use the same head resolution. The portrait key includes the request so changing only the set refreshes the picture. A rolled Wings gene shows the pair from the lookup's `WingSets` with any head and any ears or horns; only the torso needs a mount. The separate opt-in MS2 wing study still needs a Legacy Cat head fit, and rolling a Wings trait does not enable it.

## Runtime and checks

- `Genetics/NomadGeneticsComponent.*` rolls at BeginPlay when enabled. It passes `GetSlotCount`, `GetDefaultSlotCount` and `GetExtraChancePercent` to `NomadGeneticsGenerator` (wings draw from their own stream, so changing their chance never shifts the other rolls), then rolls available head sets on a fresh independent stream before `OnGenesGenerated`. Game Mode's Morph Seed controls starting coats only. See [seeded session replay](nomad-gen-tool.md#seeded-replay) for repeatable whole previews.
- `Unit->GetGenetics()->GetGenes()` returns filled slots with body part, zero-based slot index, default flag and IDs. `GetTraitIdsOn` and `HasTrait` inspect base trait IDs only. The active nomad's Genetics tab reads `INomadsSidePanelSource` lines. Slot numbers start at 1 and `+` marks an additive.
- `Genetics/NomadGeneticsTypes.h` defines these records. The enum preserves existing part values. Core redirects in `Config/DefaultEngine.ini` map older mandatory and bonus field names to default and extra.
- [MS2 T19 QA](qa.md) passed 91/91 headless checks on build 3. Old-style genes matched the original look across three families and three coats. QA also checked missing fits, 36 swaps, walking alignment and portrait refresh. No historical player save was available to load. The field compatibility check does not establish save-game support.
