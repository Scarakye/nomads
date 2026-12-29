# Agent Manager note

What the Agent Manager knows. How it works: `.claude/skills/agent-manager/SKILL.md`. Who is live: `roster.md`.

## Project brief
- **Nomads:** the user's personal Unreal Engine 5.9 game, C++, PC. The player commands small creature "nomads" that
  gather "resources", rest, learn by watching, and vary by genetics (body parts, coats, morphs). Test level: `Lvl_Gym`.
- **User:** solo game designer. Reads code only when pointed to it; agents write all of it. Personal project: no
  Brightrock or Unity/Kaiju accounts, tools or rules.
- **Code** `nomads_v1/Source/nomads_v1/` · **assets** `nomads_v1/Content/` (Editor only, Git LFS) · **knowledge** `Notes/`,
  one note per feature · **design docs** `I:\My Drive\GD Projects\Nomads` (local folder only).
- **One of everything:** one working tree, one Editor slot, one build at a time. This is the main bottleneck, and why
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

## State (2026-12-28, batch end of MS4)
- **MS1 and MS2** are closed and in `main` (not pushed). 19 targets in about 6 h 35 min, 25 in 6 h 22 min.
- **MS3** (`Notes/milestones/M3-third-milestone.md`): all 27 targets built and tested on 2026-12-24 in 7 h 15 min, 84 min of it a Claude limit (first real Codex handover: worked, T23). Committed on its branch, not approved, not merged:
  "Forget the MS3 feedback for now" (user, 2026-12-27, from the Producer).
- **MS4 "the campsite"** (`Notes/milestones/M4-campsite.md`): **in review since 2026-12-28 04:08 UTC.** All 16 targets closed in 7 h 9 min, 14 builds. The review page is on Your Actions, the user's Editor is open on the build (`reserve` is set: clear it when
  they give the Editor back). It branches from MS3's branch and is not merged. The four lanes are settled, the stall check is off. Fixes after the review go to fresh sessions, by "Work split in a milestone".
- **MS4 batch end, notes done 2026-12-28:** a Codex helper read 17 feature notes against the code and corrected them (180 lines in, 455 out: old build rounds and test logs, still in git). Spot-check: 8 facts right, no user decision lost.
  Ticked pages: the MS3 review and pond pages stay until the user returns to the MS3 feedback; the sight looks page can go (Producer).
- **MS4 process review, 2026-12-29: the user's yes to all four, and (1) before each milestone run.** (1) to (3) are in `milestones.md` ("Fresh team", "The loop" step 3, "Finishing" step 1), untested; the first cleaning and (4) are with the Producer, next to the MS4 review fixes. The final regression (02:22 to 04:06, from the result files): old checks 29 min · about 10 min until the next runner started · every MS4 script again, about 40 min, although nine targets had passed on build 13 at 02:13 · about 20 min of reruns for two misses that come and go.
  The old checks also ran on build 11 (00:31 to 01:00). Neither run found a new bug: the 35 to 37 reds are nearly all the known list in `qa.md`, mostly checks for rules that MS3 changed. MS4's lanes corrected only what MS4 changed; nobody cleaned up MS3's.
  The four: (1) a Codex job corrects or removes the known reds · (2) the final test = old checks once, plus only the new scripts whose code changed since QA passed them, plus one full journey; one rerun per intermittent miss, then it is listed · (3) shared test helpers for placing a site legally and holding the tribe, and each lane runs its test once before QA
  (at 01:17 T6, T7, T8 and T15 were unproven because of broken setups) · (4) a small job hunts the move order that is logged but never walked (three scripts, only with two Editors running).
- **First tries in MS4:** two new rules in `milestones.md` (user's yes, 2026-12-24): "The loop", step 3 (whoever changes a rule corrects its old checks) and "When Claude runs out of usage", step 5 (Codex runs the waiting tests).
- From 2026-12-24 to 2026-12-26 Codex was to do all building work because Claude was low on tokens; that is over and removed from `roles.md`.
- **The user was away from the PC from 2026-12-24 00:11 UTC** (whether they are back: `board.md`, or their own words) and answers from their phone: "can you ensure all requests can be completed from my phone?" The Producer has this, with how to ask.
- **For when the user is back at the PC** (not before): MuseHub still starts with Windows (needs administrator rights: Task Manager, "Startup", or they allow the Windows pop-up) · the sleep test (2 below) · whether T3's alerts reached the phone.
- **To do when MS2 is finished** (the Producer delivers the review first):
  1. Done 2026-12-23, user's yes to all: refresh limit by real size (Claude 250k, Codex 160k) and the three drift fixes ("Dashboard"; one home per fact: Producer's skill, table at the top).
     Left: the Producer trims `board.md` to its limit (its next refresh reads the new rule).
  2. **Sleep test done 2026-12-23, failed:** waking from the phone over home Wi-Fi (Turn Off PC, "WOL Local") did nothing; the user used the power button. Windows' log: real sleep (S3) from 23:45:01, woken at 23:46:41 by the
     power button only. The Ethernet card may wake the PC and "Wake on Magic Packet" is on. So the wake signal didn't reach the PC, or the BIOS ignores it. Not checked: BIOS (MSI: "Resume By PCI-E Device" on, "ErP Ready" off),
     Tailscale on the phone catching the signal, the phone on another network than the PC. The user's own Tailscale thread has the background; ask the user before writing to it.
  3. **Bring the user proposals for:** an idle lane runs the old checks in the test copy before the final regression (lesson of 2026-12-24 08:36) · a test of T3's phone alert before they leave · testing the lane
     that waited longest first · a board group "Passed, waiting to be saved" (offered 2026-12-23, no answer yet).
- **After MS2, notes that could go:** `art-morph-gen-tool-plan.md` (built; summary in `nomad-gen-tool.md`) · `unit-state-system-plan.md` and
  `unit-control-plan.md` (carried out; first move the resource Blueprint table, the rock collision lesson, unit and NavMesh sizes). Two outdated code
  comments for whoever works there next: `NomadsHUD.h` (status widget is top-right), `NomadsHudWidget.h` (cheat panel is top-left).
     Small tidy-up in the code: Knowledge's own `KnowledgeWorkedResource` should become `ANomadsUnit::GetWorkingResource()` (same rule twice; both give the same result today).
- **Bible:** confirmed 2026-12-22. The user re-exports the GDD (`.md`, rough) as it grows, and wants the bible accurate and not too specific.
- **Phone:** file links in a chat are plain text there, so point the user to the board on their phone (address below, "Dashboard"), or show content in the chat.
  Phone alerts come from T3 Code (T3 Connect), not from Claude's Remote Control: never ask the user to turn that on (the Claude sign-in is Brightrock's).
  Whether T3's alerts reach the phone is not tested yet.

## Dashboard (more changes coming)
- **On the user's phone (since 2026-12-23):** http://onion.tail49fbb1.ts.net (short: http://onion), only for devices signed in to the user's personal
  Tailscale account. `tailscale serve --bg --http=80 http://127.0.0.1:8765` passes requests to `serve.py`, which accepts the exact name Tailscale gives
  this PC. Never `funnel` (that one is public). Off: `tailscale serve --http=80 off`. Needs the PC on and the user signed in to Windows.
  Both devices must sign in to Tailscale again by 2027-06-21. On a small screen Your Actions comes first and the calendar starts folded.
- **Starts by itself** at Windows sign-in: shortcut "Nomads agent board" in the user's Startup folder (user's yes, 2026-12-23).
- **Open it:** the "Agent board" action of the Nomads project in T3 (runs `serve.py --quiet`, shows the page in T3's own browser), or
  double-click `Notes/agents/dashboard/Open dashboard.cmd` (opens the normal browser, runs until the PC restarts). Both use
  `serve.py`, which listens on this PC only, port 8765. Opened as a plain file, ticks and Open buttons are off.
- **Model on each card:** the `model` text in `data.js`, set by `dash.py add` or `dash.py model`. The keeper corrects it from T3 on a full update.
- **Parts:** `index.html` draws · `data.js` holds the data · `dash.py` is the only thing that changes it (usage at its top) ·
  `note.html` shows any `.md` as a page, read fresh, no copies made.
- **Why local, not a Claude artifact:** the signed-in Claude account is Brightrock's (banned by `CLAUDE.md`), and Codex can
  run `dash.py`. The user left the choice to the Agent Manager.
- **Calendar:** compact; what is scheduled per agent matters, precise time doesn't. Hour columns. Finished work hidden by default.
- **Editor flag:** read from `editor.lock`; `reserve` shows "kept for you" when no agent holds it. Set to the batch 3 playtest now.
- **Your Actions:** transient docs for the user, and greyed-out "Coming" entries (`dash.py coming`) for what they can't do yet. A ticked item leaves at the next command by the agent that delivered it (or by
  the Agent Manager), which is told the file can go.
- **Milestone** (user's yes, 2026-12-23): top of the board. `dash.py` reads the newest milestone file at each refresh; nobody reports progress twice.
  In the bar only "closed" is solid; other states are faint (the user read the full bar as "done", 2026-12-23).
- **Design:** the living notes in the group "Design" (the Designer's pages), between Your Actions and Agent Notes (user's wish).
- **Agent Notes:** the other living notes, a "Needs attention" list from `dash.py check` (code: `notecheck.py`) and "Kept for now"
  (`dash.py hold`). The check flags: docs nobody sorted, reviewed docs not deleted, links to missing files, notes whose code changed
  since they were checked. It finds probably outdated notes, not wrong ones. A code file counts when a note in
  "Game features" or "Art" names it twice or more. The open page re-checks at most once a minute.
- **First check, 2026-12-22 18:18 UTC:** 12 to fix, all "older than the code". No rewrite now: each is cleared when an agent next works on that feature, or at batch end.
- **Dashboard Keeper:** does the upkeep, see `dashboard-keeper.md`. Fresh memory per message keeps it cheap.
  Tested 2026-12-22: another agent can message it, and its finish wakes the Agent Manager (its parent), not only the sender. If that gets
  costly, the fix is a top-level keeper thread, which wakes nobody (needs the user's yes).
- Rules for every agent are in `CLAUDE.md` ("Parallel sessions", "Notes"); the Codex Advisor's skill points there. Threads
  started before these rules may not have read them; a refresh fixes that.
- **Old docs** deleted on 2026-12-22 are in git: revert `2e247db` to restore them.
- **Memory on each card:** `dash.py` (`measure`) reads it from Claude's and Codex's own logs at every command and page load. It learns an agent's log when that agent runs `dash.py` itself, through its
  thread id in the roster, so a new agent shows no size before its first command. Codex helpers are skipped.
- **Nobody types these** (`from_sources`): queue entries whose targets are closed in the milestone file go away; the Milestone watch's state comes from its row in the roster.
- **Note check:** `checked` stores a fingerprint of the code the note is about; the note is listed again when that code's text changes. A save or a commit doesn't matter. A "Status: not compiled"
  line is listed too. Start value 2026-12-23: all notes, right after MS2's correction round.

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

- 2026-12-23 · Before each milestone run: settle finished threads, check the notes against the code, replace long threads. In `milestones.md`, "Fresh team".
- 2026-12-23 · Up to two headless test Editors at once (`CLAUDE.md`, `locks.md`). Trial passed: full regression 552 s instead of 945 s, every check the same
  apart from one known rare miss and one flaw in a test, now fixed. The two together take up to 13 GB of memory, so not while another Editor is open.

- 2026-12-23 · "Codex Advisor can work in Astra 6.3 from now on": in `roles.md` and the Codex skill. The Milestone watch stays on GPT-6.2 Sol.

- 2026-12-23 · "yes to the CLAUDE.md line": one build at a time, never while an Editor is open on the same copy of the project.

- 2026-12-27 · "Don't forget to keep the dashboard updated during milestone work": the Producer asks the Dashboard Keeper for a full update at every build point (`milestones.md`, "Lanes"). First used at MS4's build 1.

## For the user to confirm
1. Whether feature sessions report only to the Producer (current default, one paid wake-up per report) or to both.
2. One line in `CLAUDE.md` pointing every agent at the roster. Until then only agents that read the board see it.

## Open process problems (seen in batch 3)
- **Refresh limits were not followed** (threads reached 397 items at a limit of 150). Since 2026-12-23 `dash.py` tells the agent itself; watch whether that works.
- **Reports that need no action still wake the Producer.** Several batch-3 wake-ups were repeats or acknowledgements.
- **The Editor slot is passed by hand.** Every handover goes through a Producer turn.
- **The other skills are not cleaned up yet:** Build Manager's and the Codex Advisor's still repeat shared rules and carry old goals.
- **Two skills are both named `producer`** (Claude's and the Codex Advisor's), in two folders. Shared rules are copied between
  them, and process changes must be made in both.

## Next talk with the user: optimisations (their wish, 2026-12-23)
**Test copy: rules on since 2026-12-23, first used at QA's next request** (user's yes to the copy, the trial and the `CLAUDE.md` line). Rules: `locks.md`, "Two folders"; QA's steps: its skill, "Where to test". `build.sh` tells the Editors of the two folders
apart by their command line, and refreshes the copy after a good build.
Tried 2026-12-24 00:14 UTC: the full refresh with the new script (2 s), and `tests` while QA held the real project's Editor.
**Proven in real use** (Producer's report, 2026-12-24 00:15 to 00:23 UTC): `build.sh` built without waiting while lane B's test ran in the copy (152/152 in 123 s), then refreshed the copy by itself in 1 s. MS3 tests in the copy.
**One slow build:** that one took 462 s for one touched file. The compiler used only about 17 s of CPU in the first 7 min and drive F: (a hard disk) was 74 % busy, so probably it was reading files not yet in memory (not proven). MS3's builds, where its timeline gives a time: 10 to 86 s, so it didn't come back there.
The agent board shows only the real project's Editor lock, not the copy's.
On the table:
peak memory per test run in `run_headless.ps1` · a test of T3's phone alert · a "Passed, waiting to be saved" group on the board.
No third test Editor (answered 2026-12-23).

**Test copy: trial passed, 2026-12-23 23:07 to 23:25 UTC.** `F:/UnrealProjects/Nomads-test`, made in 4 s (0.3 GB) by `Notes/qa-harness/sync_test_copy.py`.
- All of the real project's code compiled and linked in 56 s (Result: Succeeded) while a test Editor ran in the copy. No test wrote into the real project.
- Regression group `fast`, alone in the copy 514 s, next to the build 532 s. Lowest free memory 18.6 and 16.8 GB. The build overlapped only with `lane_b` (152/152) and the start of `weather` (39/39).
- Red in one of the two rounds only: `gather_anim` `exit_held_still`, `exit_move_order`, `stress_same_order_12x`, `lane_b` `ts_walk_arrives_16x`. The three of `gather_anim` ran without a build beside them, so the build isn't
  the cause. For QA to look at.

**Checked beforehand (from the source and a dry run):**
- **How:** a second folder on F: (227 GB free), filled by a script with the finished build, the assets and the tests; not `.git`, `Intermediate` or `Saved`: about 0.3 GB (dry run). Refreshed after each good build, only while no Editor is saving.
- **Not a git worktree:** that holds only committed work, and a build is committed after QA passes it, so it would lack the build under test. A plain copy doesn't touch Git LFS at all.
- **Building while the copy's Editor runs:** works (trial above). The game DLL is locked per folder, and Unreal's own block (Live Coding, `HotReload.cs` and `LiveCodingModule.cpp`) goes by Editor program: tests run
  `UnrealEditor-Cmd.exe -unattended`, which never starts Live Coding. Read in the 5.9 source.
- **Limits:** the processor has 8 cores, so tests run slower beside a build and speed measurements still run alone. At most two Editors in all. Builds took about 5 min each in MS2, so the larger gain is testing while another
  agent places and saves assets.

**PC restart, user's yes 2026-12-23 ("yes to the PC restart and both refresh rules"):** the rule is in `milestones.md`, "Only a PC restart helps", and is on since the test.
- **Restart test passed, 2026-12-23 (`shutdown /g`, 5 min warning):** boot 23:34:07 UTC, signed in 23:34:18 behind the lock screen, T3 Code, agent board and Tailscale up by 23:35:03. The scheduled check ran at 23:40 by itself; a headless Editor passed 39/39 while the screen was locked. The rule is on. T3 Code keeps an unsent draft on disk, up to the last seconds. The Producer got "tests over" at 23:46.
- **The test copy comes first:** the dead processes of MS2 came from test runs. In a copy they would lock the copy's DLL, not the one a build needs. They'd still keep about 3 GB of memory each.
- **An agent can restart the PC so that it signs in again:** `shutdown /g`, no admin rights needed. A plain `shutdown /r` stays at the sign-in screen (2026-12-19: boot 03:07, sign-in 14:40). After restarts from the
  Start menu the sign-in came 10 to 14 s after boot (2026-12-19 18:33, 2026-12-23 18:14), so automatic sign-in seems to be on; Microsoft's pages disagree on the default. T3 Code and the agent board start at sign-in.
- **Not started at sign-in any more** (user's wish, 2026-12-23): Discord, Slack, WhatsApp; Steam was already off. Set where Task Manager's "Startup" tab keeps it (`StartupApproved`, WhatsApp's startup tasks). Not seen in a
  restart yet: at the next one, check that none of the four runs (`shutdown /g` also reopens programs that asked Windows for it).
- **Windows Update may restart the PC from 18:00 to 24:00** (active hours are 00:00 to 18:00); the update restart of 2026-12-04 was at 18:41. Only the user changes this. Proposed: 14:00 to 08:00.
- **A restart as part of the go check:** advised against. MS2's dead processes appeared during the run.
- What restarted the PC on 2026-12-19 at 03:00 is still unknown (`shutdown.exe`, run by the system account).

**Refreshing during a run, measured 2026-12-23 for MS2 (user's yes, 2026-12-23; rules in `milestones.md`, "Refresh during a run", and at the top of `qa.md`):**
- **QA's item count misleads:** 2064 items in the thread, but each new request starts with fresh memory: 9 separate memories, most of them small. One reached 349k, because the Producer's follow-ups from 20:17 to 21:56 UTC
  (tests, T21, final regression) all went into the same memory.
- **Lanes A and B filled up most:** lane A compacted at 15:36, 16:03 and 16:23, lane B at 16:12 and 20:47, each at about 370k and about 1 min long. Lane A read the code for its five first targets at once and was full in 5 min.
- **What it would save:** at most about 10 % of Claude's token use (a calculation: a fresh start at 250k everywhere). Use, unweighted by model: lanes A and B 38 %, QA 28 %, the Producers 26 %.

## Lessons
- 2026-12-28 04:10 · MS4 took 7 h 9 min for 16 targets (from the Producer and the Timeline). Waiting: the Claude limit from about 22:42 to 01:00 UTC, in which Codex finished T16, T13, T9 and T10, and the final regression (above, "To look into").
  The Codex Advisor was replaced twice after 01:00, in the middle of a build round, and its predecessor's "no asset bindings" (meant for one evening) was handed on as a fixed rule, so the art waited until a Claude small job bound it.
  Do instead: an Advisor's handover says for each limit who set it and until when; a limit without that is dropped.
- 2026-12-28 02:23 · The Dashboard Keeper refused the Producer's update for build 14: with fresh memory it didn't know that it is the keeper, and took `CLAUDE.md`'s rule about Producer messages to mean that it needed the user. Its page now says who it is and whose
  requests it does, and the message starts with "You are the Dashboard Keeper". Nothing was lost: the board already matched the threads. Watch the next update.
- 2026-12-28 01:15 · What messages to the Producer cost (user's question; logs of MS4 from "go" to 01:05 UTC, list-price weights): 76 wake-ups. 50 came from the lanes = 45 % of its use; in 25 of those it only answered, without doing anything (10 %).
  Its first turn after the limit cost 13 %: after more than an hour's pause the whole thread (296k) is loaded again at full price; a fresh Producer's first turn cost 4 %. The user, 2026-12-28 02:00: "Yes to A and B, and remind me to do C in 12 hours". (A) lanes write to the Producer only when it must act
  (code ready, build or lock or decision needed, target passed, stuck), the rest goes in their note; in the Producer's skill, "Reports" (the Producer of 01:01 loaded the old text; its successor reads the new one) · (B) after a limit the Milestone watch starts a fresh Producer instead of waking the old one: `milestone-watch.md`, step 2, and `milestones.md`, "After the reset"; untested ·
  (C) the user turns the work connectors off again: they load at every agent's second step, together with other tool lists about 20k tokens (59k → 81k in a keeper that had read almost nothing), and are re-read at every step after that.
- 2026-12-28 01:05 · MS4: Claude's five-hour limit was used up at about 22:42 UTC, 1 h 43 min after "go"; Codex took over and handed back T16, T13, T9 and T10 in build 11. Share of Claude's use from 20:00 to 23:00 UTC (from the logs, weighted by
  list prices, so approximate; planning before "go" included): Producer 26 % (three threads), lane Behaviour 23 %, lanes Search, World and Menu 24 % together, Agent Manager 9 %, QA 8 %. The Producer and Behaviour both run on Opus and were the ones over their memory limit.
  The user, 2026-12-28: "We should try to split work between Claude and codex so that tokens don't run out". For the rest of MS4: the "Lanes" part of `M4-campsite.md`. Since the user's yes (2026-12-28) a rule for every milestone:
  `roles.md`, "Work split in a milestone", and `milestones.md`, "Lanes". Untested from "go" on; first real try: the milestone after MS4.
- 2026-12-27 21:26 · MS4: the Producer, new at 20:46 UTC, stood at 273k 40 min later (it started the lanes and ran two builds), and lane Behaviour (new at 20:48) at 340k, still inside its first big target. `dash.py` tells them, but neither had refreshed. At build 2 the Agent Manager
  asked the Producer to refresh. It did within 2 min, but lanes Menu, Behaviour, Search and World then still wrote to the old thread (each message a paid turn there). Now in `milestones.md`, "Refresh during a run". Watch: how fast a lane fills in one target, and whether the Producer checks sizes at every build point.
- 2026-12-24 09:22 · MS3, Claude limit from 02:36 to 04:00 UTC: Codex had only one interrupted target to take over (T23, done at 02:41), then nothing ran for 78 min, although tests were waiting (T12, T16 to T18, lanes A, B, D).
  User's yes, 2026-12-24: during a limit, Codex also runs the waiting tests, and QA judges the results afterwards. In `milestones.md`, "When Claude runs out of usage", step 5, and `milestone-watch.md` (untested).
- 2026-12-24 08:36 · MS3's final regression took 80 min instead of 35: 37 old checks were red on purpose, because MS3 had changed the rules they test, and each had to be looked at. It also started at 06:40 UTC, while the lanes had
  been idle since 05:45. User's yes, 2026-12-24: whoever builds a target that changes a rule also corrects the old checks for it. In `milestones.md`, "The loop", step 3 (untested).
- 2026-12-24 · The user looked for "pick a look" on the board: the Producer and the Agent Manager had named it as their next step in several messages, but Codex's pictures didn't exist yet (QA held the Editor from 23:48 UTC). They
  also read MS3 as started: targets, cards and queues were on the board while the file said draft. Now: `dash.py coming` (greyed out on Your Actions), "getting ready, not started" in the Milestone heading, a line in the skills
  of the Producer, the Codex Advisor and the Agent Manager, and "go" in advance in `locks.md`.
- 2026-12-23 · The Milestone watch answered "No milestone running" at least 3 times during MS2 (17:45, 20:18, 21:03 UTC): it searched for a line that is exactly `Status: running`, and the line had more words. At 17:45 it
  missed the standstill that began at 17:40 and reported it at 18:01. Fixed in `milestone-watch.md`; in MS3 its checks from 05:06 to 08:21 UTC all named the agents at work.
- 2026-12-23 · MS2's waiting (Producer): build 2 was blocked for 97 min (16:41 to 18:18 UTC) by dead Editor processes, the last 38 min with everything stopped; after that, the queue for the one Editor and QA.
  Estimates were far off (Codex 2 h 50 min real against 9 h 30 to 17 h 55; lanes A and B had none per target). Now in `milestones.md`, "Lanes". One run only: check the "third" again after MS3.
  The Producer's three recommendations for MS3, passed on at the user's request, are all in there: a third of Codex's estimates, length by QA and Editor time, an estimate for every target.
- 2026-12-23 · Codex context, from its logs: GPT-6.3 Astra compacts by itself at about 240k (the Advisor and three of its helpers, all four at 238k to 244k); a new Advisor is at 53k after its start.
  In T3 items: 44 = 56k, 89 = 79k, 154 = 119k, 206 = 140k, 268 = 244k. Its helpers start with a full copy of the Advisor's conversation: six started at 148k to 224k, three of those compacted at once.
  So refresh before handing out work. GPT-6.2 Sol has a window of 475k; its Advisor reached 301k without compacting.
- 2026-12-23 · Drift, found by comparing the boards: Codex's queue still had T19 to T21 (closed), the Milestone watch said "paused" (it was on), item counts were 2.5 h old, `board.md` has 76 lines (limit 60)
  and an old "Last updated". `nomad-survival.md` said "NOT compiled" for three days, through two saves: any save clears the check, also when the wrong line stays. Fixed the same day ("Dashboard").
- 2026-12-23 · Memory: not recorded during MS2; Windows logged no low-memory warning. One test Editor: up to 8 GB reserved, 4 GB in RAM, about 4.2 GB of the graphics card's 8. Two: 12.7 GB of RAM (trial), processor
  at 100 % at peaks. A third: no (graphics memory and processor). By the Editor logs, during MS2 (374 min) one Editor ran for about 204 min and two for about 25, so the second slot is
  hardly used: a separate test copy of the project gains more. Proposed: `run_headless.ps1` writes peak memory per run.
- 2026-12-23 · MS2: the Producer flagged QA and Codex waiting for the Editor since 20:48 UTC (T1's cause). The logs: Codex had it until about 20:52, lane B's test Editor ran
  20:53 to 20:59:38, then no Editor ran for 8 min while lane B studied the pictures (next lock 21:07:52). QA's T21 re-test (1.5 min) was ready at 20:53:49, but had to wait for the
  Producer's "go". Now in `milestones.md`, "The loop", step 3 (go in advance; untested).
- 2026-12-23 · MS2: build 3's code was ready at 18:59 UTC but waited 30+ min for QA's queue on build 2, with two lanes idle; building first would have cost QA about 8 min
  (the Producer's estimate). Now in `milestones.md`, "The loop", step 2.
- 2026-12-23 · Refresh limit, measured in the logs of 28 Claude threads: new = 60k tokens, 150 items = mostly 180k to 300k, Claude compacts by itself at about 370k (after 56 to 299 items). So 150
  stays, but items are a weak measure. The change: "To do when MS2 is finished".
- 2026-12-23 · MS2: from 16:02 UTC everything waited for the one Editor for 20+ min (measuring, two `-game` runs that hung at exit, then QA's four tests in a row; lanes A and B
  idle from 16:19). The dead processes keep memory (no two test Editors), the game's DLL (build 2 failed to link from 16:41 UTC) and
  probably some assets (`BP_Water`, `Lvl_Gym`) until the user restarted the PC at 18:14 UTC. Likely cause: a self-made timer that force-closed the game (3 runs without it closed
  cleanly, both with it hung); it was a quick fix for the crashed script below. Rule now in `unreal-mcp-lessons.md`. Agents can't rename the DLL (permission check refused it).
  What to change: "To do when MS2 is finished".
- 2026-12-23 · MS2: Codex had its clips ready 6 min after "go", then waited 20 min for build 1: the settings they plug into waited for all of lane A's code, and a
  crashed measuring script without a time limit held the Editor 6 min. Now in `milestones.md`, "Lanes" (settings first; untested, for the next run) and `locks.md` (time limit; now).
- 2026-12-23 · I told the user the full regression took 38 min; that was QA's estimate, the logs say 16. Measure from the logs before quoting a time.
- 2026-12-23 · MS1: most waiting was for tests, because everyone shares one Editor (QA rounds of 36 min to 1 h 40 min). An Editor ran for 288 of 393 min (from the logs). What helped: an idle build session
  testing another session's work, and writing the test script before the build was ready. Both are now in `milestones.md`, step 3.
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
