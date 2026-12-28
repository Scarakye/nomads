# T15: a removed stockpile leaves its contents as loose resources; nothing lost or doubled; its circle goes.
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *


def totals():
    out = {t: 0 for t in TYPES}
    for r in of(ue.NomadsLooseResource):
        out[r.get_resource_type()] += r.get_amount()
    return out


async def body():
    await ready()
    for u in nomads():
        u.get_status().set_frozen(True)
        u.set_held_still(True)
    c, p = camp(), nomads()[0].get_actor_location()
    at = lambda x, y=0: V(p.x + x, p.y + y, p.z)
    store = place(STORE, at(600))
    patch = store.get_finished_actor()
    D.ok("finished_stockpile", isinstance(patch, ue.NomadsResourcePatch))
    want = {RT.PLANTS: 7, RT.WOOD: 12, RT.ROCK: 3, RT.WATER: 0}
    for t, n in want.items():
        if n:
            patch.deposit(t, n)
    c.paint_zone(at(600), 300.0, False)
    fire = place(FIRE, at(-1000))
    half = place(FIRE, at(0, 1000), finished=False)

    c.remove_site(store)
    await D.sleep(0.5)
    D.ok("contents_on_ground", totals() == want, totals())
    D.ok("no_patch_left", not of(ue.NomadsResourcePatch))
    D.ok("circle_gone_paint_stays", not c.is_inside(at(1900)) and c.is_inside(at(600)))
    loose = of(ue.NomadsLooseResource)
    D.ok("pick_up_takes_5s", all(abs(c.get_pick_up_seconds_per_unit(r) - 5.0) < 0.01 for r in loose) and len(loose) > 0, len(loose))

    D.ok("fires_placed", fire is not None and half is not None and len(c.get_sites()) == 2, (str(fire), str(half), len(c.get_sites())))
    built = fire.get_finished_actor()
    D.R["numbers"]["fire"] = str((built, built.is_light_source if built else None, len(fires())))
    c.remove_site(fire)
    c.remove_site(half)
    await D.sleep(0.5)
    D.ok("fires_gone", built is not None and built not in of(ue.NomadsEnvProp) and not c.get_sites(), len(c.get_sites()))
    D.ok("nothing_doubled", totals() == want, totals())

    wood = [r for r in of(ue.NomadsLooseResource) if r.get_resource_type() == RT.WOOD][0]
    u = nomads()[0]
    u.set_held_still(False)
    u.get_status().set_frozen(False)
    u.gather_resource(wood)
    got = await D.until(lambda: u.get_carried_amount(RT.WOOD) >= 2, 60)
    D.ok("loose_is_picked_up", got, u.get_carried_amount(RT.WOOD))


D.start(body, os.environ["NOMADS_RESULT"])
