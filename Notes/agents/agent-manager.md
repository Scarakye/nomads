# Agent Manager note

What the Agent Manager knows. How it works: `.claude/skills/agent-manager/SKILL.md`. Who is live: `roster.md`.

## Project brief
- **Nomads:** the user's personal Unreal Engine 5.9 game, C++, PC. The player commands small creature "nomads" that
  gather "resources", rest, learn by watching, and vary by genetics (body parts, coats, morphs). Test level: `Lvl_Gym`.
- **User:** solo game designer. Reads code only when pointed to it; agents write all of it. Personal project: no
  Brightrock or Unity/Kaiju accounts, tools or rules.
- **Code** `nomads_v1/Source/nomads_v1/` · **assets** `nomads_v1/Content/` (Editor only, Git LFS) · **knowledge** `Notes/`,
  one note per feature · **design docs** `I:\My Drive\GD Projects\Nomads` (local folder only).
- **One of everything:** one working tree, one Unreal Editor, one build at a time. This is the main bottleneck, and why
  the Editor slot and `locks.md` exist.
- **Git:** solo, straight to `main`, only the Producer commits, never push unless asked.

## Where things are
| Need | File |
|---|---|
| Rules for all agents, away and batch mode | `CLAUDE.md` |
| Claude lead / Codex advisor split, message format | `Notes/producer/roles.md` |
| Editor and build locks | `Notes/producer/locks.md` |
| Current work, file ownership, Editor queue | `Notes/producer/board.md` |
| T3 tool behaviour, models, scheduling | `.claude/skills/producer/SKILL.md` |
| Codex Advisor's skills | `.agents/skills/producer/SKILL.md`, `.agents/skills/illustrated-art-plan/SKILL.md` |
| Editor use | `Notes/unreal-mcp-lessons.md` |

## State (2026-12-22, evening)
- The user is present; autonomous and batch mode are off. Process work comes first, then the game work continues.
- Standing agents were all refreshed on 2026-12-22 (thread ids in the roster).
- **Waiting on the user, in the Producer's thread:** the weather panel eye-check, their OK to close their Editor for a rebuild, and
  batch 3 playtest feedback. behaviour-2, interact-2 and hud-morph-2 stay open until that feedback is in.
- **QA** exists since 2026-12-22 (skill `qa`, note `Notes/qa.md`). First real test went well (weather panel, 39/39). The three gaps it
  showed are fixed in its skill (checks undo their changes, one list of eye-checks, QA may edit the folder it tests). The five old test
  scripts get ported at the start of MS1 (the Producer starts it).
- **Milestone system:** designed and approved by the user on 2026-12-22: `Notes/producer/milestones.md`, `milestone-watch.md` (tested both ways:
  no milestone, and a pretend stall). Switched on in `CLAUDE.md`, the Producer's and QA's skills and `Notes/qa.md`. No real run yet: watch the
  first one, above all the restart after a usage limit.
- **Designer** exists since 2026-12-22 (skill `designer`; pages: design bible, questions, briefs). First job: collect the decisions already made.
  The rules that send other agents to the bible are in `CLAUDE.md` and the Producer's and QA's skills; live since the user confirmed
  the bible on 2026-12-22. The user exported the GDD (`.md`, rough): top-level direction counts most, and they will re-export it as it grows. They want the bible
  accurate and not too specific.
- **MS1:** planned (`Notes/milestones/M1-first-milestone.md`), waits for the user's "go". Target 1 is the weather panel (QA 39/39 green, waits for the
  user's eye-checks, uncommitted); batch 3 is playtested in MS1's review.
- **When batch 3 closes:** move `batch3-feedback-2026-12-22.md` into `design-briefs.md` and `art-gym-vegetation-batch3.md` into
  `interact-env.md`; then delete both, `away-log-2026-12-22.md` and `playtest-batch.html` with `dash.py delete`; then clear the check list.

## Dashboard (more changes coming)
- **Open it:** the "Agent board" action of the Nomads project in T3 (runs `serve.py --quiet`, shows the page in T3's own browser), or
  double-click `Notes/agents/dashboard/Open dashboard.cmd` (opens the normal browser, runs until the PC restarts). Both use
  `serve.py`, this PC only, port 8765. Opened as a plain file, ticks and Open buttons are off.
- **Model on each card:** the `model` text in `data.js`, set by `dash.py add` or `dash.py model`. The keeper corrects it from T3 on a full update.
- **Parts:** `index.html` draws · `data.js` holds the data · `dash.py` is the only thing that changes it (usage at its top) ·
  `note.html` shows any `.md` as a page, read fresh, no copies made.
- **Why local, not a Claude artifact:** the signed-in Claude account is Brightrock's (banned by `CLAUDE.md`), and Codex can
  run `dash.py`. The user left the choice to the Agent Manager.
- **Calendar:** compact; what is scheduled per agent matters, precise time doesn't. Hour columns. Finished work hidden by default.
- **Editor flag:** read from `editor.lock`; `reserve` shows "kept for you" when no agent holds it. Set to the batch 3 playtest now.
- **Your Actions:** transient docs for the user. A ticked item leaves at the next command by the agent that delivered it (or by
  the Agent Manager), which is told the file can go.
- **Design:** the living notes in the group "Design" (the Designer's pages), between Your Actions and Agent Notes (user's wish).
- **Agent Notes:** the other living notes, a "Needs attention" list from `dash.py check` (code: `notecheck.py`) and "Kept for now"
  (`dash.py hold`). The check flags: docs nobody sorted, reviewed docs not deleted, links to missing files, notes older than the code
  they are mainly about. It compares dates, so it finds probably outdated notes, not wrong ones. A code file counts when a note in
  "Game features" or "Art" names it twice or more. The open page re-checks at most once a minute.
- **First check, 2026-12-22 18:18 UTC:** 12 to fix, all "older than the code". No rewrite now: each is cleared when an agent next works on that feature, or at batch end.
- **Dashboard Keeper:** does the upkeep, see `dashboard-keeper.md`. Fresh memory per message keeps it cheap.
  Tested 2026-12-22: another agent can message it, and its finish wakes the Agent Manager (its parent), not only the sender. If that gets
  costly, the fix is a top-level keeper thread, which wakes nobody (needs the user's yes).
- Rules for every agent are in `CLAUDE.md` ("Parallel sessions", "Notes"); the Codex Advisor's skill points there. Threads
  started before these rules may not have read them; a refresh fixes that.
- **Old docs** deleted on 2026-12-22 are in git: revert `2e247db` to restore them.
- Item counts come from `t3_thread_list`, so they are as fresh as the last `dash.py items`.

## Confirmed by the user
- 2026-12-22 · Split: Agent Manager = agents and process; Producer = game work, Editor slot, commits.
- 2026-12-22 · Every agent updates the board when it starts, finishes or queues a task.
- 2026-12-22 · Every doc is living (listed on the board) or transient (delivered, ticked, then deleted).
- 2026-12-22 · Agents may rebuild and use a headless Editor without asking (lock first). The user's own Editor window still needs their OK. In `CLAUDE.md`.
- 2026-12-22 · The note check, the "current state only" rule in `CLAUDE.md`, closing a session only when its notes pass, and a Haiku
  sub agent (Dashboard Keeper) that maintains the board and takes messages from other agents.
- 2026-12-22 · The Producer's cleaned-up skill is in place, and all four standing agents get refreshed. Only the Producer commits; it lists
  its own feature sessions on the roster and board; the old "Sessions" view (`queue` files, status page) is gone.

- 2026-12-22 · QA: feature sessions hand it tests, it reports bugs back to them; what a session can't fix goes to the Producer, who asks the
  user. Tests against the user's words, never fixes, 2 fix rounds, keeps every test, tries to break things, shortens the user's playtest
  page. No performance check (user's choice).

- 2026-12-22 · Milestones: run on their own branch, `main` stays at the last approved version; a target that can't be finished is parked so the
  build stays playable; one question round before the user leaves; the run ends when every target is closed.

- 2026-12-22 · Designer: helps the user shape the design and keeps the design bible; the user decides, nothing goes in without their yes. It
  isn't a gate: other agents read the bible themselves. Its output has its own "Design" section on the dashboard.

- 2026-12-22 · Codex writes the code and saves the assets its own features need, in files the Producer assigned first; the Producer reviews and
  builds, QA tests, the Producer commits. Rule: `roles.md`, "Codex code and assets".

- 2026-12-22 · "if Claude is about to run out of session usage, it may hand over to codex to complete the task" (user, in the Producer's thread).
  In `milestones.md`, "When Claude runs out of usage", with pointers in `roles.md` and Codex's skill.

## For the user to confirm
1. Whether feature sessions report only to the Producer (current default, one paid wake-up per report) or to both.
2. One line in `CLAUDE.md` pointing every agent at the roster. Until then only agents that read the board see it.

## Open process problems (seen in batch 3)
- **Refresh limits were not followed** before 2026-12-22: the threshold is 150 items, but threads reached 397. Check the counts on the board.
- **Reports that need no action still wake the Producer.** Several batch-3 wake-ups were repeats or acknowledgements.
- **The Editor slot is passed by hand.** Every handover goes through a Producer turn.
- **The other skills are not cleaned up yet:** Build Manager's and the Codex Advisor's still repeat shared rules and carry old goals.
- **Two skills are both named `producer`** (Claude's and the Codex Advisor's), in two folders. Shared rules are copied between
  them, and process changes must be made in both.

## Lessons
- 2026-12-23 · MS1: QA released `editor.lock` between two runs, the Producer started a build, and QA opened its Editor again during it. `locks.md` only
  told an agent to check its own kind of lock. Now each lock also checks the other.
- 2026-12-23 · MS1: QA refused three tests because the sessions had gone on to their next target, as `milestones.md` tells them to. Cause: two rules
  written apart. Now the request names the build. Walk a new rule through the whole loop before a run.
- 2026-12-22 · Claude's remaining usage can't be read, only a stop (`Notes/producer/usage_check.py`, from the logs). So the milestone watch runs on Codex.
  GPT-6 Luna low stopped halfway through a check; GPT-6.2 Sol medium did both test cases right. Test a watch on its final model.
- 2026-12-22 · The Codex Advisor didn't put plans on the board: its skills said "send a direct link" and the board rule was only in `CLAUDE.md`.
  When a shared rule changes, search every skill (`.claude/skills/`, `.agents/skills/`) for lines that say otherwise.
- 2026-12-22 · Batch-3 log times were estimated and ran up to ~50 min late, giving a wrong "2 h 04 min" total (real:
  about 1 h). Take times from a clock.
