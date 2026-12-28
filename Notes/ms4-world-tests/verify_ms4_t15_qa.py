# QA for MS4 T15: "When I remove a stockpile that contains resources, they remain as loose objects on the ground."
# Done when: any campfire or stockpile can be removed, finished or not; its circle leaves the zone, painted ground stays; loose resources keep
# type and amount and can be picked up; nomads never drop things off there; nothing gets lost or doubled; nomads on their way choose
# something else. Don't: no refund for a campfire.
# Run: powershell -NoProfile -File Notes/ms4-world-tests/run.ps1 verify_ms4_t15_qa -TimeoutSec 900   (result Saved/Ms4World/verify_ms4_t15_qa.json)
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from m4 import *


def loose_totals():
    out = {t.name: 0 for t in TYPES}
    for r in of(ue.NomadsLooseResource):
        out[r.get_resource_type().name] += r.get_amount()
    return out


def stock(s):
    a = s.get_finished_actor()
    return {t.name: a.get_stored_amount(t) for t in TYPES}


def state(u): return str(u.get_unit_state().export_text()).split(".")[-1].rstrip('")')
def lines(u, n=4): return [str(x)[:110] for x in list(u.get_activity_log().get_lines())[:n]]


async def stores_and_fires(p):
    c = camp()
    # (1) every kind, finished or not, can be removed; the zone follows
    s_fin = place_near(STORE, p, accept=lambda q: flat(q, p) >= 600)
    centre = s_fin.get_actor_location()
    probe = V(centre.x, centre.y + 1450, centre.z)
    # Isolate the stockpile's circle and the painted patch. A second stockpile keeps a zone
    # and is the only possible delivery destination. A second fire would consume test wood.
    def separate(q):
        return flat(q, probe) > 1550 and flat(q, centre) > 1550
    keep = place_near(STORE, centre, accept=separate)
    s_new = place_near(STORE, centre, finished=False, accept=separate)
    f_fin = place_near(FIRE, centre, accept=separate)
    f_new = place_near(FIRE, centre, finished=False, accept=separate)
    D.ok("qa_t15_four_sites_and_a_keeper_placed", all([keep, s_fin, s_new, f_fin, f_new]) and len(c.get_sites()) == 5, len(c.get_sites()))
    for s in (s_fin, f_fin):
        loc = s.get_actor_location()
        D.ok("qa_t15_circle_is_there_before_%s" % s.get_kind().name, c.is_inside(V(loc.x, loc.y + 1450, loc.z)))
    patch = s_fin.get_finished_actor()
    want = {"WATER": 4, "PLANTS": 7, "WOOD": 12, "ROCK": 3}
    for t in TYPES:
        patch.deposit(t, want[t.name])
    D.ok("qa_t15_stock_is_in_before", stock(s_fin) == want, stock(s_fin))
    before_loose = loose_totals()
    c.paint_zone(centre, 350.0, False)
    D.ok("qa_t15_probe_is_in_the_circle_before", c.is_inside(probe), "")

    # remove the finished stockpile: contents become loose, once
    c.remove_site(s_fin)
    await D.sleep(0.5)
    after = loose_totals()
    gained = {k: after[k] - before_loose[k] for k in after}
    D.ok("qa_t15_nothing_lost_all_stock_is_on_the_ground", gained == want, [gained, want])
    D.ok("qa_t15_loose_things_keep_their_type", all(r.get_resource_type() in TYPES for r in of(ue.NomadsLooseResource)) and len(of(ue.NomadsLooseResource)) >= 4, len(of(ue.NomadsLooseResource)))
    D.ok("qa_t15_site_is_really_gone", s_fin not in list(c.get_sites()) and not any(flat(a.get_actor_location(), centre) < 300 for a in of(ue.NomadsResourcePatch)), len(c.get_sites()))
    D.ok("qa_t15_its_circle_left_the_zone", not c.is_inside(probe))
    D.ok("qa_t15_painted_ground_stays", c.is_inside(centre))
    try:
        c.remove_site(s_fin)  # a second removal must not make more
    except Exception:
        pass
    await D.sleep(0.3)
    D.ok("qa_t15_removing_twice_doubles_nothing", loose_totals() == after, [loose_totals(), after])

    # unfinished sites: nothing is returned (no refund), a finished fire goes with its flame
    flames_before = len(fires())
    c.remove_site(s_new)
    c.remove_site(f_new)
    await D.sleep(0.4)
    D.ok("qa_t15_unfinished_removed_no_refund_no_loose", loose_totals() == after and s_new not in list(c.get_sites()) and f_new not in list(c.get_sites()), loose_totals())
    built = f_fin.get_finished_actor()
    c.remove_site(f_fin)
    await D.sleep(0.4)
    D.ok("qa_t15_finished_fire_and_its_light_are_gone", f_fin not in list(c.get_sites()) and len(fires()) == flames_before - 1 and (built is None or built not in of(ue.NomadsEnvProp)), [flames_before, len(fires())])
    D.ok("qa_t15_a_removed_campfire_leaves_no_loose_things", loose_totals() == after, loose_totals())
    return keep, want


async def pick_up_and_no_drop_off(store, want):
    # a stockpile for the delivery, a nomad with a full bag next to the heap
    u = nomads()[0]
    for x in nomads():
        x.set_held_still(True)
        x.get_status().set_frozen(True)
    wood = [r for r in of(ue.NomadsLooseResource) if r.get_resource_type() == RT.WOOD]
    D.ok("qa_t15_a_wood_heap_exists", bool(wood), len(wood))
    if not wood:
        return
    heap = wood[0]
    amount0 = heap.get_amount()
    u.set_editor_property("deliver_part_chance", 0.0)
    u.set_held_still(False)
    u.gather_resource(heap)
    got = await D.until(lambda: u.get_carried_amount(RT.WOOD) >= min(3, amount0), 80)
    D.ok("qa_t15_loose_wood_is_picked_up_as_wood", got, [u.get_carried_amount(RT.WOOD), amount0, lines(u)])
    # the bag is full now: whatever it does with it, it never drops it on a loose heap
    seen = []
    t_end = D.GS.get_time_seconds(D.C["w"]) + 200
    total0 = sum(loose_totals().values())
    while D.GS.get_time_seconds(D.C["w"]) < t_end:
        await D.sleep(0.5)
        seen.append(sum(loose_totals().values()))
        if stock(store)["WOOD"] >= 3:
            break
    D.ok("qa_t15_nothing_was_dropped_onto_a_heap", max(seen or [0]) <= total0, [max(seen or [0]), total0])
    D.ok("qa_t15_the_load_went_to_the_stockpile", stock(store)["WOOD"] == 3, [stock(store), u.get_carried_total(), lines(u)])
    loose, stored = loose_totals(), stock(store)
    totals = {t.name: loose[t.name] + stored[t.name] + u.get_carried_amount(t) for t in TYPES}
    D.ok("qa_t15_nothing_lost_or_doubled_overall", totals == want, [totals, want])
    u.set_held_still(True)


async def on_their_way(p):
    """A builder is heading for a site that is removed: it chooses something else, and never walks to the empty spot."""
    c = camp()
    site = place_near(FIRE, p, finished=False, accept=lambda q: flat(q, p) >= 1500)
    D.ok("qa_t15_a_site_to_walk_to", site is not None, str(site))
    if site is None:
        return
    u = nomads()[1]
    u.set_held_still(False)
    u.get_status().set_frozen(True)
    D.cmd("slomo 4")
    joined = site.add_nomad(u, True)
    started = await D.until(lambda: state(u) in ("Building", "Gathering", "Moving", "Searching"), 20)
    D.ok("qa_t15_heading_to_site_before_removal", joined and started and u.get_site() == site, [state(u), lines(u)])
    c.remove_site(site)
    await D.sleep(0.6)
    D.ok("qa_t15_the_nomad_lost_the_site_job", joined and u.get_site() is None, [state(u), lines(u)])
    await D.sleep(8.0)
    D.cmd("slomo 1")
    D.ok("qa_t15_it_does_not_stay_on_the_old_job_state", state(u) != "Building", [state(u), lines(u)])


async def body():
    await ready()
    for u in nomads():
        u.get_status().set_frozen(True)
        u.set_held_still(True)
    p = nomads()[0].get_actor_location()
    D.reveal()
    store, want = await stores_and_fires(p)
    await pick_up_and_no_drop_off(store, want)
    await on_their_way(nomads()[1].get_actor_location())


D.start(body, os.environ["NOMADS_RESULT"])
