# Batch 2 spec (user briefs + answers, 2026-12-21)

Terms: "nomads" = units, "resources" = gatherables. Haul = carried units / CarryCapacity (supply excluded).
All numbers = tunable `UPROPERTY(EditAnywhere)` with a "Where to tune" row. Defaults below.

## Nomad behaviour: Gathering (session `behaviour-1`)
- Gathering is much slower: **60 s to gain 1 unit** (`GatherSecondsPerUnit` 60; was 1).
- **Haul slows movement:** speed = MaxSpeed x lerp(1.0 at haul 0%, **0.25 at haul 100%**) (user answer: floor 25%). Supply does not affect speed. `MinHaulSpeedFraction` 0.25 tunable.

## Nomad behaviour: Stamina and resting (`behaviour-1`)
- **Tired at 30%** (`TiredFraction` 0.30): label/state only, NO behaviour change yet (they do not rest at 30%).
- **Decide to rest at 10%** (`RestBelowFraction` 0.10), always, unless a player order is active.
- **0% stamina:** the nomad stops moving and rests even if ordered. The most recent player order is **queued**; it resumes at **25%** stamina (`ResumeOrderFraction` 0.25). With no queued order it rests to 100%.
- **Rest 0 to 100% takes 20 s** (regen 5%/s; `StaminaRegenPerSecond` 5 on the 0..100 scale; check what the existing scale is).
- Existing "tired first, orders still win" behaviour in `Notes/nomad-behaviour.md` is superseded by this.

## Nomad behaviour: Survival (`behaviour-1`)
- Nomads can **drink straight from a Water resource** and **eat straight from a Plants resource** (no carrying needed). User answer: **uses 1 unit per bite/sip** (resource Amount drops by 1, existing shrink/zero-removal applies); relief and time as today (`RestorePerUnit` 25, `UseSeconds` 1).

## Nomad behaviour: Knowledge (session `knowledge-1`)
- Own task: **1% exp per 60 s** (`ExperiencePerSecond` = 1/60; was 2/s).
- **Watching:** a nomad that watches another nomad performing a task within **X range** gains **20%** of the exp the worker gains. User answer: **only idle or wandering nomads** can watch (watcher is not busy). Range X = tunable, default **500 cm**. Same knowledge tag as the worker's task. Not while the worker is not working.
- **Shared resource boost:** when 2+ nomads work the same resource actor, each gains exp **x1.1** (flat, a third nomad adds nothing; `SharedWorkExpMultiplier` 1.1).
- Which tasks give exp: unchanged (gathering, work sites, status effects). The user's multi-select only ticked "Status effects (as today)": ASSUMPTION = keep all existing sources as today; ask the Producer if unsure. Status-effect exp also becomes the new slow rate unless the note says otherwise (log it).

## Character panel (session `portrait-1`)
- When a nomad is selected the panel's **portrait window shows a head-and-shoulders shot of that specific nomad's character model, posed 3/4, facing left.** User answer: a **live 3D view** of the first selected nomad (render target, plain backdrop, soft light), empty when nothing is selected; with several selected it shows the first. Must use the nomad's actual biped body (7-part assembly, `Appearance/`), so each nomad's own genes show.

## Rules for all
- Batch mode (`.claude/skills/producer/SKILL.md`, "Batch mode"; CLAUDE.md). No unrequested features. Max effort, latest models.
- Hot files: `RTS/NomadsUnit.*`, `ST_Nomad`, `BP_NomadsUnit`, `Lvl_Gym`: `behaviour-1` owns them; `knowledge-1` and `portrait-1` ask the Producer for small hook edits (or write the exact hook as a plan in their note and send it to `behaviour-1` via the Producer).
- Header changes: batch them, write code on disk, report "UNBUILT". The Producer runs ONE full build + smoke check for the batch, then each session verifies by script. No Live Coding for lasting changes.
