# Where the tribe stands on screen at the start of a world, and whether the edge of the map is what keeps it off-centre. Mouse in the middle, so nothing pans.
# run.ps1 start_view -Game -Level "/Game/Maps/Lvl_World?Seed=3886"      Picture: Saved/WorldTests/start_view_<seed>.png
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue


def look(point):
    """Share of the screen (0.5 = middle) where the point is, and the room in cm between the view and each edge of the map."""
    pc, pawn = D.C["pc"], D.C["pawn"]
    spot = pc.project_world_location_to_screen(point, False)
    size = pc.get_viewport_size()
    b, f = pawn.get_view_bounds(), pawn.get_view_footprint()
    return {"screen": [round(spot.x / size[0], 3), round(spot.y / size[1], 3)] if spot else None,
            "arm": round(D.C["arm"].get_editor_property("target_arm_length")),
            "room": {"north": round(b.max.x - max(p.x for p in f)), "south": round(min(p.x for p in f) - b.min.x),
                     "east": round(b.max.y - max(p.y for p in f)), "west": round(min(p.y for p in f) - b.min.y)}}


async def body():
    j = ue.NomadsJourneySubsystem.get(D.C["w"])
    await D.until(lambda: j.get_phase() == ue.NomadsJourneyPhase.ON_MAP, 40)
    D.calm()
    n = D.R["numbers"]
    point, bounds = j.get_arrival_point(), D.C["pawn"].get_view_bounds()
    n["seed"], n["map"] = j.get_world_seed(), str(j.get_current_map())
    n["tribe"] = [round(point.x), round(point.y), round(point.z)]
    n["bounds"] = [round(v) for v in (bounds.min.x, bounds.max.x, bounds.min.y, bounds.max.y)]
    n["as_started"] = look(point)
    D.C["pawn"].focus_on_location(point, 0.0)
    await D.sleep(1.0)
    n["focused_again"] = after = look(point)
    await D.shot(os.path.join(os.path.dirname(os.environ["NOMADS_RESULT"]), "start_view_%d.png" % n["seed"]).replace("\\", "/"), 1280, 720)
    x, y = after["screen"] or (9, 9)
    D.ok("on_screen", 0.05 < x < 0.95 and 0.05 < y < 0.95, after["screen"])
    room = after["room"]
    D.ok("centred_or_at_edge", (abs(x - 0.5) < 0.02 or min(room["east"], room["west"]) < 50)
         and (abs(y - 0.5) < 0.02 or min(room["north"], room["south"]) < 50), room)


D.start(body, os.environ["NOMADS_RESULT"])
