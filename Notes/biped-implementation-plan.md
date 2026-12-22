# Biped proof of concept

Planning only. No art direction is decided here. The question is whether seven independently chosen parts can form one complete creature that walks correctly in Unreal.

## What the designer should be able to do

1. Open the Nomad Gen Tool and press **Randomise All**. See a complete biped whose seven visible parts match the seven displayed choices. Change one choice and see only that part change.
2. Start the test map. Each unit rolls its own complete body automatically. A preview roll does not prescribe the map population.
3. Select a unit and send it between points in different directions. It turns towards travel, walks and settles into a stationary pose when it stops.

## Minimum art handoff for a later session

| Deliverable | Requirement |
|---|---|
| One shared biped skeleton | Identical names, hierarchy, joint positions, bone orientations, scale and rest pose for all three creatures. Include a shared tail root on the pelvis. |
| Three complete sets | Cat, Dog and Rabbit each supply Head, Torso, Left Arm, Right Arm, Left Leg, Right Leg and Tail. Each of the 21 pieces must be distinguishable from the other two choices for that slot, including when seen on a mixed body. |
| One shared walk cycle | A looping walk in place at a known travel speed. Supply a comfortable standing pose as a single frame. Turning uses unit rotation. No separate idle, start, stop, turn or tail animation. |
| One simple material | Use a plain shared test material. Temporary identification colours are fine for debugging. Review the fit without relying on colour to hide seams. |

Keep each whole creature assembled in the source file for inspection. Export the seven pieces separately, all in the same full-body coordinate system. Preserve the common root and bone hierarchy on export. Do not centre individual pieces on their own pivots. Check scale, forward direction and foot height against the existing unit capsule before duplicating the template.

### How the pieces meet

The torso includes the pelvis and owns the neck, shoulder, hip and tail connections. Define those boundaries once on the template. Let each incoming piece extend slightly inside the torso so bending never exposes a hole. Keep the overlap small enough to avoid the limb emerging through the opposite surface.

Use the same joint centres and copy the template's skin weights near each join. These weights control how much each bone pulls the surface. Check the fit at both extremes of the walk, especially where arms pass the torso and thighs pass the hips. Keep the sole height and foot contact points consistent across all legs.

The outer shape may vary within that movement space. A wider torso can reuse the arms while the shoulders still line up and the swing clears the sides. Moving the shoulder joints or changing leg lengths would require a separate compatibility test outside this proof.

## Implementation order and early tests

### 1. Prove the join before finishing the library

Start with one complete Cat set, one Dog left arm and the shared walk. Use the existing character skeletal mesh for the torso with the full skeleton. Set the other six skeletal mesh components to follow its pose using Unreal's Leader Pose. Weight each tail to the common tail root for now.

**First checkpoint** — Swap only the left arm on a moving test unit. Check the shoulder in front and side views, confirm the opposite arm stays unchanged and stop the unit mid-stride. Fix export, binding or joint problems here before producing the other 13 pieces.

### 2. Connect the existing generator to the preview

- Append Torso to ENomadBodyPart, extend its iteration range and include it in the default group. Preserve existing numeric values. Check tool and panel ordering separately.
- Use a dedicated proof configuration shared by the tool and test units. Keep the existing dummy configuration intact. Give each of the seven parts one guaranteed slot with equal-weight exclusive choices Cat, Dog and Rabbit. Tail is guaranteed in this configuration only. Omit other rules. Roll left and right independently.
- Keep one editable lookup from body part and trait ID to skeletal mesh. Seven rows with three choices each are enough. Keep mesh references out of the randomiser.
- Use one shared function to translate genes into seven mesh choices and one assembly routine for preview and play. This is the first, minimal version of the anatomy layer. No separate anatomy framework is needed.
- In EUW_NomadGenTool, replace the cylinder preview with the assembled standing pose. Refresh from the session's OnGenesChanged event, including manual edits. Keep the existing Randomise All control. Clear unfilled slots on reset and identify missing mesh mappings by part and trait.

**Second checkpoint** — Finish the remaining pieces using the verified template. Assemble all Cat, all Dog and all Rabbit manually. Randomise repeatedly and compare every visible piece with the tool. Confirm re-rolling replaces old pieces without accumulating meshes.

### 3. Show the same result on the map

- Use the existing game mode's test spawner and a test unit configured with the same proof data. Hide the cylinder and nose for these units. Preserve capsule collision, selection ring, labels and navigation. Visual pieces have no gameplay collision.
- Listen for OnGenesGenerated and also read any genes already present when the appearance initialises. Assemble from that unit's genes without rolling again. The tool and map should agree whenever given identical choices.
- Keep existing turn-to-movement and path following. Drive the shared walk from horizontal speed, adjusting playback against the authored speed. Blend to the standing frame near zero speed. Movement supplies all travel so the animation cannot move the unit twice.

**Final checkpoint** — Start the map twice. Check that units appear complete immediately and their visible parts match their own genetic readouts. Duplicates are valid. Walk a mixed group through a turn, stop and reverse direction. Look for gaps, severe intersections, backwards facing, floating feet, sliding and frozen mid-stride poses.

## Small final test set

Test each of the three torsos with the other six slots set first to Cat, then Dog, then Rabbit. These nine builds cover all 54 torso-to-part pairings, including the three complete creatures. Add one deliberately asymmetric build with mismatched arms and legs to expose left/right mistakes. Random rolls supplement these checks because adjacent parts can also collide.

Run one smoke test with 50 moving units, the intended population ceiling. Record obvious slowdown or assembly hitches. Defer optimisation until there is a measured problem.

## How this stays easy to extend

A fourth compatible creature needs seven meshes and new data entries. The generator, preview and movement should need no species-specific logic. Cat, Dog and Rabbit are proof data only. A future trait may affect several parts by changing the shared translation step.

Defer additional rigs, different joint layouts, extra limbs, additive visuals, independent tails, flying, swimming, final shaders, mesh merging and custom optimisation tools. This proof establishes interchangeability within one biped skeleton only.

## Project entry points

- [Body parts and grouping](../nomads_v1/Source/nomads_v1/Genetics/NomadGeneticsTypes.h) and [existing generator](../nomads_v1/Source/nomads_v1/Genetics/NomadGeneticsGenerator.cpp)
- [Tool session](../nomads_v1/Source/nomads_v1/Tools/NomadGenSession.cpp) and [preview viewport](../nomads_v1/Source/nomads_v1Editor/Private/NomadGenToolWidget.cpp)
- [Startup spawner](../nomads_v1/Source/nomads_v1/RTS/NomadsGameMode.cpp) and [unit movement and placeholder visuals](../nomads_v1/Source/nomads_v1/RTS/NomadsUnit.cpp)
- [Epic's modular character guide](https://dev.epicgames.com/documentation/en-us/unreal-engine/working-with-modular-characters-in-unreal-engine) explains Leader Pose and its matching-bone requirements.
