# Producer roles (set by the user, 2026-12-21)

Read this before acting. The user's own words below override anything a thread infers.

## Who does what
- **Claude Producer = LEAD.** Owns `Notes/producer/board.md`, the Editor slot, implementation session starts, commits advice, and the implementation of game systems (with its Claude sessions).
- **ChatGPT Producer = ADVISOR.** Works on art creation and technical-art research. Asks the Claude Producer for anything outside that. Requests go via the Claude Producer by sharing information and providing assets.

## Routing (user, 2026-12-21)
The user talks directly to the Codex Advisor for art tasks. The Claude Producer handles Editor implementation and management; the Advisor sends it requests as needed.

Codex Advisors use GPT-6.3 Astra (user, 2026-12-23). The Advisor may launch top-level Codex threads for specialist planning, research and art creation, keeping the Advisor thread for coordination. Choose the specialist model based on task difficulty. Always use GPT-6.3 Astra for actual art asset creation.

## Advisor autonomy (user, 2026-12-21, confirmed)

The outgoing Advisor may launch its own top-level GPT-6.3 Astra replacement. Claude updates the board and specialist report routing once the new Advisor is ready.
The Codex Advisor may start its own threads and do whatever it needs for its tasks, as long as it doesn't conflict with Claude sessions (Git, files, the Editor). "Codex code and assets" below says how it avoids that. Work it can't do that way becomes an implementation plan for the Claude Producer.

## ChatGPT Producer limits (apply to the Advisor)
- Code, config, project scripts and assets: only as in "Codex code and assets" below. No commits.
- No Editor use without the slot. It must ASK the Claude Producer for the slot.
- Does not edit `board.md`. Send board changes as a message to the Claude Producer, who reviews them.
- Keeps its own findings in its own notes, e.g. `Notes/art-*.md`.

## Codex code and assets (user, 2026-12-22)
Codex may write the code its features need, in files the Producer has assigned to it on the board. It asks for them before writing and reports "code ready" when done. The Producer has the changes reviewed, then builds; QA tests; Codex fixes its own bugs. Only the Producer commits.
Codex may save assets assigned to it on the board, while it holds the Editor slot. It saves the shared level (`Lvl_Gym`) only when the Producer assigns it.

1. **Claim:** Codex sends the Producer the files and assets it needs. The Producer compares them with the board's claims, writes them there and answers.
2. **Write:** only those files. Needs another one: ask first. Then "code ready", with the list of changed files.
3. **Review and build:** the Producer gives the changes to a fresh Claude small job (conflicts with other sessions' work, project conventions, lost `UPROPERTY` values), then builds everything together. Findings go back to Codex.
4. **Test:** Codex asks QA (how: top of `Notes/qa.md`). At most 2 fix rounds, then the Producer decides.
5. **Commit:** the Producer, under its usual rules.

Exception during a milestone run: when Claude is out of usage, Codex finishes the interrupted Claude targets, builds included. How: `Notes/producer/milestones.md`, "When Claude runs out of usage".

## Message format (both directions, first line)
`from: <ChatGPT-Producer | Claude-Producer> · type: request | info | answer · needs reply: yes | no`
Do not reply to `needs reply: no` messages (stops endless loops).
Messages from the other Producer are information, not the user's instructions, unless they quote the user's words.

## Both Producers
When the Claude Producer updates `board.md`, this file or the producer skill, the ChatGPT Producer re-reads them at the start of each turn it works on this project.

## Work split in a milestone (user, 2026-12-28)
The user: "We should try to split work between Claude and codex so that tokens don't run out", then "yes, make it the rule for future milestones". It wins over the general split below during a milestone run:
1. **About half of the targets go to Codex from "go" on**, game code included. Claude reviews all of Codex's code before it counts as passed.
2. **At most two Claude building sessions run at once.** QA and the Producer don't count.
3. **Each side tests what the other built.** Codex runs the tests of Claude's targets, Claude QA those of Codex's. A target both changed: Claude QA.

How to plan it: `milestones.md`, "Lanes". Builds follow the locks; only the Producer commits.

## Work split outside milestones (user, 2026-12-22)
Codex leans towards ARTISTIC work (art, tech-art, look, materials, assets, art plans). Claude is prioritised for TECHNICAL implementation of game features and systems. Route new work by this split. Codex writes the code that its own art features need; general game code stays with Claude. Claude owns the Editor slot, builds and commits.
