# T8: finished fires (out) and stockpiles are there on the way back; unfinished sites and the zone are gone.
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *


async def body():
    await ready()
    for u in nomads():
        u.get_status().set_frozen(True)
        u.set_held_still(True)
    j = journey()
    j.cheat_new_world(101)
    await ready()
    p = nomads()[0].get_actor_location()
    at = lambda x, y=0: V(p.x + x, p.y + y, p.z)
    one, two = place(STORE, at(600)), place(STORE, at(-600))
    one.get_finished_actor().deposit(RT.WOOD, 5)
    two.get_finished_actor().deposit(RT.ROCK, 4)
    fire = place(FIRE, at(0, 700))
    place(FIRE, at(0, -700), finished=False)
    camp().paint_zone(at(0, 5000), 400.0, False)
    gone = place(STORE, at(1500, 1500))
    gone.get_finished_actor().deposit(RT.PLANTS, 6)
    camp().remove_site(gone)

    j.cheat_go_to_map(ue.IntPoint(0, 1))
    await ready()
    D.ok("new_region_is_empty", not camp().get_sites() and not camp().has_zone()
         and not of(ue.NomadsResourcePatch) and not fires() and not of(ue.NomadsLooseResource))

    j.cheat_go_to_map(ue.IntPoint(0, 0))
    await ready()
    sites = camp().get_sites()
    stores = [s for s in sites if s.get_kind() == STORE]
    burn = [s for s in sites if s.get_kind() == FIRE]
    D.ok("same_finished_sites", len(stores) == 2 and len(burn) == 1 and all(s.is_finished() for s in sites), len(sites))
    D.ok("fire_is_out", burn and not burn[0].is_burning() and burn[0].get_fuel() == 0)
    have = sorted((s.get_finished_actor().get_stored_amount(RT.WOOD), s.get_finished_actor().get_stored_amount(RT.ROCK)) for s in stores)
    D.ok("stock_is_back", have == [(0, 4), (5, 0)], have)
    D.ok("loose_is_back", sum(r.get_amount() for r in of(ue.NomadsLooseResource)) == 6)
    D.ok("circles_back_paint_not", camp().is_inside(at(600)) and not camp().is_inside(at(0, 5000)))


D.start(body, os.environ["NOMADS_RESULT"])
