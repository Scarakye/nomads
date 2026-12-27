# Nomad knowledge

Session away-c, started 2026-12-20. Status: built, compiled, self-tested in PIE (2026-12-20), committed. Working proof; no polish.
**Batch 2 (slower rates, shared boost) and Batch 3 (watching is a choice, green growing lines) at the bottom replace parts of the first version.**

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
  - **Gathering is automatic**: each tick the component checks the owner unit: state `Unit.State.Gathering` + has target + in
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

## To do (order)
1. [x] Compile data side with the unit hook batched (one rebuild).
2. [x] Status effects; re-check against away-b's events (`Notes/nomad-status.md`), add time while an effect is active.
3. [x] Points of interest: simplest option: work sites (`ANomadsResource::IsWorkSite`) give the shared tag `Knowledge.Poi.WorkSite` instead of the resource-type tag (NOT one tag per cylinder; follow-up if wanted).
4. [x] HUD list via `INomadsSidePanelSource` (no HUD edit).
5. [x] `NomadsUnit.*` hook: `Knowledge` default component + `GetKnowledge()`.
6. [x] ONE rebuild + PIE self-test (see Test log).

## Assumptions / decisions
- First-version default 2 %/s, replaced by 1 % per 60 s (Batch 2); real values are the user's to tune.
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
- Status effects count as knowledge from the moment the effect shows (`HasEffect`), per second, at the default rate.
- Work sites give `Knowledge.Poi.WorkSite` (one shared tag), not one tag per yellow cylinder.
- Tired knowledge = stamina low (`IsTired`), since Tired is not in away-b's effects.

---

# Batch 2 (session knowledge-1, 2026-12-21)
Status: **BUILT + VERIFIED by PIE script, 17/17 checks passed** (2026-12-21, after behaviour-1's ST_Nomad edit; see "Batch 2 test log").
Not yet seen by a human: the one-decimal list on screen (manual playtest below).
Only `Knowledge/` touched (`NomadsKnowledgeComponent.h/.cpp`); no hooks requested; nothing else in the code base reads the old 2 %/s rate.
Shared (cosmetic): knowledge list lines now show one decimal ("Gather Plants 0.4%") in the panel (today the Knowledge tab, bottom-right).
Spec (batch 2): own task 1 % per 60 s · watching: an idle/wandering nomad within 500 cm of a
working nomad gains 20 % of the worker's exp, same tag (**replaced in Batch 3**: only a nomad that chose to watch learns) ·
shared: 2+ nomads working the same resource actor gain x1.1 each (flat).

## Decisions (tie-break: simpler option) — for review
- **K1** `DefaultExperiencePerSecond` 2 → **1/60** (0.016667). New `Rules` rows start at the same rate. Checked by name
  search: `BP_NomadsUnit` and `Lvl_Gym` don't override any knowledge value, so the new default applies everywhere.
- **K2** Status-effect exp (incl. Tired) uses that same default → also 1 % per 60 s (the spec's "unless the note says otherwise": it doesn't).
- **K3** "Working" = unchanged definition: state `Unit.State.Gathering` + has a gather target + within gather reach
  (walking to it doesn't count). Since MS2 T2 "in reach" is only the real gap to the resource's edge (`IsInGatherReach`), no longer "standing on its claimed spot". Work sites (yellow POIs) are resource actors too: they get the boost and can be watched.
- **K4** Shared boost = x`SharedWorkExpMultiplier` when **at least one other** nomad is working the same actor. Task exp only, not status effects.
- **K5** (replaced by Batch 3: state `Unit.State.Watching`, the chosen worker only) Watching: watcher state `Unit.State.Idle` or `Unit.State.Wandering`; worker is working (K3); distance ≤ `WatchRange`
  (3D, actor to actor). Gain = `WatchExpFraction` x **the worker's current rate** (incl. its x1.1), on the worker's tag. Creates the entry if new.
- **K6** (replaced by Batch 3) Several workers in range: the watcher learns from the **nearest** only (no stacking; "watches another nomad" is singular).
- **K7** A worker already at 100 % still teaches (watcher uses the worker's rate, not its capped gain).
- **K8** The list shows **one decimal** ("Gather Plants 0.4%"): whole numbers would sit at 0 % for a minute (5 min when
  watching), so the playtest couldn't see anything move. New `DisplayDecimals` (0 = old look). Rounded down, so 100 % means full.
- **K9** The component updates **every 0.2 s**, not every frame (Component Tick → Tick Interval): at 1 %/60 s a per-frame
  gain is so small that float sums lose up to ~25 % near 100 % at high frame rates; 0.2 s steps keep it exact and make
  the new scans 12x cheaper. The engine passes the real elapsed time to interval ticks (`FTickFunction::CalculateDeltaTime`), so nothing is lost.
- **K10** No hooks needed in behaviour-1's files: reads existing getters only (`GetUnitState`, `HasGatherTarget`,
  `GetGatherTarget`, `IsInGatherReach`, `GetKnowledge`). Each component stores "what I'm working on + my rate" each
  update; other nomads read that (≤ 0.2 s old). Scan = all nomads in the world (`TActorIterator`), fine for tens of nomads.

- **K11** (after the build) behaviour-1 added `ANomadsUnit::GetWorkingResource()`, the same "working" rule as Knowledge's
  file-local `KnowledgeWorkedResource`. Kept mine for now (built; switching = a rebuild). At the next full build, swap to
  `Unit.GetWorkingResource()` (one-line `.cpp` change) so the rule lives in one place.

## Dependency on behaviour-1 (FYI, no edit requested)
behaviour-1 confirmed (2026-12-21, after the build): no state tags changed; forced rest = `Unit.State.Resting`; eating/drinking
from a resource = `Unit.State.Consuming` (not Gathering, so no gather exp); `IsTired()` = stamina ≤ `TiredFraction` 25 % (so
`Knowledge.Status.Tired` starts at 25 %).
Knowledge reads the unit state tags `Unit.State.Gathering` and `Unit.State.Watching` via `GetUnitState()`.
If those change, watching or gather exp follow that change.

## Files (all `Knowledge/`, one header batch)
- `NomadsKnowledgeComponent.h`: new tunables `WatchRange`, `WatchExpFraction`, `SharedWorkExpMultiplier`, `DisplayDecimals`;
  read-only debug fields (Details panel, PIE) `TaskTag`, `TaskExpPerSecond`, `WatchedWorker`; private helpers. Defaults
  changed: `DefaultExperiencePerSecond`, `FNomadKnowledgeRule::ExperiencePerSecond`. No UPROPERTY removed or renamed.
- `NomadsKnowledgeComponent.cpp`: update split into own task (with shared boost) → watching → status effects (unchanged).
- Tags: unchanged.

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

## Test plan (after the Producer's build; PIE script; Editor slot via the Producer)
Script: `Notes/knowledge-tests/verify_batch2.py` (starts and stops PIE itself, saves nothing, returns a JSON receipt with
one PASS/FAIL per check; refuses to run if PIE is already running or the level isn't `Lvl_Gym`). Two `execute_python` calls:
1. compile it from disk (so the file on disk is what runs):
   `src = open(path).read()` → `r = eval(compile(src, path, "exec", flags=ast.PyCF_ALLOW_TOP_LEVEL_AWAIT), {})` → `await r`
   → return `json.dumps(sys.modules["knowledge_verify_state"].R)` (imports `ast`, `json`, `sys` at the top);
2. `import sys` + `await sys.modules["knowledge_verify_state"].main("measure")`.
Python notes: no gameplay-tag library is exposed here (`unreal.BlueprintGameplayTagLibrary` missing): read a tag's name
from `tag.export_text()` (`(TagName="X.Y")`), make one with `GameplayTag().import_text(...)`. Each call starts in a fresh
namespace: keep state in a `sys.modules` entry.
1. Readback on a PIE nomad: the values in the table above.
2. Speed-up for the test only: `Default Experience Per Second` = 1 on all PIE nomads (10 s ≈ 10 %); freeze stamina so nobody rests.
3. Solo: A works resource R ~10 s → ≈ 1.0 %/s.
4. Shared: B joins R → both ≈ 1.1 %/s; C joins → still 1.1.
5. Watching: W held idle 300 cm from solo A → W gets A's tag at ≈ 0.2 %/s; at 700 cm → 0; W busy → 0; A walking → 0;
   W near boosted A → ≈ 0.22; W between two workers → only the nearer one's tag grows.
6. Status: a Thirsty nomad's `Status Thirsty` grows at the default rate.
7. List: `build_display_lines()` shows one decimal.

## Batch 2 test log (2026-12-21, PIE in Lvl_Gym, script above, test speed-up 1 %/s)
17/17 PASS. Readback on a PIE nomad: 0.016667 /s, 500 cm, 0.2, 1.1, 1 decimal, tick 0.2 s. R1 = `BP_Rock_Big_C_0`,
R2 = `BP_Grass_C_46` (54 m apart). Rates (TaskExpPerSecond): 2 on R1 = 1.1 each, 3 on R1 = 1.1 each (flat), solo = 1.0.
10 s window, gain per s: shared 1.1025 · solo 1.0023 · watcher near solo worker 0.2005 · watcher near 3 shared workers 0.2205
(nearest only; stacking would be ≥ 0.44) · Wandering watcher 0.2005 · 750 cm away 0 · busy watcher 0 · status Thirsty 1.0023 ·
worker stops → its watcher 0 in 3 s. List text: "Gather Rock 25.0%". PIE stopped, `Lvl_Gym` not dirty, no log errors.
(The +0.2 % over expected = the 0.2 s update steps at the window edges.)

## Manual playtest (user, at normal speed)
- A gathering nomad's entry grows 0.1 % every ~6 s (1 % per minute).
- A nomad in the Watching state gets the watched gatherer's entry (e.g. "Gather Wood") and it grows 5x slower.
- Two nomads on one resource learn ~10 % faster each (too small to see by eye; the script checks it).

---

# Batch 3 (session behaviour-2, 2026-12-22) — built
- Watching is now a CHOICE: learning by watching only in `Unit.State.Watching`, from `ANomadsUnit::GetWatchTarget()`
  (while it works within `Watch Range`). Idle/wandering bystanders no longer learn. Behaviour side: `Notes/nomad-behaviour.md` "Batch 3, Item 7".
- Panel: entries growing right now are green (`Active Line Color`) with `[Doing]`, `[Doing] (Bonus: Shared)`, `[Watching]`, `[Affected]`.
- `IsTired()` now ≤ 25 % (was 30 %) → `Knowledge.Status.Tired` starts at 25 %.
- Shared boost unchanged (x1.1 flat).
