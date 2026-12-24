# MS3 T14 (crowded resource: the ordered job is never just lost) and T15 (sit with one that sits apart). Result: t14t15_result.json.
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
sys.path.insert(0, HERE + "/../ms2-behaviour-tests")
from ms2_common import *

CH = ue.NomadsCheat


async def body():
    await fresh()
    U = C["U"]

    # T14: all 6 ordered to the smallest plant. Each works, waits or watches; none "gives up the job" for lack of room.
    bush = min(res(RT.PLANTS), key=lambda r: r.get_footprint_radius())
    for i, u in enumerate(U):
        put(u, near(pos(bush), 500, i * 60))
    for u in U:
        u.set_held_still(False); u.gather_resource(bush)
    await H.sleep(30.0)
    text = [str(l) for u in U for l in lines(u, 12)]
    H.ok("t14_no_lost_job_for_room", not any("gave up the job" in l for l in text), [l for l in text if "gave up" in l or "No free place" in l])
    H.ok("t14_report", True, [(state(u), order(u)) for u in U])

    # T15: one rests 12 m away, another stands next to the second one. The one that wants to rest goes to the sitter.
    await reset()
    sitter, rester, stander = U[0], U[1], U[2]
    for u in U[3:]:
        put(u, near(pos(sitter), 4000, U.index(u) * 90))
    put(rester, near(pos(sitter), 1200, 0))
    put(stander, near(pos(rester), 200, 90))
    for u in (sitter, rester):
        u.set_held_still(False)
    sitter.set_editor_property("rest_near_chance", 0.0)
    sitter.set_editor_property("space_before_rest_chance", 0.0)
    sitter.do_cheat(CH.REST)
    H.ok("t15_sitter_sits", await until(lambda: state(sitter) == "Resting", 15), state(sitter))
    await H.sleep(3.0)
    rester.set_editor_property("rest_near_chance", 1.0)
    rester.do_cheat(CH.REST)
    went = await until(lambda: state(rester) == "Resting" and dist(rester, sitter) < 300, 30)
    H.ok("t15_joins_the_sitter", went, (dist(rester, sitter), lines(rester, 4)))
    await H.end_pie()

H.start(body, HERE + "/t14t15_result.json")
