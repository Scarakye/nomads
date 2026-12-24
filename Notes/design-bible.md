# Design bible

Status: confirmed 2026-12-22.

The top-level direction of the game, decided by the user: what a future feature has to obey. Owner: the Designer, who changes it only with
the user's yes. How one feature works: its own note. Not settled yet: `Notes/design-questions.md`.

Each line ends with its source. **≈** = the Designer's or another agent's wording, not the user's.

## What the game is
- "A genetic creature-based RTS" and a roguelite: the player guides a tribe of nomads. (art chat; GDD; review)
- It is "largely RTS inspired, but simplified". (GDD)
- The nomads are the heart of it: "individuals" who live "a full life", and whose tribe carries on after them. (GDD)
- A run is "defined by the survival of the tribe". It can last many sessions. When the tribe dies out completely, the player starts a new one. (review)
- Tribes "inherit genetics, knowledge and traditions from their ancestors". They may also learn from earlier tribes that died out. (review)
- The tribe never stays in one place for too long. Many generated maps are stitched together, and "time-based challenges will incentivise or
  force the player to move the tribe to a new map". (review)

## Pillars
The names are the user's "ideas for pillars" (GDD). The explanations are put together from the rest of the GDD. (≈)
1. **Discovery & Learning**: the player has "godlike controls" but not "godlike knowledge", and discovers the world as the nomads do.
2. **Natural Behaviour**: nomads are "largely autonomous" and look after themselves. The game feels "surprisingly organic".
3. **Life Cycles**: nomads grow old, have relationships and children, pass on their genetic traits, and die.
4. **Survival**: nomads have needs, and "death is permanent".
5. **Lasting Impact**: a tribe has history, knowledge and customs, and new generations inherit them.
6. **Everyone matters**: every nomad is unique, with its own "strengths and weaknesses". There are no generic nomads.

## What it is, and what it isn't
- It is "surprisingly organic", "human feeling", and full of random events "out of your control". (GDD)
- It isn't "intensive strategy or micromanagement". (GDD)
- It isn't "big-scale, automated, grand expansion, overpowered". At most 50 units are on the map at a time. (GDD; body parts chat)
- It isn't a "base builder". Nomads may craft permanent or semi-permanent objects that stay on the map, but the tribe moves on. (GDD; review)
- It has no "skill trees". (GDD)

## Principles for every feature
- Nomads can live without the player: with no order, they choose for themselves. (GDD; batch 3 feedback)
- A player's order beats what a nomad chose for itself. (batch 3 feedback, ≈) Three exceptions:
  - Necessary rests and meals come first. (action tags)
  - "Boredom breaks the player's order". The player is always told: in the log now, later also by "visual and audio feedback". (MS1 answers)
  - Rescuing a nomad "interrupts any of their other actions", the player's order too. The nomad resumes the order afterwards. (MS1 review)
- Every action a nomad can perform has two tags: who started it (autonomous or ordered) and why (survival, enrichment or forced). A nomad "can
  only become bored if its action is enrichment or forced". New actions get their tags when they are designed. (action tags)
- Nomads learn by themselves and from each other, and they help each other. (GDD; briefs: knowledge, survival)
- Nomads differ: genes, personality and age will shape how each one behaves. (GDD; batch 3 feedback)
- "Uncovering new information is core gameplay." (GDD)
- The player sees only what living nomads see or remember. When a nomad dies, what only it knew is lost. (≈, confirmed 2026-12-23)
- The world tells the player what is happening before the UI does. The screen stays "clean and visually pleasing". (GDD, ≈)
- The stockpile and campfire together are the tribe's campsite: its "temporary base in that map". The player chooses where, and game mechanics
  will reward a good place and keeping them together. (review)
- Nomads can always go far from it: there will "never be a strict rule that nomads cannot leave the campsite". (review)

## World and look
The visual style is the least settled part and "needs much more development". "All visuals could change in future"; the game systems and tools are
the stable part. (review)
- "Grounded fantasy" with creature hybrids. (GDD)
- Nature-led, cartoony and hand drawn, with "vivid but soothing colours, bold shapes and strong patterns". Low-poly. (art chat; first brief)
- Never realistic, never "anime or manga", never stark. (art chat; first brief)
- "Readability of units and points of interest are very important." (art chat)
- Maps will be procedurally generated, with set pieces and tuning by hand, different heights and different biomes. (batch 2 art brief; first brief)
- Time of day and weather are part of the world. Night is "properly dark": without light, the map can't be seen. (GDD; night answer)
- Current art is a placeholder, cheap to replace with a human artist's work. (art chat; batch 2 art brief)

## Vocabulary
- **Nomad**: a unit of the player. **Tribe**: all of them together, across generations. (gathering brief; GDD)
- **Unit**: any character on the map. Later also friendly, neutral and hostile units that are not nomads. (review)
- **Resource**: something to gather. **Stockpile**: where nomads drop it off. **Campsite**: stockpile and campfire together. (gathering brief; brief: survival; review)
- **Haul**: what a nomad carries for the stockpile. **Supply**: its own food and water. (batch 2 brief)
- **Action tags**: (action tags)
  - **Autonomous**: the nomad chose it. **Ordered**: the player did.
  - **Survival**: the nomad must do it "to address a direct urgent need", its own or that of a nomad it rescues.
  - **Enrichment**: it doesn't depend on "current needs or standing orders".
  - **Forced**: it follows the player's order, whatever the nomad's status, or it must be finished before that order, such as a delivery.
- **Trait**: what makes a nomad different. Only the biological ones exist now; the others come later. (review)
  - **Biological** (genetic): its anatomy and looks. **Morph** is the one for colours and markings. (review; batch 2 art brief)
  - **Psychological** (genetic): how its mind works. Placeholder examples: Thinker, Learner, Prefers manual work. (review)
  - **Personality** (not simply inherited): formed by its experience, and partly, "but not entirely", influenced by genetics or tribal knowledge.
    Placeholder examples: Lazy, Altruistic, Fearful. (review)

## Sources
GDD = `I:\My Drive\GD Projects\Nomads\Nomads - GDD.md`, exported 2026-12-22, rough. Briefs, and review (the user's corrections of 2026-12-22) = `Notes/design-briefs.md`. Batch 3 feedback = "Batch 3 feedback (2026-12-22)" in `Notes/design-briefs.md`. MS1 answers = "The user's answers" in `Notes/milestones/M1-first-milestone.md`. Action tags = "Action tags and boredom" in `Notes/design-briefs.md`. MS1 review = "Briefs" in `Notes/milestones/M2-second-milestone.md`.
The rest was typed by the user in T3 threads, 19–22 December 2026: first brief ("Character, Camera, Controls"), gathering brief ("Unit state
system for nomads"), art chat ("Stylised creature art direction", "Producer | Chat GPT"), body parts chat ("Modular nomad body parts"),
batch 2 brief ("Producer | Claude (2)"), batch 2 art brief ("Producer/Advisor | Codex"), night answer ("Lead Producer | Claude").
