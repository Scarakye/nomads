# Helpers shared by the MS2 lane A tests (headless, Notes/qa-harness). No checks in here.
import math, sys
sys.path.insert(0, "F:/UnrealProjects/Nomads/Notes/qa-harness")
import qa_harness as H
import unreal as ue
GS = ue.GameplayStatics
RT, SE = ue.NomadsResourceType, ue.NomadsStatusEffect
C = {}   # w = world, U = nomads

def pos(a): return a.get_actor_location()
def d2(a, b): return math.hypot(a.x - b.x, a.y - b.y)
def dist(a, b): return d2(pos(a), pos(b))
def now(): return GS.get_time_seconds(C["w"])
def state(u): return H.tname(u.get_unit_state()).split(".")[-1]
def order(u): return u.get_active_order().name.upper()
def stage(u): return u.get_rescue_stage().name.upper()
def need(u, t): return round(u.get_survival().get_need_amount(t), 1)
def setneed(u, e, v): u.get_status().set_amount(e, v)
def lines(u, n=8): return list(u.get_activity_log().get_lines())[:n]
def full(u): u.add_stamina(u.get_max_stamina() - u.get_stamina(), True)
def patches(): return GS.get_all_actors_of_class(C["w"], ue.NomadsResourcePatch)
def res(typ): return [r for r in GS.get_all_actors_of_class(C["w"], ue.NomadsResource) if not r.is_work_site() and r.get_resource_type() == typ]
def near(base, r, deg):
    return ue.Vector(base.x + r * math.cos(math.radians(deg)), base.y + r * math.sin(math.radians(deg)), base.z + 40)
def put(u, at): u.teleport(at, u.get_actor_rotation())
def empty_hands(u):
    sv = u.get_survival()
    for t in (RT.WATER, RT.PLANTS):
        while sv.get_supply(t) > 0: sv.consume_from_supply(t)
    for t in (RT.ROCK, RT.WATER, RT.PLANTS, RT.WOOD):
        n = u.get_carried_amount(t)
        if n: u.add_carried(t, -n)
def empty_stockpiles():
    for p in patches():
        for t in (RT.WATER, RT.PLANTS): p.withdraw(t, p.get_stored_amount(t))

async def until(pred, timeout, step=0.1):
    end = now() + timeout
    while now() < end:
        if pred(): return True
        await H.sleep(step)
    return pred()

async def fresh():
    """New PIE, boredom off, noon. Every nomad held still, no needs, empty hands, empty stockpiles."""
    C["w"] = await H.start_pie(calm=True)
    C["U"] = list(GS.get_all_actors_of_class(C["w"], ue.NomadsUnit))
    C["sky"] = GS.get_all_actors_of_class(C["w"], ue.NomadsTimeWeather)[0]
    C["sky"].set_hour(12.0)
    await reset()

async def reset():
    for u in C["U"]:
        if u.is_dead(): continue
        u.get_status().set_frozen(True)
        for e in (SE.THIRSTY, SE.HUNGRY): setneed(u, e, 0.0)
    await H.sleep(0.6)
    for u in C["U"]:
        if u.is_dead(): continue
        u.clear_gather_target(); u.set_held_still(True); empty_hands(u); full(u)
    empty_stockpiles()
    await H.sleep(0.3)

async def collapse(u, eff=SE.THIRSTY):
    u.get_status().set_frozen(True)
    setneed(u, eff, 100.0)
    return await until(u.is_collapsed, 2.0, 0.05)


# Checked places (T4): find_place() after fresh(), then place(u, spot) instead of put(u, near(...)).
NAV = ue.NavigationSystemV1


def ground(p):
    """The walkable floor at p (within 60 cm sideways), or None: off the map, on a rock, in the lake."""
    g = NAV.project_point_to_navigation(C["w"], p, None, None, ue.Vector(60, 60, 400))
    if isinstance(g, tuple): g = next((x for x in g if isinstance(x, ue.Vector)), None) if any(x is True for x in g) else None
    return g if isinstance(g, ue.Vector) and d2(g, p) <= 90 else None


def walk(a, b, slack=1.15):
    """b can be reached from a without a detour."""
    path = NAV.find_path_to_location_synchronously(C["w"], a, b, None, None)
    return bool(path) and path.is_valid() and not path.is_partial() and path.get_path_length() <= d2(a, b) * slack + 50


def find_place(alone=200):
    """Other nomads at least `alone` cm from every spot. A clear spot 9 m from a rock, with a straight walk of 25 m one way, a spot 30 m the other way, and one 50 m or more off."""
    things = [(pos(x), x.get_footprint_radius() + 150) for x in GS.get_all_actors_of_class(C["w"], ue.NomadsResource)]
    things += [(pos(u), alone) for u in C["U"]]
    def clear(p): return p is not None and all(d2(p, at) > gap for at, gap in things)
    best = None
    for rock in sorted(res(RT.ROCK), key=lambda x: -x.get_editor_property("amount")):
        for deg in range(0, 360, 30):
            base = ground(near(pos(rock), 900, deg))
            if not clear(base): continue
            for way in range(0, 360, 30):
                spots = {m: ground(near(base, m * 100, way)) for m in (3, 6, 9, 20, 25)}
                if not all(clear(p) and walk(base, p) for p in spots.values()): continue
                other = [ground(near(base, 3000, way + 180 + o)) for o in (0, 30, -30, 60, -60, 90, -90)]
                other = [p for p in other if clear(p) and d2(p, spots[9]) <= 3700 and walk(p, base, 1.5)]
                if not other: continue
                far = [ground(near(base, m, a)) for m in (6500, 6000, 5500, 5000) for a in range(0, 360, 20)]
                far = [p for p in far if clear(p) and d2(p, spots[9]) >= 4700]
                best = dict(rock=rock, base=base, spots=spots, other=other[0], far=far[0] if far else None)
                if far: return best
    return best


def place(u, spot):
    """Teleport onto checked floor. Stops the test when it did not work: a wrong scene gives wrong results."""
    put(u, ue.Vector(spot.x, spot.y, spot.z + 95))
    if d2(pos(u), spot) > 150: raise RuntimeError("%s did not get to its place, %d cm off" % (u.get_name(), d2(pos(u), spot)))
