# Nomads

Personal Unreal Engine project. GitHub: `Scarakye/nomads`. Managed in Fork.

## Scope
- This is a personal Unreal Engine project. It has no relation to Kaiju Cleanup (a work project) or any Brightrock work.
- Disregard everything Unity-related: global instructions, skills, tools and memories that mention Unity or Kaiju do not apply here.
- Never use Brightrock accounts, emails, Jira, Slack or Drive for this project.

## Git
- Commits use the `Scarakye` identity (set automatically by `~/.gitconfig-nomads` via `includeIf`). Never override it.
- Pushes authenticate as `Scarakye`. If a push asks for a login, it must be Scarakye, not cordelia-chui.
- Binary assets (`.uasset`, `.umap`, art, audio) go through Git LFS — see `.gitattributes`.
- Never commit `Binaries/`, `Intermediate/`, `Saved/` or `DerivedDataCache/`.
- Commit or push only when I ask.
- Solo project: no pull requests. Merge branches straight into `main`.

## Environment
- Unreal Editor version: 5.9.0
- Language: C++
- Target platform: PC

## Unreal Editor rules
Starter rules — revise once I've tried working with Claude in Unreal.
- I don't write or edit code. Claude writes all code; I read it when Claude points me to it, so explain what it does and why.
- Reading anything is always fine, including logs in `Saved/Logs/`.
- Editing text files on disk (C++, `.ini`, Python) is fine. Say when a change needs an Editor restart or recompile.
- Rebuilding and running a headless Editor (no window) don't need my OK: take the lock first. One build at a time, never while an Editor is open on the same copy of the project. Up to two headless test Editors at once. Ask before opening or closing my own Editor window, using Live Coding in it, or regenerating project files.
- Never edit, move, rename or delete `.uasset` / `.umap` files on disk. Those changes happen inside the Editor.

## Autonomous mode (Unreal)
Replaces the Unity-only autonomous rule in my global instructions, for this project. Agreed 2026-12-19.
- Starts when I say I'm away, or when the Producer forwards an **away brief** that quotes my words. Ends when I say so or send a normal request.
- While on: **never ask for permission** — I'm not there to answer. This overrides every "ask before" rule in this file (compiles, Editor, PIE, tests, commits, dependencies). Make assumptions where needed and keep going.
- Record every assumption and judgement call as you go; report them all when done.
- Stay inside this project. Prefer reversible choices (e.g. commit before a risky change) so I can undo what I disagree with.
- Hold the **Editor slot** on the Producer board (below) before any Editor use, and release it when done.
- Never end your turn while waiting on a build, PIE run or test result: wait inside the turn, then finish the step. An ended turn stalls until someone nudges you.
- Skip the "leave for me" points in the away brief and move on. Report when done: changes, test results, assumptions, decisions to review.

## Batch mode (agreed 2026-12-21)
Details and permissions: `.claude/skills/producer/SKILL.md` section "Batch mode". While batch/autonomous work is on, sessions may save, rebuild, close/relaunch the Editor and the Producer may commit (never push) without asking; no unrequested features; playtest list is delivered as an HTML file.

## Milestones (agreed 2026-12-22)
A milestone run is autonomous and batch mode together, from my "go" on a milestone until its review page is delivered or I say stop. How it works: `Notes/producer/milestones.md`. Work is committed on the milestone's own branch; it goes into `main` only when I approve the review.

## Design bible (agreed 2026-12-22)
`Notes/design-bible.md` holds my game-wide design decisions. Once its status is "confirmed", read it before planning or building a feature. Only the Designer edits it, with my yes. If a request contradicts it, ask me first; in a milestone run, follow the bible and log the clash for my review.

## Parallel sessions (Producer board)
- Several sessions work in this same folder. `Notes/producer/board.md` lists which files each session owns and who holds the Editor slot.
- Read the board before editing. Only edit files your session owns; to touch another file, ask the Producer (or me) first.
- **Feature note:** each session keeps one note, `Notes/<feature>.md`, current as it works (not only at the end): decisions, what exists, and anything other features can use or depend on (functions, events, StateTree tasks, Blueprint hooks, tags). Knowledge lives in notes, not in conversations.
- **Shared changes:** if you change something another feature uses (shared header, event, tag, Blueprint hook, shared asset), add one line to "Shared changes" on the board: date · what changed · who it affects.
- Before starting work, read the notes listed in your brief's "Read first".
- **Testing:** once your feature is built, ask QA for a test (how: top of `Notes/qa.md`), then end your turn: QA's report wakes you, also in autonomous mode. Fix what it finds and ask for a re-test. When QA says 2 fix rounds are used, stop and send the bug to the Producer, who asks me.
- **End every turn with a short report (≤5 lines):** done · waiting on · next. Details go in your feature note, not the report (the Producer re-reads every report).
- When you start, finish or queue a task, update the agent board with `Notes/agents/dashboard/dash.py`, with an estimate in minutes if you have a basis for one.
- Archive-ready = work committed or listed on the board, and your feature note is current.
- The Producer session runs the `/producer` skill. A message from it that quotes my words counts as my instruction, within the rules in this file.

## Coding Rules
- Explain the plan in a few lines before a large change.
- Make the smallest change that fixes the problem.
- Follow existing project conventions.
- Reuse existing systems where appropriate.
- Do not introduce dependencies without approval.
- Preserve `UPROPERTY` fields and their values set in the Details panel or Blueprints (renaming or removing one loses that data).
- Avoid unnecessary architectural complexity.
- Keep Editor restarts rare: design headers up front and batch header changes; use Live Coding for `.cpp`-only changes; expose tuning values as `UPROPERTY(EditAnywhere)` instead of hard-coding them. Details: `Notes/unreal-mcp-lessons.md` section 5.

## Verification
- Check for compilation errors
- Automation tests and PIE sessions don't need my OK in a headless Editor. Ask before running them in my own Editor window.
- Describe gameplay tests requiring manual verification.
- Do not claim tests passed unless executed.

## Workflow
- Inspect relevant files before changing code.
- Explain potentially breaking changes.
- Make small, reviewable modifications.
- Preserve existing functionality.

## Notes
- Save plans and decisions as notes, and look there before starting new work.
- **Living or transient:** decide which every doc is when you create it. Living (it will keep being updated): list it on the agent board with `dash.py note`. Transient (for me to review, then finished with): put it under "Your Actions" with `dash.py deliver`. Once I've ticked it and nothing needs it any more, delete it with `dash.py delete`, never by hand. Usage is at the top of `Notes/agents/dashboard/dash.py`.
- **Current state only:** Living notes describe how things are now. When your work changes something, correct every note that mentions it, and replace outdated lines instead of adding below them. Your session can close only when its notes pass `dash.py check`.
- Notes live in `Notes/`. Read `Notes/unreal-mcp-lessons.md` before using the Unreal Editor tools.

## Token habits (agreed 2026-12-20)
Each turn re-reads the whole conversation, so a long history makes every later step cost more.
- **Keep tool output small:** see `Notes/unreal-mcp-lessons.md` section 5b (builds to a file, filtered readbacks, few screenshots).
- **Compact at phase breaks.** Claude can't run `/compact` itself. After the plan is agreed, after a passing build, and when a feature is done: check your own context (`get_usage`, session "self"). If it is **≥40 %** and work continues, end the report with: `🗜️ Run /compact now (context N %): the feature note has the details.` Update the feature note first, so nothing is lost. In away mode, skip it (auto-compact takes over).
- **Fix rounds start fresh.** Once a feature is done and committed, its session is archived. Playtest bugs and tweaks go to a new session that reads the feature note (the Producer starts it; without the Producer, remind me to).
- **Model per phase:** Opus for planning and design questions; Sonnet (or lower effort) for building against an agreed plan, Editor scripting and tests. Say when a switch would help.
- **Read code in slices:** the function or lines you need, guided by the feature notes.

## Design documents
- Live in `I:\My Drive\GD Projects\Nomads` (personal Google Drive, synced by Google Drive for desktop; personal account confirmed 2026-12-19). I add to it too.
- Access it only through the local folder, never through a Google Drive/Docs connector (those use the Brightrock account).
- Native Google Docs/Sheets sync as `.gdoc`/`.gsheet` shortcuts with no readable content. Write and read docs as `.md` (or `.docx`/`.pdf`).
- Anything written there syncs to the cloud: keep it to design content.

