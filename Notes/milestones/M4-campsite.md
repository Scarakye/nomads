# Milestone 4 (MS4): the campsite

Status: running · branch `milestone/M4-campsite` · started 2026-12-27 20:59 UTC, on the user's "Then go".
Rules: `Notes/producer/milestones.md`. "Done when" is the Producer's draft for the user to correct. Numbers marked * are proposals to tune.
The user's answers and building rules, word for word: `Notes/design-briefs.md`, "The user's answers (2026-12-27...)". **The target list is final** (all questions answered 2026-12-27).
**Base:** the branch starts from `milestone/M3-third-milestone` (7 A: "MS3 as it is"). MS3 isn't approved, so it isn't merged into `main` for this.

**Goal:** the user's "Player Story - Starting a new Journey" can be played from start to end: six nomads in an empty region, the player designates a campfire and a stockpile, the nomads build them, the player marks the campsite zone, and the tribe lives inside it.

## Targets

### T1 · Build button and menu · Must | closed
Player sees: "When I click 'Build' in the HUD, the options unroll": Campfire, Stockpile, Campsite zone.
Done when:   the button opens and closes the menu; each option starts its tool; right-click or Esc stops a tool without giving nomads an order.
Your eye:    does the menu fit the HUD, and is it clear?
Don't:       no other buildings, no building costs.
Result:      needs your eye

### T2 · Designate a campfire and a stockpile · Must | closed
Player sees: "When I choose one, a preview follows the mouse. When I click, the site is marked there." Free and instant, as many as I like.
Done when:   the preview shows whether the spot is allowed; not on water, a slope, a resource or another site; the marked site is easy to tell from a finished one; removing it: T15.
Your eye:    does placing feel good?
Don't:       a marked site gives no light and stores nothing yet; generated campfires and stockpiles stay in the Gym.
Result:      needs your eye

### T3 · A journey starts with nothing built · Must | working
Player sees: "When I start a journey, six nomads stand in the middle of the region", with no campfire and no stockpile. The same in every region the tribe enters for the first time.
Done when:   checked on 50 generated regions: no site, nomads near the middle on walkable ground, water and plants reachable; without a stockpile nomads keep their load and nobody gets stuck; without a fire they get through the first night.
Your eye:    is it clear what to do first?
Don't:       no tutorial.

### T4 · The campsite zone · Must | testing
Player sees: "When I place a campfire or a stockpile, a zone appears around it."
Done when:   a circle around each (radius 15 m*); circles that touch become one zone; every site has its own from the moment it is designated, however many there are; the edge shows while the Build menu is open.
Your eye:    is the zone easy to see, day and night?
Don't:       the zone is never a wall.

### T5 · Mark the zone yourself · Must | closed
Player sees: "When I choose 'Campsite zone', I paint the area that belongs to it, and I can erase it."
Done when:   painted ground is added to the circles; erasing doesn't touch the circles; the whole region can be marked; the zone stays when the game speed changes.
Your eye:    does painting feel easy?
Don't:       no price for a large zone yet.
Result:      needs your eye

### T6 · Nomads live inside the zone · Must | working
Player sees: "Without an order, nomads wander, gather, watch and rest inside the zone. They only leave when I order it."
Done when:   over 2 game days nobody leaves by its own choice, except for an urgent need (80 %) or a rescue with no help inside, or a search (T14); an order leads out, and afterwards the nomad walks back in; with several stockpiles and fires it uses the nearest that fits; before the first site they live as today; a zone that changes under a nomad's feet doesn't stop it for good.
Your eye:    does it look natural, not like a fence?
Don't:       no exploring by themselves yet; boredom still breaks an order.

### T7 · Evenings at the campfire · Must | working
Player sees: "When night comes, nomads gather at the campfire and rest there."
Done when:   at night every free nomad in the zone goes to the nearest burning fire with room and sits or rests there, each with its own place; a nomad with an order carries on; in the morning they go back to their day.
Your eye:    does it feel like a tribe around a fire?
Don't:       no morale or friendships yet.

### T8 · The campsite when the tribe moves on · Must | working
Player sees: "What I built is left behind", and the next region starts empty.
Done when:   the zone ends when the tribe leaves; fires (out) and stockpiles are still there on the way back, as many as there were; unfinished sites are gone; packing before the move works with none, one and several stockpiles.
Your eye:    nothing.
Don't:       what grows, spoils and decays stays as built in MS3.

### T12 · Nomads build the sites · Must | testing
Player sees: "After designation, nomads move to execute the build."
Done when:   stockpile: no resources, 30 s* of work per storage slot (4 slots now = 2 min for one nomad). Campfire: 1 rock* and 2 wood* are brought first, then 30 s* of work. A build order has player order priority: it overrides what nomads chose for themselves. left-click selects a site, finished or not, and shows how many nomads answer it and the maximum; the maximum has a default per kind of site (setting, 3*), and the player can change it there with - and +; with a nomad selected, right-click on the site adds that nomad; who drops out is replaced and nothing delivered is lost; clicking a site shows what is missing and how far it is.
Your eye:    is it easy to follow what they are doing?
Don't:       no costs for stockpiles, no new resources.

### T13 · The fire needs wood · Must | working
Player sees: "For each day that the campfire burns, 1 additional wood is needed to burn for the next day. Nomads deliver to the campfire before the stockpile."
Done when:   the 2 wood of the build cover the first day; each further day (20 min) uses 1 wood*; a nomad carrying wood or rock that a campfire needs brings it there first, the rest goes to the stockpile; nomads also fetch wood from a stockpile for it; without wood the fire goes out and gives no light, and burns again as soon as somebody brings wood; every fire in a region counts for itself. Checked over 3 days with 1 and with 3 fires.
Your eye:    do you notice in time that a fire is running low?
Don't:       a fire doesn't collect more than it needs for the next day*.

### T14 · Search for missing rock and wood · Must | testing
Player sees: "If there is no rock or wood in the campsite, nomads leave it to explore, discover the resources, and then gather and use them."
Done when:   material inside the zone or in a stockpile is used first; none there: a nomad goes to a place it remembers, else it explores unseen ground until it sees some; it never walks straight to a resource nobody has discovered; afterwards it returns to the zone; nothing in the whole region: it stops after a while and the log says so.
Your eye:    does the search look like exploring, not like wandering lost?
Don't:       exploring only for a site or a fire (GDD: exploring by personality comes later).

### T15 · Remove a site · Must | working
Player sees: "When I remove a stockpile that contains resources, they remain as loose objects on the ground."
Done when:   any campfire or stockpile can be removed, finished or not; its circle leaves the zone, painted ground stays; loose resources keep type and amount and can be picked up; nomads never drop things off there; nothing gets lost or doubled; nomads on their way to it choose something else.
Your eye:    are loose resources easy to see?
Don't:       no refund for a campfire.

### T16 · Food and water must be discovered too · Must | working
Player sees: "One rule for everything": a hungry or thirsty nomad goes to what it sees or remembers, and otherwise explores.
Done when:   an undiscovered plant or pond is never the goal, not for a rescue either; a remembered one is; knowing none, the nomad explores (T14's search) and drinks or eats when it finds something; on 20 generated regions, a tribe without orders finds water and food in time, or the report says how often it doesn't.
Your eye:    is survival fair?
Don't:       hunger and thirst keep their speed; supplies, stockpile and asking others stay as they are.

### T9 · Warming up at the fire · Stretch | open
Player sees: "When a nomad is cold, it warms up at the campfire."
Done when:   Cold falls faster near the fire*; a cold nomad without an order goes there when the fire is in reach.
Your eye:    nothing.
Don't:       Cold gets no new effects.

### T10 · Sleeping at night · Stretch | open
Player sees: "At night, nomads lie down and sleep at the campfire."
Done when:   a tired nomad sleeps by the fire at night, wakes in the morning, and wakes for an order, an urgent need or a rescue.
Your eye:    the pose.
Don't:       no dreams, no penalty for a short night.

### T11 · The look of building · Stretch | open
Player sees: the menu's icons, the preview and the edge of the zone look like part of the world.
Done when:   T1, T2 and T4 use the art instead of their placeholders.
Your eye:    all of it.
Don't:       readability comes first.

## Lanes
| Lane | Targets, in order | Files | Waits for |
|---|---|---|---|
| World and zone (`Notes/campsite-zone.md`) | T4, T3, T15, T8 | `Campsite/NomadsCampsite`, `Campsite/NomadsCampSettings` + `DA_NomadsCamp`, `Resources/NomadsLooseResource`, `World/NomadsMap*`, `NomadsJourneySubsystem`, `Resources/NomadsResourcePatch`, `RTS/NomadsGameMode` | nothing |
| Build menu (`Notes/build-menu.md`) | first `ANomadsSite`, then T1, T2, T5, T12's panel | `Campsite/NomadsPaintedArea`, `Campsite/NomadsBuildTool`, `UI/NomadsBuildMenuWidget`, `UI/NomadsSitePanelWidget`, `UI/NomadsHudWidget`, `RTS/NomadsHUD`, `RTS/NomadsRTSController` | the shared headers; T5 for T4 |
| Behaviour (`Notes/campsite-behaviour.md`) | T12, T13, T8's packing, T6, T7, T9, T10 | `RTS/NomadsUnit.*` and its second code file, `AI/NomadsUnitStateTreeNodes.*`, `AI/NomadsGameplayTags.*`, `AI/NomadsSiteNodes.*`, `ST_Nomad`, `Status/NomadsStatusComponent.*` | the shared headers |
| Search and sites (starts at "go"; plan: "Split" in `Notes/campsite-behaviour.md`) | the site's logic (T12, T13), T14, T16, T6 in `Survival/` | `Campsite/NomadsSite.*` after the first build, `Search/*`, `AI/NomadsSearchNodes.*`, `Survival/*`, `Memory/*` | the shared headers |
| Codex (art) | T11: icons first, then the preview, sites and the edge | new assets only, below | the edge waits for T4 |

**First step, all four Claude lanes:** each writes only its own headers, with empty functions that return harmless values, and reports "headers ready". The Producer makes one build. Until then no other game code: test scripts and investigation only.
Header owners: Build menu `NomadsSite`, `NomadsPaintedArea` · World `NomadsCampsite`, `NomadsCampSettings` (all lanes' settings, also the maximum number of nomads) · Search `NomadsSearchComponent` · Behaviour Unit, tags, states. Names: the "interface" sections of the three plans; where they differ, Behaviour's list for `ANomadsSite` wins (`GetMissing(Type)`, `Deliver`, `AddWork`, `IsBurning`, `GetFuel`/`SetFuel`, `RemoveNomad`, `GetNomads`, `AddNomad(Unit, bByPlayer)`), and World adds `IsActorInside`.
**Settled by the Producer:** `NomadsSiteLook.cpp` (designate, find, finish, remove, see-through look) stays with Build menu; `NomadsSite.cpp` with fuel, progress, and switching the building stages and the low or out fire is Search's · site settings live in `DA_NomadsCamp` · Build menu is the only writer of the controller, the HUD widget and `NomadsHUD.cpp`, and adds World's one call there · Build menu writes `ANomadsSite`, Search and sites owns it after the first build · campfires and stockpiles that stand in a level (the Gym) make no zone and need no wood.

### Estimates (minutes: writing or making · Editor and builds · QA)
- Without waiting and fix rounds. Editor and QA times are partly guesses.
- **World:** 23 · 57 · 38 = 118. **Build menu:** 17 · 27 · 21 = 65. **Behaviour and Search, Musts:** 48 · 81 · 40 = 169, plus 27 unattended (T16 on 20 regions). **T9, T10:** 6 · 11 · 7 = 24.
- **Whole run (the Producer's guess):** 5 to 7 h, with fix rounds and the final regression. MS1 6 h 35 min, MS2 6 h 22 min, MS3 7 h 15 min.
- **Old checks that turn red on purpose:** T3 10 scripts, T16 2 certain and 10 possible, Build menu 0 (from reading, not run).
- **Codex T11** (without builds, queues, fixes): 27–48 · 13–23 · 12–22. Icons 6–10 · 2–4 · 2–3; preview 6–10 · 3–5 · 3–5; unfinished sites 7–13 · 4–7 · 3–6; zone edge 8–15 · 4–7 · 4–8.
  Claims (new assets only, no shared code or levels): `/Game/Nomads/UI/MS4/Build/T_*`, `/Game/Nomads/Environment/MS4/Build/` (`M_Preview*`, `SM_Site*`, `M_Site*`, `M_ZoneEdge*`), `Notes/art-ms4.md`.
  Needs from Build menu: icon sizes, four texture slots, both footprints and pivots, whether a spot is allowed, site state, selection, whether the menu is open; assets bound for the cook, placeholders kept until ready.
  Needs from World: the merged circles + painted boundary, ground heights or a mask with bounds, updates on edit, removal and travel. World owns the edge's geometry and material binding.

### Codex's art list (extended 2026-12-27 after the user's question, see "Briefs")
Each piece has an empty slot in the code first; an empty slot keeps the placeholder. A piece goes into the game once QA has passed the target it belongs to; it doesn't wait for all Musts.
| Order | Piece | For | Slot, made by |
|---|---|---|---|
| 1 | 5 menu icons | T1, T5 | Build menu widget, Build menu |
| 2 | building animation (loop, hands at the ground) | T12 | `BuildAnimation` on the nomad, Behaviour |
| 3 | campfire that is low on wood, and one that is out (cold ash, no flame), recognisable from the normal zoom | T13, T8 | `DA_NomadsCamp`, World; switched by Search and sites |
| 4 | loose resources on the ground, unlike a stored pile and unlike a growing one | T15 | `DA_NomadsCamp`, one mesh per resource type, World |
| 5 | placement preview and site, with 2-3 stages of building | T2, T12 | `DA_NomadsCamp`, World; stages switched by Search and sites |
| 6 | edge of the zone, day and night | T4 | from `GetZoneEdge`, World |
| 7 | sleeping pose and lying down (only if T10 starts) | T10 | `SleepAnimation` on the nomad, Behaviour |

**Settled for the art:** low and out = complete hearth meshes (182 cm span) without a flame; low: the code makes the existing flame and light smaller, out: it hides them · building stages are real meshes, `GhostMaterial` shows only until the first delivery or work · zone edge = a flat ribbon on the ground once `ZoneEdgeMaterial` is set (final inputs: `Notes/campsite-zone.md`).
**Codex's estimates** (making · Editor · QA, without waits): building loop 12–20 · 4–8 · 4–7; fires 9–16 · 4–7 · 4–7; loose set 10–18 · 4–8 · 4–8; stages 8–15 · 3–6 · 3–6; sleep 12–22 · 4–8 · 4–8.

## Left out on purpose (in the GDD, later milestones)
Nomads that explore by themselves · permanent buildings · regions that become barren or dangerous · seasons and biomes that change · combat, shelter, wild animals · morale, companionship, grief · disease · pets, cooking · random meetings · children and the next generation · several tribes in one save.

## Assumptions
- "30 seconds per slot" = per storage slot of a stockpile (`SlotCount`, 4 now). 30 s is the work of one nomad; two need half as long.
- Building and feeding a fire count as "ordered, forced" (action tags), because the player designated the site: a nomad can get bored of it, and another takes over.
- A build order overrides what nomads chose for themselves, but not another order the player gave a nomad directly. Necessary rests, meals and rescues still come first, as with every order.
- A nomad the player adds by right-click always joins: if the site is at its maximum, the maximum goes up by one.
- "Do not know where rock and wood exists": a nomad knows what it sees or remembers. What another nomad knows doesn't count yet.
- Loose resources are gathered like any resource, also by a nomad's own choice inside the zone.
- Worked out, not measured: at 3 min per gathered unit, 1 rock + 2 wood are about 9 min of gathering, shared by the nomads that help. A day is 20 min.

- Painting the zone needs many strokes, so the paint and erase tool stays on until right-click, Esc or another choice. Only Campfire and Stockpile return to the menu after a click.
- T2: "ground the nomads see or remember" = seen now, or within 5 m of a remembered resource. Bare ground they walked over and left goes black and takes no site. For the review (QA Q14).
- T2: a click on a spot that isn't allowed does nothing and the tool stays on, so the player can click again. For the review (QA Q15).
- T5: with no site and nothing painted there is no zone, and everywhere counts as inside. So a first painted patch without a site is the whole zone, and nomads live in it. For the review (QA Q16).
- Closed on 2026-12-27, the user's answers are under "Briefs".

## Timeline
- 20:59 "go" from the user. Lanes start with the shared headers.
- 21:04 all headers ready, build 1 started.
- 21:06 Codex, made but not yet in the project (`nomads_v1/Saved/MS4Art/`): 5 icons · `A_Biped_Build` (check facing and spacing in play) · hearths low and out (flame 0.5x for low; check for a gap above the log). They need an Editor turn to import, after build 1.
- 21:14 Codex also made the preview material, building stages and loose resources, same folder. Codex Advisor refreshed. Left: zone edge (after T4), sleeping pose (only if T10 starts).
- 21:15 build 1 (shared headers) ready, 12 min. Lanes start: World T4, Build menu T1, Behaviour T12, Search the site's logic. Editor order in the real project: Behaviour (`ST_Nomad`), World (`DA_NomadsCamp`), Codex (imports).
- 21:22 build 2 started: T1, T2, T3, T4, T5, T14, T15, T16, the site's logic and panel, T6 in `Survival/`. Without Behaviour's T12, which goes into build 3. All other code was written 6 min after build 1.
- 21:21 Codex's 17 assets are imported, bound to no slot yet; captures follow after build 2. **Commit with `git add -f`:** `.gitignore` hides `Content/Nomads/UI/MS4/Build/` and `Content/Nomads/Environment/MS4/Build/` (10 assets). `ST_Nomad` and `DA_NomadsCamp` are saved.
- 21:24 build 2 ready (first try failed on two missing includes in headers). Lanes test their own targets first, then QA: World and then Search in the test copy, Build menu in the real project. Behaviour finishes T12 and World applies T8 for build 3.
- 21:26 build 3 started: T12, T13, T8, 5 s pick-up. Codex's art checks are done; it waits for T4 to pass (zone edge).
- 21:27 build 3 ready, passed at once. Not smoke-checked, and **the test copy still holds build 2**: World was testing there, so whoever has the copy next runs `sync_test_copy.py` first. No target has been through QA yet.
- 21:28 Producer and lane Behaviour refreshed (memory over the limit).
- 21:29 T1, T2, T5 with QA. The lane's own test on build 2: 187 of 188; the red one is the empty `GhostMaterial`, which World sets to `M_PreviewSite` in `DA_NomadsCamp` once QA has passed T2.
- 21:35 build 4 ready, at the first try (42 s): T6, T7, rescue search, `AddNomad`, searches for a job or a rescue may leave the zone. The test copy still holds build 2, because Search's test started there seconds too early; Search refreshes it. Order in the copy: Search, Behaviour, World. QA tests T1 and T2 in the real project.
- 21:36 T4 with QA: World's own test 14 of 14 on build 2. Codex starts the zone's edge now instead of after QA; it goes into the game once QA has passed T4.
- 21:40 T1 and T2 passed QA, 104 of 104, no bugs. World binds the see-through preview. Search tests on build 4 in the copy, then Behaviour and World.
- 21:40 Codex's zone edge `M_ZoneEdge` is made and imported (gold dashes, readable at noon and midnight in a staged check). World sets `ZoneEdgeMaterial` once QA has passed T4, then checks painting and erasing, slopes, joins, and that it shows only with the menu open.
- 21:43 build 5 ready (27 s): a searching nomad kept turning back every 5 s, because `ST_Nomad` holds no `Unit.State.Searching` tag; the code sets it now. The site checks were green on build 4. QA tests T5 in the test copy, then Behaviour T12; Search and then World test in the real project.
- 21:44 site logic and T14 with QA: Search's test 20 of 20 on build 5. Still missing for T14: a build job that sets off the search; Search writes that test now. T14 closes only with it.
- 21:54 T5 passed QA, 42 of 42, no bugs.
- 22:00 T14's build-job test: 25 of 31. One game bug, for build 6 (Behaviour, `NomadsSiteNodes.cpp`): a builder the player added gives up searching and then waits outside the zone for good. The other red checks come from the test's setup, says Search; it runs again.
- 22:05 build 6 ready (26 s, after 3 min of waiting for QA's T14 test): a builder the player added goes back to its site after a failed search; nomads who stop short of their place at the fire try again. T12 with QA: Behaviour's test 30 of 30 on build 5. T6, T7 and rescue search: 23 of 24, the red one is the place at the fire.

## Ideas
None yet.

## Briefs
For all targets: `Notes/design-briefs.md`, "Campsite zone and Build menu (2026-12-27)", the user's words unchanged.
The user, 2026-12-27: "Forget the MS3 feedback for now, we'll move on to something different. I'd like you to read the new GDD file, specifically the sections called 'Game Loops' and 'Campsite Zone'. From that analysis, get the Designer to update the design bible and show me the plan for what to implement in the next milestone to achieve these targets."

**Answers before "go" (the user, 2026-12-27):** "1. A 2. A 3. A. Assumptions - gym assets ok - build tool: return to build menu after a click (i.e. expect the player to select a different build item) - RMB click on a finish stockpile still means deliver: yes. Then go"
What was asked: 1 A sites only on ground the nomads see or remember (T2) · 2 A coming back to old fires and stockpiles: they are the campsite again, circles return, painted ground doesn't, fires stay out until someone brings wood (T8) · 3 A picking up a loose resource takes 5 s per unit (T15) · "gym assets": campfires and stockpiles that stand in the Gym make no zone and need no wood · "build tool" (T1, T2): after a click on the ground the tool ends and the open menu is back; the Producer had proposed that it stays on.
**The user, 2026-12-27, just after "go":** "Have you considered art requirements for the above features, and that codex is available to create art?" Only T11's art was planned until then; "Codex's art list" under "Estimates" is the answer.
