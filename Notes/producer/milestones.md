# Milestones

How the team works through a list of targets while the user is away. The Producer runs it; the Agent Manager owns this page.
Design approved by the user on 2026-12-22. A run is over when **every target is closed**, not when time is up.

## A target
The user gives the first line. The Producer drafts the rest, and the user corrects it.
```
### T1 · <short name> · Must | Stretch · <open | working | testing | closed>
Player sees: "When I <do this>, <this happens>."      <- the user's words
Done when:   <what QA can check, with numbers where they matter>
Your eye:    <looks or feel that no script can judge; or "nothing">
Don't:       <what must stay as it is>
Result:      <done | needs your eye | parked: why>
```
- **Must** targets are finished before any **Stretch** target starts. Suggest 5–8 Musts, so that the review stays digestible.
- Work means working proof, then stop. Spare time goes to the next target, never to polish or to features nobody asked for.

## The milestone file
`Notes/milestones/M<n>-<name>.md`, one per milestone; the Producer lists it on the agent board with `dash.py note`. It is the run's whole
memory: a fresh Producer must be able to continue from it alone. Update it at every build point. Sections:
- First lines: `Status: draft | running | review | closed`, branch, start time (from a clock).
- **Targets**, as above.
- **Briefs**: one heading per target (`T1 · <name>`) with everything the user said about it, in their words, unchanged: first request, longer
  brief, answers. Write it in the same turn they say it; a chat message is not storage.
- **Lanes**: who works on what, in which order (below).
- **Assumptions**: what was chosen · why · where to change it (setting or file).
- **Timeline**: one line per build point, with clock times and anything that made agents wait.
- **Ideas**: anything new that came up. It waits for the user.

## 1. Before the user leaves
1. Write the targets and run **one** question round for all of them, grouped by target.
   - Read the notes of the features it touches first, and don't ask what they already answer.
   - Ask for whatever you can't fill in from the user's words: what the player sees, "Done when", "Don't", and taste ("how dark should
     night be?").
   - **New feature or system:** ask for a short design brief: what it is for, what the player does, the rules, what it must not become. Offer
     to draft it from their one line, for them to correct.
   - Give a recommendation with each question. It becomes the assumption if the user skips the question.
2. **Enough work?** Sort the targets by the board's "Areas". If they fit in only one area, or there is no Stretch target, tell the user that
   the run will be short and what could be added. The first unattended run ran dry after about 35 minutes of 11 hours.
3. **Design check:** compare the targets with `Notes/design-bible.md` once it is confirmed.
4. **Clean start:** unapproved work that isn't committed gets the user's decision: approve it, or make it a target.
5. **Plan the lanes** (section "Lanes"), and send the Codex Advisor its list, so that its questions come before the user leaves.
6. **Go check.** Report each line as ✅ or ❌:
   - every lane has a first target that waits for nothing, and a next one; the Codex Advisor has no open question
   - every Must has "Done when", and no question is open
   - the user's Editor is closed (it blocks builds), and no lock is held
   - a build succeeds and one headless test runs
   - the PC doesn't go to sleep while plugged in, and no Windows restart is pending
7. The user says "go". Create the branch `milestone/M<n>-<name>` from `main`, set `Status: running`, and turn on the stall check (below).

## Lanes
A lane is one stream of work: 2–3 Claude sessions, and Codex. The aim is that no lane stands still while it could work; equal shares don't matter.
| Lane | Targets, in order | Files | Waits for |
|---|---|---|---|
- **Who gets what:** Claude lanes take code and systems. The Codex lane takes art, materials, assets and art plans, with
  the code and Editor work they need (`roles.md`, "Codex code and assets"): claim its files on the board before "go". Two targets that need the same file go in the same lane.
- **A target with art and code** becomes two parts. The code part starts with a placeholder, or its lane does another target first.
- **The Codex lane gets its whole list at once:** per target the user's words, "done when", and what to do when it is blocked (skip to the next).
  At "go", send it the user's words and "Autonomous mode (Unreal) is on per CLAUDE.md. After each target, `t3_thread_send` a report to the
  Producer, then start the next one without waiting." Codex has its own usage limit, so it can carry on while Claude waits for a reset.
- Put each lane's targets on the agent board with `dash.py queue`.
- **Before you end any turn, go through the lanes.** A lane that is idle and could start something: start it. Its next target is blocked: take
  another one that fits, then a Stretch. Nothing fits: write `<lane> idle: <why>` in the Timeline.

## 2. The loop
Feature sessions write code side by side; building and testing take turns, because both need the one Editor slot.
1. **Write.** Start 2–3 sessions on targets that share no files. Each session's brief names its target and puts the milestone file (its
   target and its brief) first under "Read first". The QA request quotes the user's words from there. Codex works through its lane at the same time;
   when it needs the Editor, it gets a turn at the build point, after QA.
2. **Build point.** Wait until every session that is writing code, Codex included, has reported "code ready", so that no half-written file gets built. Have
   Codex's code reviewed. Then one build for all of it.
3. **Test and write.** QA tests the built targets one after another. Meanwhile the sessions fix reported bugs or write the next targets.
   A session that waits for QA and has a next target starts on it.
4. **Commit** each target QA has passed, one commit per target, so that the user can undo one without the others.
5. Back to 2, until every target is closed. While something is open, always leave at least one agent running when your turn ends.

**No stopping for questions.** Take the simpler option, write it under Assumptions, and make it a setting where that is cheap.

**A bug that survived 2 fix rounds:** start one fresh session (Opus, high) with the bug, what was tried, and "find the cause before you change
anything". One attempt, then QA. Still red: **park** the target.

**Parking** keeps the build playable and loses nothing:
1. Switch the feature off if it has a setting for that. Otherwise commit the attempt as `parked: <target>` and `git revert` that commit,
   with every Editor closed. In a file shared with another target, its session takes out its own lines instead.
2. Write under Result: what works, what doesn't, what was tried, and 2–3 options for the user.

**Broken build or Editor:** after 3 failed tries, go back to the last commit that passed (with new commits, history stays), park the target that broke
it, and carry on with the others.

**Usage limit reached:** the stall check keeps trying every 30 minutes and should wake you after the reset (not proven yet: note in the
Timeline how it went). Continue from the milestone file. Never use extra usage.

**The PC restarted:** Windows did this on its own on 2026-12-04 (update) and 2026-12-19 03:00 (cause unknown). Work since the last commit is
still on disk, but every agent has stopped. Delete lock files whose Editor is gone, note the lost time in the Timeline, continue from this file.

**Your own refresh:** at a build point, when due.

## 3. Finishing
When every Must and Stretch is closed, or everything left needs the user:
1. Final build, then a full regression by QA. New bugs go through the loop once more.
2. `Notes/milestones/M<n>-review.html`, short lines, delivered with `dash.py deliver --kind playtest`:
   what to try, target by target (steps, what to judge, a picture if it is about looks) · parked targets with their options ·
   assumptions with where to change them · bugs still open · time worked and time waited. No token costs.
3. Open the Editor on the milestone build for the user (detached, see `Notes/unreal-mcp-lessons.md` section 5). Turn off the stall check.
   `Status: review`.
4. **After the review:** the user's feedback goes to fresh fix sessions on the same branch. When the user approves, merge into `main` and set
   `Status: closed`. Push only when they ask.
   Then empty the milestone file into the notes that stay, and delete it with `dash.py unnote` and `dash.py delete` (git keeps it):
   the user's words → `Notes/design-briefs.md` · how it works now, and assumptions the user kept → the feature note · parked targets
   and ideas → "Planned, not started" on the board.
5. Tell the Agent Manager the time worked and what caused the waiting. It improves this page.

## Stall check
A small Haiku thread that looks every 30 minutes whether work has stopped, and wakes the Producer only then. What it does:
`Notes/agents/milestone-watch.md`. Its scheduled task id is in `Notes/agents/roster.md`. The Producer turns it on and off with
`schedule_task` (`scheduledTaskId`, `enabled`).
