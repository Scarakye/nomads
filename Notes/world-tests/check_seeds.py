# MS3 T20, T21: many worlds checked by script. In the test copy, once the generator is built:  run.ps1 check_seeds -TimeoutSec 900
#  (a) 50 worlds = 450 maps as plain data (C++: same seed twice = same map, water, plants, wood, rock, flat camp near water, everything and
#      every used edge reachable, neighbours' edges match).
#  (b) 6 worlds = 54 maps really built: a NavMesh path from the camp to every resource and to every used edge.
# Needs from the T20 code: NomadsJourneySubsystem.check_layouts(first_seed, count) -> (maps checked, problems),
# cheat_new_world(seed) -> rebuilds as map (0, 0) of that world, get_gate_point(edge).
import math
import os
import re
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue

NAV = ue.NavigationSystemV1
PHASE = ue.NomadsJourneyPhase
EDGE = ue.NomadsMapEdge
STEPS = {EDGE.NORTH: (1, 0), EDGE.EAST: (0, 1), EDGE.SOUTH: (-1, 0), EDGE.WEST: (0, -1)}


def reachable(start, goal, reach):
    """True when a complete path from start ends within reach (cm, flat) of goal."""
    w = D.C["w"]
    end = NAV.project_point_to_navigation(w, goal, None, None, ue.Vector(reach, reach, 250))
    if end is None:
        return False
    p = NAV.find_path_to_location_synchronously(w, start, end)
    return bool(p and p.is_valid() and not p.is_partial())


def can_stand_beside(start, thing):
    """Like a nomad looking for a spot (PickStandPoint): tries all around the thing, with the same tolerance."""
    middle = thing.get_actor_location()
    ground = round(middle.z / 400) * 400  # tiers are 4 m
    for i in range(12):
        out = ue.Vector(math.cos(i * math.pi / 6), math.sin(i * math.pi / 6), 0)
        edge = thing.get_closest_point_to(middle + out * 1500)
        if reachable(start, ue.Vector(edge.x + out.x * 45, edge.y + out.y * 45, ground), 100):
            return True
    return False


async def body():
    w = D.C["w"]
    j = ue.NomadsJourneySubsystem.get(w)
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    for u in D.GS.get_all_actors_of_class(w, ue.NomadsUnit):
        u.get_status().set_frozen(True)

    checked, problems = j.check_layouts(1, 50)
    D.ok("layouts", checked == 450 and not problems, "%d maps, %d problems" % (checked, len(problems)))
    D.R["layout_problems"] = [str(p) for p in problems][:20]

    size = j.get_world_size()
    built, bad, slowest = 0, [], 0.0
    for seed in range(101, 107):
        first = True
        for x in range(size.x):
            for y in range(size.y):
                went = j.cheat_new_world(seed) if first else j.cheat_go_to_map(ue.IntPoint(x, y))
                first = False
                if not went or not await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40):
                    bad.append("%d (%d,%d): not built" % (seed, x, y))
                    continue
                built += 1
                slowest = max(slowest, j.get_last_change_seconds()[1])
                fires = [a for a in D.GS.get_all_actors_of_class(w, ue.NomadsEnvProp) if a.is_light_source]
                # MS4 T3: a new region starts with nothing built.
                if fires or j.get_stockpile():
                    bad.append("%d (%d,%d): campfire %d, stockpile %s" % (seed, x, y, len(fires), bool(j.get_stockpile())))
                    continue
                camp = NAV.project_point_to_navigation(w, j.get_arrival_point(), None, None, ue.Vector(200, 200, 250))
                kinds = set()
                for r in D.GS.get_all_actors_of_class(w, ue.NomadsResource):
                    kinds.add(str(r.get_resource_type()))
                    if not can_stand_beside(camp, r):
                        bad.append("%d (%d,%d): no way to %s at %s" % (seed, x, y, r.get_name(), r.get_actor_location().to_tuple()))
                if len(kinds) < 4:
                    bad.append("%d (%d,%d): only %s" % (seed, x, y, sorted(kinds)))
                for edge, (dx, dy) in STEPS.items():
                    if 0 <= x + dx < size.x and 0 <= y + dy < size.y and not reachable(camp, j.get_gate_point(edge), 200):
                        bad.append("%d (%d,%d): no way to edge %s" % (seed, x, y, edge))
    D.ok("built_maps", built == 54 and not bad, "%d built, %d problems" % (built, len(bad)))
    D.R["built_problems"] = bad[:30]
    D.R["numbers"]["slowest_navmesh_s"] = round(slowest, 2)

    # Not only on paper: one nomad really walks to a rock of each size and works there.
    nomad = D.GS.get_all_actors_of_class(w, ue.NomadsUnit)[0]
    for size in ("Small", "Medium", "Big"):
        rocks = []
        for seed in range(101, 111):
            j.cheat_new_world(seed)
            await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
            rocks = [r for r in D.GS.get_all_actors_of_class(w, ue.NomadsResource) if ("Rock_" + size) in r.get_name()]
            if rocks:
                break
        if not rocks:
            D.ok("gathers_rock_" + size, False, "no such rock in 10 worlds")
            continue
        nomad.add_stamina(1000.0, True)
        for k in ("wander_off_chance", "deliver_part_chance", "space_before_rest_chance", "other_bored_chance"):
            nomad.set_editor_property(k, 0.0)
        rock = min(rocks, key=lambda r: r.get_distance_to(nomad))
        nomad.gather_resource(rock)
        state = lambda: "".join(re.findall(r'TagName="[^"]*\.([^".]*)"', nomad.get_unit_state().export_text()))
        await D.until(lambda: nomad.get_working_resource() == rock or nomad.get_gather_target() != rock, 90)
        D.ok("gathers_rock_" + size, nomad.get_working_resource() == rock, "gap %d cm, %s" % (nomad.get_gap_to(rock), state()))


D.start(body, os.environ["NOMADS_RESULT"])
