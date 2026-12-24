# MS3 lane B: independent test (by MS3 A, 2026-12-24)
T8 on build 12 (05:16 UTC, real project), the rest on build 11 (04:41 UTC, test copy; one journey run in the real project). Headless.
Scripts here: `qa_lane_b.py`, `qa_lane_b_flow.py`, `qa_lane_b_wide.py` (+ `_wide219`), `qa_focus.py`, shared `qa_cam.py`;
runner `run_qa.sh <script> ["'-ResX=..', '-ResY=..'"]` (`MODE=real` for the real project). Lane B's own: flow 42/42 (build 11), T8 13/13 (build 12).

| Target | Result | What proves it | Not covered |
|---|---|---|---|
| T6 panel | green | `qa_lane_b` 51/51: all 16 buttons clicked, each does its thing; none selected = "Select a nomad first", nothing changes; refusals show a note; 60 presses in a row | real mouse; several selected at once |
| T7 memory lines | green | same: three fields on every line, "Burned area: Count: 1 Closest: 0 m", one line per kind, no old wording, nothing stale | looks and alignment on screen |
| T8 camera: speed, slider | green | pan, turn, tilt, zoom, height and glide all 30 % slower; slider and its text | real keys, mouse, edge pan |
| T8 camera: never past the edge | green (build 12) | 16:9: Gym 2880 settings + 760 moving frames, generated map (build 11) 1728 + 760. Real windows 2.49 and 3.47: 2304 + 760 each. 0 cm past, ground under every corner; tilting reacts at once; 16:9 still reaches 22 deg. Was red on build 11 (up to 31 m past), fixed by MS3 B | generated map on a wide window |
| T22 world map screen | green | `qa_lane_b_flow` 70/70: own buttons and cells, unvisited maps empty, current and far cell don't leave, count drops to /5 after a death, Cancel, toggling | tooltip with the reason (hover) |
| T24 menu | green | the game started with no map named loads `Lvl_Menu`; same script: menu buttons clicked, 6 living nomads with different names, Quit from menu and Esc panel ends play | Quit in the .exe |
| T25 game over | green | same: days 2, maps 2 (no double count), Wood 2, each nomad once with cause and day, incl. one real death of thirst and one death on the first map; second summary holds only its own tribe | the screen's looks |
| Esc, black screen | green | same: Continue, Main menu, Quit; open while leaving pauses; refused on black and game over screen; black screen takes clicks and hides the world map button | the Esc key itself; real clicks |

## Scripts that were wrong, not the game
- Give: the unit went to whichever nomad was nearest.
- "Nothing selected" (T7): the script asked a child widget, the parent panel was hidden.
- Black screen: looked one frame before the widget's tick.

## For the user (no script can)
- Press Esc on a map; click on the black and game over screens: nothing behind them reacts.
- Hold the camera-rotate button and press Esc: the panel stays closed.

## Questions
- "All camera movement is 30 % slower": pan, turn, tilt, zoom step, height and glide are. The easing after a move is as before. Fine?
- A click on a name near the map's edge: at tilt 55 (the start) the nomad is always on screen; at 40 and flatter, near some corners it stays
  off screen (8 of 20 test points; 16 of 20 at tilt 30 in the 3.47 window), because the camera may not go past the edge. Same on 16:9.
  `qa_focus.py`. Fine, or should a name click tilt the camera down?

## For the team
`run.sh` + `sync_test_copy.py tests` had a race: a sync by another session rewrote the copy's `run_headless.ps1` as a run launched, so the Editor opened the REAL
project (04:52). `run_qa.sh` checks for it. The Producer is fixing the sync script.
