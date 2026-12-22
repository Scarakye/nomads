# Design questions

What isn't settled. Owner: the Designer. A line leaves this page once the user has decided: into the design bible, a feature note, or out.
"Rec" = the Designer's recommendation. Pace numbers are worked out from the settings on 2026-12-22, without extra walking.

## For you to confirm

### 1. The bible
Read `Notes/design-bible.md`, one page. Say yes, or name the lines that are wrong or too specific. "What the game is" and "Pillars" matter most.

### 2. Decide first: these affect the next features most
**Q1. What may the player know?** Your GDD: no "godlike knowledge", uncovering information is core gameplay. Now everything shows: the whole map by day, all traits, exact percentages.
- A · Keep everything visible. Good for testing, but there is nothing to discover.
- B · Places and resources stay unknown until a nomad has seen them.
- C · B, and a nomad's traits also show only once they have been noticed in play.
- Rec: **B** first, C later, with a cheat that shows everything. Principle: information is a reward only if it was missing first.

**Q2. What does night change?** Night looks black away from fires, but nomads wander and gather exactly as by day.
- A · Only the look. No work. Night is then mostly something to wait out.
- B · Nomads without an order stay near light. Your orders still send them into the dark. Small change.
- C · Everyone goes to a fire and sleeps. Bigger change, and the player has little to do.
- Rec: **B**. Principle: a strong visual change should change a decision. Here it is "do I send someone into the dark?"

**Q3. What happens at 100 % hungry or thirsty?** Now nothing. Your GDD says that death is permanent, but no nomad can die yet.
- A · It gets weak: slower and tired sooner.
- B · It collapses. Another nomad can save it with food or water. If nobody does, it dies.
- C · It dies at once.
- Rec: **B**. It serves "Everyone matters": a death then has a story, and a chance to prevent it.

**Q4. How clean should the screen be?** Your GDD wants a clean view and feedback without UI. Later you asked for bars above every nomad.
- A · Bars above everyone, always, as now.
- B · Bars only for selected or hovered nomads, and for anyone in urgent need.
- C · No bars: posture and animation tell the state.
- Rec: **B** now, C as the goal once there is animation for it.

**Q5. Are ears and horns a body part of their own in the genes?** You asked for "a separate slot to the main head" (21 Dec), then "combined sets for now" (22 Dec). The gene list has no place for them yet.
- A · An extra part with one slot. Empty means Bare.
- B · Part of the head trait, so a cat head always has cat ears.
- Rec: **A**. It fits both answers, and gives more different nomads from the same art.

### 3. Quick yes
Built or chosen while you were away. Say "yes to all", or name the ones to change. Whether night is dark enough and night rain is visible needs your eye, in the playtest.
| # | Now in the game | Rec |
|---|---|---|
| Y1 | An urgent need (80 %) interrupts a gathering job you ordered, then the nomad returns to it. A move order is finished first | Keep: you order once and needn't babysit |
| Y2 | Nomads rarely watch: near a resource they usually start gathering instead. One watch teaches 0.2–0.6 % | Leave it until knowledge has an effect |
| Y3 | Nomads learn from others only while Watching, no longer by standing near | Keep: a choice you can see |
| Y4 | A watcher keeps watching while the worker rests, and stops if the worker leaves or changes job | Keep |
| Y5 | Orders to meet, eat, drink or deliver count as "move": rest to 50 % first, not 100 % | Keep |
| Y6 | After an order to deliver, a nomad goes back to its gathering job | Keep |
| Y7 | A campfire is scenery that gives light: selectable, but no order works on it | Keep until night is decided (Q2) |
| Y8 | You can't click the ground behind a tree's leaves; a right-click there orders gathering | Keep, unless it annoys you in the playtest |
| Y9 | Every nomad gets a random morph, all equally likely, and never the original colours | Keep until inheritance is designed |

### 4. Can wait
**Q6. Why would a nomad use the stockpile for food?** Gathering 1 unit takes about 2 minutes with rests. Eating 1 unit straight from the plant takes 1 second.
- A · Keep it: the stockpile only matters when food is far away. B · Eating at the source is slow, a stockpile meal is quick. C · No eating at the source.
- Rec: **B**, a small change. Principle: if a shortcut is always better, players stop using the longer system.

**Q7. How much should one nomad get done in a day?** A day is 10 minutes, chosen by an agent. A full bag takes about 20 minutes, so two days. A gathering nomad rests as long as it works.
- A · 10 minutes. B · 20 minutes: about one full bag a day. C · 30 minutes.
- Rec: **B**. Life cycles will need this too: a nomad's age is counted in days.

## Contradictions

### The GDD and later decisions
The later decision stands unless you say otherwise.
- **Camera:** the GDD says orthographic (no perspective). Built and approved on 19 Dec: a perspective camera that turns and tilts. Rec: keep, height is easier to read.
- **Body shape:** the GDD says "humanoid-creature hybrids". Later you asked for a less human torso and for four-legged nomads. Rec: "creature hybrids", as the bible has it now.
- **Colours:** the GDD says "grounded fantasy"; morphs may be "quite cartoonish and fantastical". Rec: grounded world, colourful nomads.
- **No duplicates:** the GDD wants none. Nothing checks for it yet. Identical nomads are unlikely, but possible. Rec: check it when nomads get children.

### Between later decisions
- **Right-click on the stockpile** meant "eat or drink" (20 Dec) and now "deliver" (22 Dec). Built: with something in the bag it delivers, with
  an empty bag it eats. A hungry nomad with a half-full bag can't be sent to eat. Rec: deliver first, then eat if it is hungry.
- **Watching:** you said "player orders, urgent needs or autonomous decisions can break" it. Built: a nomad doesn't stop by its own decision before
  the time is up, except to rest. Rec: keep, the random end time already feels like its own decision.
- **What gives knowledge:** asked which tasks count, you ticked only "Status effects (as today)". Agents kept gathering and work sites too. Rec: keep all.
- **Points of interest:** recorded as one knowledge entry per point of interest. Built: one shared entry for all of them. Rec: decide when real ones exist.
- **Grass:** "All grass needs to be 2x bigger". The 60 older tufts got twice the width, not the height. Rec: check in the playtest.

## Gaps
- **A run:** how does it start and end? Is there anything to win, or is a long-lived tribe the goal?
- **Life cycle:** how long does a nomad live, how does it find a partner, and what does a child inherit?
- **Tribe:** what do history, customs and trauma change in play?
- **Moving or settling:** it isn't a base builder, but the stockpile and campfires keep the tribe in one place. What makes it move on?
- **Genes and knowledge do nothing yet.** Traits should give strengths and weaknesses (GDD): in what way? What should knowledge change?
- **Wood and rock have no use.** What are they for, if not for building a base: tools, fire, shelter?
- **Weather doesn't touch nomads.** Cold, Hot and Wet exist, but only test areas cause them. The weather types (rain, snow, storm, sand) come from the art plan.
- **Random events:** which things "happen out of your control"?
- **Light:** can nomads carry it? Can the player place or feed a fire?
- **Danger:** the GDD names neutral and hostile units. Is there fighting?
- **Orders:** can the player queue several, or steer by holding the mouse? (open in the GDD)
- **Poisoned, Burned and Insane:** what do they do to a nomad?
- **Four-legged nomads:** what happens to the arm slots? Are "extra limbs" (4 slots) still wanted?
- **Resources:** does anything grow back?

## Parked ideas
- Nomads choose the work they know best, so that knowledge shows in what they do.

## For the owners of the feature notes
Taken out of the bible because they describe one feature. All other lines that were taken out are already in their notes.
| Note | Missing or outdated |
|---|---|
| `Notes/nomad-genetics.md` | Add: a morph is a genetic trait too, stored apart from the genes for now. The real trait list "is yet to be determined and could change at any time" (user, 2026-12-20) |
| `Notes/art-extra-bones-plan.md` | Add the reason: extra length on limbs "doesn't look good", removed until future exploration (user, 2026-12-22). Winged nomads will fly later, but an older line says "No flight is assumed" |
| `Notes/nomad-behaviour.md` | The part "Batch 2" still gives the old rules: rest at 10 %, continue at 25 %, smooth haul slowdown. "Batch 3" has the current ones |
| `Notes/tuning-values.md` | Still lists rest at 10 % and continue at 25 % |

## Sources
- [x] GDD, export of 2026-12-22. After a new export: compare it with the bible, and bring only the differences here
- [x] `Notes/design-briefs.md` and `Notes/producer/batch3-feedback-2026-12-22.md`
- [x] "Planned" and "Terms" in `Notes/producer/board.md`
- [x] Every note under "Game features" and "Art" on the agent board, `Notes/producer/away-log-2026-12-22.md` and `Notes/playtest-batch.html`
- [x] The seven deleted logs and specs, read from git
- [x] The user's naming rule (nomads, resources), checked against the message of 2026-12-19
- [x] Extra: the user's own messages in ten T3 threads, because the notes mostly paraphrase them. Not read completely: "Producer | Claude (2)" (only the batch 2
  brief and answers), parts of "Producer/Advisor | Codex", "Lead Producer | Claude" and "Unit size and multi-unit control", and the small fix-round threads
- [ ] The video in the `Captures` folder next to the GDD: not watched
