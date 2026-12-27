# T3: 50 new regions: nothing built, six nomads near the middle on walkable ground, water and plants reachable.
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *

NAV = ue.NavigationSystemV1


def reachable(start, thing):
    end = NAV.project_point_to_navigation(D.C["w"], thing.get_closest_point_to(start), None, None, V(250, 250, 500))
    path = end is not None and NAV.find_path_to_location_synchronously(D.C["w"], start, end)
    return bool(path and path.is_valid() and not path.is_partial())


async def body():
    await ready()
    for u in nomads():
        u.get_status().set_frozen(True)
    j = journey()
    bad, far = [], 0.0
    for seed in range(101, 151):
        if not j.cheat_new_world(seed) or not await ready():
            bad.append("%d: not built" % seed)
            continue
        if camp().get_sites() or of(ue.NomadsResourcePatch) or fires():
            bad.append("%d: something is built" % seed)
        b = j.get_map_bounds()
        middle = V((b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2, 0)
        tribe = nomads()
        if len(tribe) != 6:
            bad.append("%d: %d nomads" % (seed, len(tribe)))
        # 20 m to the start spot, plus the width of the block of six.
        far = max([far] + [flat(u.get_actor_location(), middle) for u in tribe])
        if any(flat(u.get_actor_location(), middle) > 2400 for u in tribe):
            bad.append("%d: a nomad starts far from the middle" % seed)
        start = NAV.project_point_to_navigation(D.C["w"], tribe[0].get_actor_location(), None, None, V(200, 200, 300))
        if start is None:
            bad.append("%d: not on walkable ground" % seed)
            continue
        for kind in (RT.WATER, RT.PLANTS):
            things = [r for r in of(ue.NomadsResource) if r.get_resource_type() == kind]
            if not any(reachable(start, r) for r in things):
                bad.append("%d: no %s reachable" % (seed, kind))
    D.ok("fifty_starts", not bad, "%d problems" % len(bad))
    D.R["problems"] = bad[:30]
    D.R["numbers"]["farthest_from_middle_m"] = round(far / 100, 1)
    checked, problems = j.check_layouts(1, 50)
    D.ok("layouts_on_paper", checked == 450 and not problems, "%d maps, %d problems" % (checked, len(problems)))


D.start(body, os.environ["NOMADS_RESULT"])
