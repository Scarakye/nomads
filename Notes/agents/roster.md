# Agent roster (address book)

Owner: Agent Manager. The only place a current thread id is recorded. Refer to agents by role and look the id up here.
Last checked against T3: 2026-12-22 18:20 UTC. Item counts: see the agent board.

## Standing agents
| Role | Thread id | Model | Skill · note | Reports to | State |
|---|---|---|---|---|---|
| Agent Manager | `mcp:0f4a568d-bd64-468a-b04c-ff7e544fc48e` | Opus 5.6 high | `agent-manager` · `Notes/agents/agent-manager.md` | User | Live |
| Producer (lead) | `mcp:73fc9cd4-f607-4cad-8894-ae264605eaa0` | Opus 5.6 (user switched it; skill says Sonnet) | `producer` · `Notes/producer/board.md` | User | Live |
| Build Manager | `mcp:850b541e-6ad7-4ad2-8444-4aff4c187d31` | Sonnet 5.5 | `build-manager` · `Notes/build-manager.md` | Producer | Idle. 311 items: refresh due |
| Codex Advisor (art, tech art) | `mcp:76945eb0-1edd-4ac1-8393-68e7aca971a5` | GPT-6.2 Sol | `.agents/skills/producer` (Codex) · `Notes/producer/art-handoff.md` | Producer; user directly for art | Idle. 172 items: refresh due |
| Dashboard Keeper | `thread:delegated-task:command%3Amcp%3Ac7dabb9d-0709-4565-8a6d-550ff595b9b3%3Adelegate-task%3Ad3c1ee71-9f34-49db-8258-e5c7c510f90c` | Haiku 5.5 medium | none · `Notes/agents/dashboard-keeper.md` (says how to message it) | Agent Manager (its sub agent) | Wakes on messages only |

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
| Producer heartbeat (hourly, away mode only) | `scheduled-task:a11cc5a2-c22e-47b0-863c-0e344b1ad7f0` | Producer | Paused. Its prompt still names the retired Producer id `mcp:60ed29ae-…` |
