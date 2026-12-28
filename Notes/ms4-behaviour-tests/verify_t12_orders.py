# MS4 T12: a player's move order holds while many sites want builders (QA's finding of 2026-12-27). Headless, Lvl_Gym, saves nothing.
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


async def body():
    await fresh()
    spot = find_place()
    H.ok("place_found", bool(spot))
    if not spot: return
    SPOT.update(spot)
    base, goal, bad = SPOT["base"], SPOT["spots"][25], ue.Vector(7950, -3983, SPOT["base"].z)
    made = []
    for i in range(8):  # unfinished sites all around, more than the tribe can serve
        kind = KIND.CAMPFIRE if i % 2 else KIND.STOCKPILE
        at = ground(near(base, 900 + 250 * (i % 3), i * 45))
        site = camp().cheat_place_site(kind, at, False) if at else None
        if site: made.append(site)
    H.R["numbers"]["sites"] = len(made)
    team = C["U"][:4]
    for i, u in enumerate(team): place(u, ground(near(base, 350, i * 90)))
    for u in team: u.set_held_still(False)
    speed(4)
    busy = await until(lambda: all(order(u) == "BUILD" for u in team), 60)
    H.ok("t12_all_are_builders", busy, [(order(u), state(u), lines(u, 2)) for u in team])
    for i, u in enumerate(team[:3]):
        u.move_to_location(goal)
        seen, end, there = [], now() + 90, False
        while now() < end and not there:
            seen.append(order(u))
            there = d2(pos(u), goal) < 200
            await H.sleep(0.03)
        H.ok("t12_order_holds_%d" % i, there and "BUILD" not in seen[1:-3], [there, sorted(set(seen)), lines(u, 4)])
    H.ok("t12_then_back_to_a_site", await until(lambda: order(team[0]) == "BUILD", 60), lines(team[0], 4))

    # QA's own goal: is it walkable ground at all, and what does an order to a place that isn't do?
    u = team[3]
    box = NAV.project_point_to_navigation(C["w"], bad, None, None, ue.Vector(60, 60, 400))
    H.R["numbers"]["qa_goal_on_walkable_ground"] = str(ground(bad))
    H.R["numbers"]["qa_goal_projected"] = str(box)
    before, at = order(u), pos(u)
    u.move_to_location(bad)
    trace = []
    end = now() + 12
    while now() < end:
        o = (order(u), state(u))
        if not trace or trace[-1][1] != o: trace.append((round(now() - end + 12, 2), o))
        await H.sleep(0.02)
    H.R["numbers"]["qa_goal_trace"] = str([before, trace, round(d2(at, pos(u))), lines(u, 4)])
    speed(1)

H.start(body, HERE + "/t12_orders_result.json")
