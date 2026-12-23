# Milestone 2 (MS2)

Status: draft (2026-12-23). **Being agreed with the user. No work has started, and there is no branch yet.** The user is still adding targets.
Rules: `Notes/producer/milestones.md`. The user's words, unchanged, are under "Briefs"; "Done when" is the Producer's draft for them to correct.
Numbers marked * are proposals.

## Targets

### T1 · Screen flicker, blur and tearing · Must | open
Player sees: a steady picture at any time of day, and a sharp one while the camera pans.
Done when: the cause of each is found and written down; no flicker in a still camera at midday, clear, and at night in rain; panning is sharp and doesn't tear.
Your eye: both, in your own Editor window. A headless Editor can't show tearing.
Don't: change the art style, or lower quality without saying so.
Known: the flicker is dark lines or bands across the whole screen for a split second, also with "Show whole map" on. Cause unknown. The fog's shaking edge is T8.
The project sets no motion blur or VSync option, and Unreal's own defaults are motion blur on and VSync off: suspects
for the blur and the tearing, not proven.

### T2 · Gathering next to the resource · Must | open
Player sees: a gathering nomad stands at the resource and faces it.
Done when: in a long run with all four types, every nomad in the gather animation is within reach of its resource and faces it, also when others
crowd it, it runs out, or it shrinks.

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
Before "go": the Designer adds "a rescue comes before an order" to the bible; the user said yes (answer 4).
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

## Not in MS2: their own milestone, planned first (user: "Ok")
- **Nicer terrain materials**, all in one: snow, desert, bog, wetland, and also the pit, steep slope, stairs and paths ("Give them the new look too").
- **Modular water system** for bodies of water of different shapes: ponds and rivers, still and flowing.

## Open questions (recommendation = ★)
1. Hidden traits (a nomad's traits stay unknown "until they were noticed in play"): ★ wait until traits do something. Today's only traits are body
   parts and colours, which the player sees at once · or in MS2: the Genetics tab shows "?" until something reveals each one; what would?

## Assumptions
- T13: the barrel has 5 water bands (empty, a quarter, half, three quarters, full), full at 50 units, which is where a pile stops growing today. Both are settings.
- T19 to T21 are Stretch: they are the largest art jobs, and nothing else waits for them.

## Settled in the MS1 review: stays as it is
T13 names · T10 time panel · T2 day length · T6 bored · T18 right-click · T19 remembered places · tired nomads may rescue · test area names show in the fog ·
a rescue takes 2 units · T5 dawn · at dawn a nomad chooses again · move, meet and deliver orders can get boring · food and water within 100 m, also unseen (for now).

## Briefs
The user, 2026-12-23: "We are going to begin building the target list for MS2, but don't start the work yet. First we will add to the list and agree upon it."

The MS1 review, unchanged (T numbers here are **MS1's**; the questions are in `M1-review.html`):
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
