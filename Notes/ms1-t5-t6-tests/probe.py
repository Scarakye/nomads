# probe 2: can the script find ground? (QA, not a check)
import sys, math
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue
GS = ue.GameplayStatics
async def body():
    w = await H.start_pie(3.0)
    out = {}
    def trace(p):
        try:
            r = ue.SystemLibrary.line_trace_single(w, ue.Vector(p.x, p.y, p.z + 2000), ue.Vector(p.x, p.y, p.z - 2000), ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
            return repr(r)[:160]
        except Exception as e:
            return "ERR " + repr(e)[:160]
    def nav(p):
        try:
            r = ue.NavigationSystemV1.project_point_to_navigation(w, p)
            return repr(r)[:160]
        except Exception as e:
            return "ERR " + repr(e)[:160]
    pts = {"fireS": ue.Vector(-1450, -4300, 0), "south_of_small": ue.Vector(-1450, -5900, 0), "east_of_small": ue.Vector(150, -4300, 0), "west_of_small": ue.Vector(-3050, -4300, 0), "north_of_large": ue.Vector(-1450, -1300, 0), "origin": ue.Vector(0, 0, 0), "far_void": ue.Vector(30000, 30000, 0)}
    out = {k: {"trace": trace(v), "nav": nav(v)} for k, v in pts.items()}
    # where are the unit z values?
    out["unit_z"] = [round(u.get_actor_location().z) for u in GS.get_all_actors_of_class(w, ue.NomadsUnit)]
    H.R["numbers"]["probe2"] = out
    await H.end_pie()
H.start(body, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms1-t5-t6/probe2.json")
