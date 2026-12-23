# Nomads art Advisor handoff · 23 December 2026

MS2 build 3 (19:46 UTC) plus the saved art and T1 fix. The Producer confirms all 25 targets closed and committed locally. QA owns final regression. Lane C has no Editor slot, open fixes, pending deliveries or specialists to reroute. **Wait for the Producer, QA or designer.** Do not resubmit tests or resume earlier briefs from the claims table.

## Ownership and next action

- Resolve the current Producer and QA in the [live roster](../agents/roster.md). Check the [board](board.md), [MS2 status and original briefs](../milestones/M2-second-milestone.md) and [milestone rules](milestones.md) before new work. At handoff MS2 is running with autonomous Unreal, batch mode and the scheduled milestone watch on. Leave the existing watch in place.
- The Producer schedules work, assigns files and the Editor, controls the board, commits and assembles the review. Follow [roles](roles.md), [locks](locks.md) and `CLAUDE.md`. No Git or board writes by the Advisor. No Editor work without a fresh slot. If the watch reports a Claude limit, follow the usage handover in the milestone rules.
- The user chose GPT-6.3 Astra for the Advisor. Keep high reasoning effort. The outgoing Advisor gave its refresh reminder at 151 items. This transfer follows the Producer's eleven-note review. The incoming Advisor verifies its own ID, pin and roster row and sends readiness to the outgoing Advisor. The outgoing Advisor reports once to the Producer and stays available until routing is confirmed.

## What is ready to review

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
