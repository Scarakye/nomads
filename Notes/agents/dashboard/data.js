window.dashData({
 "itemLimit": 150,
 "agents": [
  {
   "id": "agent-manager",
   "name": "Agent Manager",
   "group": "standing",
   "model": "Opus 5.6",
   "reports": "you",
   "queue": [
    {
     "title": "Refresh Build Manager thread",
     "min": null
    },
    {
     "title": "Refresh Producer thread",
     "min": null
    },
    {
     "title": "Refresh Codex Advisor thread",
     "min": null
    }
   ],
   "done": [
    {
     "title": "Build the agent dashboard, first draft",
     "start": "2026-12-22T17:13:00Z",
     "min": null,
     "end": "2026-12-22T17:16:49Z"
    },
    {
     "title": "Dashboard round 2: compact calendar, folding sections",
     "start": "2026-12-22T17:27:02Z",
     "min": null,
     "end": "2026-12-22T17:28:18Z"
    },
    {
     "title": "Dashboard round 3: hourly calendar columns",
     "start": "2026-12-22T17:30:09Z",
     "min": null,
     "end": "2026-12-22T17:30:29Z"
    },
    {
     "title": "Dashboard round 4: Your Actions, Agent Notes, Editor flag",
     "start": "2026-12-22T17:43:51Z",
     "min": null,
     "end": "2026-12-22T17:47:41Z"
    },
    {
     "title": "Sort the 46 old docs: delete command, backup, reading",
     "start": "2026-12-22T17:54:23Z",
     "min": null,
     "end": "2026-12-22T18:00:42Z"
    },
    {
     "title": "Save facts, then delete the approved docs",
     "start": "2026-12-22T18:03:59Z",
     "min": null,
     "end": "2026-12-22T18:05:27Z"
    }
   ],
   "items": 38,
   "waiting": "the Producer to delete and commit"
  },
  {
   "id": "producer",
   "name": "Producer",
   "group": "standing",
   "model": "Opus 5.6",
   "reports": "you",
   "queue": [],
   "done": [
    {
     "title": "Batch 3 coordination",
     "start": "2026-12-22T14:26:57Z",
     "end": "2026-12-22T15:27:00Z"
    }
   ],
   "items": 206,
   "waiting": "weather-panel-1's code, your batch 3 feedback"
  },
  {
   "id": "build-manager",
   "name": "Build Manager",
   "group": "standing",
   "model": "Sonnet 5.5",
   "reports": "Producer",
   "queue": [],
   "done": [],
   "items": 311
  },
  {
   "id": "codex-advisor",
   "name": "Codex Advisor",
   "group": "standing",
   "model": "GPT-6.2 Sol",
   "reports": "Producer, you for art",
   "queue": [],
   "done": [],
   "items": 172
  },
  {
   "id": "behaviour-2",
   "name": "behaviour-2",
   "group": "feature",
   "model": "Opus 5.5",
   "reports": "Producer",
   "queue": [],
   "done": [
    {
     "title": "Batch 3: haul, rest, watching, orders",
     "start": "2026-12-22T14:26:01Z",
     "end": "2026-12-22T15:02:41Z"
    }
   ],
   "items": 193,
   "waiting": "your batch 3 playtest feedback"
  },
  {
   "id": "interact-2",
   "name": "interact-2",
   "group": "feature",
   "model": "Sonnet 5.5",
   "reports": "Producer",
   "queue": [],
   "done": [
    {
     "title": "Batch 3: hover/select, right-click, grass",
     "start": "2026-12-22T14:26:10Z",
     "end": "2026-12-22T15:07:06Z"
    }
   ],
   "items": 190,
   "waiting": "your batch 3 playtest feedback"
  },
  {
   "id": "hud-morph-2",
   "name": "hud-morph-2",
   "group": "feature",
   "model": "Sonnet 5.5",
   "reports": "Producer",
   "queue": [],
   "done": [
    {
     "title": "Batch 3: time bar, random morph",
     "start": "2026-12-22T14:26:16Z",
     "end": "2026-12-22T15:10:24Z"
    }
   ],
   "items": 204,
   "waiting": "your batch 3 playtest feedback"
  },
  {
   "id": "weather-panel-1",
   "name": "weather-panel-1",
   "group": "feature",
   "model": "Sonnet 5.5",
   "reports": "Producer",
   "queue": [],
   "done": [],
   "current": {
    "title": "Time & weather cheat panel: code",
    "start": "2026-12-22T18:01:35Z",
    "min": null
   }
  }
 ],
 "updated": "2026-12-22T18:05:27Z",
 "itemsAt": "2026-12-22T17:16:29Z",
 "editor": null,
 "notes": [
  {
   "path": "CLAUDE.md",
   "title": "Project rules (CLAUDE.md)",
   "group": "Rules for all agents"
  },
  {
   "path": "Notes/producer/roles.md",
   "title": "Who does what: Producer and Codex Advisor",
   "group": "Rules for all agents"
  },
  {
   "path": "Notes/producer/locks.md",
   "title": "Editor and build locks",
   "group": "Rules for all agents"
  },
  {
   "path": "Notes/unreal-mcp-lessons.md",
   "title": "Working in the Unreal Editor: lessons",
   "group": "Rules for all agents"
  },
  {
   "path": ".claude/skills/agent-manager/SKILL.md",
   "title": "Agent Manager skill",
   "group": "Skills"
  },
  {
   "path": ".claude/skills/producer/SKILL.md",
   "title": "Producer skill",
   "group": "Skills"
  },
  {
   "path": ".claude/skills/build-manager/SKILL.md",
   "title": "Build Manager skill",
   "group": "Skills"
  },
  {
   "path": ".agents/skills/producer/SKILL.md",
   "title": "Codex Advisor skill",
   "group": "Skills"
  },
  {
   "path": ".agents/skills/illustrated-art-plan/SKILL.md",
   "title": "Illustrated art plan skill (Codex)",
   "group": "Skills"
  },
  {
   "path": "Notes/agents/agent-manager.md",
   "title": "Agent Manager note",
   "group": "Agents and planning"
  },
  {
   "path": "Notes/agents/roster.md",
   "title": "Agent roster",
   "group": "Agents and planning"
  },
  {
   "path": "Notes/producer/board.md",
   "title": "Producer board",
   "group": "Agents and planning"
  },
  {
   "path": "Notes/build-manager.md",
   "title": "Build Manager note",
   "group": "Agents and planning"
  },
  {
   "path": "Notes/producer/art-handoff.md",
   "title": "Codex Advisor handoff",
   "group": "Agents and planning"
  },
  {
   "path": "Notes/art-direction.md",
   "title": "Art direction",
   "group": "Art"
  },
  {
   "path": "Notes/look-dev.md",
   "title": "Look-dev",
   "group": "Art"
  },
  {
   "path": "Notes/art-global-time-weather-plan.md",
   "title": "Time of day and weather",
   "group": "Art"
  },
  {
   "path": "Notes/nomad-behaviour.md",
   "title": "Behaviour",
   "group": "Game features"
  },
  {
   "path": "Notes/nomad-survival.md",
   "title": "Survival",
   "group": "Game features"
  },
  {
   "path": "Notes/nomad-status.md",
   "title": "Status effects",
   "group": "Game features"
  },
  {
   "path": "Notes/nomad-knowledge.md",
   "title": "Knowledge",
   "group": "Game features"
  },
  {
   "path": "Notes/nomad-genetics.md",
   "title": "Genetics",
   "group": "Game features"
  },
  {
   "path": "Notes/nomad-gen-tool.md",
   "title": "Nomad Gen Tool",
   "group": "Game features"
  },
  {
   "path": "Notes/biped.md",
   "title": "Biped bodies",
   "group": "Game features"
  },
  {
   "path": "Notes/morph-pilot.md",
   "title": "Coat morphs",
   "group": "Game features"
  },
  {
   "path": "Notes/portrait.md",
   "title": "Character panel portrait",
   "group": "Game features"
  },
  {
   "path": "Notes/hud-features.md",
   "title": "HUD",
   "group": "Game features"
  },
  {
   "path": "Notes/interact-env.md",
   "title": "Interacting with the environment",
   "group": "Game features"
  },
  {
   "path": "Notes/timescale-cheat.md",
   "title": "Time scale cheat",
   "group": "Game features"
  },
  {
   "path": "Notes/unit-state-system-plan.md",
   "title": "Unit state system",
   "group": "Game features"
  },
  {
   "path": "Notes/environment-plan.md",
   "title": "Test environment",
   "group": "Game features"
  },
  {
   "path": "Notes/tuning-values.md",
   "title": "Tuning values",
   "group": "Game features"
  },
  {
   "path": "Notes/art-morph-gen-tool-plan.md",
   "title": "Gen Tool morph behaviour",
   "group": "Art"
  },
  {
   "path": "Notes/art-morph-implementation.md",
   "title": "Coat morph art rules",
   "group": "Art"
  },
  {
   "path": "Notes/art-terrain-definition-plan.md",
   "title": "Terrain definition plan",
   "group": "Art"
  },
  {
   "path": "Notes/biped-art-handoff.md",
   "title": "Biped art export and rig facts",
   "group": "Art"
  },
  {
   "path": "Notes/env-import.md",
   "title": "Environment meshes and Gym display copies",
   "group": "Art"
  },
  {
   "path": "Notes/material-test.md",
   "title": "Material test (kept assets and scripts)",
   "group": "Art"
  },
  {
   "path": "Notes/outline-normals.md",
   "title": "Outline normals contract",
   "group": "Art"
  },
  {
   "path": "Notes/terrain-proof.md",
   "title": "Terrain palette in the Gym",
   "group": "Art"
  },
  {
   "path": "Notes/visual-review.html",
   "title": "Screenshot comparison page",
   "group": "Art"
  },
  {
   "path": "Notes/unit-control-plan.md",
   "title": "Unit size and RTS controls",
   "group": "Game features"
  },
  {
   "path": "Notes/producer/queue-schema.md",
   "title": "queue.json format",
   "group": "Agents and planning"
  },
  {
   "path": "Notes/producer/testing-session-spec.md",
   "title": "Testing session spec",
   "group": "Agents and planning"
  },
  {
   "path": "Notes/design-briefs.md",
   "title": "Your design briefs, in your words",
   "group": "Game features"
  },
  {
   "path": "Notes/art-extra-bones-plan.md",
   "title": "Plan: ears, horns and part combinations",
   "group": "Art"
  },
  {
   "path": "Notes/art-quadruped-anatomy-plan.md",
   "title": "Plan: quadruped nomads",
   "group": "Art"
  }
 ],
 "actions": [
  {
   "path": "Notes/playtest-batch.html",
   "title": "Playtest batch 3",
   "kind": "playtest",
   "by": "producer",
   "at": "2026-12-22T17:46:41Z"
  }
 ],
 "unsorted": [
  "Notes/agents/doc-sorting.html",
  "Notes/art-env-followthrough-runbook.md",
  "Notes/art-environment-morph-batch.md",
  "Notes/art-gym-vegetation-batch3.md",
  "Notes/art-look-dev-implementation.md",
  "Notes/art-material-test-matrix.md",
  "Notes/art-morph-implementation.html",
  "Notes/art-outline-band-refinement.md",
  "Notes/art-outline-continuity-plan.md",
  "Notes/art-resource-first-pass.md",
  "Notes/art-terrain-definition-runbook.md",
  "Notes/art-terrain-first-pass.md",
  "Notes/art-terrain-implementation.md",
  "Notes/batch2-spec.md",
  "Notes/biped-implementation-plan.md",
  "Notes/cheats-fixes.md",
  "Notes/env-preflight.md",
  "Notes/gym-env-proof.md",
  "Notes/handoff-unit-state-system.md",
  "Notes/material-test-manifest.md",
  "Notes/model-switching-evaluation.md",
  "Notes/morph-gen-tool.md",
  "Notes/playtest-batch1-done.html",
  "Notes/playtest-batch2-done.html",
  "Notes/producer/away-log-2026-12-22.md",
  "Notes/producer/batch3-feedback-2026-12-22.md",
  "Notes/producer/handoff-2026-12-21.md",
  "Notes/producer/handoff-2026-12-22.md",
  "Notes/producer/handoff-2026-12-22b.md",
  "Notes/producer/log-2026-12-19-20.md",
  "Notes/producer/status.html",
  "Notes/producer/test-report-2026-12-20.md",
  "Notes/rock-proof.md",
  "Notes/timeweather-proof.md",
  "Notes/visual-pass.md"
 ],
 "reserved": "batch 3 playtest"
});
