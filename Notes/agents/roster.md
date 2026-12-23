# Agent roster (address book)

Owner: Agent Manager. The only place a current thread id is recorded. Refer to agents by role and look the id up here.
Last checked against T3: 2026-12-22 18:38 UTC. Item counts: see the agent board.

## Standing agents
| Role | Thread id | Model | Skill · note | Reports to | State |
|---|---|---|---|---|---|
| Agent Manager | `mcp:launch:cc7599a09919ff00c0db58144dd999504e52bedc5fbc0fbf81c013ea0aef7dfe` | Opus 5.6 high | `agent-manager` · `Notes/agents/agent-manager.md` | User | Live |
| Producer (lead) | `mcp:launch:1d00e39aab2d3686e83d4199e40edcd7d0549f0dcc8af447cf89366ee27e5cc7` | Opus 5.6 | `producer` · `Notes/producer/board.md` | User | Live |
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
| weather-panel-1 | `mcp:f2218ef2-f8a6-4809-9cb0-bae4531de157` | Sonnet 5.5 | `Notes/weather-panel.md` | Idle: QA passed, waits for the MS1 review |
| behaviour-3 | `mcp:launch:1a4b17e577827093f6cc4e904aad8137ab304f8b992d0f3272b6c44bac17b40b` | Sonnet 5.6 | `Notes/nomad-behaviour.md` | Idle: MS1 lane A done, waits for the review |
| hud-world-1 | `mcp:launch:ecb2c543c98f9aa1419a17b79f381a15633d7a19ca154701dc5d60b1437e7b50` | Sonnet 5.6 | `Notes/hud-world.md` | Idle: MS1 lane B done, waits for the review |
| discovery-1 | `mcp:launch:de897c1d1a331b34fd05cb9410b963cc67c6fdb13df0e2224deb2bb58b539fec` | Opus 5.6 | `Notes/discovery-memory.md` | Idle: MS1 lane B done, waits for the review |

## Scheduled tasks
| Task | Id | Bound to | State |
|---|---|---|---|
| Milestone stall check (every 15 min) | `scheduled-task:4d165519-c7c2-4277-9319-7175c20415cc` | Milestone watch | Off since 2026-12-23 (MS1 is in review); the Producer turns it on for a run |
