# Tuning values: where to find them

What you can tune, where to set it in the Editor, and its current value. All numbers are placeholders.
**Code defaults:** a value set on a Blueprint (e.g. `BP_NomadsUnit`) overrides the default listed here.

Updated by the Producer at each commit, from the "Where to tune" section of each feature note.
Last updated: 2026-12-20 (commit: fixes 2 + default/extra rename).

## Nomad behaviour: stamina
| What | Where in the Editor | Now |
|---|---|---|
| Max stamina | `BP_NomadsUnit` → Unit\|Stamina → `MaxStamina` | 100 |
| Drain while walking | Unit\|Stamina → `StaminaDrainPerSecond` | 10/s |
| Drain while gathering | Unit\|Gathering → `GatherStaminaDrainPerSecond` | 5/s |
| Becomes tired below | Unit\|Stamina → `TiredFraction` | 0.25 (25 %) |
| Rest speed | Unit\|Stamina → `StaminaRegenPerSecond` | 5/s (0 → 100 % in 20 s) |
| Stops resting at | `BP_NomadsUnit` → Unit\|Stamina → `RestUntilFraction` | 1.0 (100 %); keep ≥ 1 % above `TiredFraction` |
| Decides to rest at (no player order) | Unit\|Stamina → `RestBelowFraction` | 10 % |
| Queued order resumes at | Unit\|Stamina → `ResumeOrderFraction` | 25 % |
| Rest target, autonomous | Unit\|Stamina → `Rest Until (Autonomous)` | 100 % |
| Rest target before a move order / gather order | Unit\|Stamina → `Rest Until After Order: Move` / `Rest Until After Order: Gather` | 50 % / 100 % |
| Carry capacity | Unit → `CarryCapacity` | 10 |
| Gather time per unit | Unit\|Gathering → `GatherSecondsPerUnit` | 60 s |

## Nomad behaviour: movement and watching
| What | Where in the Editor | Now |
|---|---|---|
| Haul slowdown bands (fullness → speed multiplier) | Unit\|Movement → `HaulSpeedBands` | 0.2 → 1.0, 0.5 → 0.85, 0.8 → 0.6, 1.0 → 0.3 |
| Watch start range | Unit\|Watching → `WatchStartRange` | 500 cm |
| Watch chance per decision | Unit\|Watching → `WatchChance` | 0.3 |
| Time between watch decisions | Unit\|Watching → `WatchDecisionInterval` | 5 s |
| Watch length (random) | Unit\|Watching → `WatchMinSeconds` / `WatchMaxSeconds` | 60 / 180 s |
| Sit animation while resting | Unit\|Animation → `RestingAnimation` | empty (stand) |

## Nomad behaviour: hunger and thirst
| What | Where in the Editor | Now |
|---|---|---|
| Passive build-up | Status component → `EffectConfigs` → `PassiveRisePerSecond` | Hungry 0.05/s, Thirsty 0.08/s |
| Build-up in a status area | `EffectConfigs` → `BuildPerSecond` | 3/s |
| Goes to eat/drink at | Survival component → `ActThreshold` | 50 % |
| Urgent (interrupts work) at | Survival → `UrgentThreshold` | 80 % |
| Stops eating/drinking below | Survival → `StopBelow` | 10 % |
| Relief per item | Survival → `RestorePerUnit` (`UseSeconds` 1 s) | 25 % |
| Supply cap per type | Survival → `MaxSupplyPerType` | 2 |
| Retry cooldown | Survival → `RetryCooldown` | 5 s |
| Eat / drink straight from a Water / Plants resource within | Survival\|Help → `ResourceSeekRadius` | 1500 cm |
| Gap to a resource's edge when walking to eat / drink | `ST_Nomad` → Surviving → Unit: Survive → `Stand Gap` | 15 cm |
Hungry and Thirsty never decay; they only fall by eating or drinking.

## Status effects (Status component → `EffectConfigs`)
| Effect | Decays | Decay/s | Exposure s before first roll | Start chance | Start % | Build/s |
|---|---|---|---|---|---|---|
| Cold | yes | 2 | 4 | 0.5 | 5 | 6 |
| Hot | yes | 2 | 4 | 0.5 | 5 | 6 |
| Wet | yes | 3 | 2 | 0.9 | 8 | 10 |
| Poisoned | no | – | 4 | 0.4 | 5 | 4 |
| Burned | no | – | 2 | 0.6 | 8 | 8 |
| Insane | no | – | 6 | 0.3 | 3 | 3 |
All effects: `ExposureCooldownPerSecond` 2 (exposure timer drain). Each status area actor ("Status Area"): `TimeMultiplier` 1, `BonusChance` 0. All are placeholders (short times on purpose).

## HUD
All on the HUD widget class `UNomadsHudWidget`: open `/Game/Nomads/UI/WBP_NomadsHud` (Content Browser → Nomads/UI) → Class Defaults → Details. Bars widgets take their sizes from these values.
| What | Where in the Editor | Now |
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
| Overhead bars: height above nomad | HUD\|Overhead → Overhead Height | 25 cm |
| Overhead bars: width / height / font | HUD\|Overhead → Overhead Bar Width / Overhead Bar Height / Overhead Font Size | 70 / 7 px / 11 |
| Activity log width / height | HUD\|Log → Log Width / Log Height | 600 / 260 px |
| Activity log font (relative to Font Size) | HUD\|Log → Log Font Offset | -3 (= 11) |
| Nomads list / log / cheat panels start open | HUD → List Starts Open; HUD\|Log → Log Starts Open; HUD\|Cheats → Cheats Start Open | true / true / true |
| Cheat panel position (right of Nomads list) | Code only: `BuildCheatPanel` in `NomadsHudWidget.cpp` (x = Edge Margin + List Min Width + 28) | — |
| Effect bar colours | Code only: `EffectColor()` in `NomadsBarsWidget.cpp` | placeholders |
| Camera glide time | `BP_NomadsRTSController` (or its class defaults) → Focus Duration | 0.5 s |

## Genetics and gen tool
| What | Where in the Editor | Now |
|---|---|---|
| Slots per body part (total) | `Content/Nomads/Data/DA_NomadGenetics` > Body Parts > [part] > Body Part > Slot Count; or tool: Slot Chances > "slots" | Head 3, arms/legs 2, Tail 1, Wings 1, Passives 3, Extra Limbs 4 |
| Default slots per part (always filled) | `DA_NomadGenetics` > Body Parts > [part] > Default Slots; or tool: Slot Chances > "default" | Head/arms/legs 1, others 0 |
| Extra slot fill chance (%) | `DA_NomadGenetics` > Body Parts > [part] > Extra Chance Tiers (From Extra Slot + Chance Percent); or tool: Slot Chances, one % per extra slot | Head 70, 35; arms/legs 50; Tail 50; Wings 20; Passives 60/30/15; Extra Limbs 25/25/10/10 |
| Trait pool + weights per part | `DA_NomadGenetics` > Body Parts > [part] > Pool (Trait Id, Weight); or tool: All Traits > Weight / slot-type dropdown | all weights 1 (dummy animal pools) |
| Trait name / Exclusive vs Additive | `DA_NomadGenetics` > Traits (Id, Display Name, Kind); or tool: All Traits | dummy list |
| Which parts are Default / Extra parts | Code only: `GetPartGroup` in `Genetics/NomadGeneticsTypes.h` | Default = Head, arms, legs |
| Chance edits take effect in game | Tool: **Save to asset** (the game reads the saved asset) | - |
Values marked as the dummy set are from `PopulateDummyData`; the asset may differ if edited since (the tool shows the live numbers).

## Biped visuals and gen-tool preview
| What | Where in the Editor | Now |
|---|---|---|
| Part + trait → mesh | `DA_NomadBipedLookup` → Lookup → Rows | all 21 filled per Lookup.csv; no Manny |
| Walk / standing animation | `DA_NomadBipedLookup` → Rig | `A_Biped_Walk` (0.8 s, 32 frames, 140 cm/cycle) / `A_Biped_Stand` (1 frame) |
| Authored walk speed (playback = speed / this) | `DA_NomadBipedLookup` → Rig → Authored Walk Speed | 175 cm/s (set on import; old placeholder 400 cm/s was unit speed, not clip speed) |
| Standing below this speed | `DA_NomadBipedLookup` → Rig → Standing Speed Threshold | 10 cm/s |
| Mesh offset / yaw vs capsule | `DA_NomadBipedLookup` → Rig → Mesh Offset, Mesh Yaw | 0 / -90 deg |
| Which units get a biped | `BP_NomadsUnit` → Appearance → Lookup | not set yet |
| Which genes the units roll | `BP_NomadsUnit` → Genetics → Config | `DA_NomadGeneticsProof` |
| Proof gene rules | `DA_NomadGeneticsProof` (or tool tabs) | 7 parts × 1 guaranteed slot, Cat/Dog/Rabbit weight 1 |
| Species colour (Tint) | `/Game/Nomads/Biped/MI_Nomad_Cat` / `_Dog` / `_Rabbit` → Tint | Cat (0.85,0.42,0.12), Dog (0.32,0.22,0.14), Rabbit (0.55,0.65,0.85) |
| Preview orbit speed | Console var `Nomads.Preview.OrbitSpeed` (live) | 0.3 deg per pixel |
| Preview pan speed | Console var `Nomads.Preview.PanSpeed` (live) | 0.002 × distance per pixel |
| Preview exposure | Console var `Nomads.Preview.ExposureEV100` (live) | 1.0 fixed (higher = darker) |
| Preview key light / sky fill | Console vars `Nomads.Preview.KeyLight` / `Nomads.Preview.SkyLight` (read when tab opens) | 3.14 / 1.0 |
| Preview camera limits | Code only: `FNomadPreviewClient` in `NomadGenToolWidget.cpp` | distance 1–10 × half-height, pitch −80..60, pan within 1.5 × half-height |

## Cheats and debug toggles
| What | Where in the Editor | Now |
|---|---|---|
| Toggle button colours | Code only: `ToggleOnColor` / `ToggleOffColor` in `UI/NomadsHudWidget.cpp` | placeholders |
| "[cheat]" marker text | Code only: `GetTaskText()` in `RTS/NomadsUnit.cpp` | " [cheat]" |
| Overhead labels start on/off | Code only: `bOverheadLabels` in `NomadsHudWidget.h` (not a Details property) | off (`false`) |
| Cheat button layout | Code only: `BuildCheatPanel` in `UI/NomadsHudWidget.cpp` | — |

## Look-dev (Python scene)
| What | Where | Now |
|---|---|---|
| Ground/scenery colours | Code only: `PALETTE` in `NomadsLook/__init__.py` (linear RGB) | see file |
| Zoom distances | Code only: `ZOOM` in `NomadsLook/__init__.py` | see file |
| Sun / fill / softness / exposure | Code only: `look.apply(sun=, fill=, softness=, exposure=)` | see call site |
| Outline width / colour (PIE experiment) | Code only: `look.outline(cm, (r,g,b))` | see call site |

### Gym look preset (`Lvl_Gym`, saved; revert: `gym_preset.revert(confirm=True)`, then save)
| What | Where in the Editor | Now |
|---|---|---|
| Sun intensity / source angle / colour | `DirectionalLight` in Lvl_Gym → Intensity / Source Angle / Light Color | 4.0 / 3.0 / (1, .86, .68) |
| Sky intensity / colour | `SkyLight` in Lvl_Gym → Intensity / Light Color (recapture after change) | 1.2 / (.72, .85, 1) |
| Grade: exposure / contrast / saturation / gain | `LOOK_Grade` (PostProcessVolume, unbound) → Post Process Settings. Quick off: untick Enabled | 0.0 / 0.96 / 1.04 / (1.025, 1.0, 0.98) |
| Terrain colours | `/Game/Nomads/LookDev/Terrain/MI_Look_<Kind>` → Color (from `PALETTE`) | see `PALETTE` |

### Outline: exterior band (default ON)
| What | Where in the Editor | Now |
|---|---|---|
| Band width / depth bias | `/Game/Nomads/LookDev/MI_NomadBand` → `WidthPx` / `Bias` | 3 px / 20 cm |
| Band opacity / ink colour | `MI_NomadBand` → `Opacity` / `InkColor` | see asset |
| Band on or off | Console `nomads.OutlineBand 1\|0`; or `DefaultEngine.ini` [SystemSettings] | 1 (on) |
| Shared vs per-unit stencil | Console `nomads.OutlineBandShared 1\|0` | 1 (shared: touching nomads merge) |
| Custom depth mode (needed by band) | `DefaultEngine.ini` [/Script/Engine.RendererSettings] → `r.CustomDepth` | 3 |

### Outline: hull (used when band is off)
| What | Where in the Editor | Now |
|---|---|---|
| Hull on or off | Console `nomads.Outline 1\|0` | 1 |
| Width / ink colour | `/Game/Nomads/LookDev/MI_NomadInk` → `Width` / `Ink` | 5 cm / 0.032, 0.043, 0.052 |
| Smoothed normals switch | `MI_NomadInk` → Static Switch `UseSmoothed` | ON (all 21 parts have UV1) |
Set `UseSmoothed` OFF for any new mesh without UV1, or it decodes to garbage.

## Rock proof (`Res_Rock_2` in `Lvl_Gym`, saved, pending eye-check)
| What | Where in the Editor | Now |
|---|---|---|
| Collision size | `SM_Rock_Medium` → Collision (Static Mesh Editor) | sphere radius 50 cm |
| Rock colour and roughness | `/Game/Nomads/Environment/Resources/M_Env_VertexColor` → roughness constant | 0.84 (vertex colours drive base colour) |
| Material on the actor | `Res_Rock_2` → Mesh slot 0 override; `Color By Type` | slot 0 cleared; Color By Type off |
| Size | `Res_Rock_2` → Transform scale | 1.6 |
| Resources per rock | `Res_Rock_2` → Amount | 25 |
| Shrink as resources leave | `Res_Rock_2` → Resource\|Depletion → `Min Shrink Scale` / `Shrink Axes` | 0.2 / 1,1,1 |

## Terrain palette B (saved in `Lvl_Gym` since 2026-12-21)
Permanent in the Gym. How it was applied and how to go back: `Notes/terrain-proof.md`.
| What | Where in the Editor | Now |
|---|---|---|
| Plateau top colour | `/Game/Nomads/Terrain/Proof/MI_Proof_Top` → `TopColor` | (.39, .51, .25) (plan start value) |
| Plateau drop (face) colour | `MI_Proof_Top` → `FaceColor` | (.29, .25, .18) |
| Ramp toe / crest colour | `MI_Proof_Ramp` → `ToeColor` / `CrestColor` | Ground (.30, .45, .22) / Tier (.39, .51, .25) |
| Ramp height range | `MI_Proof_Ramp` → `ToeZ` / `CrestZ` | not recorded in note |
| Top/face split sharpness | Normal-Z threshold and blend in `M_TerrainProof` | code in material |
| Lip accent (not needed) | `MI_Proof_TopC` → `BandDepth` / `BandDarken` | off |

## Knowledge (learning)
All on `BP_NomadsUnit` → Components → **Knowledge** → Details.
| What | Where in the Editor | Now |
|---|---|---|
| Learning speed, own task and status effects | Knowledge → `Default Experience Per Second` | 0.016667 (1 % per 60 s; 0.033333 = 2x) |
| Speed or name of one knowledge | Knowledge → `Rules` (tag → `Experience Per Second`, `Display Name`) | empty |
| Watch range | Knowledge → `Watch Range` | 500 cm |
| Watch share of the worker's gain | Knowledge → `Watch Exp Fraction` | 0.2 (0 = no watching) |
| Shared-resource boost | Knowledge → `Shared Work Exp Multiplier` | 1.1 (flat for 2+ nomads) |
| Learn from gathering / status effects | Knowledge → `Learn From Gathering` / `Learn From Status Effects` | on / on |
| Decimals in the knowledge list | Knowledge → `Display Decimals` | 1 |
| Update rate | Component Tick → `Tick Interval (secs)` | 0.2 s |
| Green colour in the knowledge panel | Knowledge → `Active Line Color` | (110, 230, 110) |

## Nomad morphs (pilot)
| What | Where | Value |
|---|---|---|
| Palette colours (sRGB) | `DA_NomadMorphs` > Palettes > Coat / Light / Deep / Accent (bump Revision) | Lagoon, Orchid, Ember, Dusk |
| Ink / eye glint | `DA_NomadMorphs` > Ink Color / Glint Color | #282038 / #FFFCF3 |
| Markings (masks) | `DA_NomadMorphs` > Markings; `T_NomadMorph_*` | Plain, Star, Bloom, Tide |
| Which painted copy per part + trait | `DA_NomadMorphs` > Profiles | 21 rows |
| Mask sharpness at distance | `M_Nomad_Morph` > `MaskMaxMip` | 3 |
| Coat roughness | `M_Nomad_Morph` > `Roughness` | 0.8 |
| A nomad's morph | console `nomads.Morph.Set Lagoon Star`; unit Details > Appearance > Morph | default Original |
| Off switch | console `nomads.Morph 0/1` | 1 |
| Random morphs at map start (on/off, repeat seed) | `BP_NomadsGameMode` > Random Morphs > Random Morphs On Start / Morph Seed | on / 0 |
| Random morph chances (palette / marking) | `DA_NomadGenetics` > Morph > Morph Palette Weights / Morph Marking Weights | empty = equal |
| Role debug colours | console `nomads.Morph.Debug 1` | 0 |

## Time scale cheat
`WBP_NomadsHud` → Class Defaults → **HUD|Time Scale**. Applies at the next PIE start.
| What | Field | Default |
|---|---|---|
| Speed the bar starts at each time the panel opens (x normal) | Time Scale Default | 1 |
| Lowest / highest speed on the bar | Time Scale Min / Time Scale Max | 0.05 / 20 |
| Drag snap step | Time Scale Step | 0.05 |
| Bar shape (1 = even; higher = more room for slow speeds) | Time Scale Slider Exponent | 3 |
| Panel position: X = gap right of the activity log, Y = px above bottom margin | Time Panel Offset | (16, 0) |
| Spin bar width (px) | Time Spin Width | 150 |
| Panel open at game start | Time Panel Starts Open | false |

## Interaction highlight (hover / select outline)
| What | Where in the Editor | Now |
|---|---|---|
| Outline colour / width / softness / hover + selected strength | `BP_NomadsRTSController` > Highlight > `HighlightColor`, `HighlightWidthPx` / `HighlightSoftnessPx`, `HoverOpacity` / `SelectedOpacity` | 2 px / 3 px, 0.55 / 0.9 |
| Pick leaves / campfire (complex collision) or trunk only | controller `bPickWithComplexCollision` | on |
| Highlight material | controller `HighlightMaterial` | `/Game/Nomads/LookDev/MI_ResourceHighlight` |
| Display art, size, offset per resource | resource BP > Resource\|Look > `DisplayMesh`, `DisplayScale` (grass 2), `DisplayOffset`, `bHideBaseMesh`, `bDisplayClickable` | see BP |
| Stockpile art | `BP_ResourcePatch` > Patch\|Look > `DiscDisplayMesh`, `DiscDisplayHeight` | see BP |
| Outline on / off | console `nomads.Highlight 1\|0` | on |

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- Re-importing over SM_Rock_Medium wipes the hand-set collision (sphere radius 50 cm, centred); redo it. Mesh corners outside the sphere let clicks pass through; add a convex hull if that matters.
- Original Res_Rock_2 for revert: mesh /Engine/BasicShapes/Sphere, slot 0 /Game/Gym/Materials/MI_Gym_Rock, Color By Type off. Res_Rock_4 stays as the untouched sphere baseline (yaw 120 vs 40).
