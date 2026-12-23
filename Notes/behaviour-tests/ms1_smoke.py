# MS1 smoke check (behaviour-3): after an ST_Nomad edit, play Lvl_Gym for 20 s and check every nomad is there and has a state.
# Headless only (Notes/unreal-mcp-lessons.md, "Headless Editor tests"). PIE only, nothing is saved. Quits the Editor.
# Result file: path in the environment variable NOMADS_RESULT, else Saved/ms1_smoke.json.
import os
import sys
import unreal as ue

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H

GS = ue.GameplayStatics


async def body():
    w = await H.start_pie()
    if not w:
        H.ok("pie_started", False)
        return
    await H.sleep(20.0)
    units = sorted(GS.get_all_actors_of_class(w, ue.NomadsUnit), key=lambda u: u.get_name())
    H.R["numbers"]["in_game"] = len(units)
    H.R["numbers"]["states"] = [H.tname(u.get_unit_state()) for u in units]
    H.ok("all_nomads_there", len(units) == 12, "%d of 12 (spawned by the game mode, none placed)" % len(units))
    H.ok("all_have_state", all(H.tname(u.get_unit_state()) for u in units))


H.start(body, os.environ.get("NOMADS_RESULT") or ue.Paths.project_saved_dir() + "ms1_smoke.json")
