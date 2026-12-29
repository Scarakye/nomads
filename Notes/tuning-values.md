# Tuning values: where to find them

What you can tune, where to set it in the Editor, and its current value. All numbers are placeholders.
**Code defaults:** a value set on a Blueprint (e.g. `BP_NomadsUnit`) overrides the default listed here.

Updated by the Producer at each commit, from the "Where to tune" section of each feature note. Values are checked against the code defaults; "(asset)" = set in a Blueprint or data asset and taken from the notes.
Last updated: 2026-12-24 (MS3, build 14)

## Nomad behaviour: stamina
| What | Where in the Editor | Now |
|---|---|---|
| Max stamina | `BP_NomadsUnit` → Unit\|Stamina → `MaxStamina` | 100 |
| Drain while walking | Unit\|Stamina → `StaminaDrainPerSecond` | 0.4/s (empty after about 250 s) |
| Drain while gathering | Unit\|Gathering → `GatherStaminaDrainPerSecond` | 0.4/s |
| Becomes tired below (an autonomous nomad then rests) | Unit\|Stamina → `TiredFraction` | 0.25 (25 %) |
| Rest speed | Unit\|Stamina → `StaminaRegenPerSecond` | 1.25/s (0 → 100 % in 80 s) |
| Exhausted (ran out at 0 % stamina) turns into tired above; the rest goes on | Unit\|Stamina → `ExhaustedUntilFraction` | 0.05 (5 %) |
| Stops resting at (own-choice rest) | Unit\|Stamina → `Rest Until (Autonomous)` (`RestUntilFraction`) | 1.0 (100 %); keep ≥ 1 % above `TiredFraction` |
| A waiting move-type order starts at | Unit\|Stamina → `Rest Until After Order: Move` | 50 % |
| A waiting gather order starts at | Unit\|Stamina → `Rest Until After Order: Gather` | 100 % |
| Carry capacity | Unit\|Gathering → `CarryCapacity` | 3 |
| Gather time per unit | Unit\|Gathering → `GatherSecondsPerUnit` | 180 s |
| How close a nomad must be to a resource's edge to gather | Unit\|Gathering → `GatherReach` | 60 cm |

## Nomad behaviour: pace and variation (MS3)
Each nomad rolls its own speed factor per thing: walking, gathering, stamina drain, resting, hunger, thirst. Factor = 1 ± `Variation`.
| What | Where in the Editor | Now |
|---|---|---|
| How much nomads differ (0 = all equal, everyone starts full and fed) | `BP_NomadsUnit` → Unit\|Pace → `Pace` → `Variation` | 0.2 (±20 %) |
| Lowest stamina a nomad can start with (share of max) | Unit\|Pace → `Pace` → `StartStaminaMin` | 0.6 |
| Highest hunger / thirst a nomad can start with | Unit\|Pace → `Pace` → `StartNeedMax` | 40 % |
Hunger and thirst speed now come from `Pace`; `NeedSpeedVariation` (Status component) is unused.

## Nomad behaviour: a full resource (MS3)
When an ordered gather job finds every spot taken (or 4 tries fail), the nomad picks one by weight. Waiting and watching keep the job.
| What | Where in the Editor | Now |
|---|---|---|
| Weight: wait and look again | `BP_NomadsUnit` → Unit\|Gathering\|No Room → `NoRoomWaitWeight` | 1 |
| Weight: watch the others work | `NoRoomWatchWeight` | 2 |
| Weight: pick its own job | `NoRoomOwnWeight` | 1 |
| Time before looking again | `NoRoomRetrySeconds` | 5 s |
| A resource found full: not picked again by itself for | Unit\|Gathering\|No Room → `NoRoomAvoidSeconds` | 30 s |

## Nomad behaviour: movement and watching
| What | Where in the Editor | Now |
|---|---|---|
| Haul slowdown bands (fullness → speed multiplier) | Unit\|Movement → `HaulSpeedBands` | 0.2 → 1.0, 0.5 → 0.85, 0.8 → 0.6, 1.0 → 0.3 |
| Watch start range | Unit\|Watching → `WatchStartRange` | 500 cm |
| Watch chance per decision | Unit\|Watching → `WatchChance` | 0.3 |
| Time between watch decisions | Unit\|Watching → `WatchDecisionInterval` | 5 s |
| Watch length (random) | Unit\|Watching → `WatchMinSeconds` / `WatchMaxSeconds` | 60 / 180 s |
| Walk with a heavy load from this bag fullness | Unit\|Animation → `LoadedWalkFullness` | 0.5 (half full) |
| Fade between any two animations | `BP_NomadsUnit` → Appearance → `PoseBlendSeconds` | 0.2 s (0 = cut) |
| Sit animation while resting | Unit\|Animation → `RestingAnimation` | empty (stand) |
| Gather animation (looped) | `BP_NomadsUnit` → Unit\|Animation → `GatherAnimation` | `A_Biped_Gather` (0.8 s loop) |
| Collapse pose, looped (empty = resting animation) | Unit\|Animation → `CollapsedAnimation` | `A_Biped_Collapse` (2.8 s loop) |
| Dead pose, held (empty = collapsed pose) | Unit\|Animation → `DeadAnimation` | clip set on the Blueprint (0.1 s, held) |
| Helping a collapsed nomad (loops for the hand-over) / calling for help (loops) | Unit\|Animation → `RescueAnimation` / `CallForHelpAnimation` | clips set on the Blueprint (2 s / 1.6 s) |
| Putting a load down / taking supplies at a stockpile (once) | Unit\|Animation → `DropOffAnimation` / `TakeAnimation` | clips set on the Blueprint (about 1.5 s each) |
| Eating or drinking (one shared clip) / bored | Unit\|Animation → `ConsumeAnimation` / `BoredAnimation` | clips set on the Blueprint (1.6 s / 4 s) |
| Handing an item over (match it to `GiveSeconds`) | Unit\|Animation → `GiveAnimation` | clip set on the Blueprint (1 s) |
| Walk with a heavy load / walk while tired | Unit\|Animation → `LoadedWalkAnimation` / `TiredWalkAnimation` | clips set on the Blueprint (0.8 s loops, 140 cm stride) |
| Getting up after a rescue / after a rest (it can't walk until done) | Unit\|Animation → `GetUpAnimation` / `StandUpAnimation` | clips set on the Blueprint (2.5 s / 1.3 s) |
| Normal walk speed (empty bag) | `BP_NomadsUnit` → Character Movement → `Max Walk Speed` | 400 cm/s |

## Nomad behaviour: hunger and thirst
| What | Where in the Editor | Now |
|---|---|---|
| Passive build-up | Status component → `EffectConfigs` → `PassiveRisePerSecond` | Hungry 0.05/s, Thirsty 0.08/s |
| Build-up in a status area | `EffectConfigs` → `BuildPerSecond` | 3/s |
| Goes to eat/drink at (also after a delivery) | Survival component → `ActThreshold` | 75 % |
| Urgent at (interrupts work; sends it into the dark) | Survival → `UrgentThreshold` | 80 % |
| Stops eating/drinking below | Survival → `StopBelow` | 30 % |
| Relief per item (also from a rescue) | Survival → `RestorePerUnit` | 75 % |
| Time to eat or drink one item | Survival → `UseSeconds` | 1 s |
| Supply cap per type | Survival → `MaxSupplyPerType` | 2 |
| Retry cooldown (also after a failed rescue or walk to the light) | Survival → `RetryCooldown` | 5 s |
| Eat / drink straight from a Water / Plants resource within | Survival\|Help → `ResourceSeekRadius` | 10000 cm (100 m) |
| Goes to a stockpile for food / water within | Survival\|Help → `StockpileSeekRadius` | 10000 cm (100 m) |
| Gap to a resource's edge when walking to eat / drink | `ST_Nomad` → Surviving → Unit: Survive → `Stand Gap` | 15 cm |
| Where on a stockpile a nomad aims (share of its radius from the centre) | `ST_Nomad` → stockpile walk tasks → `AimFraction` | 0.8 |
Hungry and Thirsty never decay; they only fall by eating or drinking.

## Collapse and rescue (MS1)
| What | Where in the Editor | Now |
|---|---|---|
| Hunger or thirst level that collapses | `BP_NomadsUnit` → Survival\|Collapse → `CollapseThreshold` | 100 % |
| Time to die without help | Survival\|Collapse → `CollapseSecondsToDeath` | 180 s |
| How far a nomad sees a collapse on a map without fog (with fog it is its own sight) | Survival\|Collapse → `RescueRange` | 1500 cm |
| How far a call for help is heard | Survival\|Collapse → `CallRange` | 4000 cm |
| Hand-over time to a collapsed nomad | Survival\|Collapse → `RescueSeconds` | 10 s |
| Gap a nomad with nothing to give keeps while waiting and calling | Survival\|Collapse → `RescueWaitDistance` | 200 cm |
| Time to hand an item over | Survival\|Help → `GiveSeconds` | 1 s |
| Close enough to hand over | `ST_Nomad` → Rescuing → Unit: Rescue → `Give Reach` | 120 cm |

## Night, boredom, personal space and names (MS1)
| What | Where in the Editor | Now |
|---|---|---|
| How much of the lit circle a nomad strolls in at night | `BP_NomadsUnit` → Unit\|Night → `LightRoamFraction` | 0.8 |
| Chance per gather job to wander off | Unit\|Boredom → `WanderOffChance` | 0.125 |
| Chance per gather job to deliver only part | Unit\|Boredom → `DeliverPartChance` | 0.125 |
| Chance to get bored: move, meet, deliver order, watching, work site | Unit\|Boredom → `OtherBoredChance` | 0.05 |
| Work sites: gets bored within this much work | Unit\|Boredom → `OtherBoredSeconds` | 30 s |
| Chance to rest near a nomad it can see (asked first, before the one below) | Unit\|Boredom → `RestNearChance` | 0.3 |
| How far from that nomad it sits | Unit\|Boredom → `RestNearDistance` | 180 cm |
| Chance to move away from others before resting | Unit\|Boredom → `SpaceBeforeRestChance` | 0.25 |
| No own job after getting bored | Unit\|Boredom → `BoredPauseSeconds` | 60 s |
| "Too close" distance | Unit\|Boredom → `SpaceMinDistance` | 500 cm |
| Furthest spot it moves to | Unit\|Boredom → `SpaceMaxDistance` | 1000 cm |
| How much nomads differ (0 = all the same) | Unit\|Boredom → `PersonalityVariation` | 0.5 |
| Words names are picked from (empty = "Nomad N") | Unit\|Identity → `NameWords` | 38 nature words |

## Day, night and campfire light (MS1)
Actor `NomadsTimeWeather`, created at play start: change it live in the Outliner. To keep a value: `Config/DefaultGame.ini` `[/Script/nomads_v1.NomadsTimeWeather]` or the code default.
| What | Where in the Editor | Now |
|---|---|---|
| Day length | Clock → Day Seconds (also in the weather panel) | 1200 s |
| Hour the game starts at | Start Hour | 12 |
| How dim counts as dark (higher = longer night) | Light → Dark Daylight | 0.5 |
| Lit share of a light's reach | Light → Lit Radius Scale | 0.7 (665 cm for a Medium campfire) |
| Medium campfire light radius (other sizes scale with width) | Campfire → Campfire Radius | 950 cm |
| Medium campfire brightness | Campfire → Campfire Intensity | 1250 lumens |
| Campfire flicker (0 = steady) | Campfire → Campfire Flicker | 1 |
| How bright fires look by day, as a share of the night | Campfire → Campfire Day Share | 0.25 |
| Extra room nomads keep around a fire | campfire Blueprints → Prop → `BlockerMargin` | 0 cm |
| Brightness of the picture per hour (held, not automatic; EV100, lower = darker) | Clock → Clock Keys (last number of each key) | hour 0: -3 · 5.5: -1.5 · 8: 0 · 12: 0.35 · 16: 0 · 18.5: -1.65 · 20: -5 |
| Brightness added per weather | Weather → Weather EV100 | Clear 0 · Rain -0.4 · Snow +0.15 · Storm -0.8 · Sand -0.05 |
| Brightness in the dark (the hours 0 and 20 only shape the blend to it) | Clock → Night EV100 | 1 |
| Moonlight on / off (cheat button "Moonlight") | Clock → Moonlight | on |
| Moonlight brightness (share of the noon sun) / steepness / colour | Clock → Moon Strength / Moon Pitch / Moon Tint | 0.15 / -50 deg / blue (0.45, 0.60, 1.0) |
| Flame and hearth look | Materials `M_FireSprites` / `M_Hearth` | see asset |
| Pond look | Material `M_Water_Pond` | see asset |

## Campsite (MS4)

`DA_NomadsCamp` is loaded by `ANomadsGameMode`. These are the C++ defaults in `Campsite/NomadsCampSettings.h`.

| What | Field | Default |
|---|---|---|
| Circle around each site | Zone → `SiteRadius` | 1500 cm |
| Start clearing distance from centre | Start → `StartFromMiddle` | 2000 cm |
| Loose resources | Loose Resources → `PickUpSecondsPerUnit` | 5 s |
| Paint brush and allowed placement height difference | Build Tool → `BrushRadius` / `MaxHeightDifference` | 400 cm / 30 cm |
| Automatic crew limit on a new site | Sites → `CampfireMaxNomads` / `StockpileMaxNomads` | 3 / 3 |
| Work needed | Building → `CampfireWorkSeconds` / `StockpileWorkSecondsPerSlot` | 30 s / 30 s |
| Campfire materials and fuel | Building → `CampfireRockCost` / `CampfireWoodCost`; Fuel → `WoodPerDay` | 1 rock / 2 wood; 1 wood per day |
| Fire seats | Evenings → `PlacesPerFire` / `PlaceDistance` | 8 / 250 cm |
| Warmth range and recovery rate | Cold → `WarmRadius` / `WarmFactor` | 400 cm / 3x |
| Start a daytime warming trip | Cold → `WarmUpFrom` / `WarmUpReach` | 40 % / 3000 cm |
| Search grid and timing | Search → `ExploreCellSize` / `SearchGiveUpSeconds` / `SearchRetrySeconds` | 400 cm / 300 s / 120 s |
| Building and sleep clips | `BP_NomadsUnit` → Unit|Animation → `BuildAnimation` / `SleepAnimation` | bound; fallback to gather / sit |

Finished site classes come from `DA_NomadsCamp`. The generated layout contains no campfire or stockpile.

## Fog, vision and memory (MS1)
Actor `NomadsDiscovery`, created at play start: change it live in the Outliner. To keep a value: `Config/DefaultGame.ini` `[/Script/nomads_v1.NomadsDiscovery]` or the code default.
| What | Where in the Editor | Now |
|---|---|---|
| Vision by day and in light | Vision → Vision Radius | 1500 cm |
| Vision at night outside light | Vision → Night Vision Radius | 400 cm |
| Circle kept visible around a remembered place | Vision → Memory Radius (bigger things use their own size) | 500 cm |
| Brightness of remembered places | Fog → Remembered Brightness | 0.28 |
| Greyness of remembered places (1 = fully grey) | Fog → Remembered Grey | 1.0 |
| Soft edge of the circles, i.e. the day fade (never more than 60 % of a circle's radius) | Fog → Edge Softness | 710 cm |
| Moonlit colour: where it finishes fading around a nomad (never beyond its real sight) | Fog → Moon Colour Radius | 300 cm |
| Ground covered by one pixel of the fog picture (read at play start; larger on big maps) | Fog → Cell Size | 32 cm |
| Fade time | Fog → Fade Seconds | 0.4 s |
| Colour beyond the map edge | Material `M_FogOfWar` → `VoidColour` | dark blue, RGB 37/55/74 |
| Start with everything visible | Cheat → Reveal All | off |
| Shortest time between two "Remembers ..." log lines | `BP_NomadsUnit` → Memory → Log Pause Seconds | 5 s |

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
Terrain in the Gym (MS1) uses these rates: snow = Cold 6/s, desert = Hot 6/s, wetland = Wet 10/s, bog = Poisoned 4/s. Terrain colours: material instances in `/Game/Nomads/Terrain/MS1`; skin placement: in `Lvl_Gym`.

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
| Size of a resource in its portrait | HUD\|Portrait → Resource Fill | 0.85 |
| Camera glide to a body clicked in the Nomads list | HUD → Dead Focus Seconds | 0.5 s |
| Text colour of a dead nomad's row in the list | `UNomadsListRowWidget` (list row widget) → Look → Dead Text Color | grey (0.35, 0.35, 0.35) |
| Overhead bars above every nomad (cheat "All bars"; also hides name and task) | HUD\|Overhead → All Overhead Bars | off |
| Cursor distance at which a nomad's bars show | HUD\|Overhead → Overhead Hover Radius | 30 px |
| Overhead bars: height above nomad | HUD\|Overhead → Overhead Height | 25 cm |
| Overhead bars: width / height / font | HUD\|Overhead → Overhead Bar Width / Overhead Bar Height / Overhead Font Size | 70 / 7 px / 11 |
| Activity log width / height | HUD\|Log → Log Width / Log Height | 600 / 260 px |
| Activity log font (relative to Font Size) | HUD\|Log → Log Font Offset | -3 (= 11) |
| Nomads list / log / cheat panels start open | HUD → List Starts Open; HUD\|Log → Log Starts Open; HUD\|Cheats → Cheats Start Open | true / true / true (cheats: false in a packaged build) |
| Cheat panel position (right of Nomads list) | Code only: `BuildCheatPanel` in `NomadsHudWidget.cpp` (x = Edge Margin + List Min Width + 28) | - |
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
| Which parts are Default / Extra parts | Code only: `GetPartGroup` in `Genetics/NomadGeneticsTypes.h` | Default = Head, Torso, arms, legs, Ears / horns |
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
| Which units get a biped | `BP_NomadsUnit` → Appearance → Lookup | `DA_NomadBipedLookup` (asset) |
| Which genes the units roll | `BP_NomadsUnit` → Genetics → Config | `DA_NomadGeneticsProof` |
| Proof gene rules | `DA_NomadGeneticsProof` (or tool tabs) | 7 parts × 1 guaranteed slot, Cat/Dog/Rabbit weight 1; Wings: 1 optional slot, Fan, 20 % |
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
| Cheat button layout | Code only: `BuildCheatPanel` in `UI/NomadsHudWidget.cpp` | - |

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
| Shrink as resources leave | `Res_Rock_2` → Resource\|Depletion → `Min Shrink Scale` (size with 1 unit left) / `Shrink Axes` | 0.4 / 1,1,1 |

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
| Which painted copy per part + trait | `DA_NomadMorphs` > Profiles | 35 rows (asset) |
| Mask sharpness at distance | `M_Nomad_Morph` > `MaskMaxMip` | 3 |
| Coat roughness | `M_Nomad_Morph` > `Roughness` | 0.8 |
| A nomad's morph | console `nomads.Morph.Set Lagoon Star`; unit Details > Appearance > Morph | default Original |
| Off switch | console `nomads.Morph 0/1` | 1 |
| Random morphs at map start (on/off, repeat seed) | `BP_NomadsGameMode` > Random Morphs > Random Morphs On Start / Morph Seed | on / 0 |
| Random morph chances (palette / marking) | `DA_NomadGenetics` > Morph > Morph Palette Weights / Morph Marking Weights | empty = equal |
| Role debug colours | console `nomads.Morph.Debug 1` | 0 |

## Time and weather panels
`WBP_NomadsHud` → Class Defaults → **HUD\|Time Scale** and **HUD\|Weather Panel**. Applies at the next PIE start.
| What | Field | Now |
|---|---|---|
| Speeds the arrows step through (x normal) | Time Scale Steps | 0.25, 0.5, 1, 1.5, 2, 4, 8, 16 |
| Speed each time the panel opens | Time Scale Default | 1 |
| Half the smallest width of the speed button | Time Bar Cell Width | 52 px |
| Time panel position (X = right of the log, Y = above the bottom margin) | Time Panel Offset | (16, 0) px |
| Time panel open at game start | Time Panel Starts Open | false |
| Weather panel position (X = right of the two cheat columns, Y = below top margin) | Weather Panel Offset | (390, 0) px |
| Weather panel width | Weather Panel Width | 440 px |
| Weather panel height before it scrolls | Weather Panel Max Height | 700 px |
| Weather panel open at game start | Weather Panel Starts Open | false |
| Quick time buttons | Dawn / Noon / Dusk / Midnight Hour | 6 / 12 / 18 / 0 |

## Live 3D portrait
`WBP_NomadsHud` → Class Defaults → **HUD\|Portrait → Portrait**. Restart PIE to see changes.
| What | Field | Now |
|---|---|---|
| Picture resolution (square) | Resolution | 256 px |
| Lens zoom (smaller = closer) | Field Of View | 30 deg |
| Camera distance from the head area | Camera Distance | 200 cm |
| Picture centre height above the feet | Focus Height | 150 cm |
| Camera tilt (negative = looks down) | Camera Pitch | -8 deg |
| Nomad turn (0 = faces camera) | Turn | 45 deg |
| Backdrop colour | Backdrop Color | warm grey |
| Key light (yaw / pitch / brightness / colour) | Key Light | -45 / 35 / 12 cd / warm white |
| Fill light (yaw / pitch / brightness / colour) | Fill Light | 60 / 5 / 4 cd / cool white |
| Whole picture brightness (stops) | Exposure | -1 |

## Interaction highlight (hover / select outline)
| What | Where in the Editor | Now |
|---|---|---|
| Outline colour / width / softness / hover + selected strength | `BP_NomadsRTSController` > Highlight > `HighlightColor`, `HighlightWidthPx` / `HighlightSoftnessPx`, `HoverOpacity` / `SelectedOpacity` | 2 px / 3 px, 0.55 / 0.9 |
| Pick leaves / campfire (complex collision) or trunk only | controller `bPickWithComplexCollision` | on |
| Highlight material | controller `HighlightMaterial` | `/Game/Nomads/LookDev/MI_ResourceHighlight` |
| Display art, size, offset per resource | resource BP > Resource\|Look > `DisplayMesh`, `DisplayScale` (grass 2), `DisplayOffset`, `bHideBaseMesh`, `bDisplayClickable` | see BP |
| Stockpile art | `BP_ResourcePatch` > Patch\|Look > `DiscDisplayMesh`, `DiscDisplayHeight` | see BP |
| Outline on / off | console `nomads.Highlight 1\|0` | on |

## Stockpile piles (MS2)
| What | Where in the Editor | Now |
|---|---|---|
| Units one pile or barrel holds (a new one starts in the next free slot after this) | `BP_ResourcePile` → Pile → `Max Amount` | 50 |
| Pile width: first unit / full | `BP_ResourcePile` → Pile → `MinDiameter` / `MaxDiameter` | 50 / 180 cm |
| Water levels visible in a barrel (1 to Max Amount) | `BP_ResourcePile` → Pile\|Look → `WaterBandCount` | 5 |
| Art per resource type / water surface | `BP_ResourcePile` → Pile\|Look → `PileMeshes` / `WaterSurfaceMesh` | see BP |

## Ears, horns, wings and the compact cat (MS2, wings and ears updated MS3)
| What | Where in the Editor | Now |
|---|---|---|
| Ear / horn sets per body family (no pick = old baked head; Bare = clean head) | `DA_NomadBipedLookup` → Head Sets; `DA_NomadMorphs` → Profiles | Cat, Dog, Rabbit sets; horns Crescent, LeafCrescent |
| Wings chance (a trait "Fan" in the one extra Wings slot; review the frequency) | `DA_NomadGeneticsProof` → Wings → Extra Chance Tiers | 20 % (the dummy `DA_NomadGenetics` has 20 % too) |
| Wing mesh and where it sits on the back, per wings trait | `DA_NomadBipedLookup` → Wings → `WingSets` (`PairMesh`, `FoldSpreadAnimation`, `ChestMounts`) | see asset |
| Ear / horn shapes per family | Gen Tool → Default parts; builder script `Saved/MS3Ears/build.py` | see asset |
| Compact cat walk clip (in place, with entry and exit poses) | `MS2/Quadruped/A_Q_Walk` | 2.4 s (asset) |

## Camera (MS3)
On the camera pawn (`NomadsCameraPawn`; open `BP_NomadsRTSController`'s pawn class defaults) → Camera. Cheat slider "Camera speed" changes `SpeedScale` live.
| What | Where in the Editor | Now |
|---|---|---|
| Lens (narrower = camera stands further back) | Camera → `FieldOfView` | 60 deg |
| Speed of everything (pan, zoom step, turn, tilt, height, glide) | Camera → `SpeedScale` | 0.7 |
| Cheat slider: lowest / highest / step | `WBP_NomadsHud` → HUD\|Cheats → `CameraSpeedRange` | 0.25 / 1.5 / 0.05 |
| How softly the view follows (0 = instant) | Camera → `FollowSpeed` | 10 |
| Pan speed | Camera → `PanSpeed` | 2500 cm/s |
| Zoom: start / closest / furthest (as seen through a 90 deg lens) | Camera → `DefaultArmLength` / `MinArmLength` / `MaxArmLength` | 2500 / 800 / 3600 cm |
| Distance per mouse-wheel notch / zoom smoothing | Camera → `ZoomStep` / `ZoomInterpSpeed` | 300 cm / 10 |
| Tilt: start / steepest / flattest | Camera → `Pitch` / Camera\|Rotate → `MinPitch` / `MaxPitch` | -55 / -85 / -22 deg |
| Height change speed / lowest / highest | Camera\|Height → `ElevateSpeed` / `MinHeightOffset` / `MaxHeightOffset` | 1500 cm/s / -400 / 2000 cm |
| View stays on the map (no horizon, no void) | Camera\|Edge → `bKeepViewOnMap` | on |
| Gym only: how far inside the NavMesh the view stays / ground height at the edge | Camera\|Edge → `NavBoundsMargin` / `EdgeGroundZ` | 200 / 0 cm |

## Journey screens and world map (MS3)
| What | Where in the Editor | Now |
|---|---|---|
| Game over screen appears after the last death | `NomadsJourneyWidget` → Journey → `GameOverDelaySeconds` | 3 s |
| Black screen waits this long for the new map, then logs a warning | `NomadsJourneyWidget` → Journey → `BlackScreenWarnSeconds` | 30 s |
| Game pauses while the Esc menu is open | `NomadsJourneyWidget` → Journey → `bPauseWhileEscapeMenu` | on |
| Screen panel colour / title colour / title size / text size | `NomadsJourneyWidget` → Look → `PanelColor` / `TitleColor` / `TitleSize` / `TextSize` | black alpha 0.85 / 255,210,90 / 48 / 18 |
| World map: size of one cell / how long a "can't travel" note stays | `UNomadsWorldMapWidget` → World Map → `CellSize` / `NoteSeconds` | 110 px / 4 s |
| Cheat action buttons: how long the "not possible now" note stays | `WBP_NomadsHud` → HUD\|Cheats → `ActionNoteSeconds` | 2.5 s |
| Menu screen class | Game mode of `Lvl_Menu` (`NomadsMenuGameMode`) → Menu → `MenuWidgetClass` | set in the level's game mode (asset) |

## World, maps and travel (MS3)
All on `/Game/Nomads/Data/DA_NomadsWorld`. Any change to Amounts changes every map. The level's game mode (`Lvl_World`) holds the asset link and the seed.
| What | Where in the Editor | Now |
|---|---|---|
| Which world a journey uses (0 = a new random world each journey; `?Seed=5` in the level address wins) | Game mode of `Lvl_World` → Journey → `FixedWorldSeed` | 0 |
| World size (maps north, maps east) / start map | `DA_NomadsWorld` → Journey → `WorldSize` / `StartMap` | 3 x 3 / (1, 1) |
| What a nomad packs before leaving | Journey → `PackMode` | AsMuchAsPossible (other: SupplyOnly) |
| Room between two nomads at the edge | Journey → `LeaveSpacing` | 150 cm |
| Counts as "at the edge" within | Journey → `LeaveReach` | 200 cm |
| Walking to its spot this long without getting closer: put there | Journey → `StuckSeconds` | 60 s |
| Black screen time before the old map goes | Journey → `BlackoutSeconds` | 0.5 s |
| NavMesh not ready after this: go on anyway, log an error | Journey → `NavTimeoutSeconds` | 20 s |
| Hills / ponds / places with effects (Min, Max per map) | Amounts → `Hills` / `Ponds` / `StatusAreas` | 1-2 / 2-3 / 1-2 (at most 4) |
| Groves / trees per grove | Amounts → `Groves` / `TreesPerGrove` | 2-3 / 4-6 |
| Plant patches / plants per patch | Amounts → `PlantPatches` / `PlantsPerPatch` | 3-4 / 3-4 |
| Rocks / spots for reeds | Amounts → `Rocks` / `ReedSpots` | 3-5 / 2-4 |
| Which Blueprints fill a map (small to large) | Things → `TreeClasses`, `PlantClasses`, `RockClasses`, `WaterClass`, `ReedsClass`, `CampfireClass`, `StockpileClass`, `StatusAreaClass` | set in the asset (empty slot = left out) |
| Ground / cliff meshes | Ground → `CubeMesh`, `RampMesh`, `RampMeshUpYaw` | cube, ramp, -90 deg |
| Ground / cliff materials | Ground → `GroundMaterial` / `CliffMaterial` | `M_MS3_Ground` / `M_MS3_Cliff` (asset) |
| How far from water the damp shore reaches | Ground → `ShoreWidth` | 400 cm |

## Ground look: pattern amounts (MS3)
Materials in `/Game/Nomads/Environment/MS3/Materials/`. Values are from the build script `Saved/MS3Terrain/t26.py` (asset, not read from the asset itself).
| What | Where in the Editor | Now |
|---|---|---|
| Patchiness of grass / dirt / forest ground | `M_MS3_Ground` → `GrassVarAmount` / `DirtVarAmount` / `ForestVarAmount` | 0.6 / 0.6 / 0.4 |
| Size of those patches | `M_MS3_Ground` → `GrassVarScale` / `DirtVarScale` / `ForestVarScale` | 900 / 700 / 900 cm |
| Forest litter patches (amount) | `M_MS3_Ground` → `PatchAmount` | 0.7 |
| Damp shore darkening | `M_MS3_Ground` → `WetAmount` | 1.0 |
| Cliff bands (amount / width / wobble) | `M_MS3_Cliff` → `BandAmount` / `BandScale` / `BandWobble` | 0.5 / 120 cm / 0.35 |
| Tree crown colour gradient / backlight | `M_MS3_Canopy` → `GradAmount` / `BacklightAmount` | see asset |

## While the tribe is away, and remains (MS3)
All on `DA_NomadsWorld`. Shares are of the full amount, per game day away (1 = all of it). Only whole units change; the rest is kept for the next absence.
| What | Where in the Editor | Now |
|---|---|---|
| Plants, reeds and ponds grow back | Away → `PlantsGrowPerDay` | 1.0 (100 %) |
| Trees grow back (also used-up ones) | Away → `TreesGrowPerDay` | 0.1 (10 %) |
| Stored plants spoil (water, wood and rock keep; rocks never grow back) | Away → `PlantsSpoilPerDay` | 0.1 (10 %) |
| A body becomes a skeleton after | Remains → `DaysToSkeleton` | 2 days |
| A skeleton becomes dust after | Remains → `DaysToDust` | 6 days |
| Skeleton / dust meshes | Remains → `SkeletonMesh` / `DustMesh` | `SM_Skeleton` / `SM_Dust` (asset) |

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- Re-importing over SM_Rock_Medium wipes the hand-set collision (sphere radius 50 cm, centred); redo it. Mesh corners outside the sphere let clicks pass through; add a convex hull if that matters.
- Original Res_Rock_2 for revert: mesh /Engine/BasicShapes/Sphere, slot 0 /Game/Gym/Materials/MI_Gym_Rock, Color By Type off. Res_Rock_4 stays as the untouched sphere baseline (yaw 120 vs 40).
