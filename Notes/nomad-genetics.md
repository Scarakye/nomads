# Nomad genetics (away-a)

**Terms (user, 2026-12-20):** *default slots* / *extra slots* = the slots inside one body part (were "mandatory"/"bonus"). *Default parts* (Head, arms, legs) / *Extra parts* (Tail, Wings, Passives, Extra Limbs) = groups of body parts (`ENomadPartGroup`, fixed in code). Old asset names load through Core Redirects in `DefaultEngine.ini`.

Status: DONE and self-tested in PIE 2026-12-20 (see "Test log" at the bottom). Waiting for user playtest + real trait list.
Assets: `/Game/Nomads/Data/DA_NomadGenetics` (assigned on `BP_NomadsUnit`'s Genetics component). Edit traits, slots, chances and pools there.
User brief: each nomad gets a unique identity from genetic traits (labels only, no stat effects yet).

A **morph** is a genetic trait too, stored apart from the genes for now. The real trait list "is yet to be determined and could change at any time" (user, 2026-12-20).

## What exists
| File | What it does |
|---|---|
| `Genetics/NomadGeneticsTypes.h` | Enums (`ENomadBodyPart`, `ENomadTraitKind`) and structs (trait def, pool entry, extra-chance tier, per-part rules, `FNomadGene`). |
| `Genetics/NomadGeneticsConfig.*` | `UNomadGeneticsConfig` data asset: trait library + rules per body part. Starts filled with dummy animal data (`PopulateDummyData`, also a button in the asset's Details). |
| `Genetics/NomadGeneticsComponent.*` | `UNomadGeneticsComponent`: rolls genes at BeginPlay, stores `Genes`, shows them in the side panel. |
| `SidePanel/NomadsSidePanelSource.h` | Interface `INomadsSidePanelSource` for left-edge panel sections. |
| `RTS/NomadsHUD.*` | Draws the left-edge panel for **selected** nomads. |
| `RTS/NomadsUnit.*` | Only a hook: `Genetics` component + `GetGenetics()`. |

## Rules (as built)
- 9 body parts, slot counts / default counts / chances / pools all live in the config asset.
- Default slots (first N of a part) always fill, with an **exclusive** trait if the pool has one.
- Extra slots are rolled one by one: chance = the tier with the highest `FromExtraSlot` <= extra index (0 = first slot after the default ones). No tiers = never fills.
- A trait never repeats on one part; max one exclusive per part; additive any number. Pool empty of valid picks = slot stays empty.
- Trait weights (`Weight` in pool entries) bias the pick.
- Component extension points for future modifiers: `GetSlotCount`, `GetDefaultSlotCount`, `GetExtraChancePercent` (change those, not `GenerateGenes`).

## Using it from other features
- `Unit->GetGenetics()->GetGenes()`, `GetTraitIdsOn(Part)`, `HasTrait(Id)`, event `OnGenesGenerated`.
- **Left-edge panel (for away-c and others):** implement `INomadsSidePanelSource` on your component
  (`GetSidePanelTitle`, `GetSidePanelOrder`, `GetSidePanelLines`). The HUD asks every component of every selected nomad; no HUD edit.
  Order: Genetics = 100, Knowledge = 200 (suggested). Sections stack top to bottom; per section each selected nomad is listed (capped by HUD `MaxNomadsListed`, default 3).
- Panel is drawn at top-left (HUD `SidePanelMargin`, default 16, 100 px).

## Assumptions / decisions to review
1. Trait identity = its `Id`. "Cat" exclusive and "cat additive" would be two traits with different Ids (e.g. `Cat`, `Cat Fur`).
2. Extra slots roll independently (a later slot can fill while an earlier one stays empty); the panel shows slot numbers, so gaps are visible.
3. Percentages are 0-100 in the asset.
4. Default slots get an exclusive trait (Producer assumption).
5. Dummy pools are invented placeholders; chances are varied so each nomad differs visibly.
6. Panel line format: `Head: 1 Cat, 2 +Spiky` (number = slot used, `+` = additive).
7. `Build.cs` got two include paths (`Genetics`, `SidePanel`).

## Test log (self-playtest, PIE in Lvl_Gym, 12 nomads)
- Build succeeded (together with away-b/away-c code present at the time).
- All 12 nomads got genes; every one had all 5 default slots filled with an exclusive trait.
- No repeated trait on a part, never two exclusive traits on one part; extra slots varied per nomad (tail/wings/extra limbs often empty, as set by chances).
- Selecting 2 nomads showed the "Genetics" section at the left edge, one block per nomad (screenshot checked): `Head: 1 Bear, 3 +Scaly`.
- NOT verified: more than 3 selected ("+N more" line), many sections stacked (waiting for away-c), packaged build.
- Manual test for the user: Play Lvl_Gym, click a nomad, then shift+click / box-select several; read the left panel.
