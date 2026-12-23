# Agent roster (address book)

Owner: Agent Manager. The only place a current thread id is recorded. Refer to agents by role and look the id up here.
Last checked against T3: 2026-12-23 15:22 UTC. Item counts: see the agent board.

## Standing agents
| Role | Thread id | Model | Skill · note | Reports to | State |
|---|---|---|---|---|---|
| Agent Manager | `mcp:6c2acf52-3c7d-4543-8b4a-b14042b5da57` | Opus 5.6 high | `agent-manager` · `Notes/agents/agent-manager.md` | User | Live |
| Producer (lead) | `mcp:launch:d2aada6b6e7d001f002c233d83f323a1d4680e56d7689e4d2fe4950c7e5048b0` | Opus 5.6 | `producer` · `Notes/producer/board.md` | User | Live |
| Build Manager | `mcp:launch:b080013f5e39c049466d60f6471a7771e1b81f2c106bcbcf3468bf30b67b2cb5` | Sonnet 5.5 | `build-manager` · `Notes/build-manager.md` | Producer | Idle |
| Codex Advisor (art, tech art) | `mcp:launch:97bf98152ea579f34d399a44dfcf936dd95db93a6d78ab2f59b942c8e9806196` | GPT-6.3 Astra | `.agents/skills/producer` (Codex) · `Notes/producer/art-handoff.md` | Producer; user directly for art | Live |
| Designer | `mcp:de45bd6a-0cf3-4325-b767-fe72fb730966` | Opus 5.6 high | `designer` · `Notes/design-bible.md`, `Notes/design-questions.md` | User | Live |
| QA | `mcp:7c1563f0-fb45-49cd-8bbc-89d0fa3a0bbb` | Sonnet 5.5 medium | `qa` · `Notes/qa.md` (says how to ask for a test) | The session that asked | Wakes on messages only |
| Milestone watch | `mcp:7c0e085c-85de-4a08-b185-4d673e8b419c` | GPT-6.2 Sol medium | none · `Notes/agents/milestone-watch.md` | Producer when work has stopped; Codex Advisor at a Claude limit | Paused; runs during a milestone |
| Dashboard Keeper | `thread:delegated-task:command%3Amcp%3Aaeef4cfd-5539-437d-a34d-dcf7ce3f3df4%3Adelegate-task%3Ac8530d6b-854b-42a2-b380-18424859b0a7` | Haiku 5.5 medium | none · `Notes/agents/dashboard-keeper.md` (says how to message it) | Agent Manager (its sub agent) | Wakes on messages only |

## Feature sessions (the Producer's)
None. Earlier sessions are settled; what they know is in the feature notes. The Producer adds a row per session it starts.
| Session | Thread id | Model | Note | State |
|---|---|---|---|---|

## Scheduled tasks
| Task | Id | Bound to | State |
|---|---|---|---|
| Milestone stall check (every 15 min) | `scheduled-task:4d165519-c7c2-4277-9319-7175c20415cc` | Milestone watch | Off; the Producer turns it on for a run |
