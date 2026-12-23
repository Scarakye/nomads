# Nomads art Advisor handoff · 23 December 2026

MS1 merged into main. Its five art specialists are settled and all four previews are reviewed. MS2 is a final target list in draft status. Wait for the designer's “go” through the Producer. No active specialist, Editor slot, build or implementation task to inherit. The outgoing Advisor gave its refresh reminder. Count the new thread independently.

Read Notes/milestones/M2-second-milestone.md for the verbatim brief, agreed animation names and acceptance criteria. Resolve live roles through Notes/agents/roster.md. No open designer questions for lane C. The user chose one shared eating/drinking gesture and kept wings and Compact Cat last, accepting the extra time.

## Lane C in execution order

These are proposed claims and hands-on minutes before waits, builds and QA. Confirm current board ownership before edits. Shared clip work uses Nomads/Biped/Animations and assigned BP_NomadsUnit animation defaults. Lane A owns RTS/NomadsUnit.*, playback, order transitions and Appearance/ first. Lane B owns HUD, screen flicker, exposure and wind.

| Priority | Target | Minutes | Scope and decisions |
|---|---|---|---|
| Must | T5 distress and death | 25–45 | Loop CollapsedAnimation with repeated weak head lift, reach and sink. Read at farthest zoom. Distinct held DeadAnimation. Lane A/B handle state and list. |
| Must | T22 helping and calling | 30–50 | RescueAnimation bends over for 10 s. CallForHelpAnimation raises one arm with open torso, readable from every yaw. No icon. |
| Must | T8 fog | 35–70 | Discovery/ drawing and fog material only. Soften the 50 cm visibility mask and map edge. Compare BeforeDOF with current pass for jitter, exposure, still and moving views. Keep sight and click logic. Full-screen flicker belongs to T1. |
| Stretch | T23 stockpile | 25–45 | DropOffAnimation and TakeAnimation once, facing target. Confirm interruption handling with lane A. |
| Stretch | T25 get up | 40–75 | GetUpAnimation after rescue and StandUpAnimation after rest. Match endpoints to avoid snapping. Lane A queues orders until upright. |
| Stretch | T24 everyday | 90–150 | Shared ConsumeAnimation, BoredAnimation, GiveAnimation, LoadedWalkAnimation and TiredWalkAnimation. Check planted feet across Cat, Dog and Rabbit. |
| Stretch | T13 stockpile art | 35–65 | Stockpile BP and Environment/Resources/Stockpile. Small pieces of plants, wood and rock form growing piles. One fixed open barrel with banded water. Draft settings are five bands and full at 50 units. Claim update code only if needed. |
| Stretch | T17 pond | 15–30 | BP_Water and new Environment/Resources/Water material. Ripple in place. Keep the flowing look for rivers. |
| Stretch | T16 markers | 30–55 | Lvl_Gym and Environment/Gym/MS2. Reeds for four pond cylinders, weathered posts on land. Preserve marker readability and collision. |
| Stretch | T15 fire comparison | 35–70 | Environment/Campfire/MS2 and Lvl_Gym. Real wind-responsive particles next to current material-driven sprites. Keep existing fires. Get read-only wind from lane B. |
| Last | T19 ears and horns | 60–120 | After Appearance/ transfer, Genetics/, DA_NomadGenetics, Gen Tool and meshes. One combined slot, Bare, repeatable compatible draws, clean swaps. Protect baked heads and old data. |
| Last | T20 wings | 60–120 | Appearance/ and new pair of wing meshes and clips. Check fold/spread clearance against arms, tail and load. Rig for later flight. |
| Last | T21 Compact Cat | 90–180 | Isolated four-legged rig, mesh, standing pose, walk, display BP and Lvl_Gym. Compare beside biped. Check proportions and paw contact on flat ground, then stop. |

Estimated hands-on total 9 h 30 to 17 h 55. T19–21 account for 3 h 30 to 7 h. Keep inheritance, longer limbs, flight gameplay and a quadruped parts library outside this proof. Hidden traits wait until traits affect gameplay. Floating action icons, wider terrain overhaul and modular bodies of water are future work.

## Coordination after go

- Launch fresh specialists for assigned work. Use GPT-6.3 Astra for asset production. Give each the designer's words, claims, proof, stop point and current Advisor report address. First work is T5 using the shared biped rig. Prior Blender files are under F:/3D Modelling/Projects/Nomads/Biped/MS1_Clips/. MS1 proof is under nomads_v1/Saved/MS1Anim/.
- Share useful previews early and label offline versus Unreal. Deliver each finished or revised HTML plan with dash.py deliver codex-advisor under Your Actions and link it directly. Use the RTS reference at 55 degrees and 2500 cm, plus zoom extremes, rotation and movement.
- Producer assigns files, Editor slots and Lvl_Gym explicitly. Follow current lock rules. Send code ready with changed files for review and build. Route built work to QA, fix issues, report each target and proceed to the next available one. Producer commits. Report waits over 20 minutes to Producer with blocker and start time for Agent Manager escalation.
- Fog references are Notes/look-dev.md (Jitter fix) and Notes/discovery-memory.md (Drawing). Anatomy references are Notes/art-extra-bones-plan.md and Notes/art-quadruped-anatomy-plan.md. MS1 fire and water implementation details are in Notes/art-ms1-fire-water.md.
