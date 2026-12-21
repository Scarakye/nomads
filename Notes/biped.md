# Biped proof of concept: feature note

Plan (source of truth): `Notes/biped-implementation-plan.md`. This note tracks decisions and status.

## Decisions (user, 2026-12-21)
- Art (skeleton, 21 pieces, walk cycle) is made in a separate session; the user sends it when the Producer asks.
- Code sessions start now on everything that needs no art; they report back when art is the next blocker.
- The Producer/biped-code session holds the Editor slot for biped work. The user still closes the Editor before full rebuilds.
- All earlier feature sessions are finished and committed (up to `cfb3a52`).

## Status
| Step | State |
|---|---|
| 0. Art handoff | Waiting: art session not started/delivered |
| 1. Join proof (checkpoint 1) | Blocked on art |
| 2. Generator + tool preview (code part) | Built OK (full rebuild, no errors). Assets made. Python-checked; preview NOT seen by a human eye |
| 3. Map units + walk driver (code part) | Built OK. `BP_NomadsUnit` points at proof data. PIE run 2026-12-21 (see test log). Walk driver unverifiable until the real walk cycle exists |

## Implementation plan (biped-code-1, 2026-12-21): APPROVED, code written
Scope: plan steps 2 + 3, everything that needs no art. ONE batch of header changes, ONE full rebuild.

**Data (2 new assets, made in the Editor after the rebuild)**
- `DA_NomadGeneticsProof` (`UNomadGeneticsConfig`, new button `PopulateProofData`): traits Cat/Dog/Rabbit (exclusive, weight 1);
  7 parts (Head, Torso, L/R Arm, L/R Leg, Tail) each 1 slot, 1 default (= guaranteed, Tail too), pool = the three. Other parts: no rules. `DA_NomadGenetics` untouched.
- `DA_NomadBipedLookup` (`UNomadBipedLookup`, new): rows `(BodyPart, TraitId) -> USkeletalMesh` (7 x 3, prefilled, meshes empty) +
  rig settings: walk anim, standing anim, authored walk speed, standing-speed threshold, mesh offset/yaw. The ONE editable place.

**Code**
1. `Genetics/NomadGeneticsTypes.h`: append `Torso` (after ExtraLimbs, values kept), range last = Torso, group = Default.
   `Tools/NomadGenSession.cpp` `GetSlotViews`: iterate by group so Torso sits under DEFAULT PARTS (else a second heading appears after EXTRA).
2. New `Appearance/` (module-root includes, no Build.cs change):
   - `NomadBipedLookup.*`: data asset + `NomadBiped::Resolve(genes, lookup) -> 7 meshes + list of missing "Part/Trait"` (the one translate function).
   - `NomadBipedRig.*`: plain class owning 7 `USkeletalMeshComponent`s. `Apply(...)`: Torso = leader, others Leader Pose; unfilled/unmapped slots set to null (no accumulation). Used by tool AND unit.
   - `NomadBipedAppearanceComponent.*`: on the unit. Listens to `OnGenesGenerated` AND reads existing genes at BeginPlay; builds rig on the capsule; walk driver in Tick.
3. `RTS/NomadsUnit.*`: add `Appearance` component + getter; hide BodyMesh/NoseMesh when an appearance is set up. Capsule, ring, labels, navigation untouched.
4. `Tools/NomadGenToolWidget.*`: preview = rig (cylinder removed) fed by `OnGenesChanged`; missing meshes shown in the message line; tool loads the proof config + lookup (soft paths as `EditAnywhere` props). Randomise All kept.
5. `RTS/NomadsGameMode.*`: probably no change (spawner uses `TestUnitClass`).
6. Editor, after rebuild: create the 2 assets, point `BP_NomadsUnit` (Genetics Config + Appearance lookup) at them, torso row = existing character mesh as wiring placeholder.

**Calls made (tie-break: simpler)**
- Walk driver switches to the standing frame below the speed threshold (no cross-fade). Playback rate = speed / authored speed.
- Rig settings live on the lookup asset so the tool and the map always agree. No gameplay collision on visual parts.
- Unverifiable without art: walk driver, Leader Pose against the real skeleton, checkpoint 1.

## What exists / what others can use (code written 2026-12-21, NOT compiled)
| File | What |
|---|---|
| `Genetics/NomadGeneticsTypes.h` | `ENomadBodyPart::Torso` appended (Default group); range ends at Torso. |
| `Genetics/NomadGeneticsConfig.*` | `PopulateProofData()` (button in the asset): Cat/Dog/Rabbit, 7 parts x 1 guaranteed slot. Fill `DA_NomadGeneticsProof` with it. |
| `Appearance/NomadBipedLookup.*` | `UNomadBipedLookup` data asset (rows part+trait -> mesh, walk/standing anim, speeds, placement; button `PopulateProofRows`). `NomadBiped::Resolve(genes, lookup, choices, missing)` = THE translate function. `NomadBiped::GetParts()` = Torso, Head, L/R Arm, L/R Leg, Tail. |
| `Appearance/NomadBipedRig.*` | `FNomadBipedRig`: 7 skeletal mesh components, `Apply(genes, OutMissing)` (assembly; Torso leads, others Leader Pose; unfilled parts set to null), `UpdateMotion(speed)` (walk driver). Used by tool + unit. |
| `Appearance/NomadBipedAppearanceComponent.*` | On `ANomadsUnit` (`GetAppearance()`). Inactive until `Lookup` is set. Assembles on `OnGenesGenerated` and from genes already present; walk driver in Tick; logs missing meshes once per part/trait (`LogNomads`). `RefreshAppearance()` + `HasBipedBody()` are Blueprint-callable. |
| `RTS/NomadsUnit.*` | New `Appearance` component, `GetAppearance()`, `SetPlaceholderBodyVisible(bool)` (hides cylinder + nose). |
| `Tools/NomadGenToolWidget.cpp` | Preview = rig fed from `RefreshNomadPanels` (runs on `OnGenesChanged`). Loads proof config + lookup from fixed paths (`NomadBiped::ProofConfigPath` / `LookupPath` = `/Game/Nomads/Data/DA_NomadGeneticsProof`, `DA_NomadBipedLookup`). Missing meshes show in the message line. |
| `Tools/NomadGenSession.cpp` | `GetSlotViews` now lists Default parts then Extra parts (Torso under Default). |

## Editor steps (done 2026-12-21 unless marked)
1. DONE: created `DA_NomadGeneticsProof` + `DA_NomadBipedLookup` in `/Game/Nomads/Data`, press the two Populate buttons (or Python equivalents).
2. DONE (saved): `BP_NomadsUnit`: Genetics > Config = proof asset; Appearance > Lookup = lookup asset. (Revert Config to `DA_NomadGenetics` to get the old dummy population back.)
3. DONE: placeholder: torso rows = `SKM_Manny_Simple` (wiring only); other six parts report as missing by part + trait.
4. Python part DONE; rest waits for the user: Python session roll x N (7 genes, all Cat/Dog/Rabbit, left/right differ sometimes); open tool, Randomise All; PIE spawn, labels/selection/nav still work. Ask before PIE.

## Needs art (checkpoint 1)
Shared skeleton, 21 meshes, walk cycle + standing frame. See plan "Minimum art handoff".

## Where to tune
| What | Where | Value |
|---|---|---|
| Part + trait -> mesh | `DA_NomadBipedLookup` > Lookup > Rows | empty until art |
| Walk / standing animation | `DA_NomadBipedLookup` > Rig | empty until art |
| Authored walk speed (playback = speed / this) | `DA_NomadBipedLookup` > Rig > Authored Walk Speed | 400 cm/s (matches unit MaxWalkSpeed) |
| Standing below this speed | `DA_NomadBipedLookup` > Rig > Standing Speed Threshold | 10 cm/s |
| Mesh offset / yaw vs capsule | `DA_NomadBipedLookup` > Rig > Mesh Offset, Mesh Yaw | 0 / -90 deg |
| Which units get a biped | `BP_NomadsUnit` > Appearance > Lookup | not set yet |
| Which genes the units roll | `BP_NomadsUnit` > Genetics > Config | `DA_NomadGenetics` (set to proof asset after rebuild) |
| Proof gene rules | `DA_NomadGeneticsProof` (or tool tabs) | 7 parts x 1 guaranteed slot, Cat/Dog/Rabbit weight 1 |

## Test log (2026-12-21)
- Full rebuild: first try failed (`IsActive` clashed with `UActorComponent::IsActive`; renamed `HasBipedBody`), second succeeded. No warnings.
- Python, `NomadGenSession` on `DA_NomadGeneticsProof`, 300 rolls: always 7 genes on 7 different parts, `validate_nomad` clean, Cat/Dog/Rabbit ~equal (683/686/731 of 2100), left/right arm differ in 197/300, legs 195/300 (independent; ~200 expected). `get_slot_views` order: Head, arms, legs, Torso, Tail (Torso under Default).
- Editor: tool tab opens, no biped-related log errors. Lookup torso rows = `SKM_Manny_Simple`; other 18 rows empty (reported by part + trait).
- Python gotcha: `Session.initialize(None)` loads `DA_NomadGenetics`, not the proof asset: pass the asset. Struct arrays: build new `NomadBipedMeshRow` objects (editing a copy in the list does nothing).
- NOT verified: how the preview/units look; PIE (no OK yet); animation.
**User check (by eye):** open `EUW_NomadGenTool` > Randomise All: a Manny body (torso only) should show, the message line should name the six missing parts/traits; Slots list shows Torso under DEFAULT PARTS. PIE (ask first): units show Manny, no cylinder, selection ring/labels still there; log warns once per missing part/trait.

## PIE test (2026-12-21, user OK; Python-driven, Lvl_Gym, 12 units)
Seen by script (not by eye): 12 units, each with 7 genes and `HasBipedBody` true; each shows ONE skeletal mesh (`SKM_Manny_Simple`, the torso); `BodyMesh`/`NoseMesh` hidden; selecting a unit shows `SelectionRing`; `StateLabel`/`CarryLabel` present ("Wandering"); a move order walked the unit 533 cm at 400 cm/s, yaw turned to 94 deg; no errors or warnings in the log except exactly 18 "Biped: no mesh in the lookup for <Part> / <Trait>" lines (6 parts x 3 traits, once each, as designed).
Gotcha: first PIE after loading Lvl_Gym from another level had NO NavMesh at the units (projection None, units idle / "no reachable spot"). After `RebuildNavigation` in the Editor world, PIE navigation worked. Probably a stale/unbuilt NavMesh in the level, not the biped code (it adds no collision and no nav effect), but I did not test a clean baseline. `Lvl_Gym.umap` was NOT saved by me.
NOT seen: the pictures. Walk cycle (needs art).

## ART NEEDED (checkpoint 1: swap only the left arm on a moving unit)
1. ONE shared biped skeleton: identical bone names, hierarchy, joint positions, orientations, scale, rest pose for all pieces; tail root on the pelvis. Sized to the capsule (radius 30, height 180, feet at capsule bottom; forward direction known: set `Mesh Yaw` in the lookup, default -90).
2. 21 skeletal meshes on that skeleton: Cat, Dog, Rabbit x Head, Torso, Left Arm, Right Arm, Left Leg, Right Leg, Tail. All in the same full-body coordinate system (not re-centred). Each torso includes the pelvis and owns the neck/shoulder/hip/tail joins; limbs overlap slightly into the torso; skin weights copied from the template at the joins.
3. ONE looping walk-in-place animation (UAnimSequence) + its authored travel speed in cm/s (goes in `Authored Walk Speed`).
4. ONE standing pose animation (single frame) -> `Standing Animation`.
5. One plain shared material (temporary identification colours fine).
Then: fill `DA_NomadBipedLookup` rows (21), Walk/Standing animation, speed; I swap the left arm on a moving unit (checkpoint 1).
