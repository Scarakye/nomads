# Design questions

What isn't settled. Owner: the Designer. A line leaves this page once the user has decided: into the design bible, a feature note, or out.
Decided on 2026-12-22: see "Bible review and design answers" and "MS1 answers" in `Notes/design-briefs.md`.

## For you to confirm
For the Designer: ask in short, plain sentences, one point each. The user found a table with many quick questions "too difficult for me to read".

Nothing now.

## Built without your decision
Agents chose these in batch 3. They stay as they are, and nobody should treat them as your decisions. The Designer asks about one only when it matters.
- Nomads learn from others only while Watching. They rarely watch, because they usually start gathering instead.
- Orders to move, meet and deliver, watching and work sites get boring about 1 time in 20 (MS1, `OtherBoredChance`). Gathering stays at 1 in 4.
- A nomad keeps watching while the other one rests.
- Before an order to meet, eat, drink or deliver, a tired nomad rests to 50 %. (That a necessary rest comes first is your decision; the number isn't.)
- After an order to deliver, a nomad goes back to gathering.
- A campfire gives light, but nomads can't do anything with it.
- You can't click the ground behind a tree's leaves.
- Every nomad gets a random morph on the map, and never the original colours.
- To look at in the playtest: is night dark enough, is night rain visible, and are the 60 older tufts of grass big enough? They got wider, not taller.

## Contradictions
None open.

## Gaps
The user knows these: "Future development, planned." Ask about one when its feature comes up.
- **A run:** is there anything to win, or is a long-lived tribe the goal? How does a new tribe learn from one that died out?
- **Life cycle:** how long does a nomad live, how does it find a partner, and what does a child inherit?
- **Tribe:** what do history, customs and trauma change in play?
- **Moving on:** which time-based challenges push the tribe to a new map? What happens to its stockpile and crafted objects? Can it go back?
- **Campsite:** what makes one place better than another, and what does keeping stockpile and campfire together give the player?
- **Genes and knowledge do nothing yet.** Traits should give strengths and weaknesses (GDD): in what way? What should knowledge change? A nomad's traits get hidden from the player only once they do something (user, 2026-12-23): what reveals one?
  The small personal difference in hunger and thirst (MS2) will later "tie into each nomad's traits, knowledge and personality" (MS1 review).
- **Wood and rock have no use.** Which objects can nomads craft from them?
- **Weather doesn't touch nomads.** Should rain make them Wet, or snow Cold? In MS1 only terrain does (desert, wetland, bog, snow). The weather types (rain, snow, storm, sand) come from the art plan.
- **Memory:** which decisions will nomads base on it, and how does a memory become tribal knowledge? (MS1 only stores and shows memories)
- **Bodies:** they stay on the map. For how long, and do other nomads react to them?
- **Random events:** which things "happen out of your control"?
- **Light:** can nomads carry it? Can the player place or feed a fire?
- **Danger:** what do neutral and hostile units do? Is there fighting? How else can a nomad die or be saved?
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
- [x] The user's review of the bible and answers, 2026-12-22
- [x] GDD, export of 2026-12-22. After a new export: compare it with the bible, and bring only the differences here
- [x] `Notes/design-briefs.md` and `Notes/producer/batch3-feedback-2026-12-22.md`
- [x] "Planned" and "Terms" in `Notes/producer/board.md`
- [x] Every note under "Game features" and "Art" on the agent board, `Notes/producer/away-log-2026-12-22.md` and `Notes/playtest-batch.html`
- [x] The seven deleted logs and specs, read from git
- [x] The user's naming rule (nomads, resources), checked against the message of 2026-12-19
- [x] Extra: the user's own messages in ten T3 threads, because the notes mostly paraphrase them. Not read completely: "Producer | Claude (2)" (only the batch 2
  brief and answers), parts of "Producer/Advisor | Codex", "Lead Producer | Claude" and "Unit size and multi-unit control", and the small fix-round threads
- [ ] The video in the `Captures` folder next to the GDD: not watched
