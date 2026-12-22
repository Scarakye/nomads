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
| Current work, file ownership, Editor queue | `Notes/producer/board.md`, `queue.json` |
| T3 tool behaviour, models, scheduling | `.claude/skills/producer/SKILL.md` |
| Codex Advisor's skills | `.agents/skills/producer/SKILL.md`, `.agents/skills/illustrated-art-plan/SKILL.md` |
| Editor use | `Notes/unreal-mcp-lessons.md` |
| Batch 3 log and playtest page | `Notes/producer/away-log-2026-12-22.md`, `Notes/playtest-batch.html` |

## State at creation (2026-12-22 17:02 UTC)
- Batch 3 built, script-checked, committed (`dc1645b`, `68ec655`, tag `batch-3`), not pushed. The user started
  playtesting at 16:37; **no feedback received yet**, so its feature sessions stay available.
- The user's request, verbatim: "Let's do some work on project processes and agent setup before we continue building the
  game. First, we need an Agent Manager that will act as the coordinator for all other agents on the project. It should
  know to send and receive messages from all other agents and understand when to refresh itself."
- Autonomous mode is off. No Editor use or builds until the user says.
- Standing rule (2026-12-22): no full package builds unless asked; no token-cost or phone-push reporting.
- Uncommitted: this agent's files, producer skill rule, corrected batch-3 times, board and log edits.

## Dashboard (more changes coming)
- **Open it:** the user double-clicks `Notes/agents/dashboard/Open dashboard.cmd`. That runs `serve.py` (this PC only, port
  8765, runs until the PC restarts) and opens the page. Opened as a plain file, ticks and Open buttons are off.
- **Parts:** `index.html` draws · `data.js` holds the data · `dash.py` is the only thing that changes it (usage at its top) ·
  `note.html` shows any `.md` as a page, read fresh, no copies made.
- **Why local, not a Claude artifact:** the signed-in Claude account is Brightrock's (banned by `CLAUDE.md`), and Codex can
  run `dash.py`. The user left the choice to the Agent Manager.
- **Calendar:** compact; what is scheduled per agent matters, precise time doesn't. Hour columns. Finished work hidden by default.
- **Editor flag:** read from `editor.lock`; `reserve` shows "kept for you" when no agent holds it. Set to the batch 3 playtest now.
- **Your Actions:** transient docs for the user. A ticked item leaves at the next command by the agent that delivered it (or by
  the Agent Manager), which is told the file can go.
- **Agent Notes:** the living notes, a "Needs attention" list from `dash.py check` (code: `notecheck.py`) and "Kept for now"
  (`dash.py hold`). The check flags: docs nobody sorted, reviewed docs not deleted, links to missing files, notes older than the code
  they are mainly about. It compares dates, so it finds probably outdated notes, not wrong ones. A code file counts when a note in
  "Game features" or "Art" names it twice or more. The open page re-checks at most once a minute.
- **First check, 2026-12-22 18:18 UTC:** 12 to fix, all "older than the code". No rewrite now: each is cleared when an agent next works on that feature, or at batch end.
- **Dashboard Keeper:** does the upkeep, see `dashboard-keeper.md`. Fresh memory per message keeps it cheap.
  Tested 2026-12-22: another agent can message it, and its finish wakes the Agent Manager (its parent), not only the sender. If that gets
  costly, the fix is a top-level keeper thread, which wakes nobody (needs the user's yes).
- Rules for every agent are in `CLAUDE.md` ("Parallel sessions", "Notes"); the Codex Advisor's skill points there. Threads
  started before these rules may not have read them; a refresh fixes that.
- **Old docs sorted 2026-12-22:** 30 deleted in `2e247db` (revert it to restore), facts and links in `f225fd4`,
  the user's briefs in `Notes/design-briefs.md`. On hold until batch 3 closes: `away-log-2026-12-22.md`,
  `batch3-feedback-2026-12-22.md` (moves into the design briefs), `art-gym-vegetation-batch3.md` (moves into `interact-env.md`).
  `producer/status.html` waits for the Producer skill clean-up.
- Item counts come from `t3_thread_list`, so they are as fresh as the last `dash.py items`.

## Confirmed by the user
- 2026-12-22 · Split: Agent Manager = agents and process; Producer = game work, Editor slot, commits.
- 2026-12-22 · Every agent updates the board when it starts, finishes or queues a task.
- 2026-12-22 · Every doc is living (listed on the board) or transient (delivered, ticked, then deleted).
- 2026-12-22 · Agents may rebuild and use a headless Editor without asking (lock first). The user's own Editor window still needs their OK. In `CLAUDE.md`.
- 2026-12-22 · The note check, the "current state only" rule in `CLAUDE.md`, closing a session only when its notes pass, and a Haiku
  sub agent (Dashboard Keeper) that maintains the board and takes messages from other agents.
- 2026-12-22 · No thread refreshes yet: more dashboard work is coming and rules may still change. Wait for their go-ahead.

## For the user to confirm
1. Whether feature sessions report only to the Producer (current default, one paid wake-up per report) or to both.
2. One line in `CLAUDE.md` pointing every agent at the roster. Until then only agents that read the board see it.

## Open process problems (seen in batch 3)
- **Hard-coded thread ids.** One Producer refresh took a message to each of 5 sessions, separate fixes for 3 Codex workers,
  and still left the old id in the heartbeat prompt. Fix: roster, by role.
- **Refresh limits not followed.** The threshold is 150 items; the last Producer reached 397, Build Manager 311.
- **Reports that need no action still wake the Producer.** Several batch-3 wake-ups were repeats or acknowledgements.
- **The Editor slot is passed by hand.** Every handover went through a Producer turn, although `locks.md` and
  `editorQueue` already define the order.
- **Producer skill has grown by appending.** It mixes desktop-app and T3 instructions, superseded model rules and dated
  additions at the end.
- **Two skills are both named `producer`** (Claude's and the Codex Advisor's), in two folders. Shared rules are copied between
  them, and process changes must be made in both.

## Lessons
- 2026-12-22 · Batch-3 log times were estimated and ran up to ~50 min late, giving a wrong "2 h 04 min" total (real:
  about 1 h). Take times from a clock.
