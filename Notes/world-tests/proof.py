# MS3 T22 and the map change: the map is swapped 4 times under 6 living nomads, then they pack and walk to the next map. In the test copy:
#   run.ps1 proof [-Game]
# Works on any generated map. Whether a map itself is good (ways to everything, water closed off): check_seeds.py.
import os
import sys
import time
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ms4-world-tests"))
import camp_cheat

NAV = ue.NavigationSystemV1
PHASE = ue.NomadsJourneyPhase
CAPSULE = 90.0


def nomads():
    return sorted(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit), key=lambda u: u.get_nomad_number())


def on_navmesh(point, reach=60):
    return NAV.project_point_to_navigation(D.C["w"], point, None, None, ue.Vector(reach, reach, 250)) is not None


async def check_map(tag, j, before):
    units = nomads()
    D.ok(tag + "_same_nomads", [u.get_name() for u in units] == before and not any(u.is_dead() for u in units), len(units))
    heights = [round(u.get_actor_location().z) for u in units]
    D.ok(tag + "_on_the_ground", all(60 < z < 130 for z in heights), heights)
    D.ok(tag + "_released", not any(u.is_held_still() for u in units))

    ring = [ue.Vector(x, y, 0) for x, y in ((6200, 0), (-6200, 0), (0, 4600), (0, -4600), (6200, 4600))]
    D.ok(tag + "_ring_closed", not any(on_navmesh(p) for p in ring))

    old = [u.get_actor_location() for u in units]
    for u in units:
        at = u.get_actor_location()  # its own goal: with one for all, whoever stood there already didn't walk
        u.move_to_location(at + ue.Vector(-800 if at.x > 0 else 800, 0, 0))
    await D.sleep(4.0)
    moved = [round(((u.get_actor_location() - o) * ue.Vector(1, 1, 0)).length()) for u, o in zip(units, old)]
    D.ok(tag + "_all_walk", all(d > 150 for d in moved), moved)


async def body():
    w = D.C["w"]
    j = ue.NomadsJourneySubsystem.get(w)
    if not D.ok("journey_exists", j is not None and j.is_journey()) and j is None:
        return
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    D.ok("first_map_ready", j.get_phase() == PHASE.ON_MAP, j.get_phase())
    D.R["numbers"]["first_map_s"] = [round(v, 2) for v in j.get_last_change_seconds()]
    await D.sleep(1.0)
    before = [u.get_name() for u in nomads()]
    D.ok("six_nomads", len(before) == 6, len(before))
    for u in nomads():  # needs and boredom would mix in: this is about the ground
        u.get_status().set_frozen(True)
        for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            u.set_editor_property(k, 0.0)
    await check_map("start", j, before)

    for i, (x, y) in enumerate(((2, 1), (2, 2), (1, 2), (1, 1)), 1):
        tag = "swap%d" % i
        D.ok(tag + "_begins", j.cheat_go_to_map(ue.IntPoint(x, y)))
        await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
        m = j.get_current_map()
        total, nav = j.get_last_change_seconds()
        D.R["numbers"][tag + "_s"] = [round(total, 2), round(nav, 2)]
        D.ok(tag + "_map", (m.x, m.y) == (x, y) and j.get_phase() == PHASE.ON_MAP, (m.x, m.y))
        D.ok(tag + "_navmesh_within_5s", nav < 5.0, round(nav, 2))
        await D.sleep(1.0)
        await check_map(tag, j, before)

    patch = camp_cheat.stockpile(j)
    stock = {k: patch.deposit(k, 12) for k in (ue.NomadsResourceType.WATER, ue.NomadsResourceType.PLANTS)}
    # On foot: pack, everyone to the south edge, arrive on (0, 1) at the north edge.
    refused = j.request_travel(ue.IntPoint(0, 0))
    D.ok("diagonal_refused", not (refused[0] if isinstance(refused, tuple) else refused), refused)
    D.R["numbers"]["travel_answer"] = str(j.request_travel(ue.IntPoint(0, 1)))
    D.ok("travel_starts", j.get_phase() == PHASE.PACKING, j.get_phase())
    ready = [0]
    began = time.time()

    def arrived():
        ready[0] = max(ready[0], j.get_ready_count()[0])
        m = j.get_current_map()
        return (m.x, m.y) == (0, 1) and j.get_phase() == PHASE.ON_MAP
    came = await D.until(arrived, 150, 0.5)
    D.R["numbers"]["travel_s"] = round(time.time() - began)
    D.ok("travel_on_foot", came, "most ready at once: %d, phase %s" % (ready[0], j.get_phase()))
    if came:
        xs = [round(u.get_actor_location().x) for u in nomads()]
        D.ok("arrive_at_the_north_edge", all(x > 4500 for x in xs), xs)
        bags = {str(u.get_nomad_name()): [u.get_carried_total()] + [u.get_survival().get_supply(k) for k in stock] for u in nomads()}
        D.R["numbers"]["bag_water_plants"] = bags
        D.ok("they_took_supplies", all(b[1] + b[2] > 0 for b in bags.values()), bags)
        await D.sleep(1.0)
        await check_map("travel", j, before)
    D.ok("maps_visited", j.get_stats().get_editor_property("maps_visited") == 5, j.get_stats().get_editor_property("maps_visited"))


D.start(body, os.environ["NOMADS_RESULT"])
