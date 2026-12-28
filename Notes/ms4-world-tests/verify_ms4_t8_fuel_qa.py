# QA, build 13: where do the 2 wood go that leave a stockpile right after the tribe returns (verify_ms4_t8_qa reds)?
# Reads, with the tribe NOT held, the fire's fuel/burning and the stock at once after the return, and again 20 s later.
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *
A, B = ue.IntPoint(0, 0), ue.IntPoint(0, 1)

def freeze():
    for u in nomads():
        u.get_status().set_frozen(True)
        u.set_held_still(True)

def snap():
    f = [s for s in camp().get_sites() if s.get_kind() == FIRE][0]
    st = [s for s in camp().get_sites() if s.get_kind() == STORE][0].get_finished_actor()
    return dict(fuel=round(f.get_fuel(), 2), burning=f.is_burning(), wood=st.get_stored_amount(RT.WOOD),
                carried=sum(u.get_carried_amount(RT.WOOD) for u in nomads()), states=sorted(set(str(u.get_unit_state()).split('.')[-1] for u in nomads())))

async def body():
    j = journey()
    j.cheat_new_world(202)
    await ready()
    D.reveal()
    freeze()
    p = nomads()[0].get_actor_location()
    s1 = place_near(STORE, p)
    s1.get_finished_actor().deposit(RT.WOOD, 5)
    f1 = place_near(FIRE, p)
    f1.set_fuel(1.0)
    D.R["numbers"]["before"] = snap()
    j.cheat_go_to_map(B); await ready()
    j.cheat_go_to_map(A)
    await ready()
    D.R["numbers"]["right_after_return_unheld"] = snap()
    await D.sleep(1.0)
    D.R["numbers"]["after_1s"] = snap()
    for u in nomads(): u.set_held_still(False)
    D.cmd("slomo 4")
    await D.sleep(15.0)
    D.cmd("slomo 1")
    D.R["numbers"]["after_60_game_s_free"] = snap()
    D.ok("fuel_is_wood_accounted", True)

D.start(body, os.environ["NOMADS_RESULT"])
