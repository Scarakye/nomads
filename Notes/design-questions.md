# Design questions

What isn't settled. Owner: the Designer. A line leaves this page once the user has decided: into the design bible, a feature note, or out.
Decided on 2026-12-22: see "Bible review and design answers" and "MS1 answers" in `Notes/design-briefs.md`.
Decided on 2026-12-27: see "Campsite zone and Build menu" there.

## For you to confirm
For the Designer: ask in short, plain sentences, one point each. The user found a table with many quick questions "too difficult for me to read".

1. Nomads don't know where undiscovered rock and wood are (user, 2026-12-27). Does the same go for food and water? Today a hungry or thirsty nomad
   walks straight to the nearest plant or water within 100 m, also when nobody has seen it yet.
   - A ★ Yes, the same rule for everything: it goes to what it sees or remembers, else it explores. Exploring early matters more, and a tribe that knows no water can die.
   - B No, hunger and thirst keep their "instinct". Safer, but nomads then know more than the player.

## Built without your decision
Agents chose these in batch 3. They stay as they are, and nobody should treat them as your decisions. The Designer asks about one only when it matters.
- Nomads learn from others only while Watching. They rarely watch, because they usually start gathering instead.
- Orders to move, meet and deliver, watching and work sites get boring about 1 time in 20 (MS1, `OtherBoredChance`). Gathering stays at 1 in 4.
- A nomad keeps watching while the other one rests.
- Before an order to meet, eat, drink or deliver, a tired nomad rests to 50 %. (That a necessary rest comes first is your decision; the number isn't.)
- After an order to deliver, a nomad goes back to gathering.
- A campfire gives light, and nomads go to it at night. They can't warm up or sleep there yet; the GDD of 2026-12-27 wants both.
- You can't click the ground behind a tree's leaves.
- Every nomad gets a random morph on the map, and never the original colours.
- To look at in the playtest: is night dark enough, is night rain visible, and are the 60 older tufts of grass big enough? They got wider, not taller.

## Contradictions
None open.

## Gaps
The user knows these: "Future development, planned." Ask about one when its feature comes up.
- **A run:** how does a new tribe learn from one that died out? How many tribes fit in one save file ("up to X")? What happens to a living tribe the player abandons?
- **Life cycle:** how long does a nomad live, how does it find a partner, and what does a child inherit?
- **Tribe:** what do history, customs and trauma change in play?
- **Moving on:** how, and how fast, does a region become "barren or dangerous"?
- **Campsite:** what does keeping stockpile and campfire together give the player? Which "tactical reasons" will there be against a zone over the whole region?
- **Greater needs:** how do morale and companionship show, and what happens when they are low? "Enrichment" is now a need in the GDD and also an action tag: the same thing?
- **Sleep:** is it something else than resting? Do all nomads sleep at night?
- **Seasons and biomes:** what changes with a season, and how do the tribe's actions influence weather or daylight?
- **Pets and cooking** are named in the GDD: how do they work?
- **Genes and knowledge do nothing yet.** Traits should give strengths and weaknesses (GDD): in what way? What should knowledge change? A nomad's traits get hidden from the player only once they do something (user, 2026-12-23): what reveals one?
  The small personal difference in hunger and thirst (MS2) will later "tie into each nomad's traits, knowledge and personality" (MS1 review).
- **Wood and rock** will be used for campfires. Which other objects can nomads craft from them?
- **Weather doesn't touch nomads.** Should rain make them Wet, or snow Cold? In MS1 only terrain does (desert, wetland, bog, snow). The weather types (rain, snow, storm, sand) come from the art plan.
- **Memory:** which decisions will nomads base on it, and how does a memory become tribal knowledge? (MS1 only stores and shows memories)
- **Bodies:** do other nomads react to them, now that grief exists in the GDD?
- **Random events:** which come first? Examples in the GDD: "a lost wanderer, a suspicious patch of mushrooms or a particularly affectionate beast".
- **Light:** can nomads carry it?
- **Danger:** there will be combat, shelter and escape (GDD). Who fights whom, how much does the player steer it, and what is a shelter?
- **Orders:** can the player queue several, or steer by holding the mouse? (open in the GDD)
- **Poisoned, Burned, Insane, and disease:** what do they do to a nomad?
- **Four-legged nomads:** what happens to the arm slots? Are "extra limbs" (4 slots) still wanted?
- **Resources:** plants "may or may not grow back" (GDD). What decides it? In MS3 they always do while the tribe is away.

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
- [x] The user's review of the bible and answers, 2026-12-22
- [x] GDD, exports of 2026-12-22 and 2026-12-27 (only "Game Loops" is new). After a new export: compare it with the bible, and bring only the differences here
- [x] `Notes/design-briefs.md`
- [x] "Planned" and "Terms" in `Notes/producer/board.md`
- [x] Every note under "Game features" and "Art" on the agent board, the away log of 2026-12-22 (since deleted)
- [x] The seven deleted logs and specs, read from git
- [x] The user's naming rule (nomads, resources), checked against the message of 2026-12-19
- [x] Extra: the user's own messages in ten T3 threads, because the notes mostly paraphrase them. Not read completely: "Producer | Claude (2)" (only the batch 2
  brief and answers), parts of "Producer/Advisor | Codex", "Lead Producer | Claude" and "Unit size and multi-unit control", and the small fix-round threads
- [ ] The video in the `Captures` folder next to the GDD: not watched
