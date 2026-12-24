# MS3 build 1, lane A: cheats (T6), exhausted ends early (T1), bored obeys (T2), own pace (T5), new defaults (T4). No ST_Nomad change needed.
# Result: Notes/ms3-behaviour-tests/b1_result.json
import sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *

RESULT = "F:/UnrealProjects/Nomads/Notes/ms3-behaviour-tests/b1_result.json"
CH = ue.NomadsCheat


def sv(u): return u.get_survival()
def frac(u): return u.get_stamina() / u.get_max_stamina()


async def body():
    await fresh()
    U = C["U"]
    u, other = U[0], U[1]

    # T4 defaults
    want = dict(stamina_drain_per_second=0.4, stamina_regen_per_second=1.25, gather_seconds_per_unit=180.0, carry_capacity=3)
    got = {k: round(u.get_editor_property(k), 3) for k in want}
    H.ok("t4_unit_defaults", got == want, got)

    # T5: variation 0 = all equal; 0.2 = they differ and stay in range
    rates = lambda n: [round(n.get_rate(r), 3) for r in (ue.NomadsRate.WALK, ue.NomadsRate.GATHER, ue.NomadsRate.HUNGER)]
    for n in U: n.set_pace_variation(0.0)
    H.ok("t5_zero_all_equal", all(rates(n) == [1.0, 1.0, 1.0] and frac(n) == 1.0 for n in U), rates(u))
    for n in U: n.set_pace_variation(0.2)
    all_rates = [rates(n) for n in U]
    H.ok("t5_rates_differ_in_range", len(set(map(tuple, all_rates))) > 6 and all(0.79 <= x <= 1.21 for r in all_rates for x in r), all_rates[:3])
    H.ok("t5_start_values", all(0.59 <= frac(n) <= 1.0 for n in U) and all(need(n, RT.WATER) <= 40.1 for n in U))
    for n in U: n.set_pace_variation(0.0)
    await reset()

    # T1: exhausted ends above 5 %, tired above 25 %
    u.set_held_still(False)
    u.get_status().set_frozen(False)
    H.ok("t6_exhausted", u.do_cheat(CH.EXHAUSTED) and u.is_exhausted(), frac(u))
    seen = await until(lambda: not u.is_exhausted(), 40)
    H.ok("t1_exhausted_ends_early", seen and 0.04 < frac(u) < 0.15 and u.is_tired(), (seen, frac(u), state(u)))
    H.ok("t1_still_resting", state(u) == "Resting", state(u))
    await reset()

    # T2: bored, then an order with every boredom chance at 1
    u.set_held_still(False)
    H.ok("t6_bored", u.do_cheat(CH.BORED), str(u.get_task_text()))
    u.set_editor_property("other_bored_chance", 1.0)
    start = pos(u)
    goal = near(start, 800, 0)
    u.move_to_location(goal)
    await H.sleep(0.5)
    H.ok("t2_stays_bored_label", "bored" in str(u.get_task_text()), str(u.get_task_text()))
    arrived = await until(lambda: d2(pos(u), goal) < 100, 15)
    H.ok("t2_order_carried_out", arrived, (d2(pos(u), goal), lines(u, 3)))
    u.set_editor_property("other_bored_chance", 0.0)
    await reset()

    # T6: every button
    u.set_held_still(False)
    H.ok("t6_tired", u.do_cheat(CH.TIRED) and u.is_tired(), frac(u))
    await reset(); u.set_held_still(False); u.get_status().set_frozen(False)
    H.ok("t6_drink", u.do_cheat(CH.DRINK), need(u, RT.WATER))
    drank = await until(lambda: need(u, RT.WATER) < 40, 15)
    H.ok("t6_drink_done", drank, (need(u, RT.WATER), lines(u, 3)))
    await reset(); u.set_held_still(False); u.get_status().set_frozen(False)
    H.ok("t6_eat", u.do_cheat(CH.EAT), need(u, RT.PLANTS))
    ate = await until(lambda: need(u, RT.PLANTS) < 40, 15)
    H.ok("t6_eat_done", ate, (need(u, RT.PLANTS), lines(u, 3)))
    await reset(); u.set_held_still(False)
    H.ok("t6_help_without_collapsed_false", not u.do_cheat(CH.HELP))
    H.ok("t6_call_without_collapsed", u.do_cheat(CH.CALL))
    H.ok("t6_get_up_when_up_false", not u.do_cheat(CH.GET_UP), state(u))
    H.ok("t6_take_empty_stockpile_false", not u.do_cheat(CH.TAKE))
    H.ok("t6_drop_off", u.do_cheat(CH.DROP_OFF), lines(u, 2))
    await until(lambda: u.get_carried_total() == 0, 40)
    H.ok("t6_drop_off_done", u.get_carried_total() == 0, lines(u, 3))
    await reset(); u.set_held_still(False)
    a = pos(u)
    H.ok("t6_walk_loaded", u.do_cheat(CH.WALK_LOADED) and u.get_carried_total() == u.get_carry_capacity(), lines(u, 2))
    await H.sleep(2.0)
    H.ok("t6_walk_loaded_moves", d2(a, pos(u)) > 50, d2(a, pos(u)))
    await reset(); u.set_held_still(False)
    H.ok("t6_walk_tired", u.do_cheat(CH.WALK_TIRED) and u.is_tired() and order(u) == "MOVE", (frac(u), order(u)))
    await reset(); u.set_held_still(False)
    H.ok("t6_rest", u.do_cheat(CH.REST), frac(u))
    rests = await until(lambda: state(u) == "Resting", 10)
    H.ok("t6_rest_rests", rests, state(u))
    H.ok("t6_get_up_from_rest", u.do_cheat(CH.GET_UP), frac(u))
    await reset()
    put(other, near(pos(u), 200, 0)); await H.sleep(0.3)
    H.ok("t6_give", u.do_cheat(CH.GIVE), lines(u, 2))
    await reset(); u.set_held_still(False)
    H.ok("t6_collapse", u.do_cheat(CH.COLLAPSE) and u.is_collapsed(), lines(u, 2))
    H.ok("t6_others_false_when_down", not u.do_cheat(CH.REST))
    H.ok("t6_get_up", u.do_cheat(CH.GET_UP) and not u.is_collapsed(), state(u))
    H.ok("t6_kill", u.do_cheat(CH.KILL) and u.is_dead(), lines(u, 3))
    H.ok("t6_dead_false", not u.do_cheat(CH.GET_UP))
    await H.end_pie()

H.start(body, RESULT)
