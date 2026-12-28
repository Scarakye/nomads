# T4: a circle per site, touching circles are one zone, any number of sites, the edge exists.
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *


async def body():
    await ready()
    for u in nomads():
        u.get_status().set_frozen(True)
        u.set_held_still(True)
    D.reveal()  # Test the geometry, independent of the direction the tribe can see.
    c, origin = camp(), nomads()[0].get_actor_location()
    # Rotate the same 28 m baseline to fit this region. Two 15 m circles overlap by 2 m.
    pair = next(((p, dx, dy) for p in legal_points(FIRE, origin)
                 for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1))
                 if D.C["pc"].can_place_site_at(STORE, V(p.x + dx*2800, p.y + dy*2800, p.z))), None)
    if not pair:
        raise RuntimeError("No legal pair of sites 28 m apart")
    p, dx, dy = pair
    at = lambda x, y=0: V(p.x + x*dx - y*dy, p.y + x*dy + y*dx, p.z)
    D.ok("no_site_no_zone", not c.has_zone() and c.is_inside(at(90000)) and not c.get_zone_edge())

    a = place(FIRE, at(0))
    D.ok("site_makes_zone", a is not None and c.has_zone())
    D.ok("radius_15m", c.is_inside(at(1450)) and not c.is_inside(at(1550)))
    back = c.get_closest_point_inside(at(3000))
    D.ok("way_back_in", c.is_inside(back) and flat(back, at(1500)) < 250, back.to_tuple())
    D.ok("edge_drawn", len(c.get_zone_edge()) > 20, len(c.get_zone_edge()))

    b = place(STORE, at(2800), finished=False)
    D.ok("unfinished_site_counts_too", c.is_inside(at(2800, 1400)))
    D.ok("touching_circles_join", all(c.is_inside(at(x)) for x in range(0, 2801, 100)))
    D.ok("nearest_site", b is not None and c.find_nearest_site(at(2700), STORE, False) == b and c.find_nearest_site(at(2700), STORE, True) is None)
    D.ok("sites_listed", len(c.get_sites()) == 2, len(c.get_sites()))

    wander = [c.find_random_point_inside(at(0), 3000.0) for _ in range(30)]
    D.ok("random_points_inside", all(q is not None and c.is_inside(q) for q in wander))

    c.paint_zone(at(0, 5000), 400.0, False)
    D.ok("painted_is_inside", c.is_inside(at(0, 5000)) and not c.is_inside(at(0, 6000)))
    c.paint_zone(at(0), 600.0, True)
    D.ok("erasing_leaves_circles", c.is_inside(at(0)))
    c.paint_zone(at(0, 5000), 600.0, True)
    D.ok("erasing_removes_paint", not c.is_inside(at(0, 5000)))

    for _, point in zip(range(20), legal_points(FIRE, origin)):
        place(FIRE, point, finished=False)
    D.ok("any_number_of_sites", len(c.get_sites()) == 22, len(c.get_sites()))


D.start(body, os.environ["NOMADS_RESULT"])
