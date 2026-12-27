# Modular biped · built

The designer approved the moving shoulder join. Cat, Dog and Rabbit now mix on one 21-bone skeleton. The [art handoff](biped-art-handoff.md) covers the source files. See [coats](morph-pilot.md), [animation](art-ms1-animation.md) and [ears, horns and wings](art-extra-bones-plan.md) for the related art and checks.

## What assembles a nomad

- `BP_NomadsUnit` and `EUW_NomadGenTool` use `/Game/Nomads/Data/DA_NomadGeneticsProof` and `DA_NomadBipedLookup`. The tool uses `NomadBiped::ProofConfigPath` and `LookupPath`. The main `DA_NomadGenetics` stays separate.
- `NomadBiped::GetParts()` returns Torso, Head, left and right arms, left and right legs, Tail. `NomadBiped::Resolve` takes the lowest filled gene slot per part and finds its mesh by part and trait. Each proof part has one guaranteed slot. The lookup has 21 base rows.
- T19 adds `HeadAccessoryId` on the primary Head gene. The eighth visual role, `HeadAccessory`, draws one combined set on a clean head. Bare leaves the clean head alone. An empty ID, Legacy or a missing fit shows the intact head with its original ears. A failed fit reports the problem and keeps the request. The generator rolls seven body parts plus an optional Wings gene.
- `FNomadBipedRig::Apply` chooses original or painted meshes and sets the coat and outline. Torso leads the pose. Six body followers and one optional accessory follower copy it. Reapplying rebuilds bone maps and clears empty meshes, visibility, material overrides and outline state. A limb or head swap keeps the stride. A torso replacement during walking restores the clip position and rate.
- `UNomadBipedAppearanceComponent` assembles existing genes and listens for `OnGenesGenerated`. Assign its lookup to enable the body. `GetAppearance()`, `RefreshAppearance()`, `HasBipedBody()`, `SetMorph` and `RandomiseMorph` expose the runtime path. Missing meshes are logged once per part and trait. The Gen Tool refreshes on gene changes and shows missing choices in its message line.
- Wings (MS3 T16): `DA_NomadBipedLookup` → `WingSets[Fan]` holds the pair mesh, its folded pose and one Chest mount per torso. A rig built with a lookup that has wing sets (or an enabled study) gets one extra wing component; `ApplyWings` shows it for a Wings gene, with outline and in portraits. Swapping the lookup on a live rig isn't supported. The shared lookup has the MS2 study (`DogFan`) disabled. The [Gym displays](art-quadruped-anatomy-plan.md) have no unit logic.

## Playback

`ANomadsUnit` supplies the clips. The appearance component passes horizontal speed, pose, loop flag and walk override to `FNomadBipedRig::UpdateMotion`. Movement supplies all travel. The rig plays in place.

| Condition | Playback |
| --- | --- |
| Above 10 cm/s with a walk available | Loop at ground speed divided by 175. At 400 cm/s that is 2.29×. Loaded takes priority at half capacity by default, then tired, then normal. Switching walks preserves the fraction of the stride. |
| At or below 10 cm/s with a pose | Start at frame zero and rate 1. Loop only when requested. A one-shot holds its last frame while selected. |
| Otherwise | Hold `A_Biped_Stand` at frame zero and rate zero. Without a stand clip the reference pose shows. |

`GetPoseAnimation` takes the first match in this order.

1. Death holds the final frame. Without a death clip it uses the collapse clip once. Collapse loops distress, with a held sit as fallback.
2. An active action plays once. Getting up from rest or rescue and giving hold the feet. Drop-off and take can yield to movement. Sitting to rest holds its final frame.
3. Helping, calling for help, gathering in place, consuming and bored idle loop. Bored requires Idle and no hold-still order.

The torso runs `UNomadBipedAnimInstance`. On a state, clip or pose-loop change, its proxy fades from the last evaluated pose into the new one over `PoseBlendSeconds` (0.2 s by default). It skips the fade without a matching bone count. Repeated ticks of the same choice leave playback running. Use `SetAnimation` and `Play` on the leader. `PlayAnimation` or `SetAnimationMode` there would replace the custom player and lose the fade.

## Where to tune
| What | Where | Value |
|---|---|---|
| Part + trait -> mesh | `DA_NomadBipedLookup` > Lookup > Rows | 21 base meshes |
| Walk / standing animation | `DA_NomadBipedLookup` > Rig | `A_Biped_Walk` (0.8 s, 32 frames, 140 cm/cycle) / `A_Biped_Stand` (1 frame) |
| Authored walk speed (playback = speed / this) | `DA_NomadBipedLookup` > Rig > Authored Walk Speed | **175 cm/s** (140 cm in 0.8 s) |
| Standing or posing at or below | `DA_NomadBipedLookup` > Rig > Standing Speed Threshold | 10 cm/s |
| Mesh offset / yaw vs capsule | `DA_NomadBipedLookup` > Rig > Mesh Offset, Mesh Yaw | 0 / -90 deg |
| Which units get a biped | `BP_NomadsUnit` > Appearance > Lookup | `DA_NomadBipedLookup` |
| Which genes the units roll | `BP_NomadsUnit` > Genetics > Config | `DA_NomadGeneticsProof` |
| Proof gene rules | `DA_NomadGeneticsProof` (or tool tabs) | 7 parts x 1 guaranteed slot, Cat/Dog/Rabbit weight 1; Wings 1 optional slot, Fan 20 % |
| Species colour (Original look only, overridden by [morphs](morph-pilot.md)) | `/Game/Nomads/Biped/MI_Nomad_Cat / _Dog / _Rabbit` > `Tint` | Cat (0.85,0.42,0.12), Dog (0.32,0.22,0.14) dark grey-brown, Rabbit (0.55,0.65,0.85) |
| Preview orbit speed | Console var `Nomads.Preview.OrbitSpeed` (live) | 0.3 deg per pixel |
| Preview pan speed | `Nomads.Preview.PanSpeed` (live) | 0.002 x distance per pixel |
| Preview exposure | `Nomads.Preview.ExposureEV100` (live) | 1.0 fixed (higher = darker) |
| Preview key light / sky fill | `Nomads.Preview.KeyLight` / `Nomads.Preview.SkyLight` (read when the tab opens) | 3.14 / 1.0 |
| Preview camera limits | `FNomadPreviewClient` in `NomadGenToolWidget.cpp` (code) | distance 1-10 x half-height, pitch -80..60, pan within 1.5 x half-height |
| Head sets | `DA_NomadBipedLookup` > Head Sets | Three host rows, with clean head, native ears and the family's versions of Crescent and LeafCrescent |
| Wings | `DA_NomadBipedLookup` > WingSets | `Fan` |
| Fade | Unit appearance > Pose Blend Seconds | 0.2 s |
| Walk variant | Unit > Loaded Walk Fullness | 0.5 of capacity, with at least one item |

## Preview and authoring

`FNomadPreviewClient` ticks its preview world and fixes exposure so dark surroundings do not wash out the nomad. Drag left or right to orbit, middle to pan. Wheel or W/S zooms, A/D and Q/E turn in 10° steps. F or Reset camera restores framing. For scripted previews initialise the session with the proof configuration.

- Use `/Game/Nomads/Biped/Cat/SK_Biped_Cat_Torso_Skeleton`. Preserve full-body coordinates, bind, orientation, scale and bone names on every part. The torso owns pelvis, neck, shoulder, hip and tail joins. Overlap the seams slightly and match skin weights. Tail starts under Pelvis. The capsule radius is 30 cm and half-height 90 cm.
- Set `Interchange.FeatureFlags.Import.FBX 0` in the importing Editor process before FBX import. The tested Interchange path shrank the bind by 100×. Verify the loaded skeleton and positions in cm after import. Pelvis Z should be 77, Head 140, Foot 11, ToeFlex 4 and soles 0. Inspect any extra mesh or physics assets produced by the legacy animation importer. Use the stand file's sample rate and 40 fps for Walk.
- Preserve normals, tangents, vertex colours and slot 0 `M_Nomad_VertexColor` with the species material instance. Preserve UV0 and UV1 outline data, plus UV2 coat masks and UV3 locks on painted meshes. Check the original and painted versions through a moving swap.
- A new compatible species needs its own seven meshes, traits and lookup rows. Optional head fits and paint need matching profiles. A different bind, joint layout or stride needs separate validation. The Compact Cat has its own rig.

[QA](qa.md) covers the shared playback and head-set checks. The moving left-arm swap kept the other limbs in phase. The older 50-unit smoke test predates the extra follower and current animation set, so it gives no current performance budget.
