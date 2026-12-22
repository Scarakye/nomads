# Batch 2 playtest feedback → Batch 3 work (user, 2026-12-22, verbatim)

Card numbers = `Notes/playtest-batch.html` cards. User then LEFT (away mode ON, implement through, assume + log).
Answers to Producer questions: builds go to `F:\UnrealProjects\NomadsBuilds` · exhausted nomad + GATHER order rests to 100%, + MOVE order to 50% · run both tracks in parallel, behaviour bug (item 5) first · item 19 scope = FULL (day/night cycle, properly dark night, light-source visibility, weather; campfire = light source).
Item "21." was blank (no 20): ignore, log.

1. Ok
2. Haul slowdown looks ok for now. We should use a threshold system instead, e.g. 0-20% of bag full doesn't affect movement speed, 20%-50% of bag full is slower, 50%-80% of bag full is much slower, 80%-100% is really slow. Also, the player should be able to order a nomad to the stockpile to force delivery (selecting a nomad with LMB and then clicking on the stockpile with RMB)
3. Ok. Ask Codex to create a sitting down animation for when nomads are resting.
4. Updated rules: If a nomad was acting autonomously and is tired or exhausted, then given a order from the player, it rests until 50% before resuming. Once the nomad has a standing order from the player, it will rest until 50% for movement and until 100% for gathering. These target stamina values need to be tuneable, so in future, different nomads can make decisions on how long to rest based on their personality (or the player's orders). If a nomad is tired or exhausted and does not have a standing order from the player, it will rest until 100% (tuneable) before making its own choice to wander or gather. Tired triggers at 25%, but doesn't interrupt a player's order. A tired nomad acting by itself will choose to rest until 100%. Tell me if you need clarification or if anything I said is conflicting.
   (Producer clarification, user-confirmed: exhausted + GATHER order → 100%; exhausted + MOVE order → 50%. All targets are UPROPERTY/tuneable.)
5. Ok, but issue found: a nomad was gathering a plant (own choice) and my player order to gather water did not override it. It got stuck, neither gathering plants nor moving to gather water.
6. Ok
7. Hard to see. Let's make new rules and adjust the debug to help: An idle or wandering nomad that comes within 500cm (tuneable) range of a gathering nomad can choose to watch, entering the 'Watching' state. This is logged in the activity log as "Watching [Nomad Name] gather [resource type]". Watching doesn't burn stamina, but the nomad will stop watching at a random point between 1-3 minutes (this will later be tuneable by personality type or other factors such as age). The nomad becomes idle and chooses what to do next. Player orders, urgent needs or autonomous decisions can break the Watching state. In the nomad's Knowledge panel, highlight an item in green if it is currently affected and how, e.g. "[Doing]", "[Doing] (Bonus: Shared)", "[Watching]"
8. Ok
9. Behaviour works but UI/UX could be improved. Let's use a bar with left/right arrows with the default setting at 1x, and covers this range of options: 0.25x, 0.5x, 1.5x, 2x, 4x, 8x, 16x
10. Ok
11. Ok. Implement random morph combinations in-game on map start
12. Ok for now. add a cheat button to the cheat panel that applies random morph combination to selected nomad(s)
13. ok
14. Trees are good. Stockpile is good. Campfire OK. All grass needs to be 2x bigger. Water is good. Implement all resources as actual working game elements that can be selected. Hovering with the cursor should apply a soft white outline to the object while it's hovered, selecting with LMB should make it stick while selected. The outline is cleared when a different object or nomad is selected. Selecting a nomad and using RMB on a resource to order them to interact should work for all new resource assets.
15. Cannot test in PIE
16. Go for it, populate the level with grass and trees in clusters (no clipping at the base)
17. Ok to keep
18. Ok but put future builds in F:\UnrealProjects  (→ `F:\UnrealProjects\NomadsBuilds`)
19. Implement this in engine based on my feedback  (night = properly dark; map unseen outside proximity of light sources; tech art must support it; FULL scope incl. weather)

## Earlier decisions still in force (Advisor owns the plans)
Ears + horns = combined sets, Bare selectable; winged rig designed for future flight; DROP extra limb length; no inheritance rules (just prove random combinations of existing parts); quadruped = A (Compact) first.
