# MS4 T6 (life inside the zone), T7 (evenings at the campfire) and T16's rescue search. Headless, Lvl_Gym, saves nothing.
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


async def zone():
    site, crowd = await scene(3)
    H.ok("t6_there_is_a_zone", camp().has_zone())
    worst, moved, start = [0.0, ""], 0.0, [pos(u) for u in crowd]
    end = now() + 400
    while now() < end:
        C["sky"].set_hour(12.0)
        for u, at in zip(crowd, start):
            moved = max(moved, d2(pos(u), at))
            if over(u) > worst[0]: worst = [round(over(u)), about([u])]
        await H.sleep(0.1)
    H.ok("t6_nobody_leaves_by_its_own_choice", worst[0] <= EDGE, worst)
    H.ok("t6_they_still_live", moved > 300, round(moved))

    u = crowd[0]
    out = SPOT["spots"][25]
    H.ok("t6_the_place_outside_is_outside", not camp().is_inside(out))
    u.move_to_location(out)
    H.ok("t6_order_leads_out", await until(lambda: d2(pos(u), out) < 200, 120), about([u]))
    H.ok("t6_walks_back_in_after_the_order", await until(lambda: over(u) == 0, 120), about([u]))
    H.ok("t6_log_says_so", any("Walking back to the campsite" in str(x) for x in lines(u, 12)), lines(u, 12))

    clear_sites()
    camp().cheat_place_site(KIND.CAMPFIRE, SPOT["other"], True)
    H.ok("t6_zone_moved_under_their_feet", any(over(u) > 0 for u in crowd), about(crowd))
    H.ok("t6_all_walk_into_the_new_zone", await until(lambda: all(over(u) == 0 for u in crowd), 240), about(crowd))

    site, crowd = await scene(2, fire=False)
    start = [pos(u) for u in crowd]
    H.ok("t6_without_a_zone_as_before", not camp().has_zone() and await until(
        lambda: any(d2(pos(u), at) > 300 for u, at in zip(crowd, start)), 120), about(crowd))


async def evening():
    many = min(10, len(C["U"]))  # more than one ring holds, if the Gym has that many
    site, crowd = await scene(many, 23.0)
    busy = crowd[-1]
    busy.move_to_location(SPOT["spots"][20])
    rest = crowd[:-1]
    H.ok("t7_all_free_nomads_sit_at_the_fire", await until(lambda: all(state(u) == "AtFire" and u.is_sitting_to_rest() for u in rest), 150), about(rest))
    H.ok("t7_order_is_carried_out_at_night", await until(lambda: d2(pos(busy), SPOT["spots"][20]) < 200, 90), about([busy]))
    H.ok("t7_then_it_comes_too", await until(lambda: state(busy) == "AtFire" and busy.is_sitting_to_rest(), 150), about([busy]))
    gaps = [d2(pos(a), pos(b)) for i, a in enumerate(crowd) for b in crowd[i + 1:]]
    H.ok("t7_each_has_its_own_place", min(gaps) > 90, round(min(gaps)))
    away = sorted(round(d2(pos(u), pos(site))) for u in crowd)
    H.ok("t7_first_ring_at_250cm", all(170 <= a <= 340 for a in away[:min(8, many)]), away)
    turned = [ue.MathLibrary.dot_vector_vector(u.get_actor_forward_vector(), ue.MathLibrary.normal(pos(site) - pos(u))) for u in crowd]
    H.ok("t7_they_face_the_fire", min(turned) > 0.7, [round(t, 2) for t in turned])

    before = [u.get_stamina() for u in crowd]
    crowd[0].get_status().set_frozen(False)  # frozen, it doesn't rest either
    crowd[0].add_stamina(-40.0, True)
    low = crowd[0].get_stamina()
    H.ok("t7_rests_there", await until(lambda: crowd[0].get_stamina() > low + 5, 60) and state(crowd[0]) == "AtFire", [before[0], low, crowd[0].get_stamina()])
    crowd[0].get_status().set_frozen(True)

    site.set_fuel(0.0)
    H.ok("t7_fire_out_ends_it", not site.is_burning() and await until(lambda: all(state(u) != "AtFire" for u in crowd), 20), about(crowd))
    site.set_fuel(3.0)
    H.ok("t7_burning_again_they_come_back", await until(lambda: all(state(u) == "AtFire" for u in crowd), 120), about(crowd))
    C["sky"].set_hour(9.0)
    H.ok("t7_morning_back_to_the_day", await until(lambda: all(state(u) != "AtFire" for u in crowd), 30), about(crowd))


async def rescue_search():
    """Nobody has water or knows any: one searches, finds it and brings it. At night, so that they don't see it at once."""
    speed(1)
    clear_sites()
    await reset()
    C["sky"].set_hour(23.0)
    waters = res(RT.WATER)
    def dry(at): return min(d2(pos(r), at) - r.get_footprint_radius() for r in waters)
    at = max((p for p in (SPOT["base"], SPOT["other"], SPOT["far"]) if p), key=dry)  # else someone sees water before a search is needed
    H.R["numbers"]["water_away_m"] = round(dry(at) / 100)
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
    H.ok("t16_rescuer_searches", not any(knew) and await until(seek, 30), [knew, about(crowd)])
    H.ok("t16_only_one_searches", len(searched) == 1, len(searched))
    H.ok("t16_searcher_brings_help", await until(lambda: not v.is_collapsed() or v.is_dead(), 400) and not v.is_dead(), [about(crowd), lines(v, 5)])


async def body():
    await fresh()
    spot = find_place()
    H.ok("place_found", bool(spot))
    if not spot: return
    SPOT.update(spot)
    H.R["numbers"]["nomads"] = len(C["U"])
    await zone()
    await evening()
    await H.end_pie()
    await fresh()  # a new game: ground seen above would be left out of the search, and Python cannot make them forget it
    await rescue_search()
    speed(1)

H.start(body, HERE + "/t6_t7_result.json")
