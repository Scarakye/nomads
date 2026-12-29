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
6. **Fresh team** (user's rule, 2026-12-23). When the target list and the lanes are final and in the milestone file, tell the Agent Manager
   "list final". The user holds their "go" until it is done. The Agent Manager, in this order:
   1. settles the threads whose work is finished and committed: last milestone's feature sessions and Codex specialists. Open playtest feedback is no
      reason to keep one, because fixes start fresh
   2. has one helper (Sonnet) check every note that `dash.py check` calls older than its code, and correct it. First the notes, then
      settling the sessions that wrote them
   3. has the old checks cleaned (user's rule, 2026-12-29: "a regular check before each milestone run"). One Codex helper, in the test copy, started while the target list is still being written, so that the "go" doesn't wait for it:
      - It takes the reds of the last full regression. If the build has changed since, it runs `run_regression.sh all 2` first.
      - Each red gets one outcome: the user changed the rule → correct the check · the feature is gone → remove the check · the test itself is shaky or its setup is wrong → repair the test · anything else → a bug, to the Producer.
      - It lists each change as `<check>: <old> → <new or removed>, because <the user's words>`. QA compares the list with the user's words, so that no bug gets hidden.
      - Done when the corrected scripts are green and every red that is left has an open bug or a line under "Intermittent" in `Notes/qa.md`.
   4. has every standing agent the board marks "refresh due" replaced by a fresh thread, itself included, when it holds no lock and runs nothing. QA and the
      Milestone watch can keep their thread and start with a fresh memory instead (`freshContext`)
   5. updates the roster and the board, gives the user the new links, and tells the Producer "team is fresh"
7. **Go check.** Report each line as ✅ or ❌:
   - the Agent Manager said "team is fresh", which includes the old checks: no red without a bug or an "Intermittent" line
   - `usage_check.py` says "CLAUDE: OK" and gives a percentage for Codex
   - every lane has a first target that waits for nothing, and a next one; the Codex Advisor has no open question
   - every Must has "Done when", and no question is open
   - the user's Editor is closed (it blocks builds), and no lock is held
   - a build succeeds (`build.sh`) while one headless test runs in the test copy. If the copy fails here, the run tests in the real project instead
   - the PC doesn't go to sleep while plugged in, and no Windows restart is pending
8. The user says "go". Create the branch `milestone/M<n>-<name>` from `main`, set `Status: running`, and turn on the stall check (below).

## Lanes
A lane is one stream of work: at most two Claude sessions at once, and Codex with its specialists. The aim is that no lane stands still while it could work, and that Claude's five-hour limit lasts.
| Lane | Targets, in order | Files | Waits for |
|---|---|---|---|
- **Who gets what** (user's rule, 2026-12-28: `roles.md`, "Work split in a milestone"): about half of the targets to Codex, by estimated minutes, not by count. First all art, materials and assets with the code they need, then whole game-code
  targets that share few files with Claude's. Claude keeps the targets that change shared systems most (the unit, its StateTree, shared headers). Claim Codex's files on the board before "go" (`roles.md`, "Codex code and assets"). Two targets that need the same file go in the same lane.
  More than two Claude lanes planned: they take turns; the third starts when one has no target left.
- **Who tests:** the "Lanes" table gets a column "Tested by": Codex for Claude's targets, Claude QA for Codex's. So a Claude lane sends its test request to the Codex Advisor, in the format at the top of `Notes/qa.md`. Say so in each brief, because `CLAUDE.md` says "ask QA".
  Why: in MS4 four Claude lanes plus QA used up the limit 1 h 43 min after "go".
- **A target with art and code** becomes two parts. The code part starts with a placeholder, or its lane does another target first.
- **Settings another lane plugs into come first** (e.g. the fields that new animation clips go in). At "go" their lane writes only those, and the other lanes
  investigate, make assets or write test scripts, but save no code yet. Then one small build, and everyone goes on. Skip this when nobody needs such settings.
- **The Codex lane gets its whole list at once:** per target the user's words, "done when", and what to do when it is blocked (skip to the next).
  At "go", send it the user's words and "Autonomous mode (Unreal) is on per CLAUDE.md. After each target, `t3_thread_send` a report to the
  Producer, then start the next one without waiting." Codex has its own usage limit, so it can carry on
  while Claude waits for a reset. Tell it to read "When Claude runs out of usage" at "go".
- Put each lane's targets on the agent board with `dash.py queue`.
- **Every target gets an estimate before "go"**, from the lane that builds it (`dash.py queue --min`). For Codex, plan with a third of its lowest number: in MS2 it needed
  2 h 50 min against 9 h 30 min to 17 h 55 min. The run's length comes from Editor and QA time, not from writing: MS1 took 6 h 35 min for 19 targets, MS2 6 h 22 min for 25, MS3 7 h 15 min for 27 (84 min of it a Claude limit), MS4 7 h 9 min for 16 (over 2 h with Codex alone; final regression 1 h 44 min).
  In MS2, QA's turns came to about 3 h 20 min, lane B's to 1 h 40 min and lane A's to 56 min. Plan QA's final round at 35 min.
- **The user follows the run on their phone.** The board's "Milestone" section reads this milestone file: `Status:`, each target heading
  (`### T1 · <name> · Must | <open, working, testing or closed>`, parked = `closed: parked: <why>`) and the last Timeline line. So change a target's state in the turn it
  changes, and keep that format. At every build point, also clear what is no longer true on the board: `wait` lines, finished tasks, old queue entries.
  Then ask the Dashboard Keeper for a full update (how: `Notes/agents/dashboard-keeper.md`): one message per build point, and one when the run ends (user, 2026-12-27: "Don't forget to keep the dashboard updated during milestone work"). The Agent Manager is woken by its report and settles what the keeper can't.
- **Before you end any turn, go through the lanes.** A lane that is idle and could start something: start it. Its next target is blocked: take
  another one that fits, then a Stretch. Nothing fits: write `<lane> idle: <why>` in the Timeline.

## 2. The loop
Feature sessions write code side by side. Builds and saving assets take turns in the real project; QA tests in the test copy at the same time (`locks.md`, "Two folders").
1. **Write.** Start at most two Claude sessions, on targets that share no files. Each session's brief names its target and puts the milestone file (its
   target and its brief) first under "Read first". The QA request quotes the user's words from there. Codex works through its lane at the same time;
   when it needs the Editor, it gets a turn at the build point, after QA.
2. **Build point.** Wait until every session that is writing code, Codex included, has reported "code ready", so that no half-written file gets built. Have
   Codex's code reviewed. Then one build for all of it.
   **Build or test first?** Build as soon as the code is ready: QA's tests in the copy go on with the build they started on, and QA takes the new one between two runs.
   If QA has to test in the real project, build between two of its runs instead of after its whole queue: a build takes 5 to 8 min, a queue 30 or more.
3. **Test and write.** The built targets are tested one after another, each by the side that didn't build it ("Who tests", above; "QA" below means that tester). Meanwhile the sessions fix reported bugs or write the next targets.
   A session that waits for QA and has a next target starts on it. The QA request names the build that has the feature, so newer code doesn't
   stop the test.
   **A target that changes a rule** (user's yes, 2026-12-24): its lane also corrects the old checks that test the old rule, before "code ready". Find them by searching `Notes/*-tests/` and `Notes/qa-harness/` for the function, tag or number that
   changed. Change only what the new rule makes wrong, and list each one in the QA request as `<check>: <old> → <new>, because <the user's words>`. QA compares that list with the user's words, so that no bug gets hidden. A red old check in
   the final regression then points to a bug. In MS3, 37 old checks were red on purpose and the final test took 80 min instead of 35.
   **Try the test before QA gets it** (user's yes, 2026-12-29): whoever wrote a test script runs it once on the build and repairs its setup before the QA request. Placing sites legally, holding the tribe and similar setup comes from shared helpers in `Notes/qa-harness/`;
   a new helper goes there, not into one script. In MS4, T6, T7, T8 and T15 couldn't be judged at first because their setups were broken.
   Tests are the longest wait, because at most two Editors run at once, so shorten the queue: test scripts are written before the build is ready, and
   a build session with nothing left to write tests another session's work (never its own), with QA's harness.
   **Short test ready while another session looks for a cause?** That session needs the Editor in bursts, with thinking in between. Give the tester its "go" in
   advance: "run as soon as the test copy's `editor.lock` is gone". Not when the session is changing something the test looks at.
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

**Claude runs out of usage:** Codex takes over, see the section below. Never use extra usage.

**The PC restarted:** Windows did this on its own on 2026-12-04 (update) and 2026-12-19 03:00 (cause unknown). Work since the last commit is
still on disk, but every agent has stopped. Delete lock files whose Editor is gone, note the lost time in the Timeline, continue from this file.

**Only a PC restart helps** (user's yes, 2026-12-23). Tested with the user the same day: signed in and T3 Code running within a minute, behind the lock screen.
Only the Producer does it, once per run, when all of these are true:
- the run is on, a dead process blocks the work (say which one, and what you tried), and no other target can go on
- the user's own Editor is closed, and no other agent is running, building or testing
- everything is saved on disk; the Timeline says `PC restart by the Producer: <why>` and what to do next

Then: `shutdown /g /t 300 /c "Nomads agents restart this PC in 5 minutes. To cancel: Windows key + R, type shutdown /a"`. Use `/g`, not `/r`: only `/g` is meant to sign the user in again.
It force-closes every program, so unsaved work in the user's other programs is lost, and the last seconds of a message they are typing in T3 Code: if they are at the PC, ask them instead. If they cancel it, don't try again.
Afterwards the stall check wakes you; continue as in "The PC restarted". Needed a second time in one run: park the targets it blocks and tell the user.

**Refresh during a run** (user's yes, 2026-12-23):
- **You:** at a build point, when `dash.py` says it is due. Lanes remember the old id: your successor names itself in its first message to each lane, and every lane reads the Producer's id in `roster.md` right before each send
  (put that line in each brief). In MS4 four lanes wrote to the old thread, and each message started a turn there.
- **A lane:** at a build point, after its "code ready", when it is due. Its note and the milestone file are current first; then start a new session, which also fixes what QA finds, and settle the old one. Never in the middle of a target
  or a fix round.
- **QA:** fresh memory for every new request, also yours: `freshContext: true`, with the whole request in the message. Only the "go" for a test it has just prepared continues the old memory. The final regression is a new request.

## When Claude runs out of usage
The user's rule (2026-12-22): "if Claude is about to run out of session usage, it may hand over to codex to complete the task". During a handover this
section wins over `roles.md` and `locks.md`. First real run: MS3, 2026-12-24. T23 was handed back after 5 min, but then nothing ran for 78 min; step 5 is the answer to that.

**Be ready for it, from "go" on:** a limit gives no warning and stops every Claude thread at once. So each Claude session writes in its feature note at
every step: done · next · files open.

**How it starts:** the stall check (a Codex model, so it keeps running) finds the limit with `Notes/producer/usage_check.py`, within about 15 minutes, and
messages the Codex Advisor.

**The Codex Advisor then:**
1. Timeline: `<time> Claude limit until <time>. Codex takes over: <targets>`. Those are the Claude targets marked `working`, and no others.
2. Takes them one at a time, each with a fresh specialist: read the target, its brief, the feature note, then the files as they are now. Before the first edit,
   save the present state: `git diff` of the target's files into `nomads_v1/Saved/handover/<target>.diff`, new files copied next to it.
3. Finishes the target up to "Done when", in that target's files only. Builds, and runs the target's own script headless, with the locks. A lock left by a
   stopped Claude thread may be deleted once its process is gone. Another lane's half-written file breaks the build: finish that target first.
4. Writes into the feature note what was done and the test results, sets the target to `testing`, and adds to the Timeline
   `<time> <target> handed back`. Review, QA and the commit wait for Claude.
5. Takes the next interrupted target. None left: back to its own lane, and at the same time a specialist runs **the tests that are waiting** (user's yes, 2026-12-24):
   - Which: every target marked `testing` whose test script is ready, and open QA requests. Not a target that this specialist built. Then the old checks (`run_regression.sh all 2`), if they haven't run on this build.
   - Where: the test copy, with its lock (`locks.md`). It changes no game code and no test script.
   - Results: in the Timeline, `<time> <target> tested by Codex on build <n>: <green>/<total>, <result file>`, red checks by name. The target stays `testing`. A red check in Codex's own target: Codex fixes it.
   - Nothing left to test: Timeline `<time> waiting tests done`.
   At 90 % in `usage_check.py`, Codex takes on nothing more and spends no credits.

**During the limit** Codex sends the Producer nothing: everything goes in the Timeline.

**After the reset, a fresh Producer** (user's yes, 2026-12-28). After more than an hour's pause, waking the old thread loads its whole conversation again at full price (MS4: 13 % of the Producer's use in one turn, a fresh start 4 %).
So the stall check launches a new Producer from the notes, and wakes the old one only if the pause was under an hour. The new one first writes its roster row and the Timeline line `<time> Claude is back`, settles the old thread
(it has stopped, so it can't do that itself; its small jobs are lost: start again what is still needed), and tells the Codex Advisor its new id. Stopped Claude sessions get the same treatment: start again only what the split needs, with `freshContext: true`.
It reads the Timeline before anything else. A target that Codex hasn't handed back stays with
Codex: tell its stopped Claude session so before that session continues. Handed-back targets get the review, QA and their commit.
For a target Codex has tested, the QA request names the result file: QA judges the results, runs again only what is red, doubtful or built since, and closes the target.

## 3. Finishing
When every Must and Stretch is closed, or everything left needs the user:
1. Final build, then the final test by QA (user's yes, 2026-12-29; two Editors at once, the user's Editor must be closed). The request says that this list replaces "Regression" in QA's skill:
   - the old checks, once: `run_regression.sh all 2` (about 30 min)
   - of this milestone's scripts, only those whose code changed since QA passed them. The Producer names them in the request, from the commits since each verdict; when in doubt, it's in
   - one full journey: menu, start, travel, game over
   - the runner for the second and third point is written before the final build
   - a red check runs once more, alone. Green then: a line under "Intermittent", no further reruns. Red again: a bug, through the loop once more.
   Why: MS4's final test took 1 h 44 min, about 40 min of it repeating every MS4 script and 20 min chasing two misses that come and go.
2. `Notes/milestones/M<n>-review.html`, short lines, delivered with `dash.py deliver --kind playtest`:
   what to try, target by target (steps, what to judge, a picture if it is about looks) · parked targets with their options ·
   assumptions with where to change them · bugs still open · time worked and time waited · an "Anything else you noticed" box
   that Copy answers includes (user, 2026-12-23; copy it from `M2-review.html`). No token costs.
3. Open the Editor on the milestone build for the user (detached, see `Notes/unreal-mcp-lessons.md` section 5). Turn off the stall check.
   `Status: review`.
4. **After the review:** the user's feedback goes to fresh fix sessions on the same branch. When the user approves, merge into `main` and set
   `Status: closed`. Push only when they ask.
   Then empty the milestone file into the notes that stay, and delete it with `dash.py unnote` and `dash.py delete` (git keeps it):
   the user's words → `Notes/design-briefs.md` · how it works now, and assumptions the user kept → the feature note · parked targets
   and ideas → "Planned, not started" on the board.
5. Tell the Agent Manager the time worked and what caused the waiting. It improves this page.

## Stall check
A small Codex thread that looks every 15 minutes. Work has stopped: it wakes the Producer. Claude is at its limit: it wakes the Codex Advisor. The limit is over: it starts a fresh Producer. What it does:
`Notes/agents/milestone-watch.md`. Its scheduled task id is in `Notes/agents/roster.md`. The Producer turns it on and off with
`schedule_task` (`scheduledTaskId`, `enabled`).
