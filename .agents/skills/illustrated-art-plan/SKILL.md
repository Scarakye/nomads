---
name: illustrated-art-plan
description: Turn game art feedback or a visual system brief into credited references, matched mock-ups, and an illustrated implementation plan. Use for Nomads art direction, look development, terrain, characters, lighting, and weather studies that need designer review before implementation.
---

# Illustrated art plan

## Frame the proof

- Read the current art direction and the nearest approved proof or implementation notes. Identify what already works, what the designer wants changed, and the smallest comparison that could answer the question. Separate designer decisions from trial values.
- Check existing captures, assets and relevant settings before proposing changes. Distinguish possible art causes from render, capture or engine causes. Flag what needs live confirmation.
- Start with credited human-made references. Attach or link the relevant view, and explain which visual decision it informs. Use existing project assets for original mock-ups when practical.

## Make comparable visuals

- Show a baseline and a small number of alternatives with matching assets, framing, lighting and settings except for the variable under test. Use actual renders or captures. Label offline approximations, current in-game evidence and untested hypotheses separately.
- Use the gameplay reference camera for comparisons. Check representative zoom, pan, pitch and rotation where they affect the result. Use close views or greyscale when they reveal meaningful differences.
- Keep placeholders cheap to replace. For terrain and environment work, account for procedural generation, repeatability, transitions and manual set-piece overrides. For global systems, prefer controls and shared effects that avoid extra biome-specific assets.

## Deliver for review and implementation

- Share the first useful visual inline in the Advisor thread. Say what the designer can judge from it and link the gallery or specialist thread.
- Deliver a readable local HTML page with an overview, jump links, credited references, labeled mock-ups and the implementation plan. Include a shortlist and a recommendation. Verify image paths and comparison controls. Keep the full-resolution source images accessible.
- Send the HTML link to the designer when the illustrated plan is complete, and record its path in the Markdown handoff. If the designer asks for the page later, retrieve and link the existing HTML. If a plan has no HTML yet, publish a local HTML copy and link it.
- Write the implementation handoff in Markdown under `Notes/`. Specify the initial scope, target assets, starting settings, validation and rollback. Include readability, gameplay and performance checks appropriate to the change. List decisions and dependencies still open.
- Follow the Nomads Producer workflow for specialist routing, Editor access and handoff. A research brief does not authorize Unreal implementation. Keep project-specific values in the feature notes.
