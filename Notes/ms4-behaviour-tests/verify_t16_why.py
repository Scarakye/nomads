# MS4 T16, diagnosis: why does a search give up early? Repeats GetExploreGoal's sums at the moment it gives up. Headless, Lvl_Gym, saves nothing.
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


SIZE = 400.0


def project(p, box):
    g = NAV.project_point_to_navigation(C["w"], p, None, None, box)
    if isinstance(g, tuple): g = next((x for x in g if isinstance(x, ue.Vector)), None) if any(x is True for x in g) else None
    return g if isinstance(g, ue.Vector) else None
def reach(a, b, who):
    path = NAV.find_path_to_location_synchronously(C["w"], a, b, who, None)
    return bool(path) and path.is_valid() and not path.is_partial()
def cell(p): return (math.floor(p.x / SIZE), math.floor(p.y / SIZE))


async def one(tag):
    waters = res(RT.WATER)
    fog = GS.get_all_actors_of_class(C["w"], ue.NomadsDiscovery)[0]
    vols = [v.get_actor_bounds(False) for v in GS.get_all_actors_of_class(C["w"], ue.NavMeshBoundsVolume)]
    lo = ue.Vector(min(o.x - e.x for o, e in vols), min(o.y - e.y for o, e in vols), min(o.z - e.z for o, e in vols))
    hi = ue.Vector(max(o.x + e.x for o, e in vols), max(o.y + e.y for o, e in vols), max(o.z + e.z for o, e in vols))
    C["sky"].set_hour(23.0)
    v, u = C["U"][-1], C["U"][0]
    def dry(q): return min(d2(pos(r), q) - r.get_footprint_radius() for r in waters)
    at = max((q for q in (SPOT["base"], SPOT["other"], SPOT["far"]) if q), key=dry)  # the same place as in verify_t16_rescue
    place(v, at)
    place(u, ground(near(at, 250, 90)))
    await H.sleep(0.5)
    for x in C["U"]: x.get_memory().forget_everything()
    await collapse(v)
    u.set_held_still(False)
    speed(4)
    seen, walked, last = set(), 0.0, pos(u)
    def look():
        nonlocal walked, last
        p, r = pos(u), fog.get_vision_radius(u)
        walked += d2(p, last); last = p
        c, n = cell(p), int(r / SIZE) + 1
        seen.add(c)
        for x in range(c[0] - n, c[0] + n + 1):
            for y in range(c[1] - n, c[1] + n + 1):
                if math.hypot((x + .5) * SIZE - p.x, (y + .5) * SIZE - p.y) <= r: seen.add((x, y))
    begin, gave = now(), False
    while now() - begin < 330 and v.is_collapsed():
        look()
        if any("gives up" in str(x) for x in lines(u, 3)):
            gave = True
            break
        await H.sleep(0.02)
    speed(0.1)
    N = H.R["numbers"]
    here = pos(u)
    N[tag + "ended"] = dict(gave_up=gave, seconds=round(now() - begin), helped=not v.is_collapsed(), walked_m=round(walked / 100), at=[round(here.x), round(here.y), round(here.z)], sight=round(fog.get_vision_radius(u)))
    box = ue.Vector(SIZE / 2, SIZE / 2, (hi.z - lo.z) / 2 + 100)
    fwd = u.get_actor_forward_vector()
    allc, unseen = 0, []
    for x in range(math.floor(lo.x / SIZE), math.floor(hi.x / SIZE) + 1):
        for y in range(math.floor(lo.y / SIZE), math.floor(hi.y / SIZE) + 1):
            g = project(ue.Vector((x + .5) * SIZE, (y + .5) * SIZE, (lo.z + hi.z) / 2), box)
            if not g: continue
            allc += 1
            if (x, y) in seen: continue
            w = d2(g, here)
            ahead = ((g.x - here.x) * fwd.x + (g.y - here.y) * fwd.y) / max(w, 1)
            unseen.append((max(abs(x - cell(here)[0]), abs(y - cell(here)[1])), w * (1.5 - .5 * ahead), g))
    ok = [reach(here, g, u) for _, _, g in unseen]
    first = min((r for r, _, _ in unseen), default=0)
    near3 = sorted((s, o, r, round(g.z)) for (r, s, g), o in zip(unseen, ok) if r <= first + 2)
    N[tag + "cells"] = dict(walkable=allc, unseen=len(unseen), unseen_reachable=sum(ok), nearest_ring=first, candidates=len(near3), first_12_reachable=[o for _, o, _, _ in near3[:12]], heights=[z for _, _, _, z in near3[:12]])
    side = [ground(near(pos(r), r.get_footprint_radius() + 150, a)) for r in waters for a in range(0, 360, 30)]
    N[tag + "water_shore_reachable"] = sum(1 for p in side if p and reach(here, p, u))
    H.ok(tag + "does_not_give_up_with_ground_left", not gave or sum(ok) == 0, N[tag + "cells"])
    speed(1)


async def body():
    for n in range(3):
        if n: await H.end_pie()
        await fresh()
        spot = find_place()
        if not spot: continue
        SPOT.update(spot)
        await one("run%d_" % n)

H.start(body, HERE + "/t16_why_result.json")
