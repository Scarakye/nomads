# Biped proof of concept: feature note

Built and verified. This note is the source of truth for the biped: decisions, status and what is left for later.

## Decisions (user, 2026-12-21)
- Art (skeleton, 21 pieces, walk cycle) is made in a separate session; the user sends it when the Producer asks.
- Code sessions start now on everything that needs no art; they report back when art is the next blocker.
- The Producer/biped-code session holds the Editor slot for biped work. The user still closes the Editor before full rebuilds.
- All earlier feature sessions are finished and committed (up to `cfb3a52`).

## Status
| Step | State |
|---|---|
| 0. Art handoff | Done: [FBX package](biped-art-handoff.md), all 21 meshes, walk and stand imported |
| 1. Join proof (checkpoint 1) | Done: the user said "join OK" (2026-12-21) |
| 2. Generator + tool preview | Done |
| 3. Map units + walk driver | Done: nomads are bipeds on the map |
| Since | Coat morphs ([morph-pilot](morph-pilot.md)); gather and collapse animations (MS1, [art-ms1-animation](art-ms1-animation.md)) |

Sections below are the build record of 2026-12-21; "Where to tune" is current.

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
4. `nomads_v1Editor/Private/NomadGenToolWidget.*`: preview = rig (cylinder removed) fed by `OnGenesChanged`; missing meshes shown in the message line; tool loads the proof config + lookup (soft paths as `EditAnywhere` props). Randomise All kept.
5. `RTS/NomadsGameMode.*`: probably no change (spawner uses `TestUnitClass`).
6. Editor, after rebuild: create the 2 assets, point `BP_NomadsUnit` (Genetics Config + Appearance lookup) at them, torso row = existing character mesh as wiring placeholder.

**Calls made (tie-break: simpler)**
- Walk driver switches to the standing frame below the speed threshold (no cross-fade). Playback rate = speed / authored speed.
- Rig settings live on the lookup asset so the tool and the map always agree. No gameplay collision on visual parts.
- Unverifiable without art: walk driver, Leader Pose against the real skeleton, checkpoint 1.

## What exists / what others can use (built)
| File | What |
|---|---|
| `Genetics/NomadGeneticsTypes.h` | `ENomadBodyPart::Torso` appended (Default group); range ends at Torso. |
| `Genetics/NomadGeneticsConfig.*` | `PopulateProofData()` (button in the asset): Cat/Dog/Rabbit, 7 parts x 1 guaranteed slot. Fill `DA_NomadGeneticsProof` with it. |
| `Appearance/NomadBipedLookup.*` | `UNomadBipedLookup` data asset (rows part+trait -> mesh, walk/standing anim, speeds, placement; button `PopulateProofRows`). `NomadBiped::Resolve(genes, lookup, choices, missing)` = THE translate function. `NomadBiped::GetParts()` = Torso, Head, L/R Arm, L/R Leg, Tail. |
| `Appearance/NomadBipedRig.*` | `FNomadBipedRig`: 7 skeletal mesh components, `Apply(genes, OutMissing, Morph = {})` (assembly + coat; Torso leads, others Leader Pose; unfilled parts set to null), `UpdateMotion(speed, RestAnim = null, GatherAnim = null)` (walk driver; a rest / collapse animation plays once and is held, a gather animation loops). Used by tool + unit. |
| `Appearance/NomadBipedAppearanceComponent.*` | On `ANomadsUnit` (`GetAppearance()`). Inactive until `Lookup` is set. Assembles on `OnGenesGenerated` and from genes already present; walk driver in Tick; logs missing meshes once per part/trait (`LogNomads`). `RefreshAppearance()` + `HasBipedBody()` are Blueprint-callable, as are the morph calls (`SetMorph`, `RandomiseMorph`, ...: `Notes/morph-pilot.md`). |
| `RTS/NomadsUnit.*` | New `Appearance` component, `GetAppearance()`, `SetPlaceholderBodyVisible(bool)` (hides cylinder + nose). |
| `nomads_v1Editor/Private/NomadGenToolWidget.cpp` | Preview = rig fed from `RefreshNomadPanels` (runs on `OnGenesChanged`). Loads proof config + lookup from fixed paths (`NomadBiped::ProofConfigPath` / `LookupPath` = `/Game/Nomads/Data/DA_NomadGeneticsProof`, `DA_NomadBipedLookup`). Missing meshes show in the message line. |
| `Tools/NomadGenSession.cpp` | `GetSlotViews` now lists Default parts then Extra parts (Torso under Default). |

## Editor steps (done 2026-12-21 unless marked)
1. DONE: created `DA_NomadGeneticsProof` + `DA_NomadBipedLookup` in `/Game/Nomads/Data`, press the two Populate buttons (or Python equivalents).
2. DONE (saved): `BP_NomadsUnit`: Genetics > Config = proof asset; Appearance > Lookup = lookup asset. (Revert Config to `DA_NomadGenetics` to get the old dummy population back.)
3. DONE: placeholder: torso rows = `SKM_Manny_Simple` (wiring only); other six parts report as missing by part + trait.
4. Python part DONE; rest waits for the user: Python session roll x N (7 genes, all Cat/Dog/Rabbit, left/right differ sometimes); open tool, Randomise All; PIE spawn, labels/selection/nav still work. Ask before PIE.

## Needs art (checkpoint 1) — delivered
Shared skeleton, 21 meshes, walk cycle + standing frame. See plan "Minimum art handoff".

## Where to tune
| What | Where | Value |
|---|---|---|
| Part + trait -> mesh | `DA_NomadBipedLookup` > Lookup > Rows | all 21 filled per Lookup.csv; no Manny |
| Walk / standing animation | `DA_NomadBipedLookup` > Rig | `A_Biped_Walk` (0.8 s, 32 frames, 140 cm/cycle) / `A_Biped_Stand` (1 frame) |
| Authored walk speed (playback = speed / this) | `DA_NomadBipedLookup` > Rig > Authored Walk Speed | Set to **175 cm/s** on import. Existing placeholder 400 cm/s is the unit speed, not the clip speed. |
| Standing below this speed | `DA_NomadBipedLookup` > Rig > Standing Speed Threshold | 10 cm/s |
| Mesh offset / yaw vs capsule | `DA_NomadBipedLookup` > Rig > Mesh Offset, Mesh Yaw | 0 / -90 deg |
| Which units get a biped | `BP_NomadsUnit` > Appearance > Lookup | `DA_NomadBipedLookup` |
| Which genes the units roll | `BP_NomadsUnit` > Genetics > Config | `DA_NomadGeneticsProof` (restored; the temporary `DA_NomadGeneticsCatTest` was deleted) |
| Proof gene rules | `DA_NomadGeneticsProof` (or tool tabs) | 7 parts x 1 guaranteed slot, Cat/Dog/Rabbit weight 1 |
| Species colour (Original look only; random morphs at map start paint over it, `Notes/morph-pilot.md`) | `/Game/Nomads/Biped/MI_Nomad_Cat / _Dog / _Rabbit` > `Tint` | Cat (0.85,0.42,0.12), Dog (0.32,0.22,0.14) dark grey-brown (was 0.45,0.28,0.14), Rabbit (0.55,0.65,0.85) |
| Preview orbit speed | Console var `Nomads.Preview.OrbitSpeed` (live) | 0.3 deg per pixel |
| Preview pan speed | `Nomads.Preview.PanSpeed` (live) | 0.002 x distance per pixel |
| Preview exposure | `Nomads.Preview.ExposureEV100` (live) | 1.0 fixed (higher = darker) |
| Preview key light / sky fill | `Nomads.Preview.KeyLight` / `Nomads.Preview.SkyLight` (read when the tab opens) | 3.14 / 1.0 |
| Preview camera limits | `FNomadPreviewClient` in `NomadGenToolWidget.cpp` (code) | distance 1-10 x half-height, pitch -80..60, pan within 1.5 x half-height |

## Fix round (2026-12-21, after playtest)
- **Materials:** vertex colours DO import (eyes, nose, stripes show). The art's base colour is white, so parts looked plain. `M_Nomad_VertexColor` now = VertexColor x `Tint`; one Material Instance per species, assigned to all 21 meshes. Checked by screenshot (orange Cat, brown Dog, pale blue Rabbit).
- **Preview lighting:** default FPreviewScene sky light had no cubemap (no ambient fill) + strong key light = harsh split. Now: Persona's soft sky cubemap + dimmer key light.
- **Preview flicker (cause NOT confirmed):** best guess is Lumen GI/reflections, AO, TAA and dynamic shadows shimmering on the tiny skinned scene. All switched off in the preview client's show flags. Needs the user's eyes; if it still flickers, next suspect is the realtime sky capture.
- **Preview sensitivity:** `FNomadPreviewClient` (in `NomadGenToolWidget.cpp`) scales mouse movement; camera speed lowered. Values are console variables, so tuning them needs no header change.
- **Build/verify (2026-12-21):** rebuilt OK (no errors), Editor reopened, tool tab spawned, log has no errors/warnings for the tool. A script screenshot only captures the level viewport, not the tool tab, so lighting/flicker/sensitivity are **unverified by me**: user's eyes needed. Flicker cause still unconfirmed.

### Fix round 2 (2026-12-21, Opus; user: "still blow-out, still flickering, camera flies off")
Round 1 was guesses and failed. This round only fixes causes with evidence in the engine source. Video: no ffmpeg/OpenCV on the PC, so I could not view it.
- **Blow-out: cause found.** Editor viewports default to auto-exposure (`FExposureSettings` bFixed=false; project also sets `ExtendDefaultLuminanceRange`). The preview frame is mostly empty/dark, so auto-exposure brightens until the model blows out. Proof: Epic's own asset viewer clamps auto-exposure with the comment "This will stop scene from becoming bright due to exposure" (`AssetViewerSettings.h`). Fix: fixed exposure (`ExposureSettings.bFixed`, EV100 1.0, the engine's default fixed value); key/sky back to engine-normal 3.14 / 1.0.
- **Flicker: likely cause found, not seen.** Our client never ticked its preview world. Every Epic preview client does (Static Mesh editor, Material editor, Persona, Blueprint SCS: `PreviewScene->GetWorld()->Tick(LEVELTICK_All, dt)`). An unticked world means skinned parts and eye adaptation never get a normal frame update. Fix: tick it. Auto-exposure itself (now off) is the other flicker candidate. Ruled out: re-assembly every frame (Apply only runs on gene/slot events and only swaps changed meshes); a second light (FPreviewScene has exactly one key + one sky). Round-1 TAA/bloom/motion-blur switches removed again (no evidence; TAA off adds edge shimmer). Lumen GI/reflections, AO, dynamic shadows stay off.
- **Camera: rewritten.** `FNomadPreviewClient` swallows mouse buttons/WASD so the stock free-fly camera never runs. Own orbit camera: left/right-drag orbit, middle-drag pan, wheel or W/S zoom, A/D and Q/E turn in 10 deg steps, F reset. Everything is clamped and re-applied every tick, so the model cannot be lost. **Reset camera** button + help line under the preview.
- **Dog colour:** done (asset only, saved). Screenshot `Saved/Screenshots/WindowsEditor/biped_dog_cat2.png`: dark grey-brown Dog next to orange Cat. A first try (0.20,0.16,0.13) read near-black/blue in sky light.
- **Shared rebuild (2026-12-21, with cheats-fixes-1): Succeeded**, 0 errors/warnings. Editor reopened, tool tab spawns, the new console vars exist (OrbitSpeed 0.3, ExposureEV100 1.0, KeyLight 3.14), log has no errors/ensures. Visuals (blow-out, flicker, camera, Reset button) are for the user's eyes: scripts can't capture the tool tab.

### 50-unit smoke test (2026-12-21, user OK, PIE in Lvl_Gym, script-measured)
Method: RebuildNavigation, PIE, 8 s baseline with the 12 start units, then the engine `summon BP_NomadsUnit_C` cheat one unit at a time up to 50, each moved to a random reachable point within 25 m; settled 3 s, measured 10 s. Frame numbers = editor frame count / wall time and PIE world delta, sampled from Python (includes editor + MCP overhead; not `stat unit`).
| | 12 units | 50 units |
|---|---|---|
| FPS (avg) | 95.8 | 60.2 |
| Frame ms avg / p50 / p95 / max | 10.4 / 10.1 / 11.2 / 14.0 | 16.6 / 16.1 / 18.9 / 29.1 |
| Units moving at a sample (wander pauses) | 0-8 | 10-19 |
- Roughly +6 ms for 38 extra units (~0.16 ms each). Still 60 FPS: no optimisation needed now (plan: defer until a measured problem).
- Spawn: ~10 ms per summoned unit (median 9.7, max 10.6; includes console-command overhead). One unit = no visible hitch; spawning dozens in ONE frame would stack (e.g. 38 at once ~ 0.35 s).
- All 50: biped body yes, AI-controlled yes, 7 visible parts each, 50 distinct bodies; parts Cat 128 / Dog 114 / Rabbit 108.
- NOT seen by eye: whether it looks smooth, clipping between units, animation quality at 50. Not split into game/render/GPU time.
- Gotchas: setting `NumTestUnits` on the game mode CDO from Python did NOT reach PIE (instance still 12); the CDO edit dirtied `BP_NomadsGameMode`, so I reloaded it from disk (clean, value 12). `summon` spawns everything on one spot, so most spawns in a batch fail: summon one, move it, repeat.
- **Stop snap/slide (not implemented):** `FNomadBipedRig::UpdateMotion` switches straight to the held standing frame the moment speed drops under the 10 cm/s threshold, while the unit is still decelerating and mid-stride, so the pose pops and feet slide. Suggested fix: a 0.15-0.25 s blend to the standing frame (small blend state in the rig, `NomadBipedRig.h` change, one rebuild). Cheap partial option: lower the threshold. User called it minor.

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

## ART NEEDED (checkpoint 1: swap only the left arm on a moving unit) — delivered; kept as the spec for new parts
1. ONE shared biped skeleton: identical bone names, hierarchy, joint positions, orientations, scale, rest pose for all pieces; tail root on the pelvis. Sized to the capsule (radius 30, height 180, feet at capsule bottom; forward direction known: set `Mesh Yaw` in the lookup, default -90).
2. 21 skeletal meshes on that skeleton: Cat, Dog, Rabbit x Head, Torso, Left Arm, Right Arm, Left Leg, Right Leg, Tail. All in the same full-body coordinate system (not re-centred). Each torso includes the pelvis and owns the neck/shoulder/hip/tail joins; limbs overlap slightly into the torso; skin weights copied from the template at the joins.
3. ONE looping walk-in-place animation (UAnimSequence) + its authored travel speed in cm/s (goes in `Authored Walk Speed`).
4. ONE standing pose animation (single frame) -> `Standing Animation`.
5. One plain shared material (temporary identification colours fine).
Then: fill `DA_NomadBipedLookup` rows (21), Walk/Standing animation, speed; I swap the left arm on a moving unit (checkpoint 1).

## Checkpoint 1 (2026-12-21)
**Import lessons (use for the other 13 parts):**
- This build imports FBX through *Interchange* by default, which gave the skeleton a ref pose at 1/100 scale (pelvis at 0.77 instead of 77) while mesh and animation stayed in cm. Fix: console `Interchange.FeatureFlags.Import.FBX 0` (legacy importer) BEFORE importing. Legacy result: Root > Pelvis > (Spine > Chest > Neck > Head, UpperArm/Forearm/Hand L+R), Tail, Thigh/Shin/Foot > ToeFlex L+R = 21 bones; pelvis z 77, head z 140, foot z 11, toe z 4. The setting resets on Editor restart: set it again in the same script.
- The legacy importer also makes a skeletal mesh + physics asset out of each animation FBX (it ignores "import mesh off"). Delete those, rename `<name>_Anim` to `<name>`. Stand needs the file's own sample rate (40 fps import rejects its 0.033 s length); Walk used 40.
- Skeleton asset: `/Game/Nomads/Biped/Cat/SK_Biped_Cat_Torso_Skeleton` (shared by all parts). Material: `/Game/Nomads/Biped/M_Nomad_VertexColor` (VertexColor RGB -> Base Color, roughness 0.8), slot 0, slot name kept. Folders: `/Game/Nomads/Biped/{Cat,Dog,Animations}`. All 8 meshes report vertex colours present.
**Checked by script (Lvl_Gym PIE, 12 units, all-Cat + Dog left arm test config):**
- Placement: facing correct with `Mesh Yaw -90`, offset 0 (toe direction (-0.83, 0.56) matched unit forward (-0.81, 0.58)); leg meshes span z 0 to 87 (feet at 0), head to 196 (ears, as handoff says).
- Every unit shows exactly 7 skeletal meshes: Cat Torso/Head/Arm_R/Leg_L/Leg_R/Tail + Dog Arm_L.
- Swap on a MOVING unit (speed 400): only the left arm changed (Cat -> Dog), six others identical, no extra components (7 before and after), playback rate 2.286 (= 400/175).
- **DEFECT found:** that swap restarted the walk (leader position 0.319 -> 0.0, rate 0), so all limbs lose phase. Cause: `FNomadBipedRig::Apply` reset the motion state on every apply. Fix written in `Appearance/NomadBipedRig.cpp` (only reset when the TORSO mesh changes). Live Coding failed ("see Live console"), so it needs a normal rebuild (Editor closed). NOT yet re-verified.
**Needs the user's eyes (I only saw one tiny, far screenshot):** front and side view of the shoulder mid-stride (closed, no gap); other limbs' phase; stopping into the standing pose; both toes bend on push-off; vertex colours (the far shot looked white, not confirmed either way); no limb poking through the torso.
**After the rebuild I will re-run:** swap on a moving unit (position must not jump), a stopped unit's feet height and standing pose (Stand anim, rate 0), no log errors.

### Re-verification after the rebuild (2026-12-21, script-driven, Lvl_Gym PIE)
- Rebuild: first attempt failed on a clash that was not from the biped code: two files (`AI/NomadsUnitStateTreeNodes.cpp` and `RTS/NomadsUnit.cpp`) each define an anonymous-namespace `BagSummary`; they only clashed once more files were compiled together (unity build). Smallest fix: renamed ours to `UnitBagSummary` in `NomadsUnit.cpp` (3 places, behaviour identical). Second build succeeded, no errors/warnings.
- **Phase fix verified:** all-Cat unit moving at 400 cm/s (rate 2.286 = 400/175); left arm swapped Cat -> Dog by re-rolling its genes; parts before/after differ ONLY in the left arm; walk position 0.014 before and 0.014 after (no restart), rate unchanged, still playing, advanced 0.593 s in 250 ms (expected 0.572).
- **Stopped unit:** play rate 0.0 and position 0.0 (the held Stand frame); Foot_L/Foot_R both 11.0 cm and ToeFlex_L/R both 4.0 cm above the capsule bottom (= the bind pose: soles at Z 0). Head 139.9.
- Log: no errors/warnings from the biped code. Seen at PIE start: `Unable to find RecastNavMesh instance` and at load `Recreating dtNavMesh ... mismatch in number of bytes ... maxTile`: the NavMesh saved in `Lvl_Gym` is stale for this build (explains the idle units earlier). `RebuildNavigation` in the Editor fixes it for the session; saving `Lvl_Gym` afterwards would keep it (not done: the user decides).
- Not touched: the saved `DA_NomadGeneticsCatTest` (left arm pool = Dog, as saved; my in-memory Cat/Dog toggles ended back on Dog). `Lvl_Gym` not saved.

### USER: what to look at (cannot be judged from numbers)
Open Lvl_Gym, press Play. All 12 units are Cat with a Dog LEFT arm (test config), walking on their own. Select a unit, order it to walk (right-click), and look from the front AND the side:
1. Left shoulder (Dog arm) mid-stride: closed, no gap or hole, nothing poking out of the other side of the torso.
2. Right arm (Cat) next to it: clearly different shape, and the two arms swing in opposite phase.
3. Legs/tail keep a steady walk (no restart or hop); feet do not float or sink; toes bend on push-off.
4. Stop the unit: it settles into the standing pose (not frozen mid-stride).
5. Colours: markings/eyes visible (vertex colours). My one far screenshot looked white: unconfirmed.
6. Facing: nose points where it walks.

## Steps 7-8 (2026-12-21, after "join OK")
- Imported the other 13 parts with the legacy importer. Gotcha: the first attempt created a separate Skeleton per part (the `skeleton` option did not take); deleted those 13 meshes + 14 skeletons and re-imported with the shared skeleton confirmed loaded first. Now: ONE skeleton (`SK_Biped_Cat_Torso_Skeleton`) for all 21 meshes, material on slot 0 of all, vertex colours present on all, all leg meshes z 0..87.
- `DA_NomadBipedLookup`: 21 of 21 rows filled and checked against names (row part+trait = mesh name), 0 Manny refs. `BP_NomadsUnit` back on `DA_NomadGeneticsProof`. `DA_NomadGeneticsCatTest` DELETED.
- **Scripted checks (Lvl_Gym PIE, 12 units):**
  - Startup: all 12 units' visible meshes equal their own genes (12/12), 12 distinct bodies, torso mix Dog 6 / Cat 5 / Rabbit 1.
  - 60 re-rolls across units: 0 mismatches, always exactly 7 visible meshes, component count constant (8 = 7 + the character's empty default mesh): nothing accumulates. 59 distinct bodies.
  - Final test set: 9 torso builds (each torso with all-Cat, all-Dog, all-Rabbit rest) + 1 asymmetric (Dog torso, Cat head, Dog L arm, Rabbit R arm, Rabbit L leg, Cat R leg, Dog tail): 10/10 show exactly the expected 7 meshes.
  - Rabbit legs on a Cat torso, walking at 400 cm/s: ToeFlex bone height above the capsule bottom 4.0 to 13.7 cm (never below its standing 4.0 = no sinking by the numbers), Foot 11.0 to 21.3.
  - No new log errors/warnings from the biped code; no "no mesh" lines (every mapped).
  - Tool: `EUW_NomadGenTool` tab opens, no log errors. I CANNOT read the preview from script: whether it matches the readouts is for the user's eye.
- Not run: the 50-unit smoke test (needs the user's OK first). Not seen by me: any look at the pieces together (collisions, gaps, toes, colours) beyond what the user checked on the left arm.
- Side change: `NomadsUnit.cpp` helper `BagSummary` renamed `UnitBagSummary` (unity-build clash with `AI/NomadsUnitStateTreeNodes.cpp`; Producer: shared-change line). `Lvl_Gym.umap` shows modified again in git: I did not save it (the nav rebuild/load dirtied it); the user decides whether to keep the rebuilt NavMesh.

### USER eye-check list (steps 7-8)
1. `EUW_NomadGenTool` > Randomise All several times: the picture must match the readouts (Head/Torso/L-R arm/L-R leg/Tail lines); each press replaces every piece, nothing left over; click a slot, pick a different trait: only that part changes.
2. Lvl_Gym play: units look complete immediately, differ from each other, no cylinder; select/labels/move/stop work.
3. Find a unit with Rabbit legs (esp. on a Cat or Dog torso): both toes bend on push-off, nothing sinks into the floor; look for limbs poking through the torso, gaps at the hips/shoulders, floating feet, sliding, backwards facing.
4. Reverse a unit's direction and stop it: turns smoothly, ends in the standing pose.
5. Tell me which combinations look wrong (torso + part), then I can narrow it down.

**Dog ear fix 2026-12-21:** re-imported `SK_Biped_Dog_Head` from the fixed FBX over the existing asset (legacy importer, same settings as other parts, shared Skeleton, no extra assets created). Before and after: 1 material slot `M_Nomad_VertexColor` = `MI_Nomad_Dog`, 0 sockets, Skeleton `SK_Biped_Cat_Torso_Skeleton`. `DA_NomadBipedLookup` still references the same path (unchanged, not saved).
Checked by asset thumbnail only (both ears solid and outward-facing); winding not measured by script (no Python mesh-data API). Needs a look in PIE/viewer from the side.

## Saved from older docs (sorted 2026-12-22)
Facts moved here when finished plans and proofs were deleted. Values are as of 2026-12-21/22.

- Adding a fourth compatible creature needs only 7 meshes plus new lookup rows; generator, preview and movement need no species-specific logic. Cat/Dog/Rabbit are proof data only; a trait affecting several parts changes the shared translate step (NomadBiped::Resolve).
- Outside the proof (deferred): extra rigs, different joint layouts, extra limbs, additive visuals, independent tails, flying, swimming, final shaders, mesh merging, custom optimisation tools. Moving shoulder joints or changing leg lengths needs a separate compatibility test.
