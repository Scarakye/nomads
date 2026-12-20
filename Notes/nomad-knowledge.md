# Nomad knowledge

Session away-c, started 2026-12-20. Status: built, compiled, self-tested in PIE (2026-12-20). Working proof; no polish.

## What the user asked
Each nomad gains a **knowledge tag + % experience** when it works with a resource, a point of interest (yellow
cylinders in Lvl_Gym) or experiences a status effect. Proof: text list at the left edge, below genetic traits, selected nomads only.
Rules (user): experience grows **per second spent**, amount tunable **per knowledge entry**, caps at 100 %. Labels only.
One tag per resource type / per point of interest / per status effect, created the **first time** the nomad touches it.

## What exists (`Source/nomads_v1/Knowledge/`)
- `UNomadKnowledgeComponent` (ActorComponent). Entries = `{Tag, Experience 0-100}`, in order of first contact.
  - `AddExperienceTime(Tag, Seconds)`: **the one call any source uses** (gain = Seconds × rule's ExperiencePerSecond).
  - `GetExperience`, `HasKnowledge`, `GetKnowledge`, `GetDisplayName`, `BuildDisplayLines(OutLines)` ("Gather Plants 14%").
  - `OnKnowledgeChanged(Tag, NewExperience, bNew)` event.
  - Tuning (UPROPERTY, per Blueprint): `DefaultExperiencePerSecond` (2 = 50 s to 100 %), `Rules` map (per-tag speed + display name), `bLearnFromGathering`.
  - **Gathering is automatic**: each tick the component checks the owner unit: state `Unit.State.Gathering` + has target + in
    reach → adds time to the tag of the target's resource type. No change needed in StateTree tasks.
- `NomadsKnowledgeTags.*`: native tags `Knowledge.Gather.{Plants,Wood,Water,Rock}`, `Knowledge.Status.{Tired,Hungry,Thirsty,Cold,Hot,Wet,Poisoned,Burned,Insane}`;
  `NomadsKnowledgeTags::ForResourceType(Type)`. Any other `Knowledge.*` tag added in Project Settings works too.

- **Left-edge list:** the component implements `INomadsSidePanelSource` (order 200, title "Knowledge", one line per entry,
  e.g. `Gather Plants 14%`). The HUD asks every selected nomad's components; no HUD edit.
- **Status effects:** polled every tick: while `UNomadsStatusComponent::HasEffect(E)` (away-b) is true, time is added to
  `Knowledge.Status.<E>`; `Knowledge.Status.Tired` while `Unit->IsTired()`. `bLearnFromStatusEffects` turns it off.
  (Polling instead of event binding keeps it independent of away-b's event signatures.)

## For other features
- To grant knowledge: `Unit->FindComponentByClass<UNomadKnowledgeComponent>()->AddExperienceTime(Tag, DeltaTime)` each frame the activity lasts.
- No class includes the component yet except via the unit hook (pending).

## To do (order)
1. [ ] Compile data side with the unit hook batched (one rebuild).
2. [x] (code written, uncompiled) Status effects; re-check against away-b's events (`Notes/nomad-status.md`), add time while an effect is active.
3. [x] Points of interest: simplest option: work sites (`ANomadsResource::IsWorkSite`) give the shared tag `Knowledge.Poi.WorkSite` instead of the resource-type tag (NOT one tag per cylinder; follow-up if wanted).
4. [x] HUD list via `INomadsSidePanelSource` (no HUD edit).
5. [x] `NomadsUnit.*` hook: `Knowledge` default component + `GetKnowledge()` (written, uncompiled).
6. [x] ONE rebuild + PIE self-test (see Test log).

## Assumptions / decisions
- Default 2 %/s, chosen so a few seconds of play visibly moves the number; real values are the user's to tune.
- Component creation lives in the unit (hook) so every nomad has one; other unit types can opt out.

## Test log (2026-12-20, PIE in Lvl_Gym, driven by Python)
- Build: succeeded (1 rebuild, Editor closed and relaunched).
- Status: all 12 nomads showed `Status Thirsty` / `Status Hungry` entries that rose with the status values (Thirsty 22 % -> ... shown in `build_display_lines`). OK.
- Gathering: nomad placed next to `BP_Grass_C_9`, gather order -> `Gather Plants 6%` after ~3 s (grass has 3 units, so it ran out). OK.
- NOT verified: the on-screen look of the left-edge panel (stacking under Genetics, selected-only). Checked by code only
  (`INomadsSidePanelSource`, order 200 vs 100). Needs a human look.
- Side finding (not mine): in this PIE run units could not path (`LogNomads ... gave up ... no reachable spot`, wander/gather
  orders from afar failed). Probably NavMesh not built after loading the level via Python; I teleported a nomad instead. Worth a manual check.
- Python tip: C++ out-array params come back as the return value (`k.build_display_lines()`), not as an argument.

## Assumptions / decisions to review
- Status effects count as knowledge from the moment the effect shows (`HasEffect`), per second, 2 %/s for everything.
- Work sites give `Knowledge.Poi.WorkSite` (one shared tag), not one tag per yellow cylinder.
- Tired knowledge = stamina low (`IsTired`), since Tired is not in away-b's effects.
