# Agent roster (address book)

Owner: Agent Manager. The only place a current thread id is recorded. Refer to agents by role and look the id up here.
Last checked against T3: 2026-12-28 04:10 UTC. Item counts: see the agent board.

## Standing agents
| Role | Thread id | Model | Skill · note | Reports to | State |
|---|---|---|---|---|---|
| Agent Manager | `mcp:launch:4a4ac671000395cd1bd31dbe9174fb7efcd44238e80c656796d3733c4b003e32` | Opus 5.6 high | `agent-manager` · `Notes/agents/agent-manager.md` | User | Live |
| Producer (lead) | `mcp:8e635552-e764-43dc-afb9-9f199cc43e31` | Opus 5.6 | `producer` · `Notes/producer/board.md` | User | Live |
| Build Manager | `mcp:launch:b080013f5e39c049466d60f6471a7771e1b81f2c106bcbcf3468bf30b67b2cb5` | Sonnet 5.5 | `build-manager` · `Notes/build-manager.md` | Producer | Idle |
| Codex Advisor (art, tech art) | `mcp:launch:28042d39038569710a5d27707336be0b07810b99824d3a11db93d1c774f502e5` | GPT-6.3 Astra | `.agents/skills/producer` (Codex) · `Notes/producer/art-handoff.md` | Producer; user directly for art | Live |
| Designer | `mcp:launch:b6f5dcbd4dde1e76b00dac1be11d9e33acba1498a8496635be7520e214fae820` | Opus 5.6 high | `designer` · `Notes/design-bible.md`, `Notes/design-questions.md` | User | Live |
| QA | `mcp:7c1563f0-fb45-49cd-8bbc-89d0fa3a0bbb` | Sonnet 5.5 medium | `qa` · `Notes/qa.md` (says how to ask for a test) | The session that asked | Wakes on messages only |
| Milestone watch | `mcp:7c0e085c-85de-4a08-b185-4d673e8b419c` | GPT-6.2 Sol medium | none · `Notes/agents/milestone-watch.md` | Producer when work has stopped; Codex Advisor at a Claude limit | Off, MS4 in review |
| Dashboard Keeper | `thread:delegated-task:command%3Amcp%3A1162a7e7-3cc3-4832-ae1c-6cc0dd458b46%3Adelegate-task%3A6cbbe923-8eb0-431d-a407-6affb8fe8b27` | Haiku 5.5 medium | none · `Notes/agents/dashboard-keeper.md` (says how to message it) | Agent Manager (its sub agent) | Wakes on messages only |

## Feature sessions (the Producer's)
Earlier sessions are settled; what they know is in the feature notes. The Producer adds a row per session it starts.
| Session | Thread id | Model | Note | State |
|---|---|---|---|---|
| MS4 World and zone | `mcp:96793e4c-e30f-4138-a17a-1ac69bdd47b3` | Sonnet 5.6 medium | `Notes/campsite-zone.md` | Settled 2026-12-28 01:17 UTC, done |
| MS4 Build menu | `mcp:adb2df0a-a7f4-4d28-8c94-afecbfd9725a` | Sonnet 5.6 medium | `Notes/build-menu.md` | Settled 2026-12-28 01:17 UTC, done |
| MS4 Behaviour | `mcp:7ec63d55-e0fc-478e-aad7-80c28c149fc9` | Opus 5.6 high | `Notes/campsite-behaviour.md` | Settled 2026-12-28 01:17 UTC, done |
| MS4 Search and sites | `mcp:d7d735a7-4d63-490f-aae2-9d23f09769dc` | Sonnet 5.6 medium | `Notes/campsite-search.md` | Settled 2026-12-28 01:17 UTC, done |

## The user's own threads
Not agents of this team: leave them alone unless the user asks.
| Thread | Thread id | Model | For |
|---|---|---|---|
| Tailscale PC connection setup | `90d6ddb3-dc04-4900-9a30-bf640f1a3c05` | GPT-6.3 Astra | Reaching and waking the PC from the phone (sleep test) |

## Scheduled tasks
| Task | Id | Bound to | State |
|---|---|---|---|
| Milestone stall check (every 15 min) | `scheduled-task:4d165519-c7c2-4277-9319-7175c20415cc` | Milestone watch | Off since 2026-12-28, MS4 in review |
| Reminder for the user: turn off the work connectors (once, 2026-12-28 14:00 UTC) | `scheduled-task:acc6d0bb-1e9e-4239-bd4a-19c68523feb0` | A new thread; delete this row after it ran | Waiting |
