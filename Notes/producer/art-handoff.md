# Nomads art Advisor handoff

## Current state · 22 December 2026

- Refresh requested at 172 items. The replacement uses its own count. Resolve the current Producer and Agent Manager through `Notes/agents/roster.md`. Follow the Producer skill, roles and locks. Coordinate art here and route builds and Editor slots through the lead.
- Batch 3 awaits designer playtest feedback. Sitting passed in PIE on 12 nomads, with immediate exit to Walk or Stand. Packaged verification and Rabbit paw and seat contact are open. Evidence: `nomads_v1/Saved/Screenshots/WindowsEditor/SitRest00000.png`.
- Time/weather night and local-light tests passed in the Gym. Night rain was faint. See `Notes/art-global-time-weather-plan.md` and `nomads_v1/Saved/NomadsLook/timeweather/batch3/`. Check current build status for the campfire flag and height fixes and the weather panel before repeating any tests. Designer: “Night look should be properly dark, so the map cannot be seen outside of proximity to sources of light.”
- Gym vegetation saved with three clusters, 15 trees and 26 grass patches placed, 60 existing grass footprints doubled and three selectable campfires. Paths matched baseline. Physical selection, gathering and live stair traversal remain open. See `Notes/art-gym-vegetation-batch3.md` and `nomads_v1/Saved/NomadsLook/batch3_vegetation/`.
- Optional anatomy and quadruped briefs are ready in `Notes/art-extra-bones-plan.md` and `Notes/art-quadruped-anatomy-plan.md`. Combined ears and horns, Bare selectable, rig supports future flight, random combinations of existing compatible parts. Limb length and inheritance are deferred. Designer: “Quadruped - go for A (Compact) first.” Start neither during refresh.
- Terrain proof restored after capture. Narrower transitions helped edges; plainness, motion and GPU cost remain open. See `Notes/art-terrain-definition-plan.md`. For outline comparisons the designer said “The 5cm outline is much better.” Matched evidence in `nomads_v1/Saved/NomadsLook/20261221_181713_580349_standard/`.
- Show in-game previews early and preserve direct HTML links to illustrated plans. In autonomous mode, proceed through authorised implementation with reasonable logged assumptions. Read `Notes/producer/batch3-feedback-2026-12-22.md` for the verbatim playtest brief.

## MS1 Advisor checkpoint

- Current Advisor reached 163 T3 items on 23 December 2026. Refresh reminder given. Finish active Editor-slot coordination at a safe point before replacing the Advisor.
- T7/T8 imported and assigned in Build 1. Gather QA queued; collapse rescue waits for T4. Headless PIE evidence: `nomads_v1/Saved/MS1Anim/receipt.txt`.
- T14/T15 share the first art Editor turn, activation pending Producer. Offline review pages: `nomads_v1/Saved/MS1Campfire/T14-Embers/Fire.html` and `nomads_v1/Saved/MS1Water/T15-QuietPond/Pond.html`. Lane B owns campfire intensity flicker. Report any pond map override.
- T16/T17 approved for the next slot, activation pending Producer, T17 specialist holds one lock. Do T16 first, save map and copy it to `nomads_v1/Saved/MS1Rocks/Lvl_Gym_T16.umap` before terrain. Then T17 and any pond map override. Cover walkable ground only. Preserve status actors, labels, rates, collision and navigation. Leave unclear surfaces or incompatible rocks and report them.
- T16/T17 review pages on Your Actions: `nomads_v1/Saved/MS1Rocks/index.html` and `nomads_v1/Saved/MS1Terrain/index.html`. Use current Producer from roster and existing specialists. Do not start an Editor turn before explicit activation.
- T14 revision: campfire light radius scales with mesh width (small/medium/large ~585/950/1390 cm); brightness scales by width ratio squared. Keep base meshes at original scales and leave lighting to Lane B. Revised preview delivered to Your Actions.
