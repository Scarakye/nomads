# Dog outline continuity | 21 December 2026

**Recommendation** — Prove a single outside line around the visible Dog first. Keep the current 5 cm smoothed overlay as the comparison. The working assumption is that facial features should retain their painted shading and the nose should still get a line when it breaks the profile. Confirm the desired amount of limb separation with the designer before rollout.

## What the captures show

Real PIE attachments in C:/Users/corde/.t3/userdata/attachments/, prefix mcp-77468e49-8359-4338-9150-363deb69be00-, all PNG.

| View and suffix | Read at supplied size |
| --- | --- |
| Front e9d7722b-6859-476b-b8b6-d6b84c05f8cb | Dark arcs around eyes, across cheeks and around muzzle and nose. Heavy ear borders, pinches at ear joins and neck, ink between legs. |
| Side 02885202-9a02-4ffc-a669-29b26c40808d | Nose projects beyond face. Ear draws a loop over head. Thin or interrupted-looking transitions at ear, jaw to chest and lower body. |
| Rear three-quarter c6c3975e-8afa-4b3d-82c1-1994cc815e30 | Uneven ear ends and neck junction, dark tail rim over back, uneven torso to arm and leg boundaries. Foot edges fade at ground contact. |

These are apparent breaks. Some heavy outer spans remain continuous. An internal line ending behind another part, dark ink blending into fur or shadow, and a missing stroke against clear background are different failures. These stills lack a registered ink-off frame, depth and motion. They cannot identify every dark pixel or prove holes at the reported tips.

## Evidence and likely causes

Read Notes/outline-normals.md, Notes/look-dev.md and F:/3D Modelling/Projects/Nomads/Biped/Exports/Outline.md. The documented overlay moves vertices outward and retains backfaces. Smoothing makes hard corners of one shell move together. It gives that shell no knowledge of the whole nomad's visible boundary.

* Read-only Blender 5.3.1 FBX import of all seven Dog parts, rest geometry in world units. All 30 connected shells had positive signed volume, no non-manifold edges and consistent adjacent winding. Both ears face outward. Head has 12 shells in one mesh including skull, two ears, paired eyes, glints and brows, muzzle, nose and lower mouth. Each limb has four shells. Torso and tail each have one. No evidence for a blanket winding fix or open source seams.
* Eye shells measure about 6.7 cm across and glints 1.7 cm. A 5 cm offset on each side is large enough to surround those features. Expanded backfaces can sit in front of the cheek, skull or torso even with correct depth testing. A nearer opaque part can also hide a neighbouring rim. This explains likely facial rings, partial arcs and overlap ink. Disabling Head would also lose the skull and ears.
* Offline stress test used normalized sums of incident triangle area normals per connected vertex. After offset, compare each triangle cross product with its original normal. At 5 cm, 6 of 136 triangles per ear had negative dot products, at 2.5 cm four per ear. At 5 cm none elsewhere. These are upper inner ear roots (original centre heights 171–176 cm), **not evidence of tip flips**. Local folding is plausible even with ideal directions. This test does not simulate skinning, imported tangents, projected facing, visibility or all self-intersections.
* Even a closed hull can give a thin projected rim at a grazing corner. Separate offsets can cross near the neck or leave a narrow wedge between parts. Ground depth can clip the feet. Check these against a contrasting background before changing geometry.
* Export notes report maximum raw direction error 0.000021° and simulated half-UV error 0.107°. Look-dev records two UV sets, recomputation disabled, high precision tangents and improved PIE hard edges. This weighs against a global encoding failure. The export convention describes Interchange while rollout used legacy FBX. A normalized decode or successful compile cannot prove corner parity, correct backface masking or runtime assignment.

## Smallest decision test | Claude look-dev-2 owns materials and C++

1. Freeze one Dog and camera per supplied view. Capture ink off, current smoothed 5 cm and bright diagnostic ink at the same exposure. Check all seven overlays and the active switch. Compare outer pixels against the uninked silhouette. If a break survives bright ink, isolate the part, then restore neighbours and ground one at a time. A rim returning in isolation points to occlusion. A persistent break merits a facing and displacement check.
2. For the cheapest visual proof, take a flat visible mask of those seven unexpanded parts together. On the same ink-off frames composite a small round dilation of that mask minus the original mask. Try 1 and 2 output pixels at supplied size, then match the clean crown thickness for a fair comparison. No interior depth or normal edges. This can be a still mock-up before a live pass. It tests the art direction only.
3. If preferred, trial one opt-in Dog with the hull disabled and one shared custom stencil value on all its parts. Compare custom depth with scene depth at the source to reject hidden surfaces. Reject stroke pixels behind nearer scenery at the destination too, allowing for slope and depth bias. Inspect the raw mask, then the outside band. Preserve other stencil users and previous component settings. Reapply on modular swaps. Test temporal stability and GPU cost before extending.

If isolated hull defects persist, compare reconstructed world directions on both sides of a hard split against the expected posed direction. Check UV0 tangents, bitangent sign, UV1 V compensation exactly once, oct fold, LOD precision, skin-cache recompute and front/back mask after displacement. Compare stable rest and walk frames. Do not flip V or rebake from a screenshot.

## Alternatives and art ownership

* **Targeted suppression** keeps world-space width and selected overlap detail. Art could stage a duplicate Dog head with a constant per-shell enable mask in an agreed spare channel. Preserve UV0, UV1, colours, skin and shading. Claude clips disabled shells in the ink pass. Start with eyes, glints and brows, then compare muzzle, mouth and nose separately. A permanent nose exclusion loses its profile rim. This cannot guarantee continuity across parts. Only investigate local ear-root offset limits or a simpler proxy if isolation implicates them.
* **Whole visible silhouette** follows mixed parts without rebaking and keeps profile features automatically. It removes tail and limb lines over the body too. Real background holes still receive a rim and narrow gaps may bridge. One shared ID merges touching nomads. Distinct IDs with explicit visible-boundary rules can separate them at extra cost and with limited IDs. Check feet, walls and intersecting units for halos. Pixel width needs zoom tuning independently of the 5 cm reference.
* **Environment** stays independent. Simple closed props can retain the smoothed hull with separate widths and protected lightmap UVs. A shared scenery mask could merge adjacent rocks or buildings and erase wanted contact lines. Test grouping and occlusion separately before reuse.

Art reviews the registered frames, marks intended overlaps and handles any later staged mesh experiment. No production art change is needed for the first proof.

## Acceptance and rollback

Match front, side and rear three-quarter, then orbit slowly through both ear tips. Check close and standard gameplay zoom, stand and full walk, light and dark backgrounds, mixed arms, tail over back, crossed legs, two touching nomads and a foreground wall. Require no added eye rings or muzzle arcs, a readable profile nose, continuous exposed ear, neck, torso and limb edges, no flickering gaps or ink through occluders, unchanged base shading and readable ground contact. Review lost limb separation before expanding to Cat and Rabbit.

Discard mock-ups or disable the temporary pass, restore prior depth, stencil and overlay settings, and return to the saved smoothed 5 cm instance with nomads.Outline 1. Verify against the baseline and confirm 0 clears ink. Keep the level unsaved and any art trial separate. No Unreal test or asset change was performed for this plan.
