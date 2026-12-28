# QA's own T8 check (independent of the lane's verify_move_on). User: "What I built is left behind", the next region starts empty.
# Done when: the zone ends when the tribe leaves; fires (out) and stockpiles are still there on the way back, as many as there were;
# unfinished sites are gone; packing before the move works with none, one and several stockpiles.
# Run: powershell -File Notes/ms4-world-tests/run.ps1 verify_ms4_t8_qa -TimeoutSec 900   (result Saved/Ms4World/verify_ms4_t8_qa.json)
import os
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *

A, B, C = ue.IntPoint(0, 0), ue.IntPoint(0, 1), ue.IntPoint(1, 1)


def census():
    """What stands on this map, as numbers a check can compare: kind, place (10 cm steps), finished, burning, stock."""
    rows = []
    for s in camp().get_sites():
        p, fin = s.get_actor_location(), s.is_finished()
        stock = ()
        if fin and s.get_kind() == STORE:
            stock = tuple(s.get_finished_actor().get_stored_amount(t) for t in TYPES)
        rows.append((s.get_kind().name, round(p.x / 10), round(p.y / 10), fin, bool(fin and s.is_burning()), stock))
    return sorted(rows)


def loose():
    return sorted((int(r.get_actor_location().x / 10), int(r.get_actor_location().y / 10), r.get_amount()) for r in of(ue.NomadsLooseResource))


async def go(m):
    j = journey()

    # FinishChange releases the tribe just before this event. By the next ready()
    # poll a builder can already have taken wood from the restored stockpile.
    def hold_on_arrival(_map):
        freeze()

    j.on_map_ready.add_callable(hold_on_arrival)
    try:
        j.cheat_go_to_map(m)
        if not await ready() or j.get_current_map() != m:
            raise RuntimeError(f"Did not arrive on {m}")
    finally:
        j.on_map_ready.remove_callable(hold_on_arrival)


def freeze():
    D.reveal()
    for u in nomads():
        u.get_status().set_frozen(True)
        u.set_held_still(True)


def out_and_dry(site):
    # IsLightSource identifies the prop even when its actual lights are off.
    lights = site.get_finished_actor().get_components_by_class(ue.LocalLightComponent)
    return not site.is_burning() and site.get_fuel() == 0.0 and bool(lights) and not any(c.is_visible() for c in lights)


async def body():
    await ready()
    freeze()
    j = journey()

    # 1. NONE: nothing built here -> leave and come back: still nothing; the next region is empty too.
    j.cheat_new_world(202)
    await ready()
    freeze()
    D.ok("none_start_empty", not camp().get_sites() and not camp().has_zone())
    await go(B)
    await go(A)
    D.ok("none_back_empty", not camp().get_sites() and not camp().has_zone() and not of(ue.NomadsLooseResource), census())

    # 2. ONE stockpile, one fire (fuel set), stock of 4 types. Zone: painted ground too.
    p = nomads()[0].get_actor_location()
    paint = V(p.x, p.y + 6000, p.z)
    s1 = place_near(STORE, p)
    centre = s1.get_actor_location()
    for t, n in zip(TYPES, (3, 4, 5, 6)):
        s1.get_finished_actor().deposit(t, n)
    f1 = place_near(FIRE, p)
    D.ok("one_fire_placed", f1 is not None)
    f1.set_fuel(1.0)
    camp().paint_zone(paint, 400.0, False)
    before_one = census()
    D.ok("one_built", len(before_one) == 2 and f1.is_burning() and camp().has_zone() and camp().is_inside(paint), before_one)
    await go(B)
    # Without a zone, everywhere is permitted. No site, boundary or painted area survives.
    D.ok("one_zone_ends_on_leaving", not camp().has_zone() and not camp().get_sites() and not camp().get_zone_edge()
         and camp().is_inside(centre), [camp().has_zone(), len(camp().get_sites()), camp().is_inside(centre)])
    D.ok("one_new_region_empty", not of(ue.NomadsLooseResource) and not fires())
    await go(A)
    after = census()
    exp = [(k, x, y, fin, False, st) for (k, x, y, fin, _b, st) in before_one]  # same, but the fire is out
    D.ok("one_same_sites_fire_out", after == sorted(exp), (before_one, after))
    fire = [s for s in camp().get_sites() if s.get_kind() == FIRE]
    D.ok("one_fire_is_out_and_dry", len(fire) == len(fires()) == 1 and out_and_dry(fire[0]), [len(fire), len(fires()), after])
    D.ok("one_circle_back_paint_not", camp().is_inside(centre) and not camp().is_inside(paint) and camp().has_zone())

    # 3. SEVERAL: 3 stockpiles + 2 fires + an unfinished stockpile and fire. Three round trips A-B-A-B-A must not change or duplicate anything.
    made = [place_near(kind, p) for kind in (STORE, STORE, FIRE)]
    D.ok("several_all_three_placed", all(made), [bool(m) for m in made])
    for i, s in enumerate([x for x in camp().get_sites() if x.get_kind() == STORE]):
        s.get_finished_actor().deposit(TYPES[i % 3], 2 + i)
    for kind in (STORE, FIRE):
        place_near(kind, p, finished=False)
    built = [r for r in census() if r[3]]
    D.ok("several_before_has_5", len(built) == 5 and len(camp().get_sites()) == 7
         and sum(r[0] == STORE.name for r in built) == 3, census())
    for trip in range(3):
        await go(B)
        D.ok(f"several_trip{trip}_away_empty", not camp().get_sites() and not camp().has_zone())
        await go(A)
        now = census()
        D.ok(f"several_trip{trip}_count", len(now) == len(built) == 5 and all(r[3] for r in now), now)
        D.ok(f"several_trip{trip}_same_places_and_stock", [r[:4] + (r[5],) for r in now] == [r[:4] + (r[5],) for r in built], (built, now))
        restored = [s for s in camp().get_sites() if s.get_kind() == FIRE and s.is_finished()]
        D.ok(f"several_trip{trip}_all_fires_out", len(restored) == len(fires()) == 2 and all(out_and_dry(s) for s in restored), now)
        D.ok(f"several_trip{trip}_unfinished_gone", not any(not r[3] for r in now))

    # 4. Each map keeps its own record: build 1 stockpile on B, then C empty, A has 5, B has 1.
    await go(B)
    sb = place_near(STORE, nomads()[0].get_actor_location())
    sb.get_finished_actor().deposit(RT.ROCK, 9)
    await go(C)
    D.ok("own_record_c_empty", not camp().get_sites())
    await go(A)
    D.ok("own_record_a_still_5", len(camp().get_sites()) == 5, census())
    await go(B)
    sites = camp().get_sites()
    D.ok("own_record_b_one_with_9_rock", len(sites) == 1 and sites[0].get_finished_actor().get_stored_amount(RT.ROCK) == 9, census())

    # 5. Loose resources (a removed stockpile with stock): kept, same place, same amount.
    await go(A)
    first = [s for s in camp().get_sites() if s.get_kind() == STORE][0]
    camp().remove_site(first)
    lo, ce = loose(), census()
    D.ok("loose_made", len(lo) >= 1 and len(ce) == 4, (lo, ce))
    await go(B)
    D.ok("loose_gone_on_other_map", not of(ue.NomadsLooseResource))
    await go(A)
    D.ok("loose_back_same", loose() == lo, (lo, loose()))
    D.ok("loose_removal_kept_4_sites", len(census()) == 4)

    # 6. A cancelled trip changes nothing (zone, sites stay).
    zone_before, c_before = camp().has_zone(), census()
    j.request_travel(B)
    j.cancel_travel()
    await D.sleep(1.0)
    D.ok("cancel_keeps_everything", camp().has_zone() == zone_before and census() == c_before and j.get_current_map() == A)

    # 7. Record taken at a REAL leave (request_travel, nomads walk and pack), not only the cheat. One stockpile with stock.
    for u in nomads():
        u.set_held_still(False)
        u.get_status().set_frozen(False)
    j.cheat_new_world(303)
    await ready()
    D.reveal()
    p7 = nomads()[0].get_actor_location()
    s7 = place_near(STORE, p7)
    s7.get_finished_actor().deposit(RT.ROCK, 12)
    place_near(FIRE, p7)
    placed = census()
    rock_total = sum(r[5][3] for r in placed if r[5])
    j.request_travel(B)
    D.cmd("slomo 6")
    left = await D.until(lambda: j.get_current_map().y == 1 and j.get_phase() == PHASE.ON_MAP, 420, 0.2)
    D.cmd("slomo 1")
    D.ok("real_trip_arrived", left)
    D.ok("real_trip_zone_ended_new_region_empty", not camp().has_zone() and not camp().get_sites())
    if left:
        await go(A)
        back = census()
        D.ok("real_trip_sites_back", len(placed) == 2 and [r[:4] for r in back] == [r[:4] for r in placed], (placed, back))
        # packing shares the stock out: what nomads took with them is not on the shelf; shelf <= before, none invented
        shelf = sum(r[5][3] for r in back if r[5])
        D.ok("real_trip_stock_not_invented", shelf <= rock_total, (shelf, rock_total))
        D.ok("real_trip_fire_out", all(not r[4] for r in back))


D.start(body, os.environ["NOMADS_RESULT"])
