# MS4 T16: the rescue search alone, in three new games (nothing seen before). Headless, Lvl_Gym, saves nothing.
# Run it with run.ps1. The fire is a finished site placed by cheat: only those make a zone.
import os, sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
from ms2_common import *

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
KIND = ue.NomadsSiteKind
SPOT = {}
EDGE = 200.0  # cm over the line that still count as inside: a nomad has a body, and works at the edge


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def over(u):
    """How far outside the zone, in cm. 0 = inside."""
    p = pos(u)
    return 0.0 if camp().is_inside(p) else d2(p, camp().get_closest_point_inside(p))
def about(us): return [(str(u.get_nomad_name()), state(u), round(over(u)), lines(u, 3)) for u in us]
def clear_sites():
    for s in list(camp().get_sites()): camp().remove_site(s)


async def scene(free, hour=12.0, fire=True):
    speed(1)
    clear_sites()
    await reset()
    C["sky"].set_hour(hour)
    crowd = C["U"][:free]
    for i, u in enumerate(crowd): place(u, ground(near(SPOT["base"], 450, i * 360 / free)))
    site = camp().cheat_place_site(KIND.CAMPFIRE, SPOT["base"], True) if fire else None
    if site: site.set_fuel(3.0)
    for u in crowd: u.set_held_still(False)
    speed(8)
    return site, crowd


async def rescue_search(tag):
    """Nobody has water or knows any: one searches, finds it and brings it. At night, so that they don't see it at once."""
    speed(1)
    clear_sites()
    await reset()
    C["sky"].set_hour(23.0)
    waters = res(RT.WATER)
    def dry(at): return min(d2(pos(r), at) - r.get_footprint_radius() for r in waters)
    at = max((p for p in (SPOT["base"], SPOT["other"], SPOT["far"]) if p), key=dry)  # else someone sees water before a search is needed
    H.R["numbers"][tag + "water_away_m"] = round(dry(at) / 100)
    v, crowd = C["U"][-1], C["U"][:2]
    place(v, at)
    for i, u in enumerate(crowd): place(u, ground(near(at, 250, 90 + 180 * i)))
    await H.sleep(0.5)
    for u in C["U"]: u.get_memory().forget_everything()
    knew = [any(u.get_memory().remembers(r) for r in waters) for u in crowd]
    await collapse(v)
    for u in crowd: u.set_held_still(False)
    speed(4)
    searched = []
    def seek():
        for u in crowd:
            if state(u) == "Rescuing" and any("Searching for" in str(x) for x in lines(u, 4)) and u not in searched: searched.append(u)
        return bool(searched)
    H.ok(tag + "t16_rescuer_searches", not any(knew) and await until(seek, 30), [knew, about(crowd)])
    H.ok(tag + "t16_only_one_searches", len(searched) == 1, len(searched))
    H.ok(tag + "t16_searcher_brings_help", await until(lambda: not v.is_collapsed() or v.is_dead(), 400) and not v.is_dead(), [about(crowd), lines(v, 5)])


async def body():
    for n in range(3):
        if n: await H.end_pie()
        await fresh()
        spot = find_place()
        H.ok("run%d_place_found" % n, bool(spot))
        if not spot: continue
        SPOT.update(spot)
        begin = now()
        await rescue_search("run%d_" % n)
        H.R["numbers"]["run%d_seconds" % n] = round(now() - begin)
        speed(1)

H.start(body, HERE + "/t16_rescue_result.json")
