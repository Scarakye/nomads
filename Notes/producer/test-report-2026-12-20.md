# Test report 2026-12-20 (Testing session, away mode)

Scope: genetics (away-a), status effects + work sites (away-b), knowledge (away-c), regressions. Commits 1766546, 128926e, ffe63b1.
Method: clean full rebuild, then PIE in `Lvl_Gym` driven by Python (selection, orders, readbacks, screenshots in `nomads_v1/Saved/TestReport/`).
Nothing was fixed or edited by Testing. Only the board's Editor-slot line was touched (now released).

## Passed
- **Full build:** `Rebuild.bat nomads_v1Editor Win64 Development` succeeded (Editor was closed for it, relaunched after). No code warnings. Only warnings: engine Fab plugin, compiler version, and `.uproject` does not list the `StateTree` plugin although module `nomads_v1` uses it (pre-existing; see "Notes").
- **Logs:** no errors or warnings from Nomads/Genetics/Status/Knowledge/SidePanel in `Saved/Logs`.
- **Genetics:** all 12 nomads get genes; mandatory slots filled; selecting 5 shows 3 nomads + `+2 more selected` (screenshot 01); unselected nomads not listed (`IsSelected` readback matched the 5 chosen).
- **Stacking:** Knowledge section sits under Genetics, selected nomads only (screenshots 01, 02).
- **Status:** Hungry/Thirsty rise on their own; Hot/Wet came from areas; at the `GYM_B_Field` work site Wet went 38 % to 100 % within ~5 s (boost works); text above heads shows e.g. `Hungry 11% | Thirsty 18% | Wet 100%`.
- **Knowledge:** gathering gives `Gather Rock/Plants/Water`, work site gives `Poi WorkSite`, status effects give `Status X`, Tired gives `Status Tired`. Numbers grow while the activity lasts.
- **Regressions:** selection (single, additive, clear: counts matched); move order (3 nomads reached 60-66 cm of target, then Resting, Idle, Wandering); wander/rest loop runs on its own; gather order on a grass patch and on a POI work site (state `Gathering`, resource depleted, then Idle).
- **NavMesh question (away-c's 'no reachable spot'):** 0 occurrences in a normal Lvl_Gym PIE run, units path fine. It was an artefact of loading the level via Python.

## Failed / open
1. **Side panel can run off the bottom of the window** (minor, owner away-a HUD, away-c FYI). No height cap or scroll. At 1092x595 the Knowledge section of the 2nd selected nomad is cut off; Genetics for 3 nomads alone is ~370 px. Screenshot 02. Reported to the Producer. Status: open, not retested (no fix yet). Suggested simplest fix: cap lines per nomad per section or let the panel scale/columns when taller than the viewport.

## Fixed
None (no retest rounds needed: only issue 1, minor, sent for the Producer to decide).

## Not covered (be honest)
- Real mouse input (click, drag box-select, shift+click, RMB order): the Python driver calls `SelectUnit`/`IssueMoveOrderTo`/`IssueGatherOrder` directly, so the input mapping itself was not exercised. Same for the camera controls.
- Status areas other than Wet/Hot, `TaskExposures`, `ReportExposure`.
- Label overlap above heads: clustered nomads (2 on one POI) show overlapping text in screenshot 03, but the capture is too small/far to judge. Needs a human eye.
- Panel at a real 1080p window size.

## Notes (not caused by the three features)
- `LogNomads: ... gave up on BP_Rock_Medium_C_0 after 4 tries: still 65-90 cm from the edge` (37 times in ~5 min, always that one rock). The message exists since commit 696eb7f (unit states + gathering), so pre-existing. Wanderers keep retrying one rock they can't get close enough to. No owner; for the user to decide.
- `.uproject` should list the `StateTree` plugin (pre-existing build warning).
- Python's `BlueprintGameplayTagLibrary` isn't exposed; read tags with `tag.get_editor_property('tag_name')`. Selected-units API from Python: `pc.select_unit`, `pc.issue_move_order_to`, `pc.issue_gather_order`. (Useful for future test runs.)

## For you to feel (your own playtest)
- **Knowledge pacing:** Hungry/Thirsty are always active, so their knowledge hits 100 % in about 50-100 s of play (2 %/s), long before the status itself matters. Does "Status Hungry 100 %" mean anything then?
- **Knowledge list length:** one nomad had 5-8 lines after 5 minutes. Readable, or too much next to Genetics?
- **Panel size:** it covers the left third of a small window. Too big for play? Open only when selected is fine, but a drag-select of many nomads shows 3 plus "+N more".
- **Labels above heads:** with status lines plus state text, do nomads standing together become unreadable?
- **Work sites:** Wet 38 % to 100 % in 5 s at the boosted POI. Too fast for real use (placeholder numbers) or good for readability while testing?
- **Wander vs. orders:** after a move order nomads rest, idle, then wander off again within ~10 s. Intended?
