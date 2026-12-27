# QA, MS4 T2 on GENERATED maps (the Gym is flat and has no fog): the allowed-spot rule judged by independent traces (level, not water, not on
# a resource or site) and "only ground the nomads see or remember" (fog). Runs in a windowless Editor on Lvl_World (run_world.sh).
# Run: cd /f/UnrealProjects/Nomads && bash Notes/ms4-menu-tests/run_world.sh verify_ms4_menu_world 700
import os, sys, math
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms3-world-qa-tests"))
sys.path.insert(0, os.path.join(HERE, "..", "ms4-world-tests"))
import wq
from wq import D, N, V, ok, nomads, alive, d2, ready, J
import unreal as ue

KIND = ue.NomadsSiteKind
SL = ue.SystemLibrary
R_FIRE = 91.0


def box(a):
    o, e = a.get_actor_bounds(False)
    return o, e


def box_dist(a, p):
    o, e = box(a)
    dx = max(o.x - e.x - p.x, 0.0, p.x - (o.x + e.x))
    dy = max(o.y - e.y - p.y, 0.0, p.y - (o.y + e.y))
    return math.hypot(dx, dy)


def ground_z(x, y, z0):
    try:
        r = SL.line_trace_single_for_objects(D.C["w"], V(x, y, z0 + 4000), V(x, y, z0 - 4000), [ue.ObjectTypeQuery.OBJECT_TYPE_QUERY1],
                                             False, [], ue.DrawDebugTrace.NONE, True)
        for h in (r if isinstance(r, tuple) else (r,)):
            if isinstance(h, ue.HitResult):
                t = h.to_tuple()
                if t[0]:
                    return t[5].z
    except Exception as e:
        N["trace_error"] = repr(e)[:120]
    return None


def spread(p):
    zs = [ground_z(p.x, p.y, p.z)]
    for k in range(8):
        a = k * math.pi / 4
        zs.append(ground_z(p.x + math.cos(a) * R_FIRE, p.y + math.sin(a) * R_FIRE, p.z))
    return None if any(z is None for z in zs) else max(zs) - min(zs)


def sweep(ctrl, centre, half=6000, step=500):
    out = {}
    n = half // step
    for ix in range(-n, n + 1):
        for iy in range(-n, n + 1):
            p = V(centre.x + ix * step, centre.y + iy * step, centre.z)
            out[(ix, iy)] = (p, ctrl.can_place_site_at(KIND.CAMPFIRE, p))
    return out


async def one_map(tag, ctrl):
    tribe = alive()
    cx = sum(u.get_actor_location().x for u in tribe) / len(tribe)
    cy = sum(u.get_actor_location().y for u in tribe) / len(tribe)
    centre = V(cx, cy, tribe[0].get_actor_location().z)
    res = [r for r in D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsResource)]
    maxdiff = ue.load_asset("/Game/Nomads/Data/DA_NomadsCamp").get_editor_property("max_height_difference")
    sites = D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsSite)
    ok("%s_no_site_at_the_start" % tag, len(sites) == 0, len(sites))
    # --- fog: seen/remembered only
    fog = sweep(ctrl, centre)
    D.reveal(True)
    await D.sleep(0.5)
    full = sweep(ctrl, centre)
    D.reveal(False)
    await D.sleep(0.5)
    unseen = [(k, full[k][0]) for k in full if full[k][1] and not fog[k][1]]
    wrongly_hidden = [k for k in full if fog[k][1] and not full[k][1]]
    near = [k for k in full if full[k][1] and min(d2(full[k][0], u.get_actor_location()) for u in tribe) < 800]
    near_refused = [k for k in near if not fog[k][1]]
    N["%s_fog" % tag] = {"allowed_with_fog": sum(1 for k in fog if fog[k][1]), "allowed_revealed": sum(1 for k in full if full[k][1]),
                         "hidden_by_fog": len(unseen), "near_8m_allowed_revealed": len(near)}
    ok("%s_fog_hides_ground_nobody_has_seen" % tag, len(unseen) >= 10, len(unseen))
    ok("%s_fog_never_allows_what_revealed_refuses" % tag, not wrongly_hidden, wrongly_hidden[:3])
    ok("%s_ground_next_to_a_nomad_is_allowed_with_fog" % tag, len(near) >= 3 and not near_refused, [len(near), near_refused[:3]])
    closest = min((min(d2(p, u.get_actor_location()) for u in tribe) for _, p in unseen), default=99999)
    N["%s_closest_hidden_spot_cm" % tag] = round(closest)
    ok("%s_hidden_spots_are_beyond_sight" % tag, closest > 1000, round(closest))
    # a click on hidden ground does nothing
    if unseen:
        ctrl.start_build_tool(ue.NomadsBuildTool.CAMPFIRE)
        before = len(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsSite))
        hit = ctrl.use_build_tool_at(unseen[0][1])
        ok("%s_click_on_unseen_ground_is_refused" % tag, not hit and len(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsSite)) == before)
        ctrl.stop_build_tool()
    # --- remembered: walk (teleport) away, the old ground stays allowed
    spots_near = [full[k][0] for k in near][:6]
    # ground beside a thing the nomads can see now (5 m memory circle round a resource, see Discovery.cpp)
    seen_res = [r for r in res if min(d2(r.get_actor_location(), u.get_actor_location()) for u in tribe) < 1000]
    beside = [full[k][0] for k in full if full[k][1] and any(150 < box_dist(r, full[k][0]) < 350 for r in seen_res)
              and min(d2(full[k][0], u.get_actor_location()) for u in tribe) > 1000][:6]
    N["%s_spots_beside_seen_things" % tag] = len(beside)
    far = [p for _, p in unseen if d2(p, centre) > 3500][:1]
    if far and spots_near:
        for u in tribe:
            loc = V(far[0].x + (u.get_nomad_number() % 3) * 150, far[0].y + (u.get_nomad_number() % 2) * 150, far[0].z + 60)
            u.set_actor_location(loc, False, True)
        await D.sleep(4.0)
        after_far = ctrl.can_place_site_at(KIND.CAMPFIRE, far[0])
        still = [ctrl.can_place_site_at(KIND.CAMPFIRE, p) for p in spots_near]
        N["%s_after_moving_away" % tag] = {"new_place_allowed": after_far, "old_spots_allowed": still}
        ok("%s_new_place_is_allowed_once_seen" % tag, after_far)
        # Bare ground that was seen and left is NOT remembered (the fog keeps circles round THINGS only): a question for the user, not a check.
        N["%s_old_bare_ground_still_allowed" % tag] = sum(1 for x in still if x)
        now_beside = [ctrl.can_place_site_at(KIND.CAMPFIRE, p) for p in beside]
        N["%s_beside_things_after_leaving" % tag] = now_beside
        if beside:  # this map had no free ground beside a resource that is seen now: nothing to judge (map 1 judges it)
            ok("%s_ground_beside_a_remembered_thing_stays_allowed" % tag, sum(now_beside) >= max(1, len(beside) - 1), [len(beside), now_beside])
    D.reveal(True)
    await D.sleep(0.4)
    # --- rules, judged without the code's help
    full = sweep(ctrl, centre)
    allowed = [full[k][0] for k in full if full[k][1]]
    refused = [full[k][0] for k in full if not full[k][1]]
    N["%s_sweep" % tag] = {"allowed": len(allowed), "refused": len(refused)}
    ok("%s_sweep_has_both" % tag, len(allowed) > 20 and len(refused) > 20, N["%s_sweep" % tag])
    bad_res = [str(p) for p in allowed if any(box_dist(r, p) < R_FIRE - 1 for r in res)]
    ok("%s_no_allowed_spot_on_a_resource" % tag, not bad_res, bad_res[:3])
    water = [r for r in res if r.get_resource_type() == ue.NomadsResourceType.WATER]
    bad_w = [(r.get_name(), str(p)) for r in water for p in allowed if box_dist(r, p) < 1.0]
    N["%s_water_things" % tag] = len(water)
    ok("%s_never_on_water" % tag, not bad_w, bad_w[:3])
    sp = [(spread(p), p) for p in allowed[:150]]
    probe = [s for s, _ in sp if s is not None]
    N["%s_traced" % tag] = {"allowed_traced": len(probe), "of": len(sp)}
    steep = [(round(s, 1), str(p)) for s, p in sp if s is not None and s > maxdiff + 15]
    ok("%s_every_allowed_spot_is_level_by_traces" % tag, len(probe) >= 20 and not steep, [maxdiff, len(probe), steep[:3]])
    steep_ref = 0
    water_ref = 0
    for p in refused:
        if any(box_dist(r, p) < 500 for r in res):
            continue
        s = spread(p)
        if s is not None and s > maxdiff + 15:
            steep_ref += 1
        if steep_ref >= 3:
            break
    N["%s_steep_refused_clear_of_things" % tag] = steep_ref
    ok("%s_slopes_exist_and_are_refused" % tag, steep_ref >= 1, steep_ref)
    D.reveal(False)


async def body():
    await ready()
    wq.setup_calm()
    for u in nomads():
        u.set_held_still(True)
    ctrl = D.C["pc"]
    N["seed_first"] = "first map"
    await one_map("m1", ctrl)
    j = J()
    if j.cheat_new_world(222) and await ready():
        wq.setup_calm()
        for u in nomads():
            u.set_held_still(True)
        await one_map("m2", ctrl)
    else:
        ok("m2_second_map_built", False)


D.start(body, os.environ.get("NOMADS_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms4-menu/verify_ms4_menu_world.json"))
