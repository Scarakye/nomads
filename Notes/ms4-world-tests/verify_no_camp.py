# T3: one day and night with no campfire and no stockpile, at 16x: everyone lives and nobody gets stuck.
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *

SPEED = 16.0


async def body():
    await ready()
    j = journey()
    for seed in (101, 102, 103):
        j.cheat_new_world(seed)
        await ready()
        tribe = nomads()
        D.GS.set_global_time_dilation(D.C["w"], SPEED)
        still = {u.get_name(): [u.get_actor_location(), u.get_carried_total(), 0] for u in tribe}
        longest = 0
        for _ in range(30):  # 30 x 40 game seconds = one day of 20 minutes
            await D.sleep(40.0 / SPEED)
            for u in nomads():
                s = still[u.get_name()]
                same = u.get_actor_location().distance(s[0]) < 50 and u.get_carried_total() == s[1]
                s[0], s[1], s[2] = u.get_actor_location(), u.get_carried_total(), s[2] + 1 if same else 0
                longest = max(longest, s[2])
        D.GS.set_global_time_dilation(D.C["w"], 1.0)
        D.ok("all_live_%d" % seed, len(nomads()) == len(tribe), "%d of %d" % (len(nomads()), len(tribe)))
        # Resting can take long: 8 samples = 320 game seconds without moving or a change in the bag.
        D.ok("nobody_stuck_%d" % seed, longest < 8, "longest still: %d x 40 s" % longest)
        D.ok("nothing_built_%d" % seed, not camp().get_sites() and not of(ue.NomadsResourcePatch))


D.start(body, os.environ["NOMADS_RESULT"])
