# Producer board

Source of truth for parallel sessions. Maintained by the Producer (`/producer`). Every session: read before editing,
only edit files you own. Last updated: 2026-12-19 23:35 (start-of-day check).

## Editor slot
- **Held by:** nobody (away-b released 2026-12-20; Editor running, Lvl_Gym open, PIE stopped)
- **Queue:** —

## Sessions
| Session | Feature | Owns (files/folders) | Editor? | Model | Status | Needs you? |
|---|---|---|---|---|---|---|
| [away-a](#local_b3bd6637-ac8f-4502-a178-fbfdb7fa4888) | Genetic traits | `Source/nomads_v1/Genetics/`, `RTS/NomadsHUD.*`, `Notes/nomad-genetics.md`, minimal hook in `RTS/NomadsUnit.*` (first) | slot | Sonnet | briefed (away) | no, user away |
| [away-b](#local_961417de-493e-4c13-956f-d4007997cd35) | Status effects | `Source/nomads_v1/Status/`, `Notes/nomad-status.md`, areas + yellow-cylinder interaction (`Resources/`, `AI/` minimal), `Lvl_Gym.umap` + new Status assets via Editor, minimal hook in `RTS/NomadsUnit.*` (after A's) | slot | Sonnet | briefed (away) | no |
| [away-c](#local_543e44cf-2238-4f06-90fb-b7e529914304) | Nomad knowledge | `Source/nomads_v1/Knowledge/`, `Notes/nomad-knowledge.md`, minimal hook in `RTS/NomadsUnit.*` (last) | slot | Sonnet | briefed (away) | no |

## Away protocol (all three)
- Editor slot: edit the "Editor slot" lines above; take it only if "Held by: nobody", release right after. Keep holds short; batch header changes into ONE rebuild per session; don't close the Editor while another session holds the slot.
- `NomadsUnit.*` / `nomads_v1.Build.cs` edits: tiny, one session at a time, in order A, B, C. Add a "Shared changes" line each time.
- Commit only your own files at safe points (explicit `git add <paths>`), message ends with the Co-Authored-By trailer; list commits in your report.
- Usage: if a limit stops you, the Producer resumes you at the 03:00 UTC reset with your next step.

Archived 2026-12-19: unit-states, unit-size, camera/controls, UE research, token research (all committed).

Paths are under `nomads_v1/` unless they start with `Notes/`.

## Shared changes
Format: date · what changed · who it affects · relayed?
2026-12-20 · away-c: `RTS/NomadsUnit.*` now has `Knowledge` component (`UNomadKnowledgeComponent`, `GetKnowledge()`); includes `Knowledge/` headers (uncompiled) · testing session · relayed? no
2026-12-20 · away-a: `RTS/NomadsUnit.*` now has `Genetics` component + `GetGenetics()` (edit DONE, B may edit next); `nomads_v1.Build.cs` got include paths `nomads_v1/Genetics`, `nomads_v1/SidePanel` · B, C · relayed? yes (Producer messaged)
2026-12-20 · away-a: new interface `INomadsSidePanelSource` (`SidePanel/NomadsSidePanelSource.h`): any component on a nomad that implements it gets a section in the left-edge panel of SELECTED nomads (HUD needs no edit; Genetics = order 100, Knowledge should use 200) · C · relayed? yes
2026-12-20 · away-b: `RTS/NomadsUnit.*` now has `Status` component (`UNomadsStatusComponent`, `GetStatus()`), status lines in the state label (`UpdateStateLabel`), `LabelLineHeight`; `Resources/NomadsResource.*` got `bWorkSite` (point of interest), `StatusModifiers`; `AI/NomadsUnitStateTreeNodes.cpp` Harvest handles work sites. (NomadsUnit edit DONE, C may edit next) · C (status events in `Notes/nomad-status.md`) · relayed? NO: held, usage pause (send at resume)

## Queue (waiting for files or the Editor slot)
0. **away-c**: needs the Editor slot after away-b for ONE rebuild (new `Knowledge/` + `NomadsUnit.*` hook, headers changed) + PIE self-test of the Knowledge panel.
1. **Testing session** (fresh, Sonnet/medium, auto, no worktree): start only after away-a, away-b and away-c all report done; then holds the Editor slot for the run. Spec: `Notes/producer/testing-session-spec.md`. Report: `Notes/producer/test-report-2026-12-20.md`.

## Playtest batch
(Testing session will build this checklist: spec in `Notes/producer/testing-session-spec.md`.)
—

## Pending compiles (header changes waiting for one rebuild)
- away-c: new files in `Knowledge/` (4 files, nothing shared edited yet); wait for hook + HUD before compiling.

## Away briefs
Format: **session** · goal · done when · leave for me. Quote the user's words.
**away-a** (`local_b3bd6637-ac8f-4502-a178-fbfdb7fa4888`) · "Support each nomad having a unique identity by implementing genetic traits."
- Slots per body part: head 3, left arm 2, right arm 2, left leg 2, right leg 2, tail 1, wings 1, passives 3, extra limbs 4.
- Mandatory (always filled at spawn): head 1, left arm 1, right arm 1, left leg 1, right leg 1. All other slots are optional bonus slots.
- Dummy trait pools based on animals (cat, dog, reptile...). Each body part has its own pool; a trait may be in several pools. A pool can mix animals.
- Trait kinds: **exclusive** (max one per body part, e.g. cat OR dog) and **additive** (any number, e.g. spiky). Same trait never twice on one part. Cat head + cat arm is fine. Effects: labels only.
- Bonus slots use thresholds, each with its own fill chance, e.g. bonus slots 0-2 = 100 %, 3-5 = 50 %, "and so on". Must be data/editable (UPROPERTY): modifiers will later change slot counts and chances.
- Proof: selecting nomad(s) lists each selected nomad's traits (slot used + trait) in a text widget at the left edge. Multi-select: list only selected nomads (no special trigger).
- Leave for me: manual playtest and the real trait list. May self-playtest as the Producer allows.
- Assumptions (Producer, from reading the brief): mandatory slots get an exclusive trait; display list capped for many selected nomads.
- Planned claims: `Source/nomads_v1/Genetics/` (new), `RTS/NomadsUnit.*`, `RTS/NomadsHUD.*`, `Notes/nomad-genetics.md`.
**away-b** (`local_961417de-493e-4c13-956f-d4007997cd35`) · "Support each nomad feeling like an individual being."
- Status effects besides tired: Hungry, Thirsty, Cold, Hot, Wet, Poisoned, Burned, Insane. Each has a 0-100 % amount. Shown in the debug text above the nomad's head.
- Applied when a nomad spends enough time on a task or inside an area.
- Proof: map areas that apply effects. Areas may contain resources/points of interest that add (a) bonus % chance and (b) a time-elapsed multiplier, when a nomad interacts with them. Existing points of interest must become selectable/interactable (reuse the Working state).
- Tuneable parameters in the relevant Blueprints.
- Leave for me: manual playtest + feedback. May self-playtest as the Producer allows.
- Likely claims: `Source/nomads_v1/Status/` (new), `Notes/nomad-status.md`, `RTS/NomadsUnit.*` (CLASH with A), `AI/` + `Resources/` (interaction), `Lvl_Gym.umap`, Editor slot.
- User answers (B): decay is optional per effect (flag on each effect's data); Hungry/Thirsty rise on their own slowly; "chance" = odds an effect starts at the time threshold, then amount builds while in the area; labels/numbers only (Tired exists already); points of interest = the **yellow cylinders** in Lvl_Gym from map generation (see `Notes/environment-plan.md`); areas = box volumes, one per effect.
- **Architecture decision (user: "healthier architecture for future scalability")**: A and B each add their own **ActorComponent** (`UNomadGeneticsComponent`, `UNomadStatusComponent`) plus data assets/structs; `NomadsUnit.*` gets only a minimal hook per feature (create component, one event/getter). Debug text above head and the left-edge list read from the components. Both can run in parallel; `NomadsUnit.*` edits are tiny and sequenced by the Producer (A first, B after A reports its NomadsUnit edit done); `NomadsHUD.*` is A's only; B uses the existing above-head debug text via a getter.
**away-c** (`local_543e44cf-2238-4f06-90fb-b7e529914304`) · "Support each nomad feeling like an individual being that lives its own life by implementing nomad-specific knowledge."
- When a nomad interacts with a resource or point of interest, or experiences a status effect, it gains a knowledge tag + % experience towards it (e.g. gathered plants -> "gathering plants" X %; burned -> "burned" X %).
- Proof: text on the left edge of the screen, **below the genetic traits** list.
- Leave for me: manual playtest + feedback. May self-playtest as the Producer allows.
- Dependencies: reads gather/interact events (existing, `AI/` + `Resources/`), status events from B (`UNomadStatusComponent`), and shares the left-edge HUD list with A. Plan: own `UNomadKnowledgeComponent`; starts building after A/B publish their events in their notes.

## Suggested commits
Committed 2026-12-19: 0efacf8 (Producer setup), 696eb7f (unit states + gathering). Tree clean.

- Unit states + gathering: all modified/untracked files in `git status` except `CLAUDE.md`, `Notes/producer/`,
  `.claude/skills/` (those are Producer setup). `Lvl_Gym.umap` verified: plan places 5 rocks; file saved 23:25 right before this session's last activity (23:26); unit-size went idle 23:16.

## Usage (2026-12-19 23:35)
5h: 37 %, weekly: 92 % (resets 03:00 UTC, ~3 h). Extra usage enabled in account: never use.

## Rules from user (2026-12-20, apply to all briefs)
Question round before each brief. Tie-break: "If unsure, pick the simpler option and note it." Working proof then STOP (no polish). Priority: fewest changes, digestible for a human. Numbers are placeholders to tune. Evaluate burn-rate after all sessions finish.

## Usage pause (2026-12-20 00:55 UTC)
Weekly hit 95 % (5-hour 59 %). away-b stopped mid-turn by the Producer; away-a and away-c were idle (left idle). Extra usage monthly limit is now 0.00 GBP (no overflow possible). Resume at/after 03:00 UTC weekly reset: tell B "continue from where you stopped", then relay B's NomadsUnit-done message to C, then A (final report, rebuild/test per its note).
Status: A = genetics committed (1766546), awaiting build/test result; B = NomadsUnit hook done, work-site/areas in progress, uncommitted; C = data side done, waits on B hook (now done).

## Update 2026-12-20 ~01:00 UTC
- away-a: DONE (commit 1766546; build OK; PIE-tested; final report received). Release its claims except shared uncommitted `NomadsUnit.*`, `Build.cs`, `BP_NomadsUnit` (shared with B/C: commit after B/C finish). Not tested: >3 selected, stacked knowledge section.
- away-b: stopped (usage pause), idle, not done.
- away-c: idle, waiting for B's hook (note: B's hook IS done, relay at resume). Resumes: tell it to add its `NomadsUnit.*` hook, rebuild once, self-test.
- Nothing else runs until the 03:00 UTC reset. Do NOT message B before then (a message starts a turn).
- Schedule: at the 02:52 UTC check, schedule the next wakeup for ~03:05 UTC (780 s), not an hour later.

## Resumed 2026-12-20 03:06 UTC
Weekly reset (0 %, 5-hour 3 %). Sent resume to B and C. A done. Testing session starts when B and C report done.
