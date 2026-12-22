# Gym tree and grass proof

2026-12-22 · Gym PIE proof after the package build, 00:59:43–01:06:51 UTC.

[Runbook](art-env-followthrough-runbook.md) · [Import and actor labels](env-import.md) · [Local PIE probe](../nomads_v1/Saved/NomadsLook/env_followthrough/gym_env_proof.py)

## Test sequence

1. Read back the assigned lock and confirm a clean `Lvl_Gym` with PIE stopped. Start fresh PIE for the original and trial tree so the same small tree (`GYM_Tree_01`) starts at the same size and amount. Record collision, centre and edge Visibility traces, paths along both axes, and the nomad’s first harvesting position from the same approach. A Visibility trace checks the collision channel used for clicks. The gather order uses the RTS controller entry point that a right click calls.
2. Add `SM_Tree_Small` to the trial tree’s PIE actor using Unreal’s reflected component functions. Before hiding the original rendering, verify the new component’s owner, parent, scale, visibility, `NoCollision` profile and navigation flag. The original cylinder still defines the footprint and gather position. Watch for shrink and disappearance as the nomad harvests. If the component cannot be added in PIE, stop the proof there per the runbook.
3. Run the old, small, and large live grass checks in fresh PIE sessions with the same nomad label, empty bag and starting direction and distance. Use the middle patch in each row. Record the resource amount and bag gains separately, starting stamina and capacity, clickable hits, stance, shrink and removal. Fresh PIE keeps the previous patch’s job and cargo out of the next result.
4. Read the stockpile disc and dirt display geometry against each other and inspect the basin, bend and live water. Hide the basin display temporarily for the water shrink readback. Use the live water’s native `TakeUnits` in PIE to sample half depletion, and record that this is a shrink check rather than a water gathering order.
5. If the asset checks pass, capture the approved `M_Env_VertexColor` and the previously tested `M_MT_Foliage` settings on the same child mesh. Hold the nomads in place across each pair. Use the normal gameplay camera, a close view and a rotated view with a nomad near the tree to judge what the canopy hides. Save images and observations under `nomads_v1/Saved/NomadsLook/env_followthrough/`.
6. End the proof’s PIE sessions and read back zero dirty map and content packages before releasing the lock. Report observed results to the lead Producer and active Advisor.

## Where to tune the proof

| Check | Location |
| --- | --- |
| Chosen tree and grass actors | `TREE` and `GRASS` in the local probe |
| Matched starting position | `staged_nomad` uses 450 cm from the resource and checks the navigation surface |
| Canopy comparison | `CANOPY` uses the saved [material test values](material-test-manifest.md) on a PIE-only instance |

## Gameplay and geometry results

- **Tree.** Both versions had a 22.5 cm footprint. Centre Visibility traces hit the original cylinder, the 100 cm offset hit the floor, and the two sampled navigation paths matched point for point. At normal speed, Nomad 1 gathered from 109.0 cm from the centre with the original rendering and 112.0 cm with the canopy. Both versions yielded wood through the normal RTS gather order. The trial canopy started at 450 cm tall and reached 90 cm with one wood left. The final harvest removed the resource actor and its child component.
- **Grass.** Nomad 1 started with no plants. The old and small patches each yielded 3 plants, split 2 into personal supplies and 1 into the hauling bag. The large patch yielded 6, split 2 into supplies and 4 into the bag. All three hit on the Visibility trace from the gameplay camera, stood at a 17.5 cm footprint, shrank in height, and disappeared at zero. Gathering position was 104.8–107.2 cm from the centre across the three patches. The 10-unit hauling limit was never reached.
- **Stockpile and water.** The disc and dirt display both measured 620 × 620 × 2 cm, with their bases at Z 2. The pond basin and bend were non-colliding display meshes. With the basin hidden, the live pond shrank from 70 to 42 cm high after taking 500 of 1,000 water in PIE. Its 1,600 × 1,200 cm footprint, Z −100 base, and `BlockAll` collision held throughout. Basin visibility was restored before ending that PIE session.

## Assumptions and issues

- Used one small tree in the existing live cluster and the middle patch of each grass row. Kept the tree approach at normal speed for the stance comparison. The accelerated tree trial initially showed a shorter approach, so both approaches were repeated at normal speed.
- The natural grass control had repeated stamina rests. The matched yield checks used the same temporary status freeze after staging, normal speed for the approach, and 20× game time to observe depletion. The receipts count the personal supply and bag together because the nomad routes some harvested plants straight into its supply.
- The tree trial used the normal gather order for the first and last wood, with a direct `TakeUnits` of 13 in between to reach the final state. The water check also used `TakeUnits` for shrink. These choices shorten the proof while keeping the live resource’s native shrink and destruction behavior in the test.

## Captures and restoration

- [Canopy pairs](../nomads_v1/Saved/NomadsLook/env_followthrough/20261222_005943/canopy_pairs.json) contain the gameplay, close and rotated screenshots with the approved and gradient materials. In the rotated pair, the tree partly conceals the staged nomad with either material. The gradient was subtle by eye at that angle. The approved material was restored to the transient tree before ending PIE.
- [Stockpile and water captures](../nomads_v1/Saved/NomadsLook/env_followthrough/20261222_005943/stockpile_and_water.json) show the paired displays, the pond basin display, and the live water before and after taking 500. [Proof folder](../nomads_v1/Saved/NomadsLook/env_followthrough/20261222_005943/) includes all gameplay and measurement receipts.
- PIE ended on `Lvl_Gym` with [0 dirty map packages and 0 dirty content packages](../nomads_v1/Saved/NomadsLook/env_followthrough/20261222_005943/editor_restoration.json). The Editor lock was released. The feature note is the only repo-visible change from this proof. No Git writes.
