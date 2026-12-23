# QA probe (2026-12-23): why does MS1's t5_large_found_4_or_more_dark_start_spots find 0 ring spots on build 3? Reads only. Result nomads_v1/Saved/QA/ms2-anatomy/probe_dark.json
import math, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue
GS = ue.GameplayStatics

async def run():
    w = await H.start_pie(calm=True)
    sky = GS.get_all_actors_of_class(w, ue.NomadsTimeWeather)[0]
    sky.set_hour(12.0)
    await H.sleep(0.8)
    fires = [(a.get_name(), [round(a.get_actor_location().x), round(a.get_actor_location().y)]) for a in GS.get_all_actors_of_class(w, ue.Actor) if "ampfire" in a.get_name() or "Fire" in a.get_name()]
    H.R["numbers"]["fire_like_actors"] = fires
    fx, fy = -1450, -3450
    out = {}
    for extra in (1200, 1500, 1800, 2200):
        lit = floor = 0
        for deg in range(0, 360, 10):
            p = ue.Vector(fx + (972 + extra) * math.cos(math.radians(deg)), fy + (972 + extra) * math.sin(math.radians(deg)), 200)
            lit += bool(sky.is_lit(p))
            hit = ue.SystemLibrary.line_trace_single(w, ue.Vector(p.x, p.y, 600), ue.Vector(p.x, p.y, -300), ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [], ue.DrawDebugTrace.NONE, True)
            floor += bool(hit)
        out[extra] = dict(lit_points=lit, with_floor=floor, of=36)
    H.R["numbers"]["ring"] = out
    raw = sky.find_nearest_light(ue.Vector(fx + 2500, fy, 200))
    H.R["numbers"]["find_nearest_light_raw"] = str(raw)[:200]
    ok_nl = ok_path = 0
    for deg in range(0, 360, 10):
        p = ue.Vector(fx + (972 + 1200) * math.cos(math.radians(deg)), fy + (972 + 1200) * math.sin(math.radians(deg)), 200)
        r = sky.find_nearest_light(p)
        if isinstance(r, tuple) and len(r) == 3 and r[0] and ((r[1].x - fx) ** 2 + (r[1].y - fy) ** 2) ** 0.5 < 5.0:
            ok_nl += 1
        try:
            pth = ue.NavigationSystemV1.find_path_to_location_synchronously(w, ue.Vector(p.x, p.y, 105), ue.Vector(fx, fy, 105), None, None)
            ok_path += bool(pth.is_valid()) and not bool(pth.is_partial())
        except Exception as e:
            H.R["numbers"]["path_err"] = repr(e)[:100]
    H.R["numbers"]["extra1200_nearest_is_this_fire"] = ok_nl
    H.R["numbers"]["extra1200_complete_path_to_fire"] = ok_path
    await H.end_pie()
H.start(run, "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-anatomy/probe_dark.json")
