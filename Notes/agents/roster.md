# Agent roster (address book)

Owner: Agent Manager. The only place a current thread id is recorded. Refer to agents by role and look the id up here.
Last checked against T3: 2026-12-23 22:01 UTC. Item counts: see the agent board.

## Standing agents
| Role | Thread id | Model | Skill · note | Reports to | State |
|---|---|---|---|---|---|
| Agent Manager | `mcp:launch:dd86ba105c9e89ba2955d3b6a4e76417cfbcb36b9d683d88a8eb42e63df66c12` | Opus 5.6 high | `agent-manager` · `Notes/agents/agent-manager.md` | User | Live |
| Producer (lead) | `mcp:ce7a30c7-e539-4a6b-8e7d-1659ee647394` | Opus 5.6 | `producer` · `Notes/producer/board.md` | User | Live |
| Build Manager | `mcp:launch:b080013f5e39c049466d60f6471a7771e1b81f2c106bcbcf3468bf30b67b2cb5` | Sonnet 5.5 | `build-manager` · `Notes/build-manager.md` | Producer | Idle |
| Codex Advisor (art, tech art) | `mcp:launch:b6ce495afa2f9ec221daeda43c427dbe4e224935da3f873a4933e4bbd091b0e3` | GPT-6.3 Astra | `.agents/skills/producer` (Codex) · `Notes/producer/art-handoff.md` | Producer; user directly for art | Live |
| Designer | `mcp:launch:4d64b52ed6bc718602b80b43ed074399410e2a475e029d12eb1dd840229fdab7` | Opus 5.6 high | `designer` · `Notes/design-bible.md`, `Notes/design-questions.md` | User | Live |
| QA | `mcp:7c1563f0-fb45-49cd-8bbc-89d0fa3a0bbb` | Sonnet 5.5 medium | `qa` · `Notes/qa.md` (says how to ask for a test) | The session that asked | Wakes on messages only |
| Milestone watch | `mcp:7c0e085c-85de-4a08-b185-4d673e8b419c` | GPT-6.2 Sol medium | none · `Notes/agents/milestone-watch.md` | Producer when work has stopped; Codex Advisor at a Claude limit | Paused (MS2 in review) |
| Dashboard Keeper | `thread:delegated-task:command%3Amcp%3A340f7ae6-a19c-49a4-864d-71924fd26f12%3Adelegate-task%3A519ff303-85c7-4a7d-a137-a0ee1e6e62a6` | Haiku 5.5 medium | none · `Notes/agents/dashboard-keeper.md` (says how to message it) | Agent Manager (its sub agent) | Wakes on messages only |

## Feature sessions (the Producer's)
Earlier sessions are settled; what they know is in the feature notes. The Producer adds a row per session it starts.
| Session | Thread id | Model | Note | State |
|---|---|---|---|---|

## The user's own threads
Not agents of this team: leave them alone unless the user asks.
| Thread | Thread id | Model | For |
|---|---|---|---|
| Tailscale PC connection setup | `90d6ddb3-dc04-4900-9a30-bf640f1a3c05` | GPT-6.3 Astra | Reaching and waking the PC from the phone (sleep test) |

## Scheduled tasks
| Task | Id | Bound to | State |
|---|---|---|---|
| Milestone stall check (every 15 min) | `scheduled-task:4d165519-c7c2-4277-9319-7175c20415cc` | Milestone watch | Off since 2026-12-23 22:00 UTC (MS2 in review) |
