# Design briefs

The user's original feature briefs and answers. Text in quotation marks is the user's own words, copied unchanged from the old Producer log.
The bullets after each quote are the Producer's record of the user's details and answers. Later playtest feedback has changed some of these rules:
the feature notes say how things work now, this note says what was asked for.

## Genetics (2026-12-19/20)

"Support each nomad having a unique identity by implementing genetic traits."

- Slots per body part: head 3, left arm 2, right arm 2, left leg 2, right leg 2, tail 1, wings 1, passives 3, extra limbs 4.
- Mandatory (always filled at spawn): head 1, left arm 1, right arm 1, left leg 1, right leg 1. All other slots are optional bonus slots.
- Dummy trait pools based on animals (cat, dog, reptile...). Each body part has its own pool; a trait may be in several pools. A pool can mix animals.
- Trait kinds: **exclusive** (max one per body part, e.g. cat OR dog) and **additive** (any number, e.g. spiky). Same trait never twice on one part. Cat head + cat arm is fine. Effects: labels only.
- Bonus slots use thresholds, each with its own fill chance, e.g. bonus slots 0-2 = 100 %, 3-5 = 50 %, "and so on". Must be data/editable (UPROPERTY): modifiers will later change slot counts and chances.
- Proof: selecting nomad(s) lists each selected nomad's traits (slot used + trait) in a text widget at the left edge. Multi-select: list only selected nomads (no special trigger).
- Assumptions (Producer, from reading the brief): mandatory slots get an exclusive trait; display list capped for many selected nomads.

## HUD (2026-12-20)

"* Move all info panels to the right edge of the screen
   * Rearrange the existing info panels so that Knowledge appears before Genetic Traits
* Near the top-left corner, add a button labelled 'Nomads' that toggles the Nomads List (positioned at the left edge). The Nomads List contains all nomads in the scene as interactable buttons.
   * When the player clicks on a nomad's name:
      * The nomad becomes selected, i.e. the selection ring appears, it can be issued an order, and its information (Knowledge and Genetic Traits) is displayed on the right side of the screen
      * The camera moves to focus on the selected nomad (this should be a smooth transition movement, not an instant snap)
* Only one nomad's information is displayed at a time. If multiple nomads are selected by box or shift+click, show the last one in the selection
* In the bottom-right corner of the screen, display the selected nomad's status widget, which contains:
   * Portrait of the nomad
   * Current task ("idle", "resting", etc.)
   * Current status effects and %"
- User answers: placeholder portrait (coloured square + name); names "Nomad 1..N"; smooth ~0.5 s camera pan to the nomad, no auto-follow (toggle later); list scrolls/updates/highlights selected, HUD clicks don't pass through to the world; cap panel height as safety net; build with **UMG widgets** (groundwork for restyling later); user is PRESENT: autonomous mode OFF for this session (ask before compile/Editor/PIE).

## Nomad Gen Tool (2026-12-20)

"I need an editor tool that supports both manual and random nomad generation. I'll use this tool to make future design decisions such as the number of body part slots, the number of traits in each pool, which traits are compatible with each other, etc. The goal is that I gain a better understanding of all the different possible nomads that can be generated, and both myself and Claude can use it for testing.
For the first pass, it should:
* Show a placeholder character model for the nomad (we don't have any real art yet)
* Contain a field for the nomad's name, which can be randomised or inputted manually
* Display all possible genetic trait slots that currently exist for each nomad
   * Clicking on a slot will display the full pool of traits for that slot
* Contain a 'Randomise All' button that fills all fields when clicked, respecting the existing probabilities for random chances
   * The current probabilities are also displayed and editable from this tool
   * The tool should accurately present a result that could occur in a real game"
- User answers: Editor Utility Widget (UMG); 3D preview of the nomad mesh + slot list; manual picking with invalid picks blocked + reason shown, exclusive and additive traits coloured differently; probability edits WRITE to the real config asset `DA_NomadGenetics`; pools/slots view-only (edit in next pass); placeholder syllable name generator; tool calls the SAME generation code as the game, exposed to Python for Claude's testing. User is PRESENT: not autonomous (ask before compile/Editor/PIE).

## Survival (2026-12-20)

"* Nomads can choose, or be ordered to drink water from the stockpile (patch of dropped off resources) to replenish Thirsty
* Nomads can choose, or be ordered to eat plants from the stockpile to replenish Hungry
* Nomads can choose to pick up water and/or plants from the stockpile and carry it with them. Currently this is just a random behaviour, but later there will be conditions to do so.
* If a Nomad is carrying water and/or plants, it can choose to drink or eat wherever it is.
   * It can also choose to give some water/plants to another Nomad that is Thirsty or Hungry
* A Nomad that is Thirsty or Hungry can request water/plants from a nearby Nomad that is carrying them"
- User answers: 1-4 yes (25 %/unit placeholder restore; act on own at threshold ~50 %, below player orders; order = right-click the stockpile, uses the higher need; separate personal supply, e.g. 2 water + 2 plants, random pick-up chance per stockpile visit). Display: add the nomad's inventory (haul + personal supply) to the STATUS WIDGET (hud-features' `NomadsHudWidget`/`WBP_NomadsHud`). Giving/requesting assumed as proposed (radius ~5 m, give 1 unit if holding >=2 or not in need, nearest carrier, no negotiation). Rebuild held until hud-features and nomad-gen-tool release the Editor.

## Status effects (2026-12-19/20)

"Support each nomad feeling like an individual being."

- Status effects besides tired: Hungry, Thirsty, Cold, Hot, Wet, Poisoned, Burned, Insane. Each has a 0-100 % amount. Shown in the debug text above the nomad's head.
- Applied when a nomad spends enough time on a task or inside an area.
- Proof: map areas that apply effects. Areas may contain resources/points of interest that add (a) bonus % chance and (b) a time-elapsed multiplier, when a nomad interacts with them. Existing points of interest must become selectable/interactable (reuse the Working state).
- Tuneable parameters in the relevant Blueprints.
- User answers (B): decay is optional per effect (flag on each effect's data); Hungry/Thirsty rise on their own slowly; "chance" = odds an effect starts at the time threshold, then amount builds while in the area; labels/numbers only (Tired exists already); points of interest = the **yellow cylinders** in Lvl_Gym from map generation (see `Notes/environment-plan.md`); areas = box volumes, one per effect.
- **Architecture decision (user: "healthier architecture for future scalability")**: A and B each add their own **ActorComponent** (`UNomadGeneticsComponent`, `UNomadStatusComponent`) plus data assets/structs; `NomadsUnit.*` gets only a minimal hook per feature (create component, one event/getter). Debug text above head and the left-edge list read from the components. Both can run in parallel; `NomadsUnit.*` edits are tiny and sequenced by the Producer (A first, B after A reports its NomadsUnit edit done); `NomadsHUD.*` is A's only; B uses the existing above-head debug text via a getter.

## Knowledge (2026-12-19/20)

"Support each nomad feeling like an individual being that lives its own life by implementing nomad-specific knowledge."

- When a nomad interacts with a resource or point of interest, or experiences a status effect, it gains a knowledge tag + % experience towards it (e.g. gathered plants -> "gathering plants" X %; burned -> "burned" X %).
- Proof: text on the left edge of the screen, **below the genetic traits** list.

## Batch 3 feedback (2026-12-22)

Card numbers = the batch 2 playtest page cards. User then LEFT (away mode ON, implement through, assume + log).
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

## Bible review and design answers (2026-12-22)

The user's corrections to the design bible, typed to the Designer:
"'What the game is': missing that the game is intended to be a roguelite. One "run" can be made up of many sessions, but a run is defined by the survival of the tribe. A single tribe can continue or die out completely, requiring the player to start a new tribe. Tribes inherit genetics, knowledge and traditions from their ancestors. Tribes may also learn from tribes that came before them (and died out). Pillars: Good. What it is, and what it isn't: Clarification - eventually, "unit" may include friendly units, neutral units and hostile units that are not nomads. Clarification - while there may be base building elements such as crafting permanent or semi-permanent objects that stay on the map, the tribe of nomads never stay in one place for too long. The vision is that many maps are procedurally generated and stitched together, and time-based challenges will incentivise or force the player to move the tribe to a new map. Principles: good. World and look: This is the vaguest area of direction in terms of visual style, that needs much more development. The game and tooling systems will be built and iterated upon more reliably, but all visuals could change in future. Vocabulary: All good, except that "Traits" will eventually have further subdivisions. Alongside genetic traits that influence creature anatomy and visuals (biological), there will also be genetic psychological traits (e.g. but placeholder: Thinker, Learner, Prefers manual work) in addition to personality traits that are formed by the nomad's experience (e.g. but placeholder: Lazy, Altruistic, Fearful) and may be partially but not entirely influenced by genetics or tribal knowledge."

Answers to the design questions. These say what the game should do, not when it is built.
| Topic | Decision | The user's words |
|---|---|---|
| What the player knows | In natural play, places and resources stay unknown until a nomad has seen them, and a nomad's traits until they were noticed in play. A cheat shows everything. Hiding traits waits "until traits do something" (2026-12-23) | "A for debug/cheats, B and C for natural gameplay" |
| Night | Nomads without an order stay near light. Orders still send them into the dark | "B, for now, though in future some nomads may be comfortable in the dark" |
| 100 % hungry or thirsty | The nomad collapses. Another nomad can save it with food or water. If nobody does, it dies | "B, and in future there will be many more ways to die (or be saved)" |
| Bars above nomads | Later: bars only for selected or hovered nomads and urgent needs, or no bars at all, with posture and animation instead. Now: as built | "A was implemented for testing purposes. The long-term goal is B or C" |
| Ears and horns | An extra body part of their own in the genes, with one slot. Empty means Bare | "A" |
| Food from the stockpile | Eating straight from a plant stays as quick as it is | "A. The stockpile matters because future systems mean that nomads cannot move far away from it (e.g. hostile weather conditions, darkness, no resources within reach)" |
| Length of a day | 20 minutes. Built: 20 minutes (`DaySeconds` 1200) | "B. A full day at regular time scale is 20 minutes" |

Correction to the stockpile answer, later the same day: "Nomads can physically wander and move far away from the stockpile, but future game mechanics will incentivise the player to create the stockpile (and campfire) in a specific location, because keeping those things together in a specific location will benefit the player as their temporary base in that map. However, there will never be a strict rule that nomads cannot leave the campsite."

"Go with your recs for the rest" settled these:
- Right-click on the stockpile with a loaded nomad: deliver first, then eat or drink if it is hungry or thirsty. Built: it only delivers.
- Camera: the perspective camera that turns and tilts stays (the GDD said orthographic).
- Nomads are creature hybrids, on two or four legs (the GDD said humanoid). The world is grounded, the nomads may be colourful.
- No duplicate nomads: add a check when nomads get children.
- Watching stays as built. Gathering, work sites and status effects all keep giving knowledge.
- Points of interest share one knowledge entry until real ones exist.

## MS1 answers (2026-12-22)

The user's list and answers, word for word: `Notes/milestones/M1-first-milestone.md`. These are the design decisions in them.
| Topic | Decision |
|---|---|
| Boredom (which actions: see "Action tags and boredom") | Nomads can get bored of orders too, "unless the order is directly addressing a need". "Boredom breaks the player's order, but this should be logged. Eventually there will be visual and audio feedback to reinforce what has happened" |
| Night | A nomad with a gathering order keeps working in the dark. A very hungry or thirsty one goes into the dark if there is nothing in the light |
| Rescue | Nearby nomads help by themselves, or the player sends one. A rescue interrupts everything else, the player's order too, and the nomad resumes the order afterwards (MS1 review, 2026-12-23). Without help, a collapsed nomad dies after 3 minutes |
| Death | The body stays on the map |
| Names | Nature words, such as Reed or Ember |
| Fog | A place goes fully dark again when no nomad is there, "unless the fog is in memory" |
| Memory | Nomads remember places they have seen. Later they decide from their memories, and "some memories can become tribal knowledge" |
| Terrain | Desert causes Hot, wetlands Wet, bog Poisoned, snow Cold |

## Action tags and boredom (2026-12-23)

The user, to the Designer:
"Change to boredom rules: every action a nomad can perform is tagged as autonomous or ordered (by the player). From there, a secondary tag indicates whether the action is survival, enrichment or forced. Survival means the nomad must take that action to address a direct urgent need. Enrichment means the action is not dependent on current needs or standing orders. Forced means the nomad is following a player's orders regardless of its current status, or that the nomad must complete an action (not survival) before following the player's order, e.g. deliver, or that the nomad is following the player's order despite necessary rests or meals (which take precedent). From there, a nomad can only become bored if its action is enrichment or forced"

How the Designer reads it (≈):
| | Survival: never boring | Enrichment: can bore | Forced: can bore |
|---|---|---|---|
| **Autonomous** | Eats, drinks or rests because it needs to. Gathers water while thirsty | Gathers, watches, meets or wanders by its own choice | Delivers its load first, because an order waits |
| **Ordered** | Ordered to do what it needs right now, such as drinking while thirsty | Doesn't occur: enrichment never comes from an order | Any other order: gather, move, meet, deliver |

Decided the same day ("Designer recommendations are ok", typed to the Producer):
- Rescuing another nomad is a survival action.
- A need counts as survival from 50 %.

Also: "show when nomad is bored using (bored) in relevant text displays".

The same action can have different tags at different moments: gathering water is survival for a thirsty nomad and enrichment for another.

## Left out of MS3 (2026-12-23)

The user's answers on the page "Left out of MS3: your decisions". The user picked the recommended option (★) each time:

1. Shading on nomads: "Keep the present look until an artist works on the style" (not: soft, two-tone)
2. Painted shapes on the ground: "Try it after MS3, on a generated map"
3. Rivers, and water in any shape: "Its own milestone, once generated maps work"
4. Better ground for snow, desert, bog and wetland: "Together with biomes, after MS3"
5. Longer limbs: "Leave it off"
6. Four-legged cat: "Decide when you plan body types"
7. Two old playtests (batch 3, weather panel): "Count them as approved"

## Campsite zone and Build menu (2026-12-27)

The user's words, unchanged, from the GDD ("Player Story - Starting a new Journey"):
> * When the player starts a new journey, their six randomly generated nomads spawn in the middle of the region (a region is technically a single map, and many regions make up the world).
> * In the player’s HUD, there is a ‘Build’ button. When clicked, it unrolls the options for (mostly) temporary sites that the player can designate to influence nomad behaviour. In future, there may be permanent buildings, but generally they are understood to only exist while nomads are occupying that region.
> * The first “buildings” the player should place are a Campfire and a Stockpile. The Campfire is important for nomads to gather at night, warm up if they need to, spend time with each and sleep. The Stockpile is where nomads keep the resources they’re already carrying and drop off new resources that are gathered during their stay.
> * Both the Campfire and the Stockpile generate a zone area around them when placed. For example: When a Campfire is placed, it designates an area with X radius around its centre that is marked as “campsite zone”. Within the campsite zone, nomads behave differently to outside the campsite zone (e.g. wandering freely vs. Intentionally exploring unknown areas).
> * In addition to the automatically designated campsite zones (from placing Campfire and/or Stockpile), the player has an option in the ‘Build’ menu to set boundaries for the campsite zone. Initially, there may not be a disadvantage to setting the campsite zone to cover the entire region, but eventually there will be multiple tactical reasons why this should not be done (e.g. instruct nomads not to wander outside of the designated zone because that would put them in danger).
> * Nomad behaviour: within the campsite zone, nomads will wander freely, rest or become idle wherever they want to, choose to perform tasks such as Watching or Gathering, eat/drink from the stockpile, withdraw from/deposit at the stockpile, haul resources to the stockpile, gather at the campsite at night, rest at the campsite, etc. It’s the safe area where safe actions can be performed (currently, that’s all actions that exist). Nomads will not exit the campsite zone unless ordered to. In future, there will be nomads with certain personality traits that lead them to explore outside of the campsite zone.
> * Expected path for the player who has started a new journey: build a campfire, build a stockpile, and set the campsite zone to encompass both buildings as well as nearby resources that nomads should autonomously gather from.
> * Player orders always override nomad behaviours — if the player instructs a nomad to leave the campsite to move or gather outside; the nomad will obey if no other need/instruction interrupts that order.

How the Designer reads it, with the answers below (≈). The build plan: `Notes/milestones/M4-campsite.md`.
- **For:** the player shapes where the tribe lives, without steering single nomads.
- **Player does:** presses "Build", designates campfires and stockpiles (free, at once, as many as they like), then paints the zone around them and
  the resources nomads should gather by themselves. The same brush erases.
- **Nomads do:** they build what was designated. A stockpile takes only work; a campfire first needs rock and wood, and later wood for each day it burns.
  They bring those to the campfire before anything goes to the stockpile.
- **Build orders:** they count as a player's order, but don't interrupt an order given directly to a nomad. Urgent rests, meals and rescues come first.
- **Who builds:** each site has a maximum number of nomads, with a default per kind of site. Left-click selects the site and shows the maximum, and the
  player can change it. With a nomad selected, right-click on the site adds that nomad.
- **Finding rock and wood:** first what is in the campsite. If there is none, nomads leave the zone.
- **One rule for everything, food and water too:** a nomad goes to what it sees or remembers itself. If it knows of nothing, it explores until it
  discovers some.
- **The fire runs out of wood:** it goes out, and burns again as soon as someone brings wood.
- **Removing a site:** always possible. What a removed stockpile held stays on the ground as loose objects: nomads can pick them up, but don't drop
  anything off there by themselves.
- **Zone:** each site makes a round one as soon as it is designated (radius: a setting). The painted area is added to those circles; it doesn't replace them.
- **Inside:** nomads do everything they do today by their own choice. **Outside:** on an order, for a build order as above, or for an urgent need or a rescue with no help inside.
  Afterwards they walk back in. Before anything is built, they roam anywhere.
- **Marking the whole region is allowed.** It gets a price later, such as danger.
- **When the tribe moves on:** campfires and stockpiles stay as remains, the zone ends. Every new region starts without them.
- **Must not become:** a wall, or base building.
- **Touches:** choosing a resource, delivering, wandering, watching, food and water, rescue, going to the light at night, generated regions, packing before a move.
- **Named in the text, not in the game yet:** sleeping, and warming up or spending time at the fire. Nomads rest, and at night they go to the light.
- **Later, says the user:** permanent buildings, personalities that explore outside, reasons to keep the zone small.

### The user's answers (2026-12-27, typed to the Producer; what each letter meant: below)
> 1. A
> 2. A
> 3. A
> 4. Designating sites is free and instant for the player. After designation, nomads move to execute the build. For stockpiles, no resources are needed, nomads simply "work" on the area to create a stockpile (30 seconds per slot). For campfires, nomads need to bring 1 rock and 2 wood (both tuneable) and then work on the area once all resources are delivered, for 30 seconds. For each day that the campfire burns, 1 additional wood is needed to burn for the next day. Nomads deliver to the campfire before the stockpile.
> 5. B
> 6. A
> 7. A
>
> GDD updates:
> All ★

As the user was asked, in the Producer's numbering and letters:
1 A: with an urgent need, or a rescue, and help only outside the zone, a nomad goes out, then returns · 2 A: after an order outside, it walks back in · 3 A: before anything is built, nomads roam anywhere · 4: their own rule, above · 5 B: as many campfires and stockpiles per region as the player likes · 6 A: paint and erase with a brush (letters differ from the Designer's list: there it was B) · 7 A: MS4 builds on MS3 as it is, MS3 feedback is fixed later.
"GDD updates: All ★": campsite = the whole zone · staying inside is a habit, never a wall · boredom can still break an order · after the tribe moves on, campfire and stockpile stay as remains, the zone ends · when a tribe dies: new nomads from the same tribe, or a new tribe (not in MS4) · "region" replaces "map" for one place.

**Second round (2026-12-27).** The Producer asked: 1 may nomads leave the zone by themselves for the rock and wood of a site or fire · 2 the wood runs out (A: the fire goes out, and burns again once someone brings wood) · 3 when a site's zone begins (A: as soon as it is designated) · 4 can a finished site be removed. The user:
> 1. Yes but only if there is no rock and wood within the campsite, and they do not know where rock and wood exists in fog of war. First they must move there to explore and discover the resources, then they can gather and use the. Build orders from the player have player order priority, so they override nomads' own decisions.
> 2. A
> 3. A
> 4. Yes, and if a stockpile is removed while it contains resources, the resources remain as loose objects on the ground (can be picked up but nomads won't automatically drop things off there)

**Third round (2026-12-27).** On the Producer's assumptions (at most 3 nomads answer one build order; a direct order isn't interrupted by a build order; urgent rests, meals and rescues come first; a nomad knows only what it has seen itself) and the Designer's question whether the fog rule also goes for food and water (A: yes, one rule for everything). The user:
> Assumptions
> - each build is selectable by the player (left click) and shows a default max number of nomads who are answering it. This default is tuneable to the specific build item. It can also be changed by the player. If the player selects a nomad and right clicks on the build item, the nomad is added.
> - all other assumptions are correct
>
> Design bible clash
> - A
