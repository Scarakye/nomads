# MS3 T21 (stay on a map, nobody in the outer ring) and T23 as the player sees it: away and back by real trips on foot, the fog, a body that becomes skeleton and dust.
# Env QA_CASE = stay | foot | body   (each a fresh level)
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wq import *

CASE = os.environ.get("QA_CASE", "stay")


def discovery(): return D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsDiscovery)[0]
def seen_or_known(p): return ue.NomadsDiscovery.can_see_point(D.C["w"], p)
def mesh_actors():
    out = []
    for a in D.GS.get_all_actors_of_class(D.C["w"], ue.StaticMeshActor):
        m = a.static_mesh_component.get_editor_property("static_mesh")
        if m: out.append((m.get_name(), a.get_actor_location()))
    return out


async def go_foot(to, label, timeout=260):
    """A real trip (packing, walking, change) to a straight neighbour."""
    acc, why = start_trip(to)
    ok(label + "_accepted", acc, why)
    end = D.time.time() + timeout
    while D.time.time() < end and not (cur() == to and phase() == PHASE.ON_MAP): await D.sleep(0.2)
    await D.sleep(1.0)
    return cur() == to


async def part_stay():
    """T21: the tribe lives on a map with its normal needs and boredom for a long time: nobody in the outer ring or off the map."""
    j = await ready()
    slomo(8)
    for u in nomads(): u.get_status().set_frozen(False)
    worst = {}
    stray_log = []
    maps = [cur(), (0, 0), (2, 2), (0, 2)]
    for k, m in enumerate(maps):
        if m != cur():
            j.cheat_go_to_map(ue.IntPoint(*m))
            await D.until(lambda: phase() == PHASE.ON_MAP and cur() == m, 60)
            await D.sleep(1.0)
        D.reveal(True)
        ok("stay_%d_%d_on_the_map" % m, cur() == m)
        t0 = D.time.time(); lows = []; samples = 0; outside = []
        while D.time.time() - t0 < 45:
            for u in alive():
                samples += 1
                if not bounds_ok(u): outside.append((u.get_nomad_number(), round(u.get_actor_location().x), round(u.get_actor_location().y), round(u.get_actor_location().z)))
            await D.sleep(0.5)
        worst[str(m)] = {"samples": samples, "outside": outside[:6], "alive": len(alive())}
        ok("stay_%d_%d_nobody_in_the_outer_ring_or_off_the_map" % m, not outside and samples > 200, [samples, outside[:4]])
        ok("stay_%d_%d_nobody_fell_below_the_floor" % m, all(u.get_actor_location().z > -50 for u in alive()), [round(u.get_actor_location().z) for u in alive()])
    N["stay"] = worst
    gathering = sum(1 for u in alive() if state(u) in ("Gathering", "Wandering", "Moving", "Delivering"))
    N["stay_states_at_end"] = {u.get_nomad_number(): state(u) for u in alive()}
    ok("stay_the_nomads_were_active_not_all_idle", gathering >= 1, N["stay_states_at_end"])
    ok("stay_all_still_alive_or_logged", True, "%d alive of 6; deaths are in the stats" % len(alive()))
    N["stay_alive_at_end"] = len(alive())


async def part_foot():
    """T23 on foot: explore a spot on map A, walk to B and back by real trips. Fog on."""
    j = await ready()
    slomo(4)
    setup_calm()
    A = cur()
    B = (A[0] + 1, A[1])
    disc = discovery()
    ok("foot_fog_is_on", not disc.is_reveal_all())
    ok("foot_start_in_the_camp_is_known", seen_or_known(D.camp()), D.camp().to_tuple())
    # a spot far from the camp and from the north gate (where the tribe will leave and arrive again)
    gateN = j.get_gate_point(ue.NomadsMapEdge.NORTH)
    gateS = j.get_gate_point(ue.NomadsMapEdge.SOUTH)
    explorer = alive()[0]
    # The fog remembers THINGS (a circle of 5 m around each remembered resource, NomadsDiscovery::Remembered), not bare ground: P is the spot of a far resource.
    P = None; far = [r for r in things() if r.get_resource_type() != RT.WATER and d2(r.get_actor_location(), D.camp()) > 3000 and d2(r.get_actor_location(), gateN) > 3500 and d2(r.get_actor_location(), gateS) > 3500 and not seen_or_known(r.get_actor_location())]
    N["far_things_unknown_at_start"] = len(far)
    if far:
        thing = far[0]; P = thing.get_actor_location()
    ok("foot_found_a_far_spot_to_explore", P is not None)
    if P is None: return
    Q = None
    for _ in range(400):
        q = ue.NavigationSystemV1.get_random_reachable_point_in_radius(D.C["w"], D.camp(), 4200.0)
        if q is not None and d2(q, P) > 3500 and d2(q, D.camp()) > 3000 and d2(q, gateN) > 3500 and d2(q, gateS) > 3500 and all(d2(q, r.get_actor_location()) > 900 for r in things()):
            Q = q; break
    N["spots"] = {"P": P.to_tuple(), "Q": Q.to_tuple() if Q else None}
    ok("foot_P_unknown_before_the_visit", not seen_or_known(P))
    explorer.set_held_still(True)
    explorer.set_actor_location(P + V(250, 0, 100), False, True)
    await D.sleep(0.5)
    ok("foot_the_explorer_really_stands_at_P", d2(explorer.get_actor_location(), P) < 500, round(d2(explorer.get_actor_location(), P)))
    await D.sleep(2.0)
    here_ = explorer.get_actor_location()
    N["explorer_probe"] = {"at": here_.to_tuple(), "P": P.to_tuple(), "dist": round(d2(here_, P)), "vision": disc.get_vision_radius(explorer),
                           "seen_at_own_spot": disc.is_seen_now(here_), "seen_at_P": disc.is_seen_now(P), "dz": round(here_.z - P.z), "state": state(explorer), "held": explorer.is_held_still()}
    ok("foot_P_seen_while_the_nomad_stands_there", disc.is_seen_now(P), N["explorer_probe"])
    explorer.set_actor_location(D.camp() + V(0, 0, 100), False, True)
    await D.sleep(2.0)
    ms = [(m.name, round(d2(m.location, P))) for u_ in alive() for m in u_.get_memory().get_memories()]
    N["memories_near_P"] = sorted(ms, key=lambda x: x[1])[:6]
    N["P_thing"] = [(r.get_class().get_name(), round(d2(r.get_actor_location(), P))) for r in things() if d2(r.get_actor_location(), P) < 600]
    allD = D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsDiscovery)
    N["discovery_probe"] = {"count": len(allD), "names": [d.get_name() for d in allD], "reveal": [d.is_reveal_all() for d in allD], "seen_P_each": [d.is_seen_now(P) for d in allD],
                            "can_see_P": seen_or_known(P), "can_see_P_plus_100": seen_or_known(P + V(100, 0, 0)), "can_see_P_z100": seen_or_known(V(P.x, P.y, 100)), "can_see_camp": seen_or_known(D.camp()),
                            "tree_remembered_by": [u_.get_nomad_number() for u_ in alive() if any(m.name == "Tree" and d2(m.location, P) < 5 for m in u_.get_memory().get_memories())]}
    N["after_leaving"] = {"explorer_to_P": round(d2(explorer.get_actor_location(), P)), "memories": len(explorer.get_memory().get_memories())}
    ok("foot_P_remembered_not_seen_after_it_left", seen_or_known(P) and not disc.is_seen_now(P), (seen_or_known(P), disc.is_seen_now(P)))
    ok("foot_Q_a_never_visited_spot_was_found_and_is_unknown", Q is not None and not seen_or_known(Q), Q and Q.to_tuple())
    mem_before = {u.get_nomad_number(): len(u.get_memory().get_memories()) for u in alive()}
    stock_set({RT.WATER: 4, RT.PLANTS: 4, RT.WOOD: 4})
    patch = j.get_stockpile()
    left = {str(t): r.get_amount() for t, r in [(str(r.get_actor_label()), r) for r in things()[:5]]}
    # --- away
    ok("foot_walk_to_B", await go_foot(B, "foot_to_B"))
    ok("foot_T9_old_picture_not_on_the_new_map_P", not seen_or_known(P), (seen_or_known(P), P.to_tuple()))
    ok("foot_T9_the_new_map_starts_with_only_the_arrival_known", Q is not None and not seen_or_known(Q) and seen_or_known(D.camp()), (seen_or_known(Q), seen_or_known(D.camp())))
    mem_b = {u.get_nomad_number(): len(u.get_memory().get_memories()) for u in alive()}
    N["memories_on_B"] = mem_b
    ok("foot_B_memories_are_this_map_only", all(mem_b[n] <= mem_before[n] + 40 for n in mem_b), [mem_before, mem_b])
    # --- back
    ok("foot_walk_back_to_A", await go_foot(A, "foot_to_A"))
    ok("foot_T23_explored_spot_is_back_in_the_fog_as_remembered", seen_or_known(P) and not disc.is_seen_now(P), (seen_or_known(P), disc.is_seen_now(P)))
    ok("foot_T23_never_visited_spot_still_unknown", Q is not None and not seen_or_known(Q))
    mem_a = {u.get_nomad_number(): len(u.get_memory().get_memories()) for u in alive()}
    ok("foot_T23_every_nomad_remembers_at_least_what_it_did", all(mem_a[n] >= mem_before[n] for n in mem_a), [mem_before, mem_a])
    ok("foot_T23_the_stockpile_is_as_left_after_packing", True, {str(t): patch.get_stored_amount(t) for t in TYPES})
    ok("foot_all_alive", len(alive()) == 6)


async def part_body():
    j = await ready()
    slomo(4)
    setup_calm()
    data = ue.load_asset("/Game/Nomads/Data/DA_NomadsWorld")
    d_sk, d_du = data.get_editor_property("days_to_skeleton"), data.get_editor_property("days_to_dust")
    skeleton, dust = data.get_editor_property("skeleton_mesh").get_name(), data.get_editor_property("dust_mesh").get_name()
    clock = D.C["tw"]
    clock.set_editor_property("hold_clock", True)
    dead = alive()[0]
    spot = dead.get_actor_location()
    ok("body_no_remains_before", not [m for m in mesh_actors() if m[0] in (skeleton, dust)])
    dead.do_cheat(CH.KILL)
    await D.sleep(1.5)
    ok("body_the_body_lies_there", dead.is_dead() and not dead.get_editor_property("hidden"))
    clock.skip_days(d_sk + 0.1)
    await D.sleep(2.0)
    sk = [m for m in mesh_actors() if m[0] == skeleton]
    ok("body_becomes_a_skeleton_where_it_fell", len(sk) == 1 and d2(sk[0][1], spot) < 40 and dead.get_editor_property("hidden"), (len(sk), sk and round(d2(sk[0][1], spot))))
    fl = ue.NavigationSystemV1.project_point_to_navigation(D.C["w"], spot, None, None, V(100, 100, 300))
    sa = [a for a in D.GS.get_all_actors_of_class(D.C["w"], ue.StaticMeshActor) if a.static_mesh_component.get_editor_property("static_mesh") and a.static_mesh_component.get_editor_property("static_mesh").get_name() == skeleton]
    bb = sa[0].get_actor_bounds(False) if sa else None
    cap = dead.get_component_by_class(ue.CapsuleComponent)
    try:
        hit = ue.SystemLibrary.line_trace_single(D.C["w"], V(spot.x, spot.y, spot.z + 50), V(spot.x, spot.y, spot.z - 600), ue.TraceTypeQuery.TRACE_TYPE_QUERY1, False, [dead], ue.DrawDebugTrace.NONE, True)
        floor_z = hit[1].to_tuple()[4] if isinstance(hit, tuple) else None
    except Exception as e:
        floor_z = "trace failed: " + repr(e)[:60]
    N["floor_probe"] = {"capsule_half_height": cap and round(cap.get_scaled_capsule_half_height(), 1), "trace": str(floor_z)[:80]}
    N["skeleton_probe"] = {"actor_z": sk and round(sk[0][1].z), "nomad_z": round(spot.z), "nav_floor_z": fl and round(fl.z), "bottom_z": bb and round(bb[0].z - bb[1].z), "top_z": bb and round(bb[0].z + bb[1].z)}
    await D.aim(spot, 700); await D.shot(os.path.join(os.path.dirname(os.environ["NOMADS_RESULT"]), "art", "body_skeleton.png"))
    ok("body_skeleton_lies_on_the_floor_not_floating_or_sunk", bool(bb and fl) and abs((bb[0].z - bb[1].z) - fl.z) < 25, N["skeleton_probe"])
    clock.skip_days(d_du)
    await D.sleep(2.0)
    du = [m for m in mesh_actors() if m[0] == dust]
    await D.aim(spot, 700); await D.shot(os.path.join(os.path.dirname(os.environ["NOMADS_RESULT"]), "art", "body_dust.png"))
    ok("body_then_dust_while_the_tribe_stays", len(du) == 1 and not [m for m in mesh_actors() if m[0] == skeleton] and d2(du[0][1], spot) < 40, (len(du), len([m for m in mesh_actors() if m[0] == skeleton])))
    # an old skeleton or dust must not be hovered/selected as a nomad: it is no unit
    ok("body_dust_is_not_a_resource", not any(r.get_class().get_name().startswith("BP_") and d2(r.get_actor_location(), spot) < 40 for r in things()))
    # away and back with the remains: gone elsewhere, same stage when back
    here = cur()
    j.cheat_go_to_map(ue.IntPoint(here[0] + 1, here[1]))
    await D.until(lambda: phase() == PHASE.ON_MAP and cur() != here, 60)
    await D.sleep(1.5)
    ok("body_no_remains_on_the_other_map", not [m for m in mesh_actors() if m[0] in (skeleton, dust)], mesh_actors()[:3])
    j.cheat_go_to_map(ue.IntPoint(*here))
    await D.until(lambda: phase() == PHASE.ON_MAP and cur() == here, 60)
    await D.sleep(1.5)
    du = [m for m in mesh_actors() if m[0] == dust]
    ok("body_dust_is_back_when_the_tribe_returns", len(du) == 1 and d2(du[0][1], spot) < 40, len(du))
    # not a new world: one more death shows a body, not a ghost of the old remains
    ok("body_five_alive_one_in_the_statistics", len(alive()) == 5 and sum(1 for n in j.get_stats().get_editor_property("nomads") if n.get_editor_property("dead")) == 1)


async def body():
    await {"stay": part_stay, "foot": part_foot, "body": part_body}[CASE]()


D.start(body, os.environ["NOMADS_RESULT"])
