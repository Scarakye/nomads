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
| Rest speed | Unit\|Stamina → `StaminaRegenPerSecond` | 25/s |
| Stops resting at | `BP_NomadsUnit` → Unit\|Stamina → `RestUntilFraction` | 1.0 (100 %); keep ≥ 1 % above `TiredFraction` |
| Carry capacity | Unit → `CarryCapacity` | 10 |
| Gather time per unit | Unit → `GatherSecondsPerUnit` | 1 s |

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

## Terrain proof (temporary, not in the saved level)
Applied only by script: `terrain_proof.py` → `apply("B", confirm=True)` (undo: `restore(confirm=True)`). Never save `Lvl_Gym` while applied.
| What | Where in the Editor | Now |
|---|---|---|
| Plateau top colour | `/Game/Nomads/Terrain/Proof/MI_Proof_Top` → `TopColor` | (.39, .51, .25) (plan start value) |
| Plateau drop (face) colour | `MI_Proof_Top` → `FaceColor` | (.29, .25, .18) |
| Ramp toe / crest colour | `MI_Proof_Ramp` → `ToeColor` / `CrestColor` | Ground (.30, .45, .22) / Tier (.39, .51, .25) |
| Ramp height range | `MI_Proof_Ramp` → `ToeZ` / `CrestZ` | not recorded in note |
| Top/face split sharpness | Normal-Z threshold and blend in `M_TerrainProof` | code in material |
| Lip accent (not needed) | `MI_Proof_TopC` → `BandDepth` / `BandDarken` | off |
