# Milestone 2 (MS2)

Status: draft (2026-12-23). **The target list is final (user, 2026-12-23). Waits for their "go"; no work has started, and there is no branch yet.**
Rules: `Notes/producer/milestones.md`. The user's words, unchanged, are under "Briefs"; "Done when" is the Producer's draft for them to correct.
Numbers marked * are proposals.

## Targets

### T1 · Screen flicker, blur and tearing · Must | open
Player sees: a steady picture at any time of day, and a sharp one while the camera pans.
Done when: the cause of each is found and written down; no flicker in a still camera at midday, clear, and at night in rain; panning doesn't tear (VSync on, in the Editor and in the game);
the graphics card needs 14 ms* or less per frame at 1920x1080 on the user's PC, by day, by night and in rain; the user finds panning clear enough.
Your eye: both, in your own Editor window. A headless Editor can't show tearing.
Don't: change the art style, or lower quality without saying so.
Known, from the test with the user in their Editor window (2026-12-23, midday, clear, "Show whole map" on; 60 Hz monitor):
- All of it shows only while panning. Camera still for 30 s: no flashes.
- **Blur: mostly not in the picture the game draws.** A screenshot taken while panning is sharp, and a slow pan looks sharper. Motion blur off: no change. FXAA
  instead of frame blending: worse, "I see ghosts". Likely cause, not proven: frames take 19 to 20 ms (graphics card 17.8 ms, 1920x1040, fog on), but a 60 Hz
  monitor with VSync needs 16.7 ms or less, so some pictures are shown twice. What is left after that is the monitor and the pan speed (`PanSpeed` 2500).
- `r.VSyncEditor 1`: tearing and dark bands are gone ("I think so"), but the whole screen still gets darker and lighter. Reading: the bands were
  tears between a darker and a lighter frame, so there are two causes: no VSync, and a brightness that changes while panning.
- **Brightness: cause found.** `r.EyeAdaptationQuality 0` stops the flicker, and it came back with `2`. `r.DynamicGlobalIlluminationMethod 0` (Lumen off) didn't help.
  By day the exposure is automatic; at night `ANomadsTimeWeather` holds it fixed (`NightGrade`). Likely fix: hold it by day too, one value per time of day and
  weather. T7 may share this cause (the blend from fixed to automatic at dawn): fix them together.
- The fog's shaking edge is T8.

### T2 · Gathering next to the resource · Must | open
Player sees: a gathering nomad stands at the resource and faces it.
Done when: in a long run with all four types, every nomad in the gather animation is within reach of its resource and faces it, also when others
crowd it, it runs out, or it shrinks.
Lead, not proven: in the user's screenshot (2026-12-23, 15:0x UTC) Cloud, Sorrel, Elm and Ember stand in a group on open grass. The log says all four were working on a
Rock 3 to 4 m from where they started, for minutes, but no rock is visible. Rocks shrink to 20 % (`Min Shrink Scale`) while nomads mine them, so it may be a tiny
rock hidden between them, with everyone still standing at the full rock's distance.

### T3 · Needs when there is no food or water at hand · Must | open
Player sees: a hungry or thirsty nomad ordered to the stockpile looks after itself, also when the stockpile and its own supply are empty.
Done when: delivers → nothing to eat or drink in stockpile or supply → goes to the nearest plant or water → goes back to its job.
Known: today it goes on working until the need is urgent (80 %), and only then looks for a source.

### T4 · Rescue · Must | open
Player sees: a nomad that sees a collapsed one (15 m by day, 4 m in the dark) or hears a call (40 m) drops everything and helps, for 10 s. If it can't, it waits next to it and calls others.
Done when: the hand-over takes 10 s; gathering, ordered and tired nomads that notice it go; one without anything to give waits close by and calls; a
nomad that hears the call comes; when it's over, everyone
goes back to what they did, the player's order included.
Your eye: does the call read at a glance?
A rescue comes before an order: in the design bible since 2026-12-23 (the user's answer 4).
Note: replaces MS1's rules "ordered nomads don't go by themselves" and "only the fastest one goes".

### T5 · "In trouble" animation and Dead pose · Must | open
Player sees: a collapsed nomad moves in a way that says "help", not "asleep". A dead one lies in its own pose, and its name stays in the list as "Dead".
Done when: both play on every body family; the pose changes at death; the list shows the name with the task "Dead", greyed, at the bottom*, and clicking it
pans to the body*.
Your eye: tell sleeping, in trouble and dead apart from the normal camera height.

### T6 · Nobody in the fire · Must | open
Player sees: nomads walk around fires and sit beside them.
Done when: in a full night with all three fire sizes, no nomad's position is inside a fire.

### T7 · Campfire light at dawn · Must | open
Player sees: as night turns to day, the ground around a fire doesn't go white, from any camera distance.
Done when: no blown-out area around the three fires from 04:00 to 08:00*, at the closest, middle and farthest camera.
Don't: make the fires dimmer at night.

### T8 · Softer fog · Must | open
Player sees: sight fades out gradually instead of ending at a line. Edges are smooth and still, not pixelated or shaking, and beyond the map it is not a blue that looks black.
Done when: no hard step or visible pixels at any camera distance; what can be clicked stays as it is.
Your eye: does it feel like the end of sight?
Known: the fog is drawn after the tonemapper. The nomad outline shook for that reason and was fixed by drawing it earlier (`Notes/look-dev.md`, "Jitter
fix"). Likely the same here, not proven. Drawing it earlier can change the exposure, so check that too.

### T9 · Panel and log fixes · Stretch | open
- The blue text under a resource's portrait is its name ("Tree", "Rock", "Grass"), not its type.
- No "No Rock yet after X s" lines. One line per unit gathered, with the total work time it took.
- Bug left from MS1: at a boredom chance of 100 %, about 1 roll in 1000 isn't bored.

### T10 · Memories, grouped · Stretch | open
Player sees: one line per kind of object, such as "Tree · 6 seen · nearest 23 m · 8 left".
Done when: one line per kind; the numbers match what the nomad remembers; the distance follows the nomad.

### T11 · Resting near someone · Stretch | open
Player sees: some nomads that want to rest sit down near one they can see, facing them.
Done when: it happens as often as its setting says (30 %*); otherwise they look for their own space, as now.

### T12 · Personal hunger and thirst · Stretch | open
Player sees: nomads get hungry and thirsty at slightly different speeds.
Done when: each has its own fixed speed within ±15 %* of the normal one. Later this comes from traits, knowledge and personality: leave one place to plug that in.

### T13 · Stockpile piles · Stretch | open
Player sees: piles of small pieces of plants, wood and rock instead of half spheres, and one open-top barrel for water.
Done when: the piles grow with the amount; the barrel keeps its size and its water level rises and falls in bands; all can be hovered and selected as now.

### T14 · Moonlight switch · Stretch | open
Player sees: a cheat button that switches between a black night (now) and a little moonlight in which a nomad's own 4 m circle shows.
Your eye: which one stays.

### T15 · Particle campfire, as a test · Stretch | open
Player sees: a campfire of real particles that lean with the wind, next to the present one.
Done when: both stand in the Gym; the present fires are unchanged.
Your eye: which one stays.

### T16 · Art for the plain cylinders · Stretch | open
Done when: the 4 in the pond and the dark posts on some areas have real art.

### T17 · Still water for the pond · Stretch | open
Player sees: a pond that ripples in place, without a current.
Don't: throw the flowing look away; it is for rivers.

### T18 · Bars above nomads only when needed · Stretch | open
Player sees: bars above a nomad only while it is selected, hovered or in urgent need.
Done when: all three cases show them, and nothing else does; a cheat brings them all back.
Known: replaces "always on", which was "implemented for testing purposes". The user's further goal is no bars, with posture and animation instead.

### T19 · Ears and horns as their own body part · Stretch | open
Player sees: nomads with different ears and horns, or none ("Bare").
Done when: one slot in the genes, ears and horns are combined sets, Bare can be chosen; repeatable random draws fit; a swap leaves nothing behind.
Don't: break the heads with built-in ears. Brief: top of `Notes/art-extra-bones-plan.md`.

### T20 · Wings · Stretch | open
Player sees: a nomad with wings that fold and spread.
Done when: one pair on a rig that suits flying later; folded and spread wings don't cut through arms, tail or load.
Don't: flying, inheritance, longer limbs. Same brief as T19.

### T21 · Four-legged nomad, as a test · Stretch | open
Player sees: one four-legged Cat, "A · Compact", standing and walking in the Gym next to a normal nomad.
Done when: one rig, one standing pose, one walk; paws hold on flat ground; then stop for the user's look.
Don't: a library of parts, or inheritance. Brief: top of `Notes/art-quadruped-anatomy-plan.md`.

### T22 · Rescue animations: helping and calling · Must | open
Player sees: a helper bends over the collapsed nomad and helps it for the whole 10 s. A nomad that can't help visibly calls others.
Done when: both loop cleanly on every body family, start and stop with T4's states, and no pose gets stuck.
Your eye: can you tell helping, calling and gathering apart from the normal camera height?

### T23 · Stockpile animations: dropping off and taking · Stretch | open
Player sees: a nomad puts its load down at the stockpile, and picks up what it takes from there.
Done when: each plays once per drop-off or pick-up, facing the pile or barrel, on every body family; the nomad then carries on.
Don't: exact hand contact with each object.

### T24 · Animations for everyday life · Stretch | open
Player sees: from a nomad's body alone that it is eating or drinking, carrying a heavy load, bored, handing something over to another nomad, or tired while walking.
Done when: each plays in its own situation on every body family, starts and stops cleanly, and feet don't slide in the two walks.

### T25 · Getting up · Stretch | open
Player sees: a nomad stands up smoothly after a rescue and after a rest. "There is currently snapping."
Done when: no snap from lying to standing or from sitting to standing, on every body family; an order given meanwhile starts right after.

## Not in MS2: their own milestone, planned first (user: "Ok")
- **Nicer terrain materials**, all in one: snow, desert, bog, wetland, and also the pit, steep slope, stairs and paths ("Give them the new look too").
- **Modular water system** for bodies of water of different shapes: ponds and rivers, still and flowing.

## Answers for lane C (user, 2026-12-23)
- T5: unmistakable, also at the farthest zoom: lifts its head and reaches out weakly again and again, then sinks back.
- T22, calling: one raised arm and an open upper body, readable from every side. No speech icon now; floating icons for actions come later.
- T16: reeds in the pond, weathered posts on land, still readable as markers.
- T20 and T21 stay in MS2, done last: "It's ok that it will take longer this time."
- Hidden traits: "wait until traits do something", so not in MS2.

- T24: one shared hand-to-mouth movement for eating and drinking.

**Rule for this run:** "Ensure that Agent Manager is flagged when a significant bottleneck occurs." Working definition: a lane, or anything everyone needs (Editor,
build, QA), waits for more than 20 minutes. The Producer sends it what waits, on what, since when, and adds it to the Timeline.

## Lanes (agreed 2026-12-23: "Split is ok")
| Lane | Targets, in order | Files | Waits for |
|---|---|---|---|
| A Behaviour (Claude) | T4, T2, T3, T6 → T12, T11 | `RTS/NomadsUnit.*`, `Survival/`, `AI/`, `Log/`, `Appearance/` until T5's code is in | nothing; T5's clips start as placeholders |
| B Screen, world, HUD (Claude) | T1, T7 → T14, T9, T10, T18 | `Environment/`, `UI/`, `SidePanel/`, `Memory/`, render settings | T1: the user's eyes; T9's log lines: lane A's `Log/` |
| C Art (Codex) | T5, T22, T8 → T23, T25, T24, T13, T17, T16, T15 → T19, T20, T21 | clips, `Discovery/` and its material, stockpile, water, campfire and part assets | T19 to T21: `Appearance/` from lane A |

- T8 goes to Codex: it is mostly a look and a material, and lane C would otherwise have one Must. T7 and T14 stay together (same file).
- Codex's code gets a Claude review before each build. T5's code part (list, state) is lane A and B work.

**Codex's claims and own time estimates** (2026-12-23; minutes of work, without waiting, builds and QA)
| Target | Min | Files and assets |
|---|---|---|
| T5 | 25–45 | `Nomads/Biped/Animations`, clip settings on `BP_NomadsUnit` |
| T22 | 30–50 | the same |
| T8 | 35–70 | `Discovery/`: only the fog's drawing, and its material. Seeing and clicking stay as they are |
| T23 | 25–45 | as T5. Needs from lane A: what happens when it is interrupted |
| T13 | 35–65 | stockpile BP, new assets in `Environment/Resources/Stockpile`; its update code only if today's hooks can't show a barrel with bands |
| T17 | 15–30 | `BP_Water`, new still material in `Environment/Resources/Water` |
| T16 | 30–55 | `Lvl_Gym`, new assets in `Environment/Gym/MS2`. Collision and selection stay |
| T15 | 35–70 | `Environment/Campfire/MS2`, `Lvl_Gym`. Wind value: read-only, from lane B |
| T25 | 40–75 | two clips, same folder. An order waits until the nomad stands: lane A |
| T24 | 90–150 | five clips, same folder. Separate eating and drinking: 15–30 more |
| T19 | 60–120 | `Appearance/` after lane A, `Genetics/`, `DA_NomadGenetics`, Gen Tool, new meshes. Risk: heads with built-in ears, old saved data |
| T20 | 60–120 | `Appearance/` after lane A, new wing meshes and clips. Risk: fits the shared skeleton? cuts through arms and tail |
| T21 | 90–180 | new rig, mesh, two clips, own display BP, `Lvl_Gym`. Risk: proportions, walk, paws on the ground |

T8, Codex: drawing the fog earlier is a fair test against the shaking, but doesn't cure the blocky edge; that needs a softer blend in the 50 cm picture.

**Agreed names, so that nobody waits:** lane A adds these settings on `ANomadsUnit` ("Unit|Animation", like `GatherAnimation`; empty = as today) and plays them:
`DeadAnimation` (held) · `RescueAnimation` (loop) · `CallForHelpAnimation` (loop) · `DropOffAnimation` (once) · `TakeAnimation` (once) ·
`ConsumeAnimation`, `BoredAnimation` (loop) · `GiveAnimation` (once) · `LoadedWalkAnimation`, `TiredWalkAnimation` (loop) · `GetUpAnimation`, `StandUpAnimation` (once; after a
rescue, after a rest). `CollapsedAnimation` stays;
it now has to loop. Codex makes the clips and assigns them.

## Time estimate (from MS1's clock, 2026-12-23)
MS1: 19 targets in 6 h 35 min; nearly all game code was written in the first 55 min, all Musts closed after 5 h 36 min; an Editor ran for 288 of 393 min; Codex
was busy for about 70 min.
MS2, rough: Musts 4 to 6 h · everything 10 to 20 h, set by lane C, whose own work adds up to 9 h 30 min to 17 h 55 min; T19 to T21 are 3 h 30 min to 7 h of
that, and come last. Weak spots: T1 (cause unknown), T19 to T21 (new rigs; MS1 had nothing like it).

## Assumptions
- T13: the barrel has 5 water bands (empty, a quarter, half, three quarters, full), full at 50 units, which is where a pile stops growing today. Both are settings.
- T19 to T21 are Stretch: they are the largest art jobs, and nothing else waits for them.

## Settled in the MS1 review: stays as it is
T13 names · T10 time panel · T2 day length · T6 bored · T18 right-click · T19 remembered places · tired nomads may rescue · test area names show in the fog ·
a rescue takes 2 units · T5 dawn · at dawn a nomad chooses again · move, meet and deliver orders can get boring · food and water within 100 m, also unseen (for now).

## Briefs
The user, 2026-12-23: "We are going to begin building the target list for MS2, but don't start the work yet. First we will add to the list and agree upon it."

The MS1 review, unchanged (T numbers here are **MS1's**; the questions are below it):
> T13 names: Good
> T9 resource panel: Change - The blue display text under the portrait should show the name of the resource, not its resource type, e.g. "Tree" "Rock" "Grass"
> T11 tabs: Change - Keep the number of lines as small as possible by grouping memories by object type. Surfaced information in the panel is: object type, how many have been seen, distance to the nearest one and its capacity.
> T10 time panel: Good
> T7 gather animation: Change - Issue: Nomads observed using the gathering animation while standing in and facing an empty space. Check they are actually moving to and standing next to the resource they're gathering?
> T3 stockpile: Change - Works if the nomad has food/water in its supply, and presumably if there is some in the stockpile (there was not when I tested it). If neither condition is met, the nomad fulfils the work order without attending to its need.
> T12 log: Change - Remove the log entries saying "No [ResourceType] yet after X s". Just print a line when a resource unit is actually gathered, and the total work time it took to gather it.
> T8 pose: Change - It could just be sleeping. Needs to be clearer it is in trouble. Needs animation?
> T4 rescue: Change - Rescuing should take longer to complete (10s). Nomads should try to rescue each other even if they are tired. Nomads should notice a nearby nomad needs rescuing even if they are gathering, and rescuing interrupts any of their other actions. If they notice a nomad needs rescuing but cannot do it themselves, they wait nearby and call for help, which attracts other nomads' attention.
> T4 death: Change - Keep the nomad's name in the list but show their task as Dead. Create a new 'Dead' pose for the character model to use.
> T5 at the fire: Change - Issues: Nomads observed sitting on the fire (small). Nomads observed walking through fires.
> T14 campfires: Change - Issue: Light is extremely blown out/overexposed as the night turns to day. Not so bad when the camera is close-up, but still an issue. Very bad when the camera is at max distance.
> T5 dawn: Change
> T2 day length: Good
> T6 bored: Good
> T6 own space: Change - Add a random chance for a nomad who wants to rest to decide to rest near another nomad (within view), facing them.
> T18 fog by day: Change - The black fog of war is very harsh around vision areas, it should be more graduated so there's less of a harsh contrast, and vision area feels more like a fall-off rather than binary.
> T18 right-click: Good
> T18 edges: Change - Agree with the decision, but it doesn't look good. The circles are very pixellated and dim blue looks black.
> T19 remembered places: Good
> T17 terrain: Change - Ok for now but they don't look good. These terrain types should be folded into planned work for nicer terrain materials.
> T15 water: Change - Looks pretty weird right now, needs to be folded into the implementation plan and work for different shapes of bodies of water (modular system). The water looks like it's flowing in one direction, which is appropriate for a river but not for a pond. There needs to be a different effect for water without a current.
> T16 rocks: Good - Also create new meshes for resources at the stockpile to replace the existing hemispheres. They should represent the resource type that's been gathered, depicted as broken down into smaller pieces and piled up.
> Q1: ★ Add a little moonlight, so that the 4 m circle shows - Make a cheat to toggle between both options so I can compare.
> Q2: ★ Yes, late is better than never (now)
> Q3: Rebuild as real particles, which can react to wind - Show me the particle system as a test. Preserve the current implementation in case we go back to it.
> Q4: ★ Give them art in the next milestone
> Q5: ★ Leave them, they are test labels (now)
> Q6: ★ Leave it out
> Q7: ★ Fine (now)
> Q8: ★ Chooses again (now)
> Q9: ★ Keep it (now)
> Q10: ★ Fine for now
> Q11: ★ Give each one a small personal difference - In future, this will tie into each nomad's traits, knowledge and personality
> Q12: Give them the new look too
>
> Additionally, I noticed a major graphical issue: The screen is often flickering, this happens with any time of day or weather effect but is most noticeable at daytime, clear. Additionally, there's heavy blur and possible screen tearing when panning the camera.

The 12 questions they answer (options after the dash):
- Q1: Outside the firelight the night is completely black. You can't see a nomad's own 4 m circle either. — Keep it black (now) · ★ Add a little moonlight, so that the 4 m circle shows
- Q2: May a tired nomad (under 25 % stamina) go and rescue someone? It can run out on the way and rest: in the test, 26 s instead of 4 s. The limit is 3 minutes. — ★ Yes, late is better than never (now) · Only above about 40 % stamina
- Q3: Campfire flames: small moving pictures instead of Unreal's particle system. — ★ Keep them (now) · Rebuild as real particles, which can react to wind
- Q4: Some plain cylinders are left: 4 in the pond, and dark posts on some areas. — Leave them (now) · ★ Give them art in the next milestone
- Q5: The names of the test areas ("Hot area") show through the fog. — ★ Leave them, they are test labels (now) · Hide them in the fog
- Q6: A nomad that stops gathering before one unit is done logs "No Rock yet after 19.7 s". That is about 1 line in 5. — Keep the line (now) · ★ Leave it out
- Q7: A rescue takes 2 units from the stockpile: 1 for the collapsed nomad, 1 stays with the helper. — ★ Fine (now) · Take only 1
- Q8: At dawn, a nomad whose own job was stopped by the night: — ★ Chooses again (now) · Always goes back to that job
- Q9: Your orders to move, meet or deliver can get boring too (1 in 20), following your new boredom rule. — ★ Keep it (now) · Only gathering orders can get boring
- Q10: Hungry and thirsty nomads find food and water within 100 m, also in places nobody has seen. — ★ Fine for now · Only places a nomad has seen or remembers
- Q11: All nomads get hungry and thirsty at the same speed, so they can collapse in the same second. — Leave it (now) · ★ Give each one a small personal difference
- Q12: The pit, the steep slope, the stairs and the paths have their old look. — ★ Leave them (now) · Give them the new look too

The user's answers to the first question round, 2026-12-23, unchanged:
> 1. Merge MS1 into main, then make all changes in MS2
> 2. That was a mistake from me
> 3. Your rec
> 4. Your rec
> 5. Yes
> 6. Single open-top barrel at a fixed size. It doesn't grow or shrink, instead the water level it contains rises or lowers (using bands)
> 7. Ok
> 8. Two different symptoms: 1) The edge of the vision area (where it touches fog of war) is shaking/jittering constantly. 2) Even if Show whole map is turned on, there's a full-screen flicker where dark lines or bands appear for a split second. Hard to see exactly what it is in the moment, but very noticeable for a human
>
> Let's also add to the MS2 list: tasks with planned implementation that haven't actually been implemented yet. Codex Advisor has just pulled up that list.

The questions: 1 close MS1 first · 2 what should change at dawn · 3 stockpile and supply empty: nearest source, then back to the job · 4 a rescue also
interrupts the player's order, and the nomad resumes it afterwards · 5 notices what it can see, hears a call from 40 m · 6 water at the stockpile · 7 terrain and
water as their own milestone · 8 the flicker.
Codex Advisor's list: hidden traits · contextual bars · ears, horns and wings · four-legged anatomy.

The user, 2026-12-23: "Hidden traits: wait until traits do something". Then: "Does MS2 plan look reasonably distributed between Claude and Codex? Can you give
estimated times based on MS1?"

The user, 2026-12-23: "Split is ok, let's also add for Codex: animations for needing rescue, rescuing another nomad, calling for help, dropping off and taking from
the stockpile. Any other animations missing from current behaviours can be suggested. Give it its part". ("Needing rescue" is T5.)

The user, 2026-12-23, on the animation list and lane C's questions, unchanged:
> Animations: Add 1-5
> Questions:
> 1. Keep wings and cat in the current milestone. It's ok that it will take longer this time. Do it last. Ensure that Agent Manager is flagged when a significant bottleneck occurs.
> 2. Your rec
> 3. Your rec. In future we'll add floating icons for nomad actions, remember this for later.
> 4. Your rec
> 5. In addition to the animations listed above, take Codex's idea for getting up after a rescue. We also need getting up after rest, there is currently snapping.

1-5 = eating and drinking, walking with a heavy load, being bored, handing over, walking while tired. 2 = the "in trouble" gesture · 3 = the call · 4 = the cylinders.

The user, 2026-12-23: "One shared movement, target list is final, my editor is closed".
