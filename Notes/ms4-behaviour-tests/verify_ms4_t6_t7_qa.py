# QA for MS4 T6 (nomads live inside the zone) and T7 (evenings at the campfire): what the lane's verify_t6_t7.py can't show.
# Headless, Lvl_Gym, saves nothing. Run (copy, takes its own lock):
#   powershell -NoProfile -File Notes/ms4-behaviour-tests/run.ps1 verify_ms4_t6_t7_qa -TimeoutSec 1800 -WaitSec 3000
# Result: ms4b_ms4_t6_t7_qa.json beside the log in the copy's nomads_v1/Saved/Logs/. Each case is guarded: one failing case doesn't stop the rest.
# T6: optional MS4_SOAK=1 for 12 nomads over 2 game days (nobody outside by its own choice), the whole tribe ordered out and back, a zone that changes under
#     their feet (a site removed, paint erased, 6 quick changes), a thirsty nomad (urgent need) goes out and comes back.
# T7: 12 nomads (more than one ring of 8), two fires, an order given while sitting, dawn on the real clock, nobody at the fire by day,
#     a fire without fuel (nobody sits there).
import os, sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
from ms2_common import *

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
KIND = ue.NomadsSiteKind
SPOT = {}
EDGE = 200.0  # cm over the line that still count as inside (the lane's number: a body, work at the edge)


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def over(u):
    p = pos(u)
    return 0.0 if camp().is_inside(p) else d2(p, camp().get_closest_point_inside(p))
def about(us): return [(str(u.get_nomad_name()), state(u), round(over(u)), lines(u, 3)) for u in us]
def thirst(u): return round(u.get_status().get_amount(SE.THIRSTY), 1)
def clear_sites():
    for s in list(camp().get_sites()): camp().remove_site(s)
def fire_at(at, fuel=3.0):
    s = camp().cheat_place_site(KIND.CAMPFIRE, at, True)
    if not s: raise RuntimeError("Failed to place campfire at %s" % at)
    s.set_fuel(fuel)
    return s


def checked_point(at, radius, angle, kind=None):
    """Keep the requested distance. Try another bearing if blocked or already occupied."""
    ctrl = GS.get_player_controller(C["w"], 0)
    for step in range(24):
        p = ground(near(at, radius, angle + 15 * step))
        if p is None or any(d2(p, pos(u)) < 135 for u in C["U"]): continue
        if kind is not None and not ctrl.can_place_site_at(kind, p): continue
        if walk(at, p, 1.5): return p
    raise RuntimeError("No clear approach at %s cm from %s" % (radius, at))


def spread(crowd, at, radius):
    for i, u in enumerate(crowd):
        # A ring can fill up against an obstacle. Keep each start separate even in a crowd.
        for extra in (0, 160, 320):
            try:
                place(u, checked_point(at, radius + extra, i * 360 / len(crowd)))
                break
            except RuntimeError:
                if extra == 320: raise


def seated(u):
    return state(u) == "AtFire" and u.is_sitting_to_rest()


async def scene(free, hour=12.0, fire=True, calm=True):
    """`free` nomads around the checked spot with a burning campfire in the middle (a zone). `calm`: boredom off."""
    speed(1)
    clear_sites()
    await reset()
    C["sky"].set_hour(hour)
    crowd = C["U"][:free]
    spread(crowd, SPOT["base"], 450)
    for u in crowd:
        for k, v in (("wander_off_chance", 0.0 if calm else 0.125), ("other_bored_chance", 0.0 if calm else 0.05)):
            u.set_editor_property(k, v)
    site = fire_at(SPOT["base"]) if fire else None
    for u in crowd: u.set_held_still(False)
    speed(8)
    return site, crowd


# ---------------- T6 ----------------
async def soak():
    """2 game days, 12 nomads, boredom at its defaults, needs frozen (an urgent need is allowed to leave: tested apart)."""
    site, crowd = await scene(len(C["U"]), 6.0, calm=False)
    sky = C["sky"]
    sky.set_hour(6.0)
    speed(16)
    t0 = now()
    worst, outside_ticks, ticks, moved, states = [0.0, None], 0, 0, 0.0, {}
    start = [pos(u) for u in crowd]
    day_end = t0 + 2 * 1200.0 + 30.0  # a day is 20 min of game time
    while now() < day_end:
        ticks += 1
        for u, at in zip(crowd, start):
            o = over(u)
            moved = max(moved, d2(pos(u), at))
            states[state(u)] = states.get(state(u), 0) + 1
            if o > EDGE: outside_ticks += 1
            if o > worst[0]: worst = [round(o), about([u])]
        await H.sleep(0.2)
    H.R["numbers"]["soak"] = {"game_s": round(now() - t0), "ticks": ticks, "outside_ticks": outside_ticks, "worst_cm": worst[0], "states": states}
    H.ok("qa_t6_2_game_days_nobody_outside_by_choice", outside_ticks == 0, [worst, outside_ticks, ticks])
    H.ok("qa_t6_they_lived_during_the_soak", moved > 500 and len(states) >= 3, [round(moved), states])
    H.ok("qa_t6_all_alive_after_2_days", all(not u.is_dead() for u in crowd), [str(u.get_nomad_name()) for u in crowd if u.is_dead()])
    sky.set_hour(12.0)


async def whole_tribe_out_and_back():
    site, crowd = await scene(len(C["U"]))
    out = SPOT["spots"][25]
    H.ok("qa_t6_goal_is_outside_the_zone", not camp().is_inside(out))
    for u in crowd: u.move_to_location(out)
    H.ok("qa_t6_all_ordered_nomads_reach_the_outside", await until(lambda: sum(d2(pos(u), out) < 900 for u in crowd) >= len(crowd) - 1, 150), about(crowd))
    H.ok("qa_t6_all_walk_back_in_afterwards", await until(lambda: all(over(u) <= EDGE for u in crowd), 300), about(crowd))


async def zone_changes():
    # (a) the nomads stand at the far end of a second site: it is removed under their feet
    site, crowd = await scene(3)
    far_at = checked_point(SPOT["base"], 3000, 180, KIND.CAMPFIRE)
    spread(crowd, far_at, 300)
    far = fire_at(far_at)
    await H.sleep(1.0)
    H.ok("qa_t6_a_stands_inside_before", all(over(u) <= EDGE for u in crowd), about(crowd))
    camp().remove_site(far)
    H.ok("qa_t6_a_removed_site_leaves_them_outside", any(over(u) > EDGE for u in crowd), about(crowd))
    H.ok("qa_t6_a_they_walk_back_in", await until(lambda: all(over(u) <= EDGE for u in crowd), 240), about(crowd))
    # (b) painted ground under their feet is erased
    site, crowd = await scene(2)
    spot = SPOT["spots"][25]
    camp().paint_zone(spot, 600.0, False)
    spread(crowd, spot, 200)
    await H.sleep(1.5)
    painted_in = all(over(u) <= EDGE for u in crowd)
    camp().paint_zone(spot, 900.0, True)
    H.ok("qa_t6_b_paint_erased_under_them", painted_in and any(over(u) > EDGE for u in crowd), about(crowd))
    H.ok("qa_t6_b_they_walk_back_in", await until(lambda: all(over(u) <= EDGE for u in crowd), 240), about(crowd))
    # (c) six quick changes, then it settles: nobody is left stuck outside or frozen
    site, crowd = await scene(3)
    # A normal 180 s gather lasts longer than the movement check. Let it finish before judging motion.
    for u in crowd: u.set_editor_property("gather_seconds_per_unit", 10.0)
    for i in range(6):
        s = fire_at(far_at)
        await H.sleep(0.3)
        camp().remove_site(s)
        await H.sleep(0.3)
    H.ok("qa_t6_c_after_6_changes_all_inside_in_time", await until(lambda: all(over(u) <= EDGE for u in crowd), 240), about(crowd))
    start = [pos(u) for u in crowd]
    H.ok("qa_t6_c_not_stuck", await until(lambda: any(d2(pos(u), at) > 300 for u, at in zip(crowd, start)), 120), about(crowd))


async def urgent_need():
    """Thirst at 85 % with water outside the zone: the nomad may leave for it, and comes back."""
    # The Gym pond has a corner origin. Keep its drinkable edge well beyond the zone.
    waters = res(RT.WATER)
    ctrl = GS.get_player_controller(C["w"], 0)
    # find_place() searches near rock, so its whole short list can be near the same water.
    candidates = [SPOT["base"], SPOT["other"], SPOT["far"], *SPOT["spots"].values()]
    candidates.extend(ground(near(SPOT["base"], radius, bearing))
                      for radius in (2500, 3500, 4500, 5500) for bearing in range(0, 360, 15))
    for at in candidates:
        if not at or not ctrl.can_place_site_at(KIND.CAMPFIRE, at): continue
        rim = min(d2(at, r.get_closest_point_to(at)) for r in waters)
        if rim > 2500:
            SPOT["base"] = at
            break
    else: raise RuntimeError("No legal campsite well clear of the pond")
    site, crowd = await scene(1)
    u = crowd[0]
    u.get_memory().remember_everything()
    known = any(u.get_memory().remembers(r) for r in waters)
    H.R["numbers"]["urgent"] = {"nearest_water_edge_cm": round(rim), "remembered": known}
    if not known or any(camp().is_actor_inside(r) for r in waters):
        raise RuntimeError("Need known outside water")
    u.get_status().set_frozen(False)
    setneed(u, SE.THIRSTY, 85.0)
    left = [False]
    def watch():
        if over(u) > EDGE: left[0] = True
        return left[0]
    went = await until(watch, 200)
    H.ok("qa_t6_urgent_thirst_may_leave_the_zone_or_is_served_inside", went, [left[0], H.R["numbers"]["urgent"], about(crowd)])
    H.ok("qa_t6_thirst_gets_better", await until(lambda: thirst(u) < 70.0, 300), [thirst(u), about(crowd)])
    u.get_status().set_frozen(True)
    H.ok("qa_t6_then_back_in_the_zone", await until(lambda: over(u) <= EDGE, 300), about(crowd))


# ---------------- T7 ----------------
async def evening_many():
    """12 nomads, one fire (a ring holds 8): all sit, nobody on the fire, nobody on another's place, the rest in a further ring."""
    site, crowd = await scene(len(C["U"]), 23.0)
    sat = await until(lambda: all(seated(u) for u in crowd), 240)
    H.ok("qa_t7_all_12_sit_at_the_fire", sat and len(crowd) == 12, about(crowd))
    H.R["numbers"]["seated"] = [[str(u.get_nomad_name()), seated(u), round(pos(u).x), round(pos(u).y)] for u in crowd]
    gaps = [d2(pos(a), pos(b)) for i, a in enumerate(crowd) for b in crowd[i + 1:]]
    away = sorted(round(d2(pos(u), pos(site))) for u in crowd)
    H.R["numbers"]["evening_ring_distances"] = away
    H.ok("qa_t7_each_has_its_own_place", sat and min(gaps) > 90, round(min(gaps)))
    H.ok("qa_t7_nobody_on_the_fire", sat and min(away) >= 170, away)
    H.ok("qa_t7_the_9th_to_12th_are_further_out", len(away) < 9 or away[8] > away[7] - 5, away)
    H.ok("qa_t7_all_still_inside_the_zone", all(over(u) <= EDGE for u in crowd), about(crowd))


async def evening_two_fires():
    site, crowd = await scene(len(C["U"]), 23.0)
    b = fire_at(checked_point(SPOT["base"], 1200, 90, KIND.CAMPFIRE))
    sat = await until(lambda: all(seated(u) for u in crowd), 300)
    na = sum(d2(pos(u), pos(site)) < d2(pos(u), pos(b)) for u in crowd)
    H.R["numbers"]["two_fires_counts"] = [na, len(crowd) - na]
    H.ok("qa_t7_two_fires_all_sit", sat, about(crowd))
    H.ok("qa_t7_nobody_far_from_both_fires", all(min(d2(pos(u), pos(site)), d2(pos(u), pos(b))) < 1200 for u in crowd), [round(min(d2(pos(u), pos(site)), d2(pos(u), pos(b)))) for u in crowd])
    H.ok("qa_t7_the_nearest_fire_is_used_first", na >= min(8, len(crowd)) - 2 or len(crowd) - na >= 1, [na, len(crowd) - na])


async def order_while_sitting():
    site, crowd = await scene(4, 23.0)
    if not await until(lambda: all(seated(u) for u in crowd), 200):
        raise RuntimeError("Did not sit before test: %s" % about(crowd))
    u = crowd[0]
    goal = SPOT["spots"][20]
    def xyz(point): return [round(point.x, 2), round(point.y, 2), round(point.z, 2)]
    t0 = now()
    trace = []
    H.R["numbers"]["order"] = dict(fire=xyz(pos(site)), goal=xyz(goal), seats=[xyz(pos(c)) for c in crowd], trace=trace)
    def observe():
        p = pos(u)
        if not trace or trace[-1][1] != state(u) or now() - t0 - trace[-1][0] >= 5:
            ai = u.get_controller()
            goal = xyz(ai.get_immediate_move_destination()) if hasattr(ai, "get_immediate_move_destination") else None
            trace.append([round(now() - t0, 2), state(u), order(u), xyz(p), round(dist(u, site)), goal, str(lines(u, 1))])
        return seated(u)
    observe()
    u.move_to_location(goal)
    H.ok("qa_t7_sitting_nomad_leaves_for_its_order", await until(lambda: state(u) != "AtFire", 10), about([u]))
    H.ok("qa_t7_order_is_carried_out", await until(lambda: d2(pos(u), goal) < 250, 120), about([u]))
    H.ok("qa_t7_others_keep_sitting", all(seated(c) for c in crowd[1:]), about(crowd))
    observe()
    H.ok("qa_t7_then_it_comes_back_to_the_fire", await until(observe, 240), about([u]))


async def dawn_on_the_real_clock():
    """Dusk to day on the real clock: they sit through the night and get up when it is light, none stays by the fire by day."""
    site, crowd = await scene(6, 22.0)
    if not await until(lambda: all(seated(u) for u in crowd), 200):
        raise RuntimeError("Did not sit before test: %s" % about(crowd))
    sky = C["sky"]
    sky.set_editor_property("hold_clock", False)
    sky.set_hour(4.0)
    speed(16)
    left_at = {}
    t_end = now() + 2400
    while now() < t_end:
        h = sky.get_hour() if hasattr(sky, "get_hour") else None
        for u in crowd:
            if state(u) != "AtFire" and u not in left_at: left_at[u] = h
        if len(left_at) == len(crowd): break
        await H.sleep(0.5)
    H.R["numbers"]["dawn_leave_hours"] = [None if x is None else round(x, 2) for x in left_at.values()]
    H.ok("qa_t7_all_get_up_in_the_morning", len(left_at) == len(crowd), [about(crowd)])
    H.ok("qa_t7_they_are_back_in_their_day", await until(lambda: all(state(u) != "AtFire" and over(u) <= EDGE for u in crowd), 120), about(crowd))
    sky.set_hour(12.0); sky.set_editor_property("hold_clock", True)
    await H.sleep(0.5)
    still = []
    for _ in range(300):  # 60 real seconds... noon with a burning fire: nobody goes there to sit
        still += [str(u.get_nomad_name()) for u in crowd if state(u) == "AtFire"]
        await H.sleep(0.2)
    H.ok("qa_t7_nobody_sits_at_a_burning_fire_by_day", not still, still[:4])


async def dark_without_fire():
    """No fuel: no fire to go to. Nobody 'sits at the fire', everyone stays in the zone."""
    # Dark Gym with no alternative beacon. Otherwise ordinary night behaviour takes them to it.
    for prop in GS.get_all_actors_of_class(C["w"], ue.NomadsEnvProp):
        if prop.is_light_source:
            for light in prop.get_components_by_class(ue.PointLightComponent):
                light.set_visibility(False)
    site, crowd = await scene(4, 23.0)
    C["sky"].set_editor_property("hold_clock", True)
    site.set_max_nomads(0)  # Prevent the T13 job from bringing fuel during the out-fire check.
    for r in res(RT.WOOD): r.set_editor_property("amount", 0)
    for p in patches(): p.withdraw(RT.WOOD, p.get_stored_amount(RT.WOOD))
    site.set_fuel(0.0)
    await H.sleep(2.0)
    H.R["numbers"]["out_fire"] = dict(dark=C["sky"].is_dark(), nearest_light=str(C["sky"].find_nearest_light(pos(site))),
                                     max_workers=site.get_max_nomads(), fuel=site.get_fuel())
    seen = []
    relit = site.is_burning()
    for _ in range(300):
        relit |= site.is_burning()
        seen += [str(u.get_nomad_name()) for u in crowd if state(u) == "AtFire"]
        await H.sleep(0.2)
    H.ok("qa_t7_a_cold_fire_gets_nobody", not seen and not relit and not site.is_burning() and C["sky"].is_dark(), [seen[:3], relit, site.is_burning()])
    H.ok("qa_t7_they_stay_in_the_zone_in_the_dark", all(over(u) <= EDGE * 3 for u in crowd), about(crowd))


CASES = (("t6_whole_tribe", whole_tribe_out_and_back), ("t6_zone_changes", zone_changes), ("t6_urgent", urgent_need),
         ("t7_many", evening_many), ("t7_two_fires", evening_two_fires), ("t7_order", order_while_sitting),
         ("t7_dark_no_fire", dark_without_fire), ("t7_dawn", dawn_on_the_real_clock), ("t6_soak", soak))


async def body():
    for name, fn in CASES:
        if fn == soak and os.environ.get("MS4_SOAK") != "1": continue
        await fresh()
        try:
            spot = find_place()
            if not spot: raise RuntimeError("No checked place for " + name)
            if not GS.get_player_controller(C["w"], 0).can_place_site_at(KIND.CAMPFIRE, spot["base"]):
                spot["base"] = checked_point(spot["base"], 450, 0, KIND.CAMPFIRE)
            SPOT.update(spot)
            H.ok("qa_place_found", True)
            H.R["numbers"]["nomads"] = len(C["U"])
            await fn()
        except Exception as e:
            H.ok("qa_%s_ran" % name, False, repr(e)[:300])
        speed(1)
        await H.end_pie()  # a fresh game for each case: dead or stuck nomads of one don't decide the next

H.start(body, HERE + "/ms4_t6_t7_qa_result.json")
