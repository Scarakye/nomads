# MS3 T2 (bored obeys every kind of order) and T3 (rescue, 6 around one). Result: t2t3_result.json next to this file.
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
sys.path.insert(0, HERE + "/../ms2-behaviour-tests")
from ms2_common import *

CH = ue.NomadsCheat


async def bored_order(name, give, want):
    """A bored nomad with every boredom chance at 1 gets an order: it starts, is still on it 3 s later and stays bored."""
    await reset()
    u = C["U"][0]
    u.set_held_still(False)
    u.do_cheat(CH.BORED)
    u.set_editor_property("other_bored_chance", 1.0)
    give(u)
    await H.sleep(3.0)
    H.ok("t2_" + name, state(u) in want and "bored" in str(u.get_task_text()), (state(u), str(u.get_task_text()), lines(u, 3)))
    u.set_editor_property("other_bored_chance", 0.0)


async def rescue(name, stock, both=False):
    await reset()
    u, helpers = C["U"][0], C["U"][1:6]
    for i, h in enumerate(helpers):
        put(h, near(pos(u), 350, i * 72))
    if stock:
        for p in patches():
            p.deposit(RT.WATER, 5); p.deposit(RT.PLANTS, 5)
    for h in helpers:
        h.set_held_still(False); h.get_status().set_frozen(True)
    u.set_held_still(False)
    down = await collapse(u)
    if both:
        setneed(u, SE.HUNGRY, 100.0)
    H.ok(name + "_collapsed", down, state(u))
    most_calling, most_rescuing, job, started = 0, 0, False, now()
    while u.is_collapsed() and now() - started < 170:
        most_calling = max(most_calling, sum(stage(h) == "CALLING" for h in helpers))
        most_rescuing = max(most_rescuing, sum(state(h) == "Rescuing" for h in helpers))
        job = job or any(state(h) == "Rescuing" and h.has_gather_target() for h in helpers)
        await H.sleep(0.5)
    H.ok(name + "_saved", not u.is_collapsed() and not u.is_dead(), (round(now() - started), lines(u, 4)))
    H.ok(name + "_one_caller", most_calling <= 1, most_calling)
    H.ok(name + "_no_crowd", most_rescuing <= (3 if both else 2), most_rescuing)
    H.ok(name + "_fetching_is_no_gather_job", not job, [state(h) for h in helpers])  # their own-choice gathering is fine


async def body():
    await fresh()
    U = C["U"]
    u, other = U[0], U[1]
    patch = patches()[0]
    await bored_order("move", lambda n: n.move_to_location(near(pos(n), 1500, 0)), ("Moving",))
    await bored_order("gather", lambda n: n.gather_resource(res(RT.ROCK)[0]), ("Gathering",))
    await bored_order("consume", lambda n: (patch.deposit(RT.WATER, 3), setneed(n, SE.THIRSTY, 60.0), put(n, near(pos(patch), 1200, 0)), n.consume_at_patch(patch)), ("Consuming",))
    await bored_order("meet", lambda n: (put(other, near(pos(n), 3000, 0)), n.meet_nomad(other)), ("Meeting",))
    await bored_order("deliver", lambda n: (n.add_carried(RT.ROCK, 3), put(n, near(pos(patch), 1500, 0)), n.order_deliver_to_stockpile(patch)), ("Delivering",))

    await rescue("t3_no_stock", False)
    await rescue("t3_stock", True)
    await rescue("t3_both_needs", True, both=True)
    await H.end_pie()

H.start(body, HERE + "/t2t3_result.json")
