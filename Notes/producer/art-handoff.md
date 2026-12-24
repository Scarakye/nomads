# Nomads art Advisor handoff · 24 December 2026

**MS3 running, autonomous Unreal and batch mode on.** The designer chose “Go C then start ms3” from the phone. Resolve the current lead and QA from [roster](../agents/roster.md) before every send. Read [board](board.md), [MS3](../milestones/M3-third-milestone.md) including Lane C claims, [art progress](../art-ms3.md), [world interface](../world-maps.md), [roles](roles.md), [locks](locks.md), [milestone rules](milestones.md) including the Claude limit procedure, CLAUDE.md and the skill. No commits, board or roster edits. Dashboard via dash.py. No new Advisor before the refresh cue. All specialist work here used native helpers. Saved scripts are local, excluded from git.

## Current run

**04:52 UTC · Build 11.** All assigned art is saved. The Editor has been released and no specialists are active. The Producer coordinates all tests, builds and commits. Stay available for new QA findings and the user's pond choice. No new Advisor before the next dashboard cue. The outgoing Advisor arranges routing with the Producer. The user's no-roster-edit instruction still applies.

- [MS3 art](../art-ms3.md) holds changes, proof, tuning, limitations and QA. T10 wind fix round 1 passed 15/15 pictures with the bright-flame filter. [Same zoom](../../nomads_v1/Saved/MS3Fire/WindFix/reload/sameZoom.png). T9 Charcoal moving timing finished and reported, +0.62 ms median live versus discovery and fog off in Gym. No old-code comparison. T19 dawn and noon images are with the Producer. T11 and T13 passed. T26, T23 remains, ponds, reeds and fires have generated-map QA in progress. T23 memory handover during the Claude limit is complete, handed back at 02:41. Claude resumed at 04:00.
- T12 [MS3 pond ripples](../../nomads_v1/Saved/MS3Pond/review.html) delivered to Your Actions and shown inline. QA 27/27 and daytime picture check 6/6. Wait for the user via Producer, 1A keep / 1B shore lines back / 1C else. No change until answered.
- T16 QA 62/63. [QA evidence](../../nomads_v1/Saved/QA/ms3-art2/t16.json). A live change to the appearance component's lookup after rig construction leaves the previous wing pair visible. Rig.Build caches the lookup and allocates components once. Producer agreed no live swap feature and no code change. QA already has the correct compatibility re-test, populated lookup with empty WingSets and DogFan disabled **before construction**, seven base meshes counted, forced Fan gene but no pair. Do not dispatch it again. Await QA. Never repopulate DA_NomadGeneticsProof. The adjustable default is 20%.
- [Family ears](../../nomads_v1/Saved/MS3Ears/reload_1798079208060127100/LeafCrescent_close.png) T17 passed 174/174 with 35 profiles. [Compact Cat](../../nomads_v1/Saved/MS3Cat/capture/side_167.png) T18 passed 112/112, all paws below 2 cm. [Offline middle stride](../../nomads_v1/Saved/MS3Cat/walk.gif). Both already shown in chat. Portrait framing and the final look are human judgements.
- If a finding arrives, resolve current claims and routing. Use a fresh native specialist for each distinct production or Editor job. Keep scripts and drafts under nomads_v1/Saved. Before Editor access get an explicit slot from the current Producer, follow the locks and Unreal lessons, then release promptly. No unsolicited builds, commits, roster or board edits. No unrelated work.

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
