# Nomads art Advisor handoff · 28 December 2026

**MS4 running, autonomous Unreal and batch mode on.** User “Then go” followed by “Have you considered art requirements for the above features, and that codex is available to create art?” [Milestone](../milestones/M4-campsite.md) has their answers under Briefs, claims under Estimates and the extended “Codex's art list”. Read [art progress](../art-ms4.md), [Build menu](../build-menu.md), [World](../campsite-zone.md), [board](board.md), [roles](roles.md), [roster](../agents/roster.md), [locks](locks.md), [milestone rules](milestones.md) including “When Claude runs out of usage”, CLAUDE.md and the Codex producer skill. Resolve live Producer and QA via roster. Routing transferred at 01:28 UTC. Never edit roster or producer board. No commits or asset bindings. The MS4 split authorizes assigned game fixes and real builds under locks. No new Advisor before next 160k dashboard cue.

## Current run

**01:28 UTC · refresh complete.** The lead and outgoing Advisor transferred ownership. Claude is back. The four Claude lanes rest. Check the current [split and Timeline](../milestones/M4-campsite.md), [roles](roles.md), [QA verdicts](../qa.md) and both folders' locks before new work. QA has the copy. Only the real project was assigned to Codex for builds, Editor and retests. Keep new scripts and drafts under nomads_v1/Saved. Do not edit the QA harness.

**01:36 UTC · build 13 synced.** [Objective results, changed files and evidence](../../nomads_v1/Saved/MS4Fix/results.md). A, B and C addressed. Build 12 fixed T16 and confirmed all three review suspicions. Build 13 fixed T9 full-seat interruptions, T10 automatic waking and T13 spare deliveries. T7 now tries an alternate seat and retries a premature player move once on a complete route. One missed return out of five completed standard moves on 12, plus one outbound miss. Four standard runs on 13 passed, as did the replay and the deliberately blocked return. The blocked nomad briefly chose gathering. The original missed return has no exact path trace. Avoid treating it as conclusively diagnosed.

**01:43 UTC · build 13 checks complete.** All 69 focused checks passed, including a separate [early arrival](../../nomads_v1/Saved/MS4Fix/Return/b13out.json) that triggered the player retry. Real Editor exited, both folders clear. Specialists finished. Review and independent QA go to Claude.

**D stays with the lead.** The assignment explicitly says "No asset bindings". T1 icons and T2 previews read back in play on 13. The zone edge, low and out fires, build stages, loose resources, BuildAnimation and SleepAnimation still need assigning, then checks of edge visibility during building, joins, corners, fire states, construction and wake blend. No changes to Collapse or the level. Claude handles review, QA and commits.

**Latest user instruction at 23:38 UTC, applies to all tests including step 5:** "I don't need gameplay based stats right now, because the game is still developing a lot towards its next milestone. You can streamline testing to only look for objective bugs". Focus on concrete correctness and repros. Skip statistical or balance runs and lengthy soaks unless necessary to reproduce a bug. Keep updates short and bug-focused.

**01:27 UTC · earlier pose work on 12.** Only Dead and Sleep saved and reloaded on top of 2e00d09. No bindings or Collapse changes. [Live death views](../../nomads_v1/Saved/MS4Art/PoseRevision/Install/views.png) and [reload](../../nomads_v1/Saved/MS4Art/PoseRevision/Install/verify.json). No clipping, but at 5° Cat/Rabbit muzzles clear the floor 5.39/5.54 cm, Dog 0.49. Sleep curls on side, checked compressed and offline only. See [art note](../art-ms4.md). No need to remake unless asked. The previous Claude-limit handover finished at 01:00, step 5 complete, 26 MS4 results and 31 old regression receipts in Saved/handover/Step5/. Claude owns QA, review and commits.

## Earlier MS4 art work

**21:26 UTC · routing confirmed.** Parts 1–5 saved and reloaded under the Producer's 21:16 grant. All [17 packages](../../nomads_v1/Saved/MS4Art/Install/packages.txt) reported. Producer knows the two Build folders are ignored. No bindings. Build 2 test copy [staged checks](../../nomads_v1/Saved/MS4Art/Visual/CampsiteChecks.png) complete and reported. Both art locks released. See [art progress](../art-ms4.md) and [MS4Art](../../nomads_v1/Saved/MS4Art/). Do not remake. No active QA requests of ours. MS3 feedback including pond on hold. The separate M4 Mac tester issue awaits their CrossOver log or DirectX 11 result. Windows DX11 passed 5/5, no native Mac package.

- **21:41 UTC · part 6 complete.** Producer cleared the edge at 21:36 after World's 14 checks. Saved and reloaded `M_ZoneEdge`, reported the ignored package and released the real Editor at 21:40:35. [Staged Gym comparison](../../nomads_v1/Saved/MS4Art/Edge/ZoneEdge.png) uses actual boundary points. World binds after T4 QA and checks live edits and joins. No active specialists or art locks. Parts 1–6 total 18 packages, 11 ignored by the Build folder rule.
- **Installation:** the Producer grants a real Editor slot for imports. Owners bind after gameplay QA and maintain cook references. Each new task uses a fresh native specialist after dash.py size. Read Unreal lessons, check locks and permissions. Save ONLY new assets under the accepted claims. Release and report promptly. World owns DA_NomadsCamp, no changes to existing assets or levels. No Editor access before grant.
- **Claims** under /Game/Nomads: UI/MS4/Build/T_* (Icons), Biped/Animations/A_Biped_Build (Motion) and A_Biped_Sleep, Environment/MS4/Campfire/ (Fire), Environment/MS4/Loose/ (Loose), Environment/MS4/Build/{M_Preview*,SM_Site*,M_Site*,M_ZoneEdge*} (Preview, Stages and edge). Scripts/drafts only under nomads_v1/Saved. Keep Notes/art-ms4.md current. Run dash.py start codex-advisor and done per part in same turn. Report each to Producer, proceed without waiting when unblocked. No questions to user. Use preview links early, distinguish offline, Editor and QA.
- **Decisions:** representative play view 55°/25 m, plus zoom and motion extremes. Existing site refs go in gameplay slots. Low fire at 0.5× contacted the log without lowering the effect in calm air. Check its apparent size after binding. Ground site selection must survive gaps. Stage 1 after first delivery/work uses its own material. Icons and selection need actual HUD and gameplay testing. Never claim game QA from staged results.

MS3 was build 14 in review before MS4. See [MS3 art](../art-ms3.md), [QA](../qa.md) and [review](../milestones/M3-review.html). No live wing lookup swap. Never repopulate DA_NomadGeneticsProof.

## MS2 reference only

Local evidence below is relative to `nomads_v1/Saved/`. The live Source and saved packages take precedence over drafts or install scripts under Saved. Use [QA](../qa.md) and the latest JSON for test details.

| Work | Result and decision for review |
|---|---|
| T5 and T22–25 | All 13 clips imported and passed gameplay checks. Compare distress, death, calling and rescue at far zoom. Check short muzzles on the shared eating/drinking gesture and interruptions on the two prop-free stockpile gestures. See [biped playback](../biped.md) and `MS2Anim/T5/T5_T22_T23_T25_T24_verify.json`. |
| T8 | QA 55/55. [Fog](../discovery-memory.md) fades inside the sight circle. The outer strip can look dark and still accept clicks. Review moving edges at night. See `MS2Fog/plane_reload/` and [outline comparisons](../look-dev.md). |
| T13 | QA 54/54. One barrel per occupied water slot with five levels. At the default capacity the 51st unit starts a second barrel. Confirm the intended appearance. See `MS2Stockpile/`. |
| T15 | QA 37/37. The extra hearth adds wind-bent particles without collision or another gameplay light. The three original fires remain for comparison. The designer chooses the look. See `MS2Fire/height_reload/RTS.png` and `night.png`. |
| T16 | QA 128/128. Four rooted pond reed markers and 15 work-site posts. Original collision retained. Check real click-to-work and overlapping status areas. See `MS2Markers/`. |
| T17 | QA 22/22. `BP_Water` uses `M_Water_Still`. The flowing material remains available. Gathering lowers the surface until empty. Cooking remains unverified. See `MS2Pond/reload/`. |
| T19 | QA 91/91. [Head sets](../art-extra-bones-plan.md) use a clean head and one reusable `HeadAccessory`. Bare leaves it empty. An absent selection preserves baked heads. Review family recognition, portrait framing and actual widget clicks. Historical player saves remain untested. |
| T20 | QA 57/57. The wing pair uses its own Chest attachment and lookup copy. Check tail overlap and the lack of outline on folded wings. Carry tests used real inventory without a visible load mesh. |
| T21 | The Producer closed the [Compact Cat proof](../art-quadruped-anatomy-plan.md) with a visual review item. Three QA runs each passed 101/103. The left hind paw slid 3.95–5.37 cm on the first step into the walk against a 2 cm limit. Watch from the side. The deliberate reset at 8.4 s is separate. |

## Where to tune

- `BP_NomadsUnit` → Unit → Animation holds the clip references. `UNomadBipedAnimInstance` owns playback and transitions. Editable clips are under `F:/3D Modelling/Projects/Nomads/Biped/MS2_Clips/`.
- `NomadsDiscovery` → Fog controls cell size and edge softness. `BP_ResourcePile` → Pile → Look holds `PileMeshes`, `WaterSurfaceMesh` and `WaterBandCount`. Max Amount sets capacity. See [fire and water](../art-ms1-fire-water.md) for the original controls.
- `DA_NomadBipedLookup` → Head Sets and `DA_NomadMorphs` → Profiles control fitted heads. See [genetics](../nomad-genetics.md), [Gen Tool](../nomad-gen-tool.md) and [morph implementation](../art-morph-implementation.md). Keep Dog Fan disabled on the shared lookup. `MS2/Wings/DA_DogFanStudy` uses Cycle on the copy.
- `MS2/Quadruped/LS_Q_CompactPass` plays 3 s standing, 2.4 s walking 240 cm, then 3 s standing. The placed player loops. The trio is noninteractive. Flight, inheritance and a quadruped parts library remain outside the proof.

Anatomy source notes and verification are under `MS2Anatomy/T19/`, `T20/` and `T21/`. For T21 use `repeat_manifest.txt` for the sequence and Gym and `Editor/repeat_verify.json` for the 28/28 authoring checks. Independent `QA/ms2-anatomy/t21_rerun1.json` and `t21_rerun2.json` take priority for paw slide. No further fix was requested.
