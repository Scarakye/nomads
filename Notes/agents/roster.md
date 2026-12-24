# Agent roster (address book)

Owner: Agent Manager. The only place a current thread id is recorded. Refer to agents by role and look the id up here.
Last checked against T3: 2026-12-24 00:15 UTC. Item counts: see the agent board.

## Standing agents
| Role | Thread id | Model | Skill · note | Reports to | State |
|---|---|---|---|---|---|
| Agent Manager | `mcp:a8cc7ec3-a3c4-4b8c-a1ad-a1b05771a048` | Opus 5.6 high | `agent-manager` · `Notes/agents/agent-manager.md` | User | Live |
| Producer (lead) | `mcp:c371fb65-008a-424c-a9c3-5c1e2f276548` | Opus 5.6 | `producer` · `Notes/producer/board.md` | User | Live |
| Build Manager | `mcp:launch:b080013f5e39c049466d60f6471a7771e1b81f2c106bcbcf3468bf30b67b2cb5` | Sonnet 5.5 | `build-manager` · `Notes/build-manager.md` | Producer | Idle |
| Codex Advisor (art, tech art) | `mcp:launch:b6ce495afa2f9ec221daeda43c427dbe4e224935da3f873a4933e4bbd091b0e3` | GPT-6.3 Astra | `.agents/skills/producer` (Codex) · `Notes/producer/art-handoff.md` | Producer; user directly for art | Live |
| Designer | `mcp:launch:4d64b52ed6bc718602b80b43ed074399410e2a475e029d12eb1dd840229fdab7` | Opus 5.6 high | `designer` · `Notes/design-bible.md`, `Notes/design-questions.md` | User | Live |
| QA | `mcp:7c1563f0-fb45-49cd-8bbc-89d0fa3a0bbb` | Sonnet 5.5 medium | `qa` · `Notes/qa.md` (says how to ask for a test) | The session that asked | Wakes on messages only |
| Milestone watch | `mcp:7c0e085c-85de-4a08-b185-4d673e8b419c` | GPT-6.2 Sol medium | none · `Notes/agents/milestone-watch.md` | Producer when work has stopped; Codex Advisor at a Claude limit | Paused (no milestone running) |
| Dashboard Keeper | `thread:delegated-task:command%3Amcp%3A50ae26fe-b9d5-4de9-a652-ec367eab512c%3Adelegate-task%3Ad415f560-98fe-4f3f-a765-70001cf452ab` | Haiku 5.5 medium | none · `Notes/agents/dashboard-keeper.md` (says how to message it) | Agent Manager (its sub agent) | Wakes on messages only |

## Feature sessions (the Producer's)
Earlier sessions are settled; what they know is in the feature notes. The Producer adds a row per session it starts.
| Session | Thread id | Model | Note | State |
|---|---|---|---|---|
| MS3 D World maps | `mcp:launch:1c7d3d6a5f8776a4be110f846947a0221ad2d52c5abf1edc533984e1a7c22346` | Opus 5.6 high | `Notes/world-maps.md` | Planning, no code before "go" |
| MS3 A Behaviour | `mcp:launch:9e565d4fd28379bc29dfb13ec62559bfef76b7d0c1e41f582361aeacd190c590` | Opus 5.6 high | `Notes/nomad-behaviour.md` | Planning, no code before "go" |
| MS3 B HUD, camera, flow | `mcp:launch:16fbcb465d480750a362ec2e7a9daf7aeeaa092d472f18b851e48f7e928b5003` | Opus 5.6 high | `Notes/hud-world.md` | Planning, no code before "go" |

## The user's own threads
Not agents of this team: leave them alone unless the user asks.
| Thread | Thread id | Model | For |
|---|---|---|---|
| Tailscale PC connection setup | `90d6ddb3-dc04-4900-9a30-bf640f1a3c05` | GPT-6.3 Astra | Reaching and waking the PC from the phone (sleep test) |

## Scheduled tasks
| Task | Id | Bound to | State |
|---|---|---|---|
| Milestone stall check (every 15 min) | `scheduled-task:4d165519-c7c2-4277-9319-7175c20415cc` | Milestone watch | Off since 2026-12-23 22:00 UTC (no milestone running) |
