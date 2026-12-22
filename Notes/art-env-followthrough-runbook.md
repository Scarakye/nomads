# Gym environment follow-through

Next environment slot after packaging. Use the current [import notes](env-import.md) and [resource plan](art-resource-first-pass.md). The basin collision re-import is already done.

1. In fresh Gym PIE, record an original tree's root footprint, clickable hit, approach and gathering position. Try one new tree as a non-colliding child visual. Hide only the root rendering. Keep root collision and gameplay; compensate for parent scale so the child is unit world scale. Compare gathering, navigation, visibility from gameplay angles, and the child's disappearance when its tree depletes. If adding a transient component is unavailable, stop and report instead of altering the shared Blueprint.
2. Gather from one small and one large live grass patch in separate matched checks. Record starting amounts 3 and 6, actual collected totals, clickable hits, stance, shrink and disappearance. Use the same unit and conditions. Compare with the old grass patch. Note any interruption or carrying limit.
3. Inspect the stockpile dirt and water displays in current geometry. Keep live water behaviour intact. For a depletion comparison hide the Basin display in PIE first, since it would cover the live surface as it shrinks.
4. If the asset checks pass, take matched terrain-context views of the current tree and the tested canopy gradient. Keep the approved look as the baseline. Capture gameplay and close views plus a rotated view showing tree/nomad occlusion. Do not install material options globally from this test.
5. Restore transient test changes, end PIE, verify no dirty packages and release the slot. Return image paths, actual gameplay observations and issues to the Producer.
