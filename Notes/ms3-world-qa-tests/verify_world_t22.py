# MS3 T22 moving the tribe, with things going wrong (QA). Real trips through RequestTravel (packing, walking, change), not the cheat.
# Env QA_CASE = a | b   (a = the survivors' cases, b = the last nomad dies on the way; each needs a fresh level, so each is its own Editor run)
# Run: bash Notes/qa-harness/run_ms3_world.sh verify_world_t22 700 /Game/Maps/Lvl_World a
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wq import *

CASE = os.environ.get("QA_CASE", "a")


async def trip(to, label, timeout=240, kill_when=None):
    """Request a trip and follow the phases until the map changed (or the time is up). Returns (phases seen, arrived)."""
    seen = []
    accepted, why = start_trip(to)
    ok(label + "_accepted", accepted, why)
    if not accepted: return seen, False
    end = D.time.time() + timeout
    while D.time.time() < end:
        watch_phases(seen)
        if cur() == to and phase() == PHASE.ON_MAP: break
        await D.sleep(0.1)
    await D.sleep(0.5)
    return seen, cur() == to


def pack_state():
    return [(u.get_nomad_number(), state(u), u.has_packed() if hasattr(u, "has_packed") else None) for u in alive()]


async def part_a():
    j = await ready()
    slomo(4)
    setup_calm()
    N["start_map"] = cur()
    ok("six_nomads_on_the_start_map", len(alive()) == 6, len(alive()))

    # ---- 1. A normal trip: packing (water and plants first), the same individuals afterwards
    patch = stock_set({RT.WATER: 6, RT.PLANTS: 0, RT.WOOD: 30, RT.ROCK: 0})
    first = alive()[0]
    first.add_carried(RT.ROCK, 1)
    before = {u.get_nomad_number(): snap(u) for u in alive()}
    start = cur()
    to = (start[0] + 1, start[1])
    seen = []
    accepted, why = start_trip(to)
    ok("t22_trip_accepted", accepted, why)
    ok("t22_phase_is_packing_at_once", phase() == PHASE.PACKING, pname(phase()))
    last_ready = None
    snap_ready = {}
    end = D.time.time() + 240
    while D.time.time() < end:
        watch_phases(seen)
        r = j.get_ready_count()
        if isinstance(r, tuple) and len(r) >= 2 and r[1] and r[0] == r[1] and not snap_ready:
            snap_ready = {u.get_nomad_number(): snap(u) for u in alive()}
            N["stock_at_ready"] = {str(t): patch.get_stored_amount(t) for t in TYPES}
        if cur() == to and phase() == PHASE.ON_MAP: break
        await D.sleep(0.1)
    await D.sleep(0.5)
    N["phases_seen_trip1"] = seen
    ok("t22_trip_arrived", cur() == to, cur())
    ok("t22_phases_in_order_packing_walking_changing_onmap", [p for p in seen if p in ("PACKING", "WALKING", "CHANGING_MAP", "ON_MAP")][:1] == ["PACKING"] and "CHANGING_MAP" in seen and seen[-1] == "ON_MAP", seen)
    ok("t22_nomad_stock_water_first", snap_ready and N.get("stock_at_ready", {}).get(str(RT.WATER)) == 0, N.get("stock_at_ready"))
    gained = {n: sum(snap_ready[n]["supply"].values()) + sum(snap_ready[n]["bag"].values()) - sum(before[n]["supply"].values()) - sum(before[n]["bag"].values()) for n in snap_ready} if snap_ready else {}
    N["packed_gain_per_nomad"] = gained
    ok("t22_every_nomad_packed_something", bool(gained) and all(v > 0 for v in gained.values()), gained)
    ok("t22_every_nomad_wrote_a_packing_line", all(any("Pack" in l for l in snap_ready[n]["log"]) for n in snap_ready) if snap_ready else False, [n for n in snap_ready if not any("Pack" in l for l in snap_ready[n]["log"])])
    after = {u.get_nomad_number(): snap(u) for u in alive()}
    ok("t22_same_six_nomads_after", sorted(after) == sorted(before) and len(after) == 6, sorted(after))
    bad = {n: diff(snap_ready[n], after[n]) for n in after if snap_ready and diff(snap_ready[n], after[n])}
    ok("t22_name_looks_needs_knowledge_bag_the_same_field_by_field", bool(snap_ready) and not bad, bad)
    import re as _re
    norm = lambda ls: {_re.sub(r" for [0-9.]+ s$", "", l) for l in ls}   # an open action line is closed with its duration: "Packing for the move" -> "... for 54.3 s"
    bad_log = {n: len(snap_ready[n]["log"]) for n in after if snap_ready and not norm(snap_ready[n]["log"][-8:]) <= norm(after[n]["log"])}
    N["log_sample_ready_vs_after"] = {n: [snap_ready[n]["log"][-8:], after[n]["log"][-10:]] for n in list(after)[:2]} if snap_ready else None
    ok("t22_log_kept_through_the_change", bool(snap_ready) and not bad_log, bad_log)
    ok("t22_all_inside_the_walls_and_released", all(bounds_ok(u) and not u.is_held_still() for u in alive()), [(u.get_nomad_number(), round(u.get_actor_location().x), round(u.get_actor_location().y), u.is_held_still()) for u in alive() if not bounds_ok(u) or u.is_held_still()])
    ok("t22_new_stockpile_is_empty", all(j.get_stockpile().get_stored_amount(t) == 0 for t in TYPES), [j.get_stockpile().get_stored_amount(t) for t in TYPES])
    N["map_change_seconds"] = [round(v, 2) for v in j.get_last_change_seconds()]

    # ---- 2. cancel while packing
    cur_map = cur()
    stock_set({RT.WATER: 6, RT.PLANTS: 6, RT.WOOD: 6, RT.ROCK: 0})
    acc, why = start_trip((cur_map[0] - 1, cur_map[1]))
    await D.sleep(1.5)
    ok("cancel_packing_was_packing", acc and phase() == PHASE.PACKING, pname(phase()))
    ok("cancel_packing_call_true", j.cancel_travel() is True)
    await D.sleep(0.5)
    ok("cancel_packing_back_to_onmap", phase() == PHASE.ON_MAP, pname(phase()))
    await D.sleep(25)
    ok("cancel_packing_stays_here_and_nobody_leaves", cur() == cur_map and phase() == PHASE.ON_MAP and not any(u.is_walking_to_leave() or state(u) == "Leaving" for u in alive()), [(u.get_nomad_number(), state(u)) for u in alive() if state(u) == "Leaving"])
    ok("cancel_packing_second_cancel_is_refused", j.cancel_travel() is False)

    # ---- 3. empty stockpile and empty bags: nothing to pack, the tribe still goes; cancel while walking, then go again
    stock_set({})
    for u in alive():
        n = u.get_carried_total()
        for t in TYPES:
            k = u.get_carried_amount(t)
            if k: u.add_carried(t, -k)
    ok("empty_stock_and_bags_set_up", all(u.get_carried_total() == 0 for u in alive()), [u.get_carried_total() for u in alive()])
    to2 = (cur()[0] - 1, cur()[1])
    acc, why = start_trip(to2)
    ok("empty_trip_accepted", acc, why)
    got_walking = await D.until(lambda: phase() == PHASE.WALKING, 120)
    ok("empty_stockpile_reaches_walking", got_walking, pname(phase()))
    ok("empty_stockpile_log_says_nothing_to_pack", any("Nothing to pack" in l for u in alive() for l in [str(x) for x in u.get_activity_log().get_lines()]))
    if got_walking:
        ok("cancel_walking_call_true", j.cancel_travel() is True)
        await D.sleep(0.6)
        ok("cancel_walking_back_to_onmap", phase() == PHASE.ON_MAP, pname(phase()))
        await D.sleep(20)
        ok("cancel_walking_stays_here", cur() == (to[0], to[1]) and phase() == PHASE.ON_MAP, (cur(), pname(phase())))
        free = [u for u in alive() if state(u) == "Leaving"]
        ok("cancel_walking_nobody_still_leaving", not free, [(u.get_nomad_number(), state(u)) for u in free])
    seen, arrived = await trip(to2, "after_cancel_go_again")
    ok("after_cancel_the_tribe_goes_again", arrived, (cur(), seen))
    ok("everyone_alive_after_the_cancel_trips", len(alive()) == 6)

    # ---- 4. a nomad collapses while packing: no change until it is up; the others wait at the edge
    stock_set({RT.WATER: 6, RT.PLANTS: 6, RT.WOOD: 6, RT.ROCK: 0})
    here = cur()
    to3 = (here[0] + 1, here[1])
    acc, why = start_trip(to3)
    ok("collapse_trip_accepted", acc, why)
    down = alive()[2]
    await D.sleep(0.5)
    down.do_cheat(CH.COLLAPSE)
    await D.sleep(1.0)
    ok("collapse_nomad_is_down", down.is_collapsed(), state(down))
    changed_while_down = False
    rescued_at = None
    t0 = D.time.time()
    seen = []
    while D.time.time() - t0 < 240:
        watch_phases(seen)
        if down.is_collapsed():
            if phase() == PHASE.CHANGING_MAP or cur() == to3: changed_while_down = True
        elif rescued_at is None: rescued_at = D.time.time() - t0
        if cur() == to3 and phase() == PHASE.ON_MAP: break
        await D.sleep(0.1)
    N["collapse_rescued_after_real_s"] = rescued_at
    N["collapse_phases"] = seen
    ok("collapse_the_tribe_did_not_leave_without_it", not changed_while_down, seen)
    ok("collapse_it_was_rescued", rescued_at is not None, rescued_at)
    ok("collapse_then_everyone_went_together", cur() == to3 and len(alive()) == 6 and all(bounds_ok(u) for u in alive()), (cur(), len(alive())))
    ok("collapse_the_rescued_nomad_is_among_the_arrived", down in alive() and not down.is_collapsed() and state(down) != "Collapsed", state(down))

    # ---- 5. a stuck nomad is put at the edge after the stuck limit (game seconds; 4x here)
    stock_set({})
    for u in alive():
        for t in TYPES:
            k = u.get_carried_amount(t)
            if k: u.add_carried(t, -k)
    data = ue.load_asset("/Game/Nomads/Data/DA_NomadsWorld")
    stuck_s = data.get_editor_property("stuck_seconds")
    N["stuck_seconds_setting"] = stuck_s
    victim = alive()[4]
    to4 = (cur()[0], cur()[1] + 1)   # sideways: the tribe stands at the gate it came in by, so a trip through the opposite or the same edge is short
    acc, why = start_trip(to4)
    g0 = D.GS.get_time_seconds(D.C["w"])   # game seconds (slow motion included) from the start of the trip: the stuck clock starts when the nomad walks
    ok("stuck_trip_accepted", acc, why)
    await D.sleep(0.3)
    cm = victim.character_movement
    old_speed = cm.get_editor_property("max_walk_speed")
    cm.set_editor_property("max_walk_speed", 0.0)
    await D.sleep(0.4)
    vp = victim.get_actor_location()
    await D.sleep(3.0)
    held = d2(victim.get_actor_location(), vp) < 30
    ok("stuck_set_up_the_nomad_cannot_walk", held, round(d2(victim.get_actor_location(), vp)))
    await D.until(lambda: any("brought there" in str(l) for l in victim.get_activity_log().get_lines()), stuck_s / 4.0 + 90)
    waited = D.GS.get_time_seconds(D.C["w"]) - g0
    N["stuck_game_seconds_waited"] = round(waited)
    ok("stuck_nomad_is_put_at_the_edge_with_a_log_line", any("Found no way to the edge" in str(l) for l in victim.get_activity_log().get_lines()), [str(l) for l in victim.get_activity_log().get_lines()][-4:])
    ok("stuck_not_before_the_limit", waited >= stuck_s * 0.85, [round(waited), stuck_s])
    cm.set_editor_property("max_walk_speed", old_speed)
    arrived = await D.until(lambda: cur() == to4 and phase() == PHASE.ON_MAP, 200)
    ok("stuck_then_the_tribe_goes", arrived and len(alive()) == 6, (cur(), len(alive())))

    # ---- 6. one nomad dies while packing: the rest go; the body stays on its map; the statistics keep it
    stock_set({RT.WATER: 6, RT.PLANTS: 6, RT.WOOD: 6})
    from_map = cur()
    to5 = (from_map[0] - 1, from_map[1])
    victim = alive()[1]
    nm = str(victim.get_nomad_name())
    acc, why = start_trip(to5)
    await D.sleep(1.0)
    victim.do_cheat(CH.KILL)
    await D.sleep(0.5)
    ok("death_trip_accepted", acc, why)
    end = D.time.time() + 240
    while D.time.time() < end and not (cur() == to5 and phase() == PHASE.ON_MAP): await D.sleep(0.2)
    await D.sleep(0.5)
    ok("death_the_other_five_still_went", cur() == to5 and len(alive()) == 5, (cur(), len(alive())))
    stats = j.get_stats()
    dead = [n for n in stats.get_editor_property("nomads") if n.get_editor_property("dead")]
    ok("death_is_in_the_statistics_with_a_cause", len(dead) == 1 and str(dead[0].get_editor_property("name")) == nm and str(dead[0].get_editor_property("cause")), [(str(x.get_editor_property("name")), str(x.get_editor_property("cause"))) for x in dead])
    ok("death_body_is_not_on_the_new_map", not j.is_on_this_map(victim))
    seen, arrived = [], False
    j.cheat_go_to_map(ue.IntPoint(*from_map))
    await D.until(lambda: phase() == PHASE.ON_MAP and cur() == from_map, 40)
    await D.sleep(1.5)
    ok("death_body_is_back_when_the_tribe_returns", j.is_on_this_map(victim) and victim.is_dead())
    N["errors_in_log_hint"] = "see the .log for 'Error:' lines"


async def part_b():
    j = await ready()
    slomo(4)
    setup_calm()
    stock_set({})
    to = (cur()[0] + 1, cur()[1])
    here = cur()
    acc, why = start_trip(to)
    ok("last_trip_accepted", acc, why)
    walking = await D.until(lambda: phase() == PHASE.WALKING, 120)
    ok("last_reached_walking", walking, pname(phase()))
    for u in alive()[:-1]:
        u.do_cheat(CH.KILL)
    await D.sleep(1.0)
    ok("last_one_left_alive_and_trip_goes_on", len(alive()) == 1 and phase() in (PHASE.WALKING, PHASE.PACKING, PHASE.CHANGING_MAP, PHASE.ON_MAP), (len(alive()), pname(phase())))
    lone = alive()[0]
    await D.sleep(0.3)
    if phase() == PHASE.WALKING:
        lone.do_cheat(CH.KILL)
        await D.sleep(2.5)
        ok("last_nomad_died_on_the_way_phase_is_over", phase() == PHASE.OVER, pname(phase()))
        ok("last_nomad_died_no_map_change", cur() == here, cur())
        ok("last_nobody_alive", len(alive()) == 0)
        stats = j.get_stats()
        ok("last_statistics_hold_six_dead", sum(1 for n in stats.get_editor_property("nomads") if n.get_editor_property("dead")) == 6)
        r = j.request_travel(ue.IntPoint(*to))
        ok("last_no_travel_after_the_end", not (r[0] if isinstance(r, tuple) else r))
        await D.sleep(10)
        ok("last_still_over_after_10_s", phase() == PHASE.OVER and cur() == here, (pname(phase()), cur()))
    else:
        N["last_phase_when_checked"] = pname(phase())
        ok("last_nomad_was_not_walking_when_the_others_died_setup", False, pname(phase()))


async def body():
    if CASE == "b": await part_b()
    else: await part_a()


D.start(body, os.environ["NOMADS_RESULT"])
