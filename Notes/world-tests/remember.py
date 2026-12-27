# MS3 T23, a map remembers: everything that is kept, after a short and a long absence, and what becomes of a body. In the test copy:
#   run.ps1 remember [-Game]
# Expected values come from DA_NomadsWorld ("Away" and "Remains"), so tuning them doesn't turn this red.
import math
import os
import sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "ms2-world-hud-tests"))
import game_driver as D
import unreal as ue
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "ms4-world-tests"))
import camp_cheat

PHASE, CH, RT = ue.NomadsJourneyPhase, ue.NomadsCheat, ue.NomadsResourceType
HOME, AWAY = (1, 1), (2, 1)
TYPES = (RT.WATER, RT.PLANTS, RT.WOOD, RT.ROCK)


def nomads():
    return sorted(D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsUnit), key=lambda u: u.get_nomad_number())


def key(actor):
    """A thing keeps its place, not its actor: found again by class and spot."""
    p = actor.get_actor_location()
    return "%s %d %d" % (actor.get_class().get_name(), round(p.x), round(p.y))


def things():
    return {key(r): r for r in D.GS.get_all_actors_of_class(D.C["w"], ue.NomadsResource) if not r.is_work_site()}


def memories(u):
    return {(m.name, round(m.location.x / 50), round(m.location.y / 50)) for m in u.get_memory().get_memories()}


def meshes():
    """Remains lying around: [(mesh name, place)]."""
    found = []
    for a in D.GS.get_all_actors_of_class(D.C["w"], ue.StaticMeshActor):
        mesh = a.static_mesh_component.get_editor_property("static_mesh")
        if mesh:
            found.append((mesh.get_name(), a.get_actor_location()))
    return found


async def go(j, to):
    j.cheat_go_to_map(ue.IntPoint(*to))
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    for u in nomads():  # nobody uses anything up while this looks
        if not u.is_dead():
            u.set_held_still(True, False)
    await D.sleep(0.3)
    m = j.get_current_map()
    return (m.x, m.y) == to


async def body():
    w = D.C["w"]
    j = ue.NomadsJourneySubsystem.get(w)
    data = ue.load_asset("/Game/Nomads/Data/DA_NomadsWorld")
    grow = {RT.PLANTS: data.get_editor_property("plants_grow_per_day"), RT.WATER: data.get_editor_property("plants_grow_per_day"),
            RT.WOOD: data.get_editor_property("trees_grow_per_day"), RT.ROCK: 0.0}
    spoil = data.get_editor_property("plants_spoil_per_day")
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    D.calm()
    await D.sleep(1.5)  # a good look around
    clock = D.C["tw"]
    clock.set_editor_property("hold_clock", True)

    # Leave traces: of every kind one thing half used, of plants, trees and rocks also one used up.
    all_ = things()
    full = {k: r.get_full_amount() for k, r in all_.items()}
    kind = {k: r.get_resource_type() for k, r in all_.items()}
    left = {k: r.get_amount() for k, r in all_.items()}
    for t in TYPES:
        some = sorted(k for k in all_ if kind[k] == t)
        left[some[0]] = full[some[0]] // 2
        if t != RT.WATER and len(some) > 1:
            left[some[1]] = 0
    for k, n in left.items():
        if n < full[k]:
            all_[k].set_amount_left(n)
    patch = camp_cheat.stockpile(j)
    stock = {t: patch.deposit(t, 10) for t in TYPES}
    D.ok("stock_put_in", all(n == 10 for n in stock.values()), stock)
    await D.sleep(0.5)
    known = {u.get_name(): memories(u) for u in nomads()}
    D.ok("they_remember_something", all(known.values()), [len(v) for v in known.values()])

    # Parts of a unit that have grown or spoiled without showing yet: the game keeps them from visit to visit, so does this.
    owed = dict.fromkeys(left, 0.0)
    spoil_owed = 0.0

    async def absence(tag, days):
        """Away and back; checks amounts and stock against what the days should have done."""
        nonlocal left, stock, spoil_owed
        await go(j, AWAY)
        elsewhere = {u.get_name(): memories(u) for u in nomads()}
        D.ok(tag + "_old_memories_not_on_the_other_map", all(len(elsewhere[n] & known[n]) <= 1 for n in known), [len(elsewhere[n] & known[n]) for n in known])
        if days:
            clock.skip_days(days)
        D.ok(tag + "_back", await go(j, HOME))
        now = things()
        bad, seen = [], {}
        for k, before in left.items():
            total = owed[k] + full[k] * grow[kind[k]] * days
            want = min(full[k], before + int(total + 1e-4))
            have = now[k].get_amount() if k in now else 0
            seen[k] = have
            owed[k] = max(0.0, total - (have - before)) if have < full[k] else 0.0
            if abs(have - want) > (1 if days else 0):  # the clock runs a few seconds more
                bad.append("%s: %d, not %d" % (k, have, want))
        D.ok(tag + "_amounts", not bad, bad[:6])
        new = [k for k in now if k not in full]
        D.ok(tag + "_nothing_new", not new, new[:4])
        have = {t: j.get_stockpile().get_stored_amount(t) for t in TYPES}
        want = dict(stock)
        exact = max(0.0, stock[RT.PLANTS] - spoil_owed) * math.pow(1 - spoil, days)
        want[RT.PLANTS] = math.ceil(exact - 1e-4)
        spoil_owed = max(0.0, have[RT.PLANTS] - exact)
        near = abs(have[RT.PLANTS] - want[RT.PLANTS]) <= (1 if days else 0)  # the same few seconds
        D.ok(tag + "_stock", near and all(have[t] == want[t] for t in TYPES if t != RT.PLANTS),
             "%s, wanted %s" % (sorted(map(str, have.items())), sorted(map(str, want.items()))))
        left, stock = seen, have

    await absence("at_once", 0.0)
    back = {u.get_name(): memories(u) for u in nomads()}
    lost = {n: len(known[n] - back[n]) for n in known}
    D.ok("memories_are_back", all(v == 0 for v in lost.values()), "lost: %s" % lost)

    # Short absences add up: each one too short for a unit, all of them together long enough.
    before, plants, trips, short = dict(left), stock[RT.PLANTS], 5, 0.3
    for i in range(trips):
        await absence("short_%d" % (i + 1), short)
    slow = [k for k in before if before[k] < full[k] and full[k] * grow[kind[k]] * short < 0.99 and full[k] * grow[kind[k]] * short * trips > 1.05]
    D.ok("short_absences_add_up", slow and all(left[k] > before[k] for k in slow), [(k, before[k], left[k]) for k in slow][:4])
    if plants * (1 - math.pow(1 - spoil, short * trips)) > 1.05:
        D.ok("short_absences_spoil_too", stock[RT.PLANTS] < plants, (plants, stock[RT.PLANTS]))
    await absence("one_day", 1.0)
    await absence("twelve_days", 12.0)
    D.ok("trees_are_full_again", all(left[k] == full[k] for k in left if kind[k] == RT.WOOD))
    rock = sorted(k for k in left if kind[k] == RT.ROCK)
    D.ok("rocks_never_grow", left[rock[0]] == full[rock[0]] // 2 and left[rock[1]] == 0, (left[rock[0]], left[rock[1]]))

    # A body: seen here, not elsewhere, then a skeleton, then dust.
    dead = nomads()[0]
    spot = dead.get_actor_location()
    dead.do_cheat(CH.KILL)
    await D.sleep(1.2)
    D.ok("body_lies_here", dead.is_dead() and not dead.get_editor_property("hidden") and not meshes(), meshes())
    skeleton, dust = data.get_editor_property("skeleton_mesh").get_name(), data.get_editor_property("dust_mesh").get_name()

    def remains(name):
        m = meshes()
        return len(m) == 1 and m[0][0] == name and math.hypot(m[0][1].x - spot.x, m[0][1].y - spot.y) < 30 and dead.get_editor_property("hidden")

    clock.skip_days(data.get_editor_property("days_to_skeleton") + 0.1)
    await D.sleep(1.5)
    D.ok("skeleton_while_the_tribe_is_here", remains(skeleton), meshes())
    await go(j, AWAY)
    D.ok("no_remains_on_the_other_map", not meshes() and dead.get_editor_property("hidden") and not j.is_on_this_map(dead), meshes())
    clock.skip_days(data.get_editor_property("days_to_dust"))
    await go(j, HOME)
    await D.sleep(1.2)
    D.ok("dust_after_coming_back", remains(dust), meshes())
    stats = j.get_stats().get_editor_property("nomads")
    D.ok("still_in_the_statistics", len(stats) == 6 and sum(n.get_editor_property("dead") for n in stats) == 1)

    # Another world, the same place in it: the old body stays behind.
    j.cheat_new_world(j.get_world_seed() + 1)
    await D.until(lambda: j.get_phase() == PHASE.ON_MAP, 40)
    there = await go(j, HOME)
    await D.sleep(1.2)
    D.ok("no_old_body_in_a_new_world", there and not meshes() and dead.get_editor_property("hidden") and not j.is_on_this_map(dead), meshes())


D.start(body, os.environ["NOMADS_RESULT"])
