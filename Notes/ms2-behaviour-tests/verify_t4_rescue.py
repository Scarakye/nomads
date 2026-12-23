# MS2 T4: "a nomad that sees a collapsed one (15 m by day, 4 m in the dark) or hears a call (40 m) drops everything and helps, for 10 s. If it
# can't, it waits next to it and calls others. When it's over, everyone goes back to what they did, the player's order included."
# HEADLESS, PIE only, nothing saved. The actors not in a case are held still far from it (held nomads never help).
import os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *
RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour/t4.json")
ok, N = H.ok, H.R["numbers"]


async def scene(target, helper, metres, supply=1):
    """Target near a rock, helper `metres` away and free, everyone else held where they started."""
    await reset()
    for u, home in C["home"].items():
        if u not in (target, helper): put(u, home)
    place(target, C["base"]); place(helper, C["spots"][metres])
    target.set_held_still(False); helper.set_held_still(False)
    if supply: helper.get_survival().add_supply(RT.WATER, supply)
    await H.sleep(0.6)


async def watch_rescue(target, helpers, timeout=80):
    """Until the target is up. Returns when each helper started handing over and the hand-over time."""
    start = {}; end = {"up": None}
    def tick():
        for h in helpers:
            if stage(h) == "HELPING" and h not in start: start[h] = now()
        return not target.is_collapsed()
    up = await until(tick, timeout, 0.05)
    first = min(start.values()) if start else None
    return dict(up=up, handover=round(now() - first, 1) if first else None, helped_by=len(start), dist=round(dist(target, helpers[0])), log=lines(helpers[0], 6))


async def body():
    await fresh()
    U = C["U"]; T, A, B, D = U[0], U[1], U[2], U[3]
    found = find_place()
    if not found: raise RuntimeError("no place on this map fits the test")
    C.update(found); rock = C["rock"]; C["home"] = {u: pos(u) for u in (A, B, D)}
    N["place"] = {k: str(v)[:400] for k, v in found.items()}

    # 1. Ordered gatherer
    await scene(T, A, 9)
    A.gather_resource(rock); await until(lambda: A.get_working_resource() == rock, 20)
    await collapse(T); r = await watch_rescue(T, [A]); N["gatherer"] = r
    ok("ordered_gatherer_goes_and_target_gets_up", r["up"] and r["helped_by"] == 1, r)
    ok("hand_over_takes_10_s", r["handover"] is not None and 9.5 <= r["handover"] <= 11.5, r["handover"])
    back = await until(lambda: A.get_working_resource() == rock, 25)
    ok("gatherer_goes_back_to_its_ordered_job", back and order(A) == "GATHER", [back, order(A), lines(A, 4)])

    # 2. Move order: paused, then finished
    await scene(T, A, 9)
    goal = C["spots"][25]
    A.move_to_location(goal); await H.sleep(0.5)
    await collapse(T); r = await watch_rescue(T, [A])
    ok("nomad_with_a_move_order_goes", r["up"], r)
    ok("move_order_is_finished_afterwards", await until(lambda: d2(pos(A), goal) < 200, 40), [round(d2(pos(A), goal)), lines(A, 5)])

    # 3. Tired, on its own
    await scene(T, A, 9)
    A.add_stamina(-A.get_stamina() + 0.2 * A.get_max_stamina(), True); rests = await until(lambda: state(A) == "Resting", 5)
    ok("tired_one_was_resting", rests, state(A))
    await collapse(T); r = await watch_rescue(T, [A]); ok("tired_resting_nomad_goes", r["up"], r)

    # 4. 20 m away: does not see it, nobody calls
    await scene(T, A, 20)
    await collapse(T); await H.sleep(5)
    seen = dist(A, T) <= 1500
    ok("at_20_m_it_does_not_notice", seen or state(A) != "Rescuing", [state(A), round(dist(A, T))])

    # 5. Nothing to give: waits close by and calls; one that hears it (30 m, out of sight) comes with water; one 55 m from the caller does not
    await scene(T, A, 9, supply=0)
    place(B, C["other"]); B.set_held_still(False); B.get_survival().add_supply(RT.WATER, 1)
    B.move_to_location(C["other"])
    await collapse(T)
    calls = await until(lambda: A.is_calling_for_help(), 25)
    gap = dist(A, T) - 60
    ok("without_anything_it_waits_close_by_and_calls", calls and gap <= 410, [calls, round(gap), lines(A, 4)])
    p0 = pos(A); heard = await until(lambda: state(B) == "Rescuing", 5)
    ok("a_nomad_that_hears_the_call_comes", heard, [state(B), round(dist(A, B)), lines(B, 4)])
    quiet = await until(lambda: stage(A) == "WAITING", 4)
    ok("it_stops_calling_when_help_is_on_the_way", quiet, stage(A))
    ok("it_stays_put_while_waiting", d2(p0, pos(A)) < 60, round(d2(p0, pos(A))))
    r = await watch_rescue(T, [B]); ok("the_one_that_heard_it_rescues", r["up"] and r["helped_by"] == 1, r)
    ok("the_waiting_one_is_free_again", await until(lambda: state(A) != "Rescuing", 3), state(A))

    # 6. Call range
    await scene(T, A, 9, supply=0)
    if C["far"]:
        place(D, C["far"]); D.set_held_still(False); D.get_survival().add_supply(RT.WATER, 1); D.move_to_location(C["far"])
        await collapse(T); calls = await until(lambda: A.is_calling_for_help(), 25); await H.sleep(4)
        ok("too_far_to_hear", calls and dist(D, A) > 4000 and state(D) != "Rescuing", [calls, round(dist(D, A)), state(D)])
    else: N["too_far_to_hear"] = "skipped: no floor 47 m away"
    D.set_held_still(True)

    # 7. A new order while handing over waits; while only waiting it is obeyed at once
    await scene(T, A, 6)
    await collapse(T); await until(lambda: stage(A) == "HELPING", 20)
    goal = C["spots"][20]; A.move_to_location(goal); await H.sleep(1.0)
    ok("order_during_the_hand_over_waits", stage(A) == "HELPING", [stage(A), lines(A, 3)])
    up = await until(lambda: not T.is_collapsed(), 15)
    ok("then_the_order_is_done", up and await until(lambda: d2(pos(A), goal) < 200, 30), [up, round(d2(pos(A), goal)), lines(A, 4)])
    await scene(T, A, 6, supply=0)
    await collapse(T); await until(lambda: A.is_calling_for_help(), 20)
    A.move_to_location(goal); await H.sleep(1.5)
    ok("order_while_only_waiting_is_obeyed", state(A) == "Moving" and order(A) == "MOVE", [state(A), order(A), lines(A, 3)])
    ok("and_it_gets_there", await until(lambda: d2(pos(A), goal) < 200, 30), round(d2(pos(A), goal)))

    # 8. Player order with nothing to bring: goes and waits (MS1 refused it)
    await scene(T, A, 25, supply=0)
    await collapse(T); A.rescue_nomad(T)
    ok("ordered_without_anything_goes_and_calls", await until(lambda: A.is_calling_for_help(), 40), [stage(A), order(A), lines(A, 4)])

    # 9. Dark: sees 4 m only. Skipped when a fire lights the place.
    await scene(T, A, 9)
    T.set_held_still(True)   # else it walks off to the campfire before it collapses, and 3 m from its old spot is not 3 m from it
    C["sky"].set_hour(0.0); await H.sleep(1.0)
    if not C["sky"].is_lit(pos(A)):
        A.move_to_location(near(pos(A), 30, 0)); await H.sleep(1.5); await collapse(T); await H.sleep(2)
        ok("in_the_dark_it_does_not_see_9_m", dist(A, T) <= 400 or state(A) != "Rescuing", [round(dist(A, T)), state(A)])
        place(A, C["spots"][3]); A.move_to_location(C["spots"][3])
        near_by = round(dist(A, T))
        ok("in_the_dark_it_sees_3_m", near_by <= 400 and await until(lambda: state(A) == "Rescuing", 4), [near_by, state(A)])
    else: N["dark_case"] = "skipped: a fire lights this place"
    await H.end_pie()

H.start(body, RESULT)
