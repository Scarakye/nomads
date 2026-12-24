# Smoke check after an MS3 build (Producer): the new classes and functions exist, and Lvl_Gym plays 20 s with 12 nomads.
# Headless, in the test copy. PIE only, nothing is saved. Result: environment variable NOMADS_RESULT, else Saved/ms3_build_smoke.json.
import os
import sys
import unreal as ue

sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H

GS = ue.GameplayStatics
CLASSES = ["NomadsJourneySubsystem", "NomadsMap", "NomadsMapStatusArea", "NomadsWorldData", "NomadsWorldGameMode",
           "NomadsMenuGameMode", "NomadsWorldMapWidget", "NomadsIdButton"]


async def body():
    for name in CLASSES:
        H.ok("class_" + name, ue.load_class(None, "/Script/nomads_v1." + name) is not None)
    cheats = [n for n in dir(getattr(ue, "NomadsCheat", None)) if n.isupper()]
    H.ok("cheats_16", len(cheats) == 16, str(cheats))
    w = await H.start_pie()
    if not w:
        H.ok("pie_started", False)
        return
    await H.sleep(20.0)
    units = GS.get_all_actors_of_class(w, ue.NomadsUnit)
    states = [H.tname(u.get_unit_state()) for u in units]
    H.R["numbers"]["states"] = states
    H.ok("all_nomads_there", len(units) == 12, "%d of 12" % len(units))
    H.ok("all_have_state", all(states))


H.start(body, os.environ.get("NOMADS_RESULT") or ue.Paths.project_saved_dir() + "ms3_build_smoke.json")
