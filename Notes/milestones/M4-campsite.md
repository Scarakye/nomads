# Milestone 4 (MS4): the campsite

Status: review · branch `milestone/M4-campsite` · started 2026-12-27 20:59 UTC, on the user's "Then go".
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

### T3 · A journey starts with nothing built · Must | closed
Player sees: "When I start a journey, six nomads stand in the middle of the region", with no campfire and no stockpile. The same in every region the tribe enters for the first time.
Done when:   checked on 50 generated regions: no site, nomads near the middle on walkable ground, water and plants reachable; without a stockpile nomads keep their load and nobody gets stuck; without a fire they get through the first night.
Your eye:    is it clear what to do first?
Don't:       no tutorial.
Result:      needs your eye

### T4 · The campsite zone · Must | closed
Player sees: "When I place a campfire or a stockpile, a zone appears around it."
Done when:   a circle around each (radius 15 m*); circles that touch become one zone; every site has its own from the moment it is designated, however many there are; the edge shows while the Build menu is open.
Your eye:    is the zone easy to see, day and night?
Don't:       the zone is never a wall.
Result:      needs your eye

### T5 · Mark the zone yourself · Must | closed
Player sees: "When I choose 'Campsite zone', I paint the area that belongs to it, and I can erase it."
Done when:   painted ground is added to the circles; erasing doesn't touch the circles; the whole region can be marked; the zone stays when the game speed changes.
Your eye:    does painting feel easy?
Don't:       no price for a large zone yet.
Result:      needs your eye

### T6 · Nomads live inside the zone · Must | closed
Player sees: "Without an order, nomads wander, gather, watch and rest inside the zone. They only leave when I order it."
Done when:   over 2 game days nobody leaves by its own choice, except for an urgent need (80 %) or a rescue with no help inside, or a search (T14); an order leads out, and afterwards the nomad walks back in; with several stockpiles and fires it uses the nearest that fits; before the first site they live as today; a zone that changes under a nomad's feet doesn't stop it for good.
Your eye:    does it look natural, not like a fence?
Don't:       no exploring by themselves yet; boredom still breaks an order.
Result:      needs your eye

### T7 · Evenings at the campfire · Must | closed
Player sees: "When night comes, nomads gather at the campfire and rest there."
Done when:   at night every free nomad in the zone goes to the nearest burning fire with room and sits or rests there, each with its own place; a nomad with an order carries on; in the morning they go back to their day.
Your eye:    does it feel like a tribe around a fire?
Don't:       no morale or friendships yet.
Result:      needs your eye

### T8 · The campsite when the tribe moves on · Must | closed
Player sees: "What I built is left behind", and the next region starts empty.
Done when:   the zone ends when the tribe leaves; fires (out) and stockpiles are still there on the way back, as many as there were; unfinished sites are gone; packing before the move works with none, one and several stockpiles.
Your eye:    nothing.
Don't:       what grows, spoils and decays stays as built in MS3.
Result:      done

### T12 · Nomads build the sites · Must | closed
Player sees: "After designation, nomads move to execute the build."
Done when:   stockpile: no resources, 30 s* of work per storage slot (4 slots now = 2 min for one nomad). Campfire: 1 rock* and 2 wood* are brought first, then 30 s* of work. A build order has player order priority: it overrides what nomads chose for themselves. left-click selects a site, finished or not, and shows how many nomads answer it and the maximum; the maximum has a default per kind of site (setting, 3*), and the player can change it there with - and +; with a nomad selected, right-click on the site adds that nomad; who drops out is replaced and nothing delivered is lost; clicking a site shows what is missing and how far it is.
Your eye:    is it easy to follow what they are doing?
Don't:       no costs for stockpiles, no new resources.
Result:      needs your eye

### T13 · The fire needs wood · Must | closed
Player sees: "For each day that the campfire burns, 1 additional wood is needed to burn for the next day. Nomads deliver to the campfire before the stockpile."
Done when:   the 2 wood of the build cover the first day; each further day (20 min) uses 1 wood*; a nomad carrying wood or rock that a campfire needs brings it there first, the rest goes to the stockpile; nomads also fetch wood from a stockpile for it; without wood the fire goes out and gives no light, and burns again as soon as somebody brings wood; every fire in a region counts for itself. Checked over 3 days with 1 and with 3 fires.
Your eye:    do you notice in time that a fire is running low?
Don't:       a fire doesn't collect more than it needs for the next day*.
Result:      needs your eye

### T14 · Search for missing rock and wood · Must | closed
Player sees: "If there is no rock or wood in the campsite, nomads leave it to explore, discover the resources, and then gather and use them."
Done when:   material inside the zone or in a stockpile is used first; none there: a nomad goes to a place it remembers, else it explores unseen ground until it sees some; it never walks straight to a resource nobody has discovered; afterwards it returns to the zone; nothing in the whole region: it stops after a while and the log says so.
Your eye:    does the search look like exploring, not like wandering lost?
Don't:       exploring only for a site or a fire (GDD: exploring by personality comes later).
Result:      needs your eye

### T15 · Remove a site · Must | closed
Player sees: "When I remove a stockpile that contains resources, they remain as loose objects on the ground."
Done when:   any campfire or stockpile can be removed, finished or not; its circle leaves the zone, painted ground stays; loose resources keep type and amount and can be picked up; nomads never drop things off there; nothing gets lost or doubled; nomads on their way to it choose something else.
Your eye:    are loose resources easy to see?
Don't:       no refund for a campfire.
Result:      needs your eye

### T16 · Food and water must be discovered too · Must | closed
Player sees: "One rule for everything": a hungry or thirsty nomad goes to what it sees or remembers, and otherwise explores.
Done when:   an undiscovered plant or pond is never the goal, not for a rescue either; a remembered one is; knowing none, the nomad explores (T14's search) and drinks or eats when it finds something; on 20 generated regions, a tribe without orders finds water and food in time, or the report says how often it doesn't.
Your eye:    is survival fair?
Don't:       hunger and thirst keep their speed; supplies, stockpile and asking others stay as they are.
Result:      needs your eye

### T9 · Warming up at the fire · Stretch | closed
Player sees: "When a nomad is cold, it warms up at the campfire."
Done when:   Cold falls faster near the fire*; a cold nomad without an order goes there when the fire is in reach.
Your eye:    nothing.
Don't:       Cold gets no new effects.
Result:      done

### T10 · Sleeping at night · Stretch | closed
Player sees: "At night, nomads lie down and sleep at the campfire."
Done when:   a tired nomad sleeps by the fire at night, wakes in the morning, and wakes for an order, an urgent need or a rescue.
Your eye:    the pose.
Don't:       no dreams, no penalty for a short night.
Result:      needs your eye

### T11 · The look of building · Stretch | closed
Player sees: the menu's icons, the preview and the edge of the zone look like part of the world.
Done when:   T1, T2 and T4 use the art instead of their placeholders.
Your eye:    all of it.
Don't:       readability comes first.
Result:      needs your eye

## Lanes
| Lane | Targets, in order | Files | Waits for |
|---|---|---|---|
| World and zone (`Notes/campsite-zone.md`) | T4, T3, T15, T8 | `Campsite/NomadsCampsite`, `Campsite/NomadsCampSettings` + `DA_NomadsCamp`, `Resources/NomadsLooseResource`, `World/NomadsMap*`, `NomadsJourneySubsystem`, `Resources/NomadsResourcePatch`, `RTS/NomadsGameMode` | nothing |
| Build menu (`Notes/build-menu.md`) | first `ANomadsSite`, then T1, T2, T5, T12's panel | `Campsite/NomadsPaintedArea`, `Campsite/NomadsBuildTool`, `UI/NomadsBuildMenuWidget`, `UI/NomadsSitePanelWidget`, `UI/NomadsHudWidget`, `RTS/NomadsHUD`, `RTS/NomadsRTSController` | the shared headers; T5 for T4 |
| Behaviour (`Notes/campsite-behaviour.md`) | T12, T13, T8's packing, T6, T7, T9, T10 | `RTS/NomadsUnit.*` and its second code file, `AI/NomadsUnitStateTreeNodes.*`, `AI/NomadsGameplayTags.*`, `AI/NomadsSiteNodes.*`, `ST_Nomad`, `Status/NomadsStatusComponent.*` | the shared headers |
| Search and sites (starts at "go"; plan: "Split" in `Notes/campsite-behaviour.md`) | the site's logic (T12, T13), T14, T16, T6 in `Survival/` | `Campsite/NomadsSite.*` after the first build, `Search/*`, `AI/NomadsSearchNodes.*`, `Survival/*`, `Memory/*` | the shared headers |
| Codex (art) | T11: icons first, then the preview, sites and the edge | new assets only, below | the edge waits for T4 |

### The split since 2026-12-28 01:01 UTC (replaces the table above)
The user, 2026-12-28: "Claude tokens ran out for the five hour session. We should try to split work between Claude and codex so that tokens don't run out"
| Who | Does | Files |
|---|---|---|
| Codex Advisor and its specialists | (1) the bug "a hungry or thirsty nomad switches between going to the light and searching" (T16, `ShouldGoToLight`) · (2) bugs that review and QA find, in every target · (3) broken test setups of T3, T4, T6, T7, T8, T12, T15, then those tests again · (4) T11: binds the art when the Producer says that a target has passed | all of `nomads_v1/Source/`, one owner per file, the MS4 test scripts, `DA_NomadsCamp`, and the animation slots on the nomad |
| Claude small job (Producer) | reviews Codex's code, `git diff 7e08ab0 2e00d09 -- nomads_v1/Source` | none |
| Claude QA, fresh memory | judges Codex's result files; tests what Codex built or changed: T9, T10, T13, T16, T14 | its own scripts |
| Claude lanes World, Build menu, Behaviour, Search | **resting on purpose.** Started again only for a bug that Codex can't solve, one at a time, with `freshContext: true` | none |
Builds: Codex may build with `build.sh` when it holds the locks, and reports each build. Commits: the Producer. Few messages between agents: each one re-reads a whole thread.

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
- T8: "the zone ends" means that no site circle and no painted ground is left. The rule "no zone = inside everywhere" (T5) then holds in the new region too. For the review (QA Q16).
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
- 22:11 T14's build-job test green on build 6, all 5 cases; the builder who waited outside the zone is fixed. T14 now waits only for QA's own test.
- 22:13 T16's test on 20 regions now covers 2 game days instead of 1, because within 1 day only nomads that start out thirsty or hungry (0 to 40 % at random) can collapse; failures on day 1 are listed separately. That makes it 55 min instead of 27, or 28 as two halves. The trial on 1 region was clean: water after 9 min, food after 13 min.
- 22:26 T6 and T7 with QA: Behaviour's test 20 of 20 on build 6. QA on T12: 34 of 38, no game bug, the red ones are its own setup; it runs again. Open: in the rescue test (T16) the searcher gave up after 86 s, cause not known yet. T9 is written outside `Source/`.
- 22:32 The rescue search is a game bug: in 3 of 3 new games the searcher gives up after 78 to 176 s (limit 300 s) with water 56 to 74 m away. Suspect: `GetExploreGoal` (Search) tries 8 spots and then says that nothing is left. Would also affect T14 and hungry or thirsty nomads. **T14 and T16 stay open, T16's 20 regions wait for build 7.**
- 22:38 T3, T15 and T8 with QA: World's tests all green on build 5, no code changed. T12: a move order beats a building site (6 of 6); QA's order went to a point nobody can walk to, so it ended at once. No fix needed.
- 22:39 QA on T4, first run: 35 of 43. World's code for build 7 is ready: the zone's edge no longer climbs onto blocker boxes, fires and props. Build 7 waits for Search's fix. QA goes on with T8, T15, T3, T12, T6, T7 on build 6.

- 22:45 Claude limit until 2026-12-28 01:00 UTC. Codex takes over: T16, T13. Start with T16 because the rescue search fix gates build 7. The World test already running in the copy keeps its lock until exit.
- 22:46 World’s queued T3 QA script finished 13/13 on build 6 in the test copy (`Saved/Ms4World/verify_ms4_t3_qa.json`). Pre-launched checks continued after the limit.
- 22:48 Build 7 succeeded in 50 s with World's T4 ground fix and the T16 exploration change. Test copy still on build 6 during T12 QA. T16 rescue check started in the real project.
- 22:49 Pre-queued T12 QA on build 6: 38/41. Red: qa_bored_builder_leaves_the_site, qa_bored_builder_is_not_stuck, qa_other_takes_over_after_boredom. See `Saved/handover/Queue2245/ms4b_ms4_t12_qa.json`. T4's queued retry also started against old build 6, so it cannot verify the fix.
- 22:58 Pre-queued T6/T7 QA on build 7: 24/28, `Saved/handover/Queue2245/T6T7_225834.json`. Red: qa_t6_zone_changes_ran, qa_t6_urgent_thirst_may_leave_the_zone_or_is_served_inside, qa_t7_each_has_its_own_place, qa_t7_a_cold_fire_gets_nobody. A second queued run started in the copy.
- 22:59 T16 on build 7: short checks 70/70 (12 rescue, 33 build search, 5 exploration, 20 site and search), supplementary food and memory 14/14. Copy synced at 22:52. Two-day survival test started in the real project, regions 201–210. Evidence in `Saved/handover/T16/`.
- 23:04 Pre-queued T6/T7 retry on build 7: 19/24, `Saved/handover/Queue2245/T6T7_230409.json`. Red: qa_t6_zone_changes_ran, qa_t6_urgent_thirst_may_leave_the_zone_or_is_served_inside, qa_t7_two_fires_ran, qa_t7_a_cold_fire_gets_nobody, qa_t7_dawn_ran. Regions 211–220 started in the copy.
- 23:04 Behaviour to investigate after reset: in `Saved/handover/T16/food_and_memory_b7.log` around lines 2698–2711 an urgent night food search with distant fires alternated Searching and Wandering every 5 s. Food found in 31 s. Check `ShouldGoToLight` and search timeout. No change to Behaviour for this observation.

- 23:15 User extended this handover to unstarted targets too. Codex will finish T16 and T13 first, then take the remaining ready work in order. Keep one implementation owner per file. Review, independent QA and commits stay with Claude.

- 23:30 T16 handed back. Build 7, 20 regions over two days: 19/20 kept all six nomads alive. All tribes found food and water. Oak died of thirst on day one in region 217. No new deaths on day two. 119/120 survived. See `nomads_v1/Saved/handover/T16/t16_twenty_b7_summary.json`, `Notes/campsite-search.md`. No hunger or thirst tuning. Claude review, QA and commit pending. T13 next.

- 23:38 User narrowed testing to objective bugs. Focus on broken rules, crashes and reproducible failures. Skip balance statistics, long survival samples and soaks unless needed to reproduce a specific bug. T13 is checking leftover cargo after a fire delivery.

- 23:42 T13 handed back. Build 8 synced. Builders now deliver remaining wood to storage after supplying fire. `Saved/handover/T13/carrier_b8.json` missed the timing of a bag check, `placed_b8.json` verified the delivery at legal sites. Build 7 had three approach failures in forced setups, cause unresolved. Independent QA pending. All Musts now in testing or closed. T9 starts under the user's 23:15 extension.

- 23:49 T9 handed back. Build 9 synced, locks released. `Saved/handover/T9/verify_t9_b9.json` 11/12, t9_log_says_cold reads the walking reason after sitting replaced it. Same check during approach passed (`timing_b9.json` 12/12), full and distant fire checks passed (`reach_b9.json` 6/6). Original script unchanged. Review and QA pending. Advisor refresh at the dashboard cue before T10.

- 23:50 Live handover transferred to [Codex Advisor](t3-thread://v2/754b6b49-7cff-444b-973a-3ed86cd33d1e/mcp:launch:d9b17eec6ea0beecd8aba8e26597aeb3e574ab750b607290aa0451314eb20692). Producer to route through this Advisor and have the roster updated after the limit. T10 next, then objective bug checks. The outgoing Advisor forwards until routing is registered.

- 23:51 T10 started by Codex under the handover. Behaviour builds from build 9. Sleep pose produced separately, no bindings. Snapshot in `nomads_v1/Saved/handover/T10.diff` and `T10/before/`.

- 23:53 Build 10 succeeded, test copy synced. T10 gameplay checks next, with the sleep animation slot empty. Offline art in progress.

- 23:55 T10 build 10 found a loop at 20% stamina. A thirsty sleeper woke but resting kept interrupting the drink. Behaviour is fixing the conflict before another build. Sleep import waits for the final foot contact check.

- 23:56 Build 11 synced. T10 build 10 was 29/31, red thirst_need_met and hunger_need_met in `Saved/handover/T10/verify_t10_b10.json`. The rescue passed. Build 11 retest includes exhaustion and a missing supply.

- 23:59 T10 handed back. Build 11 passed 36/36 in the Gym, including urgent eating, drinking and rescue when tired. Waking for an order keeps compulsory rest. See `Saved/handover/T10/verify_t10_b11.json` and `Notes/campsite-behaviour.md`. The new sleep clip passed a separate Unreal reload in `Saved/MS4Art/Sleep/Install/verify.json`. Both folders synced. Gameplay used the seated fallback. Behaviour to bind after QA and check the wake blend.

- 00:00 UTC, 28 December. T11 open. Menu icon paths in code, preview assigned by World, zone edge still awaits T4 QA and World. All 19 art packages match between folders (`Saved/handover/T11/readiness_b11.json`), 18 already tracked. No bindings made. Step 5 starts in the test copy on build 11, objective bugs only.

- 00:03 T4 tested by Codex on build 11: 44/44, `Saved/handover/Step5/T4.json`. The ground fix was present. World still owns the art connection after QA review.
- 00:03 T8 tested by Codex on build 11: 26/39, `Saved/handover/Step5/T8.json`. Red: one_zone_ends_on_leaving, one_fire_is_out_and_dry, several_all_three_placed, several_before_has_5, several_trip0_count, several_trip0_same_places_and_stock, several_trip1_count, several_trip1_same_places_and_stock, several_trip2_count, several_trip2_same_places_and_stock, own_record_a_still_5, loose_made, loose_removal_kept_4_sites. One site was refused in setup and nomads took wood during the trip. Check the restored fire separately.

- 00:04 T15 tested by Codex on build 11: 15/16, `Saved/handover/Step5/T15.json`. Red: qa_t15_probe_is_in_the_circle_before. Incomplete. The probe is 16 m from both centres, beyond the 15 m radius. The 40 m stockpile was refused, then stock(None) stopped the run. QA to revisit setup.

- 00:04 T8 triage. The test counts the light source flag even when a lamp is hidden. The site hides the light and the light query checks visibility. No confirmed gameplay failure from that flag alone.

- 00:06 T3 tested by Codex on build 11: 13/13, `Saved/handover/Step5/T3.json`. Journey-start QA script.

- 00:07 T12 tested by Codex on build 11: 29/34, `Saved/handover/Step5/T12.json`. Red: qa_bored_builder_leaves_the_site, qa_bored_builder_is_not_stuck, qa_other_takes_over_after_boredom, qa_death_ran, qa_two_sites_ran. Incomplete. Two setup exceptions (None.x). The script sets WanderOffChance to 1 but OtherBoredChance to 0. Building uses OtherBoredChance, so these checks cannot establish a boredom bug.

- 00:10 T16 tested by Codex on build 11: 12/12, `Saved/handover/Step5/T16.json`. Rescue discovery and delivery, with the death timer held.

- 00:15 T6/T7 tested by Codex on build 11: 13/20, `Saved/handover/Step5/T6T7.json`. Red: qa_t6_zone_changes_ran, qa_t6_urgent_thirst_may_leave_the_zone_or_is_served_inside, qa_t7_each_has_its_own_place, qa_t7_nobody_on_the_fire, qa_t7_two_fires_ran, qa_t7_order_ran, qa_t7_a_cold_fire_gets_nobody. Shared 1/1, T6 5/7, T7 7/12. Three position exceptions. Thirst fell inside, the cold fire received wood, and AtFire includes walking. Check spacing after sitting.

- 00:15 T14 tested by Codex on build 11: 25/32, `Saved/handover/Step5/T14.json`. Red: a_map_still_has_rock_and_wood_to_find, a_fire_finished, b_map_still_has_rock_and_wood_to_find, c_map_still_has_rock_and_wood_to_find, c_still_finishes_the_fire, d_map_still_has_rock_and_wood_to_find, e_map_still_has_rock_and_wood_to_find. All five setups left no rock. QA to check the resource fixture.
- 00:16 T9 tested by Codex on build 11: 11/12, `Saved/handover/Step5/T9.json`. Red: t9_log_says_cold. Cold logged while walking in T9.log:2740, superseded by sitting at 2753 before the assertion.
- 00:17 T10 tested by Codex on build 11: 36/36, `Saved/handover/Step5/T10.json`. Independent rerun with seated fallback.
- 00:17 T13 tested by Codex on build 11: 13/14, `Saved/handover/Step5/T13.json`. Red: t13_fetches_from_the_stockpile. Objective cases only. Trace the source stockpile for the remaining check.
- 00:18 T15 tested by Codex on build 11: 9/9, `Saved/handover/Step5/T15remove.json`. World removal cases.
- 00:18 T8 tested by Codex on build 11: 11/11, `Saved/handover/Step5/T8pack.json`. Packing.

- 00:23 T13 triage. `Saved/handover/Step5/T13.log` lines 2744, 2753 and 2768 show two spare wood delivered, one wood fetched and brought to the fire. The fixture clears water and plants only and checks just one stockpile. The source of the wood is unlogged. QA to check all stores.

- 00:19 T8 tested by Codex on build 11: 6/6, `Saved/handover/Step5/T8move.json`. Moving on.
- 00:19 T12 tested by Codex on build 11: 6/6, `Saved/handover/Step5/T12orders.json`. Direct orders.
- 00:22 T15 tested by Codex on build 11: 19/22, `Saved/handover/Step5/T15retry.json`. Red: qa_t15_four_sites_and_a_keeper_placed, qa_t15_probe_is_in_the_circle_before, qa_t15_nothing_lost_or_doubled_overall. Completed the previously blocked cases. Failed forced placements, 16 m probe and one wood used at the fire (T15retry.log:2721). Check the path to a legally placed store.

- 00:23 T12 tested by Codex on build 11: 40/41, `Saved/handover/Step5/T12retry.json`. Red: qa_other_takes_over_after_boredom. The other four prior failures did not repeat. QA to check the boredom setup.
- 00:25 T14 tested by Codex on build 11: 33/33, `Saved/handover/Step5/T14build.json`. All five build search cases.
- 00:26 T6/T7 tested by Codex on build 11: 24/24, `Saved/handover/Step5/T6T7base.json`. Behaviour cases.
- 00:26 T16 tested by Codex on build 11: 14/14, `Saved/handover/Step5/T16memory.json`. Food, water and memory cases.

- 00:27 T16 night interruption confirmed again on build 11. `Saved/handover/Step5/T16memory.log` lines 2723–2738 show Dew at 90% hunger alternating between going to the light and searching for plants four times, then finding food and eating. Behaviour to review ShouldGoToLight. The delivery check passed, the repeated interruption remains.

- 00:27 T12/T14 tested by Codex on build 11: 20/20, `Saved/handover/Step5/T12T14site.json`. Site and search.
- 00:27 T12 tested by Codex on build 11: 188/188, `Saved/handover/Step5/T12panel.json`. Includes 6/6 panel checks.
- 00:29 T14/T16 tested by Codex on build 11: 5/5, `Saved/handover/Step5/T14T16search.json`. Exploration cases.

- 00:29 T12 tested by Codex on build 11: 30/30, `Saved/handover/Step5/T12base.json`. Behaviour cases.
- 00:29 T4 tested by Codex on build 11: 10/14, `Saved/handover/Step5/T4base.json`. Red: unfinished_site_counts_too, touching_circles_join, sites_listed, any_number_of_sites. World fixture lacked its second site 28 m from spawn. Separate QA script passed 44/44.
- 00:30 T3 tested by Codex on build 11: 2/2, `Saved/handover/Step5/T3start.json`. Layout.

- 00:31 MS4 test copy slot released. 26 receipts in `Saved/handover/Step5/results_b11.json`, triage in `audit_b11.json`. Three T6/T7 cases stopped on invalid positions. No test edits. All testing targets stay with QA for disposition. Codex takes the test copy for old regression on build 11. If still running at reset, leave that lock to Codex until release.

- 00:51 Build 11 old regression still running under Codex in the test copy (QA lock since 00:31:27). At reset please leave that run in place until Codex reports release. Real folder free. T16, T13, T9, T10 handed back, T11 needs World after QA. Please update routing to the 23:50 Advisor. No commits or bindings by Codex.

- 01:00 Old regression by Codex on build 11 finished 00:59:57, 984/1022 passed, 37 failed, 1 skipped (morph.off_all_original). All 31 receipts fresh, no script exceptions. `Saved/handover/Step5/Regression/audit_b11.json` and `triage_b11.json`. Red by script: batch3: haul_bands, exhausted_walker_rests_then_resumes_at_50, order_breaks_watching | gather_anim: gather_Rabbit_WOOD | ms2_anat_t20: t20_150_random_rolls_never_give_wings | ms2_anat_t21: t21_no_nomad_has_wings, t21_gym_same_class_counts_as_before, t21_gym_same_placed_actors_in_the_same_places | ms2_anim: call_cDog_tRabbit_bDog_empty_handed_nomad_waits_and_calls, call_cDog_tRabbit_bDog_call_asks_for_looping_call_clip, call_cDog_tRabbit_bDog_mesh_plays_call_clip_the_whole_time, call_cDog_tRabbit_bDog_call_attracts_the_nomad_out_of_sight, call_cDog_tRabbit_bDog_caller_stops_calling_when_help_comes, call_cDog_tRabbit_bDog_helper_helper_reached_the_hand_over, call_cRabbit_tDog_bRabbit_empty_handed_nomad_waits_and_calls, call_cRabbit_tDog_bRabbit_call_asks_for_looping_call_clip, call_cRabbit_tDog_bRabbit_mesh_plays_call_clip_the_whole_time, call_cRabbit_tDog_bRabbit_call_attracts_the_nomad_out_of_sight, call_cRabbit_tDog_bRabbit_caller_stops_calling_when_help_comes, call_cRabbit_tDog_bRabbit_helper_helper_reached_the_hand_over, break_Dog_dead_target_keeps_dead_pose_beside_a_helper, break_Dog_target_dies_mid_hand_over_helper_leaves_rescue_clip, break_Rabbit_dead_target_keeps_dead_pose_beside_a_helper, break_Rabbit_target_dies_mid_hand_over_helper_leaves_rescue_clip | ms2_art_t15_fire: t15_present_Small_fire_keeps_flame_sprites_and_mesh, t15_present_Medium_fire_keeps_flame_sprites_and_mesh, t15_present_Large_fire_keeps_flame_sprites_and_mesh | ms2_art_t16_markers: t16_all_19_markers_and_4_reed_groups_exist | ms2_t4: without_anything_it_waits_close_by_and_calls, a_nomad_that_hears_the_call_comes, it_stops_calling_when_help_is_on_the_way, the_one_that_heard_it_rescues, too_far_to_hear, ordered_without_anything_goes_and_calls | ms2_t5_list: t5_click_pans_to_the_body | t3_t4: t4_ordered_away_another_starts_within_2s | t5t6_other: t6_deliver_order_is_dropped_partway_bag_unchanged.
- 01:00 waiting tests done. Test lock released, no Editors. QA to review red and doubtful checks including order_breaks_watching. No Codex implementation in progress.
- 01:01 Claude is back after 2 h 20 min (limit from about 22:40 to 01:00). Codex handed back T16, T13, T9, T10, all its locks are released. Build 11 is committed as `2e00d09`: not reviewed, not judged by QA. Old checks on build 11: `Saved/handover/Regression/audit_b11.json` and `triage_b11.json`. New split: "Lanes".
- 01:03 The user gave Codex a brief for the dead and sleeping poses ("Briefs"). Codex revises both clips offline next to the T16 fix, then reimports them between two builds. Real project: Codex (builds, imports, its retests). Test copy: QA first, Codex only when QA is not using it.
- 01:03 Claude's review of build 11's code: no certain bug, no conflict, no lost values. Three suspicions, not yet sent to Codex (they go together with QA's bugs), each to be confirmed before it is fixed: (1) T13, `RTS/NomadsUnitSites.cpp:364`: if the fire job ends while the builder is gathering, resting or eating, leftover wood may never go to storage · (2) T10, `RTS/NomadsUnitSites.cpp:138`: `CanBePickedForSite` doesn't exclude Sleeping, so a rested sleeper may be picked for site work at night · (3) T9, `AI/NomadsSiteNodes.cpp:533`: by day, with every warm place taken, a cold nomad may drop its work about every 30 s and give up again.

- 01:05 Build 12 succeeded in 48 s, real project. T16 urgent hunger and thirst searches each restarted twice in 7 s on build 11. Added a light-rule guard in NomadsUnit.cpp and testing again. QA lock kept test copy at 11.
- 01:17 QA's verdicts on build 11 (`Notes/qa.md`, "MS4 VERDICTS"). Passed and closed: T3, T4, T14. Passed, open until Codex has checked the review's suspicion: T9, T10, T13. Passed with one gap: T12 (nobody proved that a bored builder is replaced). T16: only the light and searching bug is left, seen at night in a nomad that remembers no food. Not proven, because the test setups broke: T6, T7, T8, T15. Old checks (984 of 1022): no new bug. Sent to Codex in one message: the bugs, the three suspicions, the setups, the art bindings.
- 01:17 The four resting Claude lanes are settled, so that the stall check no longer counts their old limit error as a stall.
- 01:36 Build 13 succeeded in 23 s and synced to the test copy. Codex reproduced all three review concerns on 12 and fixed T9 full warm seats, T10 automatic recruitment of sleepers and T13 interrupted leftover deliveries. T7 now retries a premature arrival and changes seats after repeated misses. At 01:43 all 69 focused checks passed. The blocked return still briefly chose gathering, original intermittent cause uncertain. Locks released. Evidence in `Saved/MS4Fix/results.md`.
- 01:44 Build 13 (01:36) is current in both folders. Codex: the light and searching bug (T16) is fixed. The review's three suspicions (T9, T10, T13) were all real and are fixed. T7: nomads try another place at the fire, and a player's move order gets one more try when it ends too early. All repaired setups are green (T4, T6, T7, T8, T12, T13, T15): `nomads_v1/Saved/MS4Fix/results.md`. Not known: why one nomad once came back late to the fire (T7, before the fix). Not reviewed, not judged by QA.
- 01:44 Started side by side: review of build 13's code, QA in the test copy, and the art bindings (T11) as a Claude small job, because Codex left them to the lead.
- 01:45 Review of build 13's code: the move retry, places at the fire, T10 and T16 are clean. Four small points on leftover wood (T13) and warming up (T9) are with Codex, which writes the fixes now and builds only after QA's report (build 14, together with QA's bugs).
- 01:55 T11: all art is in its slots (`DA_NomadsCamp`, `BP_NomadsUnit`) and checked in play, 39/39 (`Notes/ms4-art-tests/`; all slots were empty before: `values_before.json`). Pictures: `nomads_v1/Saved/MS4Art/InGame/`. For build 14, with Codex: the zone edge vanishes over water; a nomad seems to stand in the flames in one picture. For the review ("your eye"): the two stockpile stages look almost alike from the normal zoom; at night a sleeper is hard to recognise.
- 02:13 QA on build 13: all nine open targets passed, no bug (`Notes/qa.md`, "MS4 VERDICTS on build 13"). Closed: T6, T8, T10, T12, T15, T16. T7, T9, T13 and T11 stay open until build 14, because it changes them once more. Seen once in 6 group moves, cause unknown: one nomad stopped 7 m short. Codex has the "go" for build 14 (nine small points), the last one before the final regression.
- 02:14 Draft of the review page: `Notes/milestones/M4-review.html`. Before `dash.py deliver` with the title "MS4 review: play the campsite": fill in `<!-- FINAL-TEST -->` and `<!-- TIME -->`, check what build 14 changed, and check in the Editor that Lvl_Menu → Play → Start Journey works (guessed). Outdated lines to correct after build 14: `campsite-zone.md` (T15 unproven), `campsite-behaviour.md` (sleep pose unbound), `qa.md` (preview not see-through).

- 02:16 Build 14 succeeded in 30 s and synced to the test copy. At 02:22 Codex passed 91/91 focused checks, released all locks. Leftover wood and pond edge fixed, T8 census corrected. The Gym display crossed the fire. The 7.1 m group move remains unexplained. Evidence in `nomads_v1/Saved/MS4Fix/build14.md`. Claude has review and final regression.
- 02:22 Build 14 (02:16) is current in both folders, 91/91 of Codex's own checks green (`nomads_v1/Saved/MS4Fix/build14.md`). Fixed: leftover wood when a builder is released or interrupted (T13), the zone edge over water (T4, T11). Not real: the repeated path searches (T9); the nomad in the flames was the Gym's display cat on its track. Still unknown: the nomad that stopped 7 m short once. Review of the code and QA's final regression started.
- 02:24 Review of build 14's code: nothing to fix before the user's review. Can wait, for the next fix round: (1) `NomadsCampsite.cpp:264`: when a pond is drained, the zone edge can hang at the old water height until the zone changes · (2) `NomadsUnit.cpp:538`, suspected: a nomad that waits with leftover wood and sees a resource keeps the wood in its bag · (3) `NomadsUnit.cpp:674`: a stockpile nobody can reach is tried again and again, with a log line each time. No new build unless QA finds something that blocks playing; then these three go along.
- 04:08 Final regression on build 14 (02:22 to 04:06, QA): MS4 654/656, old checks 987/1022, no new bug, nothing that blocks playing. T7, T9, T11, T13 closed: **all 16 targets are closed.** The nomad "7 m short" had arrived and wandered off. Open, intermittent, only seen with two Editors at once: a nomad logs "Ordered: move to target" but never starts walking (`verify_ms4_t12_qa` 2 of 4 runs, alone 0 of 5). Menu, journey, travel, game over in the test copy: 42/42. Review page delivered, stall check off.

## Ideas
None yet.

## Briefs
**User, 2026-12-27 at 23:38 UTC:** "I don't need gameplay based stats right now, because the game is still developing a lot towards its next milestone. You can streamline testing to only look for objective bugs"

**User, 2026-12-27 during the Claude limit:** "You can also take targets that aren't started yet"

**The user to Codex, 2026-12-28, about 01:00 UTC (T10, and the dead pose):** "The "dead" pose should very flat with limbs splayed and face flat on the floor (face down or to the side). The "sleeping" pose should be curled up, looking comfortable, relaxed and on its side"
Scope: new versions of `A_Biped_Dead` and `A_Biped_Sleep`, same names. `A_Biped_Collapse` stays. `A_Biped_Sleep` is bound only after T10 has passed. For the review: both poses, "your eye".

For all targets: `Notes/design-briefs.md`, "Campsite zone and Build menu (2026-12-27)", the user's words unchanged.
The user, 2026-12-27: "Forget the MS3 feedback for now, we'll move on to something different. I'd like you to read the new GDD file, specifically the sections called 'Game Loops' and 'Campsite Zone'. From that analysis, get the Designer to update the design bible and show me the plan for what to implement in the next milestone to achieve these targets."

**Answers before "go" (the user, 2026-12-27):** "1. A 2. A 3. A. Assumptions - gym assets ok - build tool: return to build menu after a click (i.e. expect the player to select a different build item) - RMB click on a finish stockpile still means deliver: yes. Then go"
What was asked: 1 A sites only on ground the nomads see or remember (T2) · 2 A coming back to old fires and stockpiles: they are the campsite again, circles return, painted ground doesn't, fires stay out until someone brings wood (T8) · 3 A picking up a loose resource takes 5 s per unit (T15) · "gym assets": campfires and stockpiles that stand in the Gym make no zone and need no wood · "build tool" (T1, T2): after a click on the ground the tool ends and the open menu is back; the Producer had proposed that it stays on.
**The user to Codex, 2026-12-27, during the Claude limit:** 23:15 "You can also take targets that aren't started yet" · 23:38 "I don't need gameplay based stats right now, because the game is still developing a lot towards its next milestone. You can streamline testing to only look for objective bugs". So no survival counts, soaks or balance numbers, also not in the final regression, unless a specific bug needs one.
**The user, 2026-12-27, just after "go":** "Have you considered art requirements for the above features, and that codex is available to create art?" Only T11's art was planned until then; "Codex's art list" under "Estimates" is the answer.
