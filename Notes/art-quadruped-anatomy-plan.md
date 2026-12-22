# Quadruped anatomy for nomads

## Approved implementation brief · 22 December 2026

Build the first reversible Gym proof with A · Compact alongside the current Cat. Use one fitted rig, one standing pose and one walking cycle. Compare silhouette, paw contact and overlap at the standard 55 degree / 2500 cm gameplay view, then at closer and rotated views. Capture a matched control and report clipping, sliding or readability issues.

Stop after the single-visitor proof. The B study remains a reference. Part-library rollout and inheritance are future work. The approved selection supersedes earlier A/B decision prompts below.

**Art proposal · 21–22 December 2026 · Offline only.** Try **A · Compact** as one temporary Gym visitor alongside the existing Cat. It retains a large face and a shorter body than B. Use the taller **B · High chest** if seeing a third paw throughout the reference view is worth the extra length. Ask for a visual decision before producing a part library. Neither shape, inheritance policy nor numerical trial is approved.

[Quick local review](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Review.html>) · [Self-contained gallery and walk](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Gallery.html>) · [Editable study](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Quadruped.blend>) · [Measured samples](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Measurements.json>) · [Design comparison](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Plates/Lineup.png>)

Open the gallery in a local browser. The self-contained copy embeds all 137 images (62 MiB). The quick review uses relative paths to the same files. All embedded image bytes and local links were checked. The controls were exercised in smaller chapter previews because the inline viewer caps a page at 25 MiB.

## What the pictures establish

- Blender 5.3.1. A local copy of the [coat study](art-morph-implementation.md) supplies the actual Cat biped, intact Cat head, Lagoon / Star material, light, clearing and resource meshes. New faceted torso, four leg meshes and tail use matched swatches. The markings on the new pieces are blocked in by face. The head has its original ears. No optional assets or working attachment sockets. No existing file was changed.
- Scene 01 is the lineup. Scene 02 is the clearing. Frame 0 holds the stance. Play 1–32 at 40 fps. Frame 33 repeats 1. The quadrupeds use baked mesh poses driven by joint calculations, plus keyed head, trunk and tail transforms. The biped keeps its own standing rig as control. The study contains **no import-ready quadruped rig, skin, FBXs or clips**.
- The current biped [Gym capture](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Plates/GymControl.png>) is existing evidence from `Saved/NomadsLook/band_final/d2500.png`. The field plates are offline comparisons at 1920 × 1080, horizontal FOV 90°, camera pivot 100 cm, fixed pose 6, constant lighting. Approximate exterior ink at 3 / 2 / 1 px for near / standard / far. The maximum also uses 1 px. Check the live [outline band](art-outline-band-refinement.md) separately. The renderer, grass and population differ from Gym.
- The smaller walk views use the same pixel scale as a central crop of a 1080p picture, a 72 cm pivot and 262 cm between roots. The pair turns in place for stable framing. The full frames orbit the camera. Rotation, pan and zoom are sampled poses. Temporal shimmer, engine motion and player recognition still need live checks.

### Visibility measured on the saved meshes

16 samples per view, every other walk frame. Cast a ray through each pixel centre against the subject alone. A paw counts if at least 12 pixels hit its terminal pad first. Head span includes ears. This threshold is an approximate screen-space test chosen for this study. It cannot tell whether a player can name a paw, read eyes, distinguish overlapping colours or see through another nomad.

| View at 1080p | A head width | A pads | B pads | Interpretation |
| --- | --- | --- | --- | --- |
| 55° down, 2500 cm, front three-quarter | 21–22 px | 2–3 | 3 | Crown, dark tail band and alternating light steps carry the design. |
| Same, side | 21–22 px | 2–3 | 2–4 | Best view to check crossing and the belly gap. |
| Same, rear three-quarter | 21–22 px | 2–3 | 2–3 | Back of head stays distinct. The facial expression is hidden. |
| 20° down, 2500 cm | 21–22 px | 3–4 | 4 | Check floor contact here. |
| 85° down, 2500 cm | 21–22 px | 1–2 | 1–2 | Only 8/16 and 9/16 samples show two pads. Use the crown and tail for direction. |
| 55°, 1100 / 4600 / 6000 cm | 49–50 / 11 / 8–9 px | 2–3 / 2–3 / 0 | 3 / 2–3 / 0 | At maximum, no pad clears the threshold. Review travel direction and group separation. |

A measures about **189 × 76 × 143 cm** in stance, B about **213 × 74 × 161 cm**, length including tail × width × height. Across the walk A reaches 81 cm forward and 111 cm back, B reaches 96 and 120. At 60 cm centre spacing, two A bodies visibly merge. At 150 cm a tail meets the next face. At 200 cm light separates them in the pictured pose. These are [60](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Plates/Gap60.png>), [150](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Plates/Gap150.png>) and [200 cm](<F:/3D Modelling/Projects/Nomads/QuadrupedAnatomy/Plates/Gap200.png>) tests, not proposed navigation rules.

## First reversible proof for Claude Producer

1. **After review**, author a single fused Compact Cat on a fresh quadruped skeleton, a held stand and one in-place walk. Suggested isolated targets under `/Game/Nomads/Quadruped/Proof/` are `SK_Q_Compact_Cat`, its new Skeleton, `A_Q_Stand`, `A_Q_Walk` and one test-only appearance preset. Use source colours and existing exterior ink conventions. No new chance rules, accessories, body library, morph dependency or population change. Keep the biped lookup, skeleton, proof configuration and class defaults intact.
2. **Prove motion and space first.** With the lead’s Editor slot, run in an unsaved Gym session. Swap only the visuals of one temporary test nomad, hide the old body on that test actor and disable gameplay collision on the new mesh. Preserve the existing upright capsule (radius 30, half-height 90 cm), root at capsule bottom, zero mesh translation relative to that bottom, ring, selection, labels, paths and interactions. Confirm forward direction with a straight move before setting yaw. Blender is −Y forward, +Z up, centimetres. The biped’s −90° import correction is a comparison value. Verify scale using head pivot and sole heights before batching. Check the [biped importer history](biped.md) for the 1/100 bind problem.
3. **Test one flat pass at 100 cm/s** with a temporary speed override on that actor only. Compare stand, acceleration, a turn, stop, reverse and a second start against an unmodified biped. Check the feet against floor marks over three straight cycles. Try live movement speed separately. A playback rate of 4× at 400 cm/s is a warning to review a faster gait. Keep movement balance unchanged. Repeat at one approach to a resource, a wall and the Gym ramp. Add a second temporary copy for nose-to-tail and crossing tests. Check the torso against the crowd, the nose against walls and click accuracy around the muzzle. Do not silently inflate navigation radius or reach.
4. **Stop here for review.** Pass if facing follows travel, the pose settles, the planted feet hold on flat ground, head and direction survive 55° / 2500 cm, the two actors are selectable and no part blocks movement. Record overlaps at the closest legal stop. If frequent body or wall penetration obscures orders, test a shorter trunk or lower tail before considering shared spacing changes. A brief that requires all four paws readable overhead would fail this study.
5. **Rollback.** End the unsaved session, discard temporary actors and overrides and restore any test-only reference. Check an ordinary biped spawn and selection. No map save. Keep unreferenced proof assets isolated or remove only through the lead’s Editor workflow. Later family support should have an opt-in switch that restores the unchanged biped path and clears test visuals.

## From proof to interchangeable parts

**Family** determines the skeleton, joint positions, standing pose, movement clips and compatible assets. **Trait** is what the nomad inherited. A Cat trait can have a fitted visual for each family. A matching trait label alone says nothing about the fit.

| Existing biped concept | Quadruped proposal | Reuse boundary |
| --- | --- | --- |
| Torso | Load-bearing body with pelvis, spine, chest, shoulder, neck and tail joins | New leader and reference pose. Never rotate the biped torso onto its hands. |
| Head | Cat, later other head identities | Reuse design and compatible paint sources. Refit the neck opening, bind and check jaw clearance. No stock biped follower. |
| Left / Right Arm | Left / Right Foreleg | Present family labels over the two existing logical side positions. Dedicated load-bearing meshes, pads and joints. No biped arm geometry, hand function or gameplay change. |
| Left / Right Leg | Left / Right Hindleg | New thigh, shin, raised hock and paw. Keep side-specific identity. Never import biped toe heights as contact values. |
| Tail | Tail under pelvis | New root angle, overlap and clearance. Retain the tail on this test design. Later absence is allowed when the rules permit. |
| Materials, genes, movement | Existing palette roles, trait IDs, actor movement and selection | Share meanings and controls. Family-specific mesh profiles, masks, local offsets, portrait focus and cadence. |

- Keep the proven [biped path](biped-implementation-plan.md) intact. Add one versioned family descriptor only after motion approval. It selects rig and bind revision, mandatory roles, allowed proportion profile, part lookup, clips, calibrated speed, placement, contact points, mounts and camera bounds. Resolve by family + rig/bind + role + side + trait + supported proportion. Keep the current enum values and seeds. Do not rewrite saved alleles when the visible label changes.
- First modular test uses one matched seven-piece A set and a second fitted **left foreleg**. Torso leads six followers using the identical full family hierarchy. Keep unused bones on the leader. Match rest transforms, units, seam loops, weights and bone orientation. Maintain small overlaps at neck, shoulders, hips and tail through a full stride. Check a moving left swap without phase reset, other-side change or component growth. B moves the joint centres. Give it a separate matched bind and clips if commissioned.
- Stage a complete valid body before switching family, preferably at stand. Reject a failed switch and keep the last valid body with an explicit reason. On a fresh invalid family preset, offer a recorded same-family complete default only if configured. Otherwise show the existing missing-appearance indicator and report the missing role. Empty optional slots clear immediately. Preserve biped missing-slot behavior. No invisible mixed rig and no fallback to a loose biped limb.

### Rig and contacts to author

- Root stays at ground origin. Pelvis → Spine → Chest → Neck → Head, plus Tail under Pelvis. From Chest on each side use shoulder blade → upper foreleg → forearm → carpus (wrist) → fore paw → toe. From Pelvis use thigh → shin → hock → hind paw → toe. A backward-pointing elbow and forward-pointing knee make the bends easy to distinguish. Place named sole markers in the pad plane. The adjustable shoulder and toe roll are authoring controls. Bake the required movement onto the leader.
- **A rest guides in cm** use Blender body space, X across, positive X on the nomad’s left. Shoulder (±20, −34, 65), hip (±21, 33, 65), head pivot (0, −53, 88), tail base (0, 48, 69). Fore and hind contact guides (±23, −37, 0) and (±24, 38, 0). Use the whole foot patch when aligning a slope. The paw centroid differs from its contact guide.
- Trial lateral walk in left hind → left fore → right hind → right fore order. Land at 1 / 9 / 17 / 25 with a closing 33. Plant for 20 of 32 intervals, swing for 12. Maximum lift 13 cm, body bob ±1.6 cm, sway ±1.7 cm. Travel 80 cm in 0.8 s at 40 samples/s gives **100 cm/s**. During contact move a pad backwards 2.5 cm per interval in body space. The actor supplies forward travel once. Drive in-place phase from actual horizontal travel divided by 80 cm. Equivalent playback rate is speed divided by 100. Start with the current 10 cm/s stand threshold and trial a 0.15–0.25 s settle if the biped snap recurs. Avoid cycling at zero speed while turning.
- The initial A elbow and knee crossed, and two passing paws touched. During the tight pass the corrected pose slides shoulder and hip guides apart by up to 5 cm each and offsets the flying paws along their paths by up to 6 cm, leaving the planted foot fixed. The saved file reopened with packed textures and no linked libraries. Both loops closed exactly at sample 33. Maximum sampled pad-height error and planted-point displacement after subtracting straight travel were below 0.001 cm. No same-side fore/hind surface crossings in 128 quarter-frame samples per design. These tests exclude self-folds, other actors, slopes, compression, turns and runtime skinning.
- Start with the authored clip on flat ground. If terrain shows floating, sample each sole, blend support height and pitch across all planted paws, then solve each chain from its planted target with a bend guide, reach limit and no automatic stretch. Free swing feet, soften release at stops and lift the foot on a pivot before it drags. Reject impossible reaches. Test the ramp crest and base in both directions before investing in a runtime ground solver.

### Shared attachment interface

Use the [extra-bone plan](art-extra-bones-plan.md) as owner of optional sets, clean hosts, wing rigs and bilateral length choices. The quadruped study supplies **reference landmarks only**. The pilot uses Legacy ears, no wings and Standard lengths.

| Key | Family host and validation |
| --- | --- |
| HeadAccessory · Ear.L/R and Horn.L/R | Head-local outer temples and inner crown. Store four independent fit points. Keep Legacy baked ears. Bare requires a clean head. A replacement is one vetted paired or combined set. Check lowered head, turn and shoulder clearance. |
| Wings · Wing.L/R | Upper thorax behind the moving shoulder blades. Use the back surface for up. Clear the foreleg arc, neck and tail. No wing bones on a follower that the leader cannot drive. |
| ForeLength / HindLength | Separate paired modifiers. Prevalidate the whole four-contact stance, chain endpoints, bend guide and clip. Fall back to Standard together for an incompatible stance. An extra bend needs a separately supported chain. |

Each fit maps family, rig/bind, host role and trait, geometry revision, side and logical key to local parent bone or mesh socket, translation, orientation, positive scale, allowed IDs and clearance range. Left/right always belong to the nomad. Validate painted copies too. If a side, host or revision is missing, clear the whole affected set, restore the intact head for a failed replacement and retain unrelated compatible choices. Preserve requested IDs for recovery and surface one reason. Never mount at world origin.

## Generation, inheritance and UI after the first proof

1. **Explicit pilot only.** Choose the family manually on a test preset. Old records with no family stay Biped and retain seeded results. Later record family ID and revision, inherited trait IDs, requested proportions, sets, palette and marking. Save the chosen outcome once when persistence exists. Never draw again on load, portrait refresh or swap.
2. **Proposed inheritance.** Same-family parents pass that family. For mixed parents, first trial one intact parental family with an even draw, then choose each role from the parental traits that have a fitted row for that family. Keep left/right traits independent within a validated stance. Example: a Biped Dog parent and a Compact Cat parent can yield Compact with a Dog head only after a fitted quadruped Dog head exists. With only Cat eligible use Cat. If neither fits, use an explicit family default with a reason or reject the candidate. Preserve the parent inputs. Never combine half a skeleton from each parent.
3. **Later draws.** Choose whole paired modifier and accessory IDs, including none, then one palette and a marking. Use stable sorted IDs and separate versioned random streams for new draws. Do not consume existing biped body or morph draws. No dominance, mutation, frequency, flight, reach or stat change is implied.
4. **One result** serves Gen Tool, Gym and portrait. Resolve family, base roles, lengths and fitted sets, then appearance, then exterior ink. Extend [morph validation](morph-pilot.md) by family/atlas and revision. Keep original colours, UV0, UV1 OutlineOct, dedicated UV2 masks and validated UV3 locks where painted. Protect ink and glints. Clear seam margins. If the requested motif fails, try Plain across the body. If base data fails, restore Original throughout. Keep requested versus displayed IDs. The existing morph pilot still requires live verification.
5. **Gen Tool.** Add a manual family selector above the part list, label fore/hind sides clearly and filter unavailable rows with a reason. Show Stand / Walk, scrub and reset-to-fit. Fit the full body envelope on explicit family switch or camera reset. Preserve orbit, zoom, name, other genes and compatible phase on a part or palette edit. On generation refresh once after the full record resolves. [Reset to saved](art-morph-gen-tool-plan.md) restores rules and retains valid preview requests. Save configuration separately from the current preview.
6. **Portrait.** Resolve the active nomad’s actual family lookup and standing copy. Include family, rig, profile, part IDs, host/fit revisions, effective sets and morph revisions in its refresh key. Use [existing portrait](portrait.md) 45° left-facing view, −8° pitch, 30° lens, 200 cm and no ink as a starting point. For A target about 57 cm forward and 109 cm up in body space, B 74 forward and 127 up. Fit the head and upper chest with crown margin, excluding the tail. Compare at 256 and 96 px. Test selection A → biped → A, missing head placeholder and deselection. The fixed biped target at 150 cm misses A’s face in Blender.

## Where to tune

These are proposed test controls only. No Editor settings have been added.

| Control | Suggested home in a later proof | Start |
| --- | --- | --- |
| Family and proportions | Test preset only | Quadruped / Compact / Standard |
| Gait and contact | Quadruped clip profile | 80 cm per 0.8 s, contact 20/32, lift 13 cm |
| Standing transition | Test motion profile | 10 cm/s, test a 0.15–0.25 s settle |
| Visual placement | Family placement relative to capsule bottom | 0 cm, verify yaw on import |
| Portrait focus | Compact camera profile | 57 cm forward, 109 cm up |
| Spacing comparison | Temporary Gym actor transforms | 60 / 150 / 200 cm, no navigation edits |

## Later validation and decisions

- Verify the same fixed record on all three surfaces. Exercise a bad bind, missing row, absent tail, invalid mount, invalid mask, family round-trip, rerolls, old seeds, reload and recovery. Compare part count, stance, outline, name and colours after each. Keep the biped’s 21 rows and moving arm swap as regressions.
- Capture 800 / 1100 / 2500 / 4600 / 6000 cm at 20° / 55° / 85°, full rotation and pan, labels off then on, outline on/off, terrain edges, shade and clustered nomads. Check player picks, direction errors, held contact, sliding, turn clips, clipping through resources, marker offsets, selection ring and portrait.
- Before rollout compare 12 and 50 moving nomads against a matched biped run. Fix route, camera, resolution and selected portrait. Record game, render and GPU frame times, draw calls, bones, components, assembly hitches and repeated swap growth. Compare a single actor before and after contact solving. No Unreal performance measurement was made here.
- **Designer choices still open** — A or B, acceptable overlap and tail height, whether a fast gait is needed, whether families can breed, parental weights and unsupported inheritance, bilateral symmetry, rarity and colour linkage. **Production dependencies** — approved silhouette, family-specific rig and animation, later fitted art and atlas revisions, extra-bone fit agreement, verified morph integration, lead-owned implementation and Editor access.

### Sources and credits

- [Eadweard Muybridge, A mastiff walking, plate 704, 1887](https://wellcomecollection.org/works/dtv3jctk) · Wellcome Collection, Public Domain Mark. Compare the advancing leg with the supporting pair in the front and rear views.
- [Hermann Dittrich, canine skeletal illustration via Oklahoma State University 4-H](https://4h.okstate.edu/projects/animal-science-companion-animals/site-files/docs/dog-files/skeletal-system-of-dog.pdf) · Locate elbow, wrist, knee and hock before simplifying them.
- [Lili Chin, Dogs of the World](https://doggiedrawings.net/pages/dogs-of-the-world-project) · Compare body proportions in small silhouettes. [Nina’s Veterinary Physiotherapy, Walk (Heidi)](https://www.youtube.com/watch?v=y9R0IbaQBpQ) · Four distinct landings and limited body bounce.
- [Epic, modular characters](https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-modular-characters-in-unreal-engine) and [mesh sockets](https://dev.epicgames.com/documentation/en-us/unreal-engine/skeletal-mesh-sockets-in-unreal-engine) · Shared-pose limits and host-specific socket placement.



