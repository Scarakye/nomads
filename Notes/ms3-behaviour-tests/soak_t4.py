# MS3 T4: soak over 2 game days, everyone on a gather order (variation 0, boredom off). Result: soak_t4_result.json.
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
sys.path.insert(0, HERE + "/../ms2-behaviour-tests")
from ms2_common import *

SPEED = 6.0
JOBS = (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK, RT.WATER, RT.PLANTS)


async def body():
    await fresh()
    U = C["U"]
    empty_stockpiles()
    for u in U:
        u.set_pace_variation(0.0)
        u.get_status().set_frozen(False)
        u.set_held_still(False)
    seen = [set() for _ in U]
    gathered = [dict() for _ in U]
    collapses = [0] * len(U)
    meals = [0] * len(U)
    was_down = [False] * len(U)
    before = [(0.0, 0.0)] * len(U)
    sky = C["sky"]
    first = sky.get_days_elapsed()
    GS.set_global_time_dilation(C["w"], SPEED)
    started = now()
    while sky.get_days_elapsed() - first < 2.0 and now() - started < 2 * 1500:
        for i, u in enumerate(U):
            if u.is_dead():
                continue
            if not u.has_gather_target() and state(u) in ("Idle", "Wandering"):
                left = sorted(res(JOBS[i % len(JOBS)]), key=lambda r: dist(u, r))
                if left:
                    u.gather_resource(left[0])
            for line in lines(u, 20):
                m = re.search(r"Gathered 1 (\w+)", str(line))
                if m and str(line) not in seen[i]:
                    seen[i].add(str(line)); gathered[i][m.group(1)] = gathered[i].get(m.group(1), 0) + 1
            after = (need(u, RT.WATER), need(u, RT.PLANTS))
            meals[i] += sum(b - a > 30 for a, b in zip(after, before[i]))
            before[i] = after
            collapses[i] += u.is_collapsed() and not was_down[i]
            was_down[i] = u.is_collapsed()
        await H.sleep(2.0)
    days = sky.get_days_elapsed() - first
    GS.set_global_time_dilation(C["w"], 1.0)
    stored = {str(t).split(".")[-1].split(":")[0]: sum(p.get_stored_amount(t) for p in patches()) for t in (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK)}
    left = {str(t).split(".")[-1].split(":")[0]: sum(r.get_amount() for r in res(t)) for t in (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK)}
    H.ok("soak_ran_2_days", days >= 1.99, round(days, 2))
    H.ok("soak_nobody_dead", not any(u.is_dead() for u in U), [u.is_dead() for u in U])
    H.ok("soak_no_collapse", sum(collapses) == 0, collapses)
    H.ok("soak_report", True, dict(gathered_per_nomad=gathered, units_used_per_nomad=meals, stored=stored, left_on_map=left))
    await H.end_pie()

H.start(body, HERE + "/soak_t4_result.json")
