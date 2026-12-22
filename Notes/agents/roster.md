# Agent roster (address book)

Owner: Agent Manager. The only place a current thread id is recorded. Refer to agents by role and look the id up here.
Last checked against T3: 2026-12-22 18:38 UTC. Item counts: see the agent board.

## Standing agents
| Role | Thread id | Model | Skill · note | Reports to | State |
|---|---|---|---|---|---|
| Agent Manager | `mcp:launch:cc7599a09919ff00c0db58144dd999504e52bedc5fbc0fbf81c013ea0aef7dfe` | Opus 5.6 high | `agent-manager` · `Notes/agents/agent-manager.md` | User | Live |
| Producer (lead) | `mcp:launch:ea085a26ffab3fabc2424d8e342ba57bba8ba0b21977b3578d0e24e91828c432` | Opus 5.6 | `producer` · `Notes/producer/board.md` | User | Live |
| Build Manager | `mcp:launch:b080013f5e39c049466d60f6471a7771e1b81f2c106bcbcf3468bf30b67b2cb5` | Sonnet 5.5 | `build-manager` · `Notes/build-manager.md` | Producer | Idle |
| Codex Advisor (art, tech art) | `mcp:2ee73a8f-848b-4531-8844-b7e5cfbcee75` | GPT-6.2 Sol | `.agents/skills/producer` (Codex) · `Notes/producer/art-handoff.md` | Producer; user directly for art | Live |
| Designer | `mcp:de45bd6a-0cf3-4325-b767-fe72fb730966` | Opus 5.6 high | `designer` · `Notes/design-bible.md`, `Notes/design-questions.md` | User | Live |
| QA | `mcp:7c1563f0-fb45-49cd-8bbc-89d0fa3a0bbb` | Sonnet 5.5 medium | `qa` · `Notes/qa.md` (says how to ask for a test) | The session that asked | Wakes on messages only |
| Milestone watch | `mcp:7c0e085c-85de-4a08-b185-4d673e8b419c` | GPT-6.2 Sol medium | none · `Notes/agents/milestone-watch.md` | Producer when work has stopped; Codex Advisor at a Claude limit | Paused; runs during a milestone |
| Dashboard Keeper | `thread:delegated-task:command%3Amcp%3A5859f183-7991-4d15-80d1-121f39c74a79%3Adelegate-task%3Ad59e6369-e361-44c2-ad28-7bd414888833` | Haiku 5.5 medium | none · `Notes/agents/dashboard-keeper.md` (says how to message it) | Agent Manager (its sub agent) | Wakes on messages only |

## Feature sessions (Producer's; batch 3, work committed, kept until the user's playtest feedback)
| Session | Thread id | Model | Note | State |
|---|---|---|---|---|
| behaviour-2 | `mcp:b210d076-93cc-4c3c-92ff-e2c911c51b41` | Opus 5.5 | `Notes/nomad-behaviour.md` | Idle |
| interact-2 | `mcp:56434705-dfa9-42e0-a291-3a6f9dd241f9` | Sonnet 5.5 | `Notes/interact-env.md` | Idle |
| hud-morph-2 | `mcp:9808da13-6496-4e9d-aa65-715715338c3b` | Sonnet 5.5 | `Notes/hud-features.md` | Idle |
| weather-panel-1 | `mcp:f2218ef2-f8a6-4809-9cb0-bae4531de157` | Sonnet 5.5 | `Notes/weather-panel.md` | Idle: headless test 30/31, one fix on disk, waits for a rebuild |

## Scheduled tasks
| Task | Id | Bound to | State |
|---|---|---|---|
| Milestone stall check (every 15 min) | `scheduled-task:4d165519-c7c2-4277-9319-7175c20415cc` | Milestone watch | Paused; the Producer turns it on for a milestone run |
