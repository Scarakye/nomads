# MS2 T3: a hungry or thirsty nomad ordered to the stockpile: delivers -> nothing in stockpile or supply -> goes to the nearest plant or water
# -> goes back to its job. HEADLESS, PIE only, nothing saved. (With something at hand: Notes/behaviour-tests/verify_ms1_t3_t4.py, T3 cases.)
import os, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/ms2-behaviour-tests")
from ms2_common import *
RESULT = os.environ.get("QA_RESULT", "F:/UnrealProjects/Nomads/nomads_v1/Saved/QA/ms2-behaviour/t3.json")
ok, N = H.ok, H.R["numbers"]


async def case(name, eff, typ, amount):
    await reset()
    u = C["U"][0]; patch = patches()[0]
    rock = min(res(RT.ROCK), key=lambda r: dist(r, patch))
    u.set_held_still(False)
    put(u, near(pos(rock), 250, 0)); await H.sleep(0.4)
    u.gather_resource(rock); await until(lambda: u.get_working_resource() == rock, 25)
    u.add_carried(RT.ROCK, 3); setneed(u, eff, amount)
    left = sum(r.get_editor_property("amount") for r in res(typ))
    t0 = now(); u.order_deliver_to_stockpile(patch)
    dropped = await until(lambda: u.get_carried_amount(RT.ROCK) == 0, 60); t_drop = now() - t0
    low = [amount]
    def fed(): low[0] = min(low[0], need(u, typ)); return low[0] < 30
    ate = await until(fed, 120); t_fed = now() - t0
    used = left - sum(r.get_editor_property("amount") for r in res(typ))
    back = await until(lambda: u.get_working_resource() == rock, 120)
    r = dict(dropped=dropped, t_drop=round(t_drop, 1), ate=ate, t_fed=round(t_fed, 1), used=used, back=back, order=order(u), log=lines(u, 8))
    N[name] = r
    ok(name + "_delivers_first", dropped and t_drop < t_fed, r)
    ok(name + "_goes_to_the_nearest_" + typ.name.lower(), ate and used >= 1, r)
    ok(name + "_goes_back_to_its_ordered_job", back and order(u) == "GATHER", r)


async def body():
    await fresh()
    GS.set_global_time_dilation(C["w"], 3.0)
    await case("thirsty", SE.THIRSTY, RT.WATER, 77.0)  # T4 (MS3): meals start at 75 %, urgent at 80 %: 77 is in between
    await case("hungry", SE.HUNGRY, RT.PLANTS, 77.0)
    await H.end_pie()

H.start(body, RESULT)
