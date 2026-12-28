# QA for MS4 T3: "When I start a journey, six nomads stand in the middle of the region." (independent of World's verify_start / verify_no_camp)
# Done when, on 50 generated regions: no site, nomads near the middle on walkable ground, water and plants reachable; without a stockpile
# nomads keep their load and nobody gets stuck; without a fire they get through the first night. Don't: no tutorial.
# Run: powershell -NoProfile -File Notes/ms4-world-tests/run.ps1 verify_ms4_t3_qa -TimeoutSec 1200   (result Saved/Ms4World/verify_ms4_t3_qa.json)
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *

NAV = ue.NavigationSystemV1
SEEDS = range(301, 351)  # World's own test uses 101-150


def walkable(p, ext=200):
    g = NAV.project_point_to_navigation(D.C["w"], p, None, None, V(ext, ext, 400))
    return g if isinstance(g, ue.Vector) else None


def reach(start, kind):
    """Some resource of this type with a whole path from start."""
    for r in of(ue.NomadsResource):
        if r.get_resource_type() != kind or r.is_depleted():
            continue
        end = NAV.project_point_to_navigation(D.C["w"], r.get_closest_point_to(start), None, None, V(250, 250, 500))
        path = end is not None and NAV.find_path_to_location_synchronously(D.C["w"], start, end)
        if path and path.is_valid() and not path.is_partial():
            return True
    return False


async def regions():
    j = journey()
    bad, far, cen, per_region = [], 0.0, 0.0, []
    for seed in SEEDS:
        if not j.cheat_new_world(seed) or not await ready():
            bad.append("%d: not built" % seed)
            continue
        for u in nomads():
            u.get_status().set_frozen(True)
        sites, patches, fire_props, loose = len(camp().get_sites()), len(of(ue.NomadsResourcePatch)), len(fires()), len(of(ue.NomadsLooseResource))
        if sites or patches or fire_props or loose:
            bad.append("%d: built things sites=%d stockpiles=%d fires=%d loose=%d" % (seed, sites, patches, fire_props, loose))
        b = j.get_map_bounds()
        mid = V((b.min.x + b.max.x) / 2, (b.min.y + b.max.y) / 2, 0)
        tribe = nomads()
        if len(tribe) != 6:
            bad.append("%d: %d nomads" % (seed, len(tribe)))
        d_mid = [flat(u.get_actor_location(), mid) for u in tribe]
        far = max([far] + d_mid)
        cx = sum(u.get_actor_location().x for u in tribe) / max(1, len(tribe))
        cy = sum(u.get_actor_location().y for u in tribe) / max(1, len(tribe))
        cen = max(cen, flat(V(cx, cy, 0), mid))
        if any(d > 2400 for d in d_mid):
            bad.append("%d: a nomad starts %d cm from the middle" % (seed, max(d_mid)))
        for u in tribe:
            if walkable(u.get_actor_location()) is None:
                bad.append("%d: %s not on walkable ground" % (seed, u.get_name()))
        start = walkable(tribe[0].get_actor_location())
        if start is not None:
            for kind in (RT.WATER, RT.PLANTS):
                if not reach(start, kind):
                    bad.append("%d: no %s reachable" % (seed, kind.name))
        per_region.append(seed)
    D.ok("qa_t3_50_regions_start_empty_and_in_the_middle", not bad, "%d problems in %d regions" % (len(bad), len(per_region)))
    D.R["problems"] = bad[:40]
    D.R["numbers"]["regions_checked"] = len(per_region)
    D.R["numbers"]["farthest_from_middle_m"] = round(far / 100, 1)
    D.R["numbers"]["tribe_centre_from_middle_m"] = round(cen / 100, 1)
    D.ok("qa_t3_tribe_centre_within_20m_of_the_middle", cen <= 2000, round(cen))


async def live(seed, hour, game_s, name, speed=16.0):
    """Six nomads with nothing built, needs running: `game_s` game seconds at `speed`."""
    j = journey()
    j.cheat_new_world(seed)
    await ready()
    tribe = nomads()
    sky = D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsTimeWeather)[0]
    sky.set_hour(hour)
    D.GS.set_global_time_dilation(D.C["w"], speed)
    t = {u.get_name(): [u.get_actor_location(), 0.0, u.get_actor_location()] for u in tribe}  # last spot, farthest roam, start
    states, loads, collapsed = set(), [], set()
    loose_max = 0
    steps = int(game_s / 20)
    for _ in range(steps):
        await D.sleep(20.0 / speed)
        loose_max = max(loose_max, len(of(ue.NomadsLooseResource)))
        for u in nomads():
            s = t[u.get_name()]
            s[1] = max(s[1], u.get_actor_location().distance(s[2]) if hasattr(u.get_actor_location(), "distance") else flat(u.get_actor_location(), s[2]))
            states.add(str(u.get_unit_state().export_text()).split(".")[-1])
            if u.is_collapsed():
                collapsed.add(u.get_name())
        loads.append(sum(u.get_carried_total() for u in nomads()))
    D.GS.set_global_time_dilation(D.C["w"], 1.0)
    alive = len(nomads())
    roam = sorted(round(s[1]) for s in t.values())
    D.R["numbers"][name] = {"alive": alive, "roam_cm": roam, "states": sorted(states), "collapsed_at_some_point": sorted(collapsed), "loose_max": loose_max, "bag_total_end": loads[-1] if loads else None}
    D.ok("qa_%s_all_6_alive" % name, alive == len(tribe), "%d of %d" % (alive, len(tribe)))
    D.ok("qa_%s_nobody_stuck_everyone_roamed_over_3m" % name, roam[0] > 300, roam)
    D.ok("qa_%s_nothing_dropped_on_the_ground_without_a_stockpile" % name, loose_max == 0, loose_max)
    D.ok("qa_%s_nothing_got_built_by_itself" % name, not camp().get_sites() and not of(ue.NomadsResourcePatch), len(camp().get_sites()))
    D.ok("qa_%s_nobody_collapsed" % name, not collapsed, sorted(collapsed))
    return tribe


async def body():
    await ready()
    await regions()
    # without a stockpile nomads keep the load: a full bag stays in the bag, and a morning to evening with needs on is lived through
    await live(311, 7.0, 600, "day_without_stockpile")
    j = journey()
    # the first night without a fire: dusk to dawn
    await live(312, 17.5, 840, "first_night_without_fire")
    # a nomad with a full bag and nothing to deliver to keeps it
    j.cheat_new_world(313)
    await ready()
    u = nomads()[0]
    u.add_carried(RT.WOOD, u.get_carry_capacity())
    full = u.get_carried_total()
    for x in nomads():
        x.get_status().set_frozen(False)
    D.GS.set_global_time_dilation(D.C["w"], 8.0)
    await D.sleep(60.0 / 8.0 * 3)
    D.GS.set_global_time_dilation(D.C["w"], 1.0)
    D.ok("qa_t3_full_bag_is_kept_without_a_stockpile", u.get_carried_total() >= full and not of(ue.NomadsLooseResource), [u.get_carried_total(), full, len(of(ue.NomadsLooseResource))])


D.start(body, os.environ["NOMADS_RESULT"])
