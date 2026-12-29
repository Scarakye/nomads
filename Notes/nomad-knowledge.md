# Nomad knowledge

Status: **built.** Learning is based on work, active effects and deliberately watching another nomad.

## What the user asked
Each nomad gains a **knowledge tag + % experience** when it works with a resource, a point of interest (yellow
cylinders in Lvl_Gym) or experiences a status effect. Proof: text list at the left edge, below genetic traits, selected nomads only.
Rules (user): experience grows **per second spent**, amount tunable **per knowledge entry**, caps at 100 %. Labels only.
One tag per resource type / per point of interest / per status effect, created the **first time** the nomad touches it.

## What exists (`Source/nomads_v1/Knowledge/`)
- `UNomadKnowledgeComponent` (ActorComponent). Entries = `{Tag, Experience 0-100}`, in order of first contact.
  - `AddExperienceTime(Tag, Seconds, Multiplier = 1)`: **the one call any source uses** (gain = Seconds × rule's ExperiencePerSecond × multiplier).
  - `GetExperience`, `HasKnowledge`, `GetKnowledge`, `GetDisplayName`, `BuildDisplayLines(OutLines)` ("Gather Plants 14%").
  - `OnKnowledgeChanged(Tag, NewExperience, bNew)` event.
  - Tuning (UPROPERTY, per Blueprint): `DefaultExperiencePerSecond` (1/60 = 1 % per minute), `Rules` map (per-tag speed + display name), `bLearnFromGathering` and more (see "Where to tune").
  - **Gathering is automatic**: each 0.2 s tick the component checks the owner unit: state `Unit.State.Gathering` + has target + in
    reach → adds time to the tag of the target's resource type. No change needed in StateTree tasks.
- `NomadsKnowledgeTags.*`: native tags `Knowledge.Gather.{Plants,Wood,Water,Rock}`, `Knowledge.Status.{Tired,Hungry,Thirsty,Cold,Hot,Wet,Poisoned,Burned,Insane}`;
  `NomadsKnowledgeTags::ForResourceType(Type)`. Any other `Knowledge.*` tag added in Project Settings works too.

- **Panel list:** the component implements `INomadsSidePanelSource` (order 100, title "Knowledge", one line per entry,
  e.g. `Gather Plants 14.0%`). The HUD shows it in the Knowledge tab of the info panel (bottom-right) for the last selected nomad.
- **Status effects:** polled every tick: while `UNomadsStatusComponent::HasEffect(E)` (away-b) is true, time is added to
  `Knowledge.Status.<E>`; `Knowledge.Status.Tired` while `Unit->IsTired()`. `bLearnFromStatusEffects` turns it off.
  (Polling instead of event binding keeps it independent of away-b's event signatures.)

## For other features
- To grant knowledge: `Unit->FindComponentByClass<UNomadKnowledgeComponent>()->AddExperienceTime(Tag, DeltaTime)` each frame the activity lasts.
- Every nomad has the component (`Unit->GetKnowledge()`).

## Learning rules
- `KnowledgeWorkedResource` checks state, target and reach. The component keeps the latest work target, tag and rate for other nomads to read.
- Two or more nomads gathering at the same actor earn the same flat shared multiplier (1.1). Status experience is unaffected.
- `Unit.State.Watching` learns from `GetWatchTarget()` within `WatchRange`. It earns a fraction of that worker's current rate, including the shared boost. A worker at 100 % still teaches.
- Display rounds down to one decimal by default so 100 % means full. Growing entries appear green with their activity.

## Where to tune (all on `BP_NomadsUnit` → Components → **Knowledge** → Details)
| What | Where (Details) | Now |
|---|---|---|
| Learning speed, own task and status effects | Knowledge → `Default Experience Per Second` | 0.016667 (= 1 % per 60 s; 0.033333 = 2x faster) |
| Speed or name of one knowledge | Knowledge → `Rules` (add row: tag → `Experience Per Second`, `Display Name`) | empty |
| Watch range | Knowledge → `Watch Range` | 500 cm |
| Watch share of the worker's gain | Knowledge → `Watch Exp Fraction` | 0.2 (20 %; 0 = no watching) |
| Shared-resource boost | Knowledge → `Shared Work Exp Multiplier` | 1.1 (flat for 2+ nomads) |
| Colour of lines growing right now | Knowledge → `Active Line Color` | (110, 230, 110) |
| Learn from gathering / status effects on/off | Knowledge → `Learn From Gathering` / `Learn From Status Effects` | on / on |
| Decimals in the knowledge list | Knowledge → `Display Decimals` | 1 |
| Update rate | Component Tick → `Tick Interval (secs)` | 0.2 s |

## Manual playtest (user, at normal speed)
- A gathering nomad's entry grows 0.1 % every ~6 s (1 % per minute).
- A nomad in the Watching state gets the watched gatherer's entry (e.g. "Gather Wood") and it grows 5x slower.
- Two nomads on one resource learn ~10 % faster each (too small to see by eye; the script checks it).

---

## Display and watching
- Watching is now a CHOICE: learning by watching only in `Unit.State.Watching`, from `ANomadsUnit::GetWatchTarget()`
  (while it works within `Watch Range`). Idle/wandering bystanders no longer learn. Behaviour side: `Notes/nomad-behaviour.md` "Batch 3, Item 7".
- Panel: entries growing right now are green (`Active Line Color`) with `[Doing]`, `[Doing] (Bonus: Shared)`, `[Watching]`, `[Affected]`.
- `IsTired()` now ≤ 25 % (was 30 %) → `Knowledge.Status.Tired` starts at 25 %.
- Shared boost unchanged (x1.1 flat).
