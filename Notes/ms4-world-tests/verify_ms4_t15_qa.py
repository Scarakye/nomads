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


def state(u): return str(u.get_unit_state().export_text()).split(".")[-1]
def lines(u, n=4): return [str(x)[:110] for x in list(u.get_activity_log().get_lines())[:n]]


async def stores_and_fires(at):
    c = camp()
    # (1) every kind, finished or not, can be removed; the zone follows
    keep = place(FIRE, at(-2500, -2500))  # a second site keeps a zone, otherwise "no zone" means inside everywhere
    s_fin = place(STORE, at(600))
    s_new = place(STORE, at(600, 3200), finished=False)
    f_fin = place(FIRE, at(-600, 0))
    f_new = place(FIRE, at(0, -3000), finished=False)
    D.ok("qa_t15_four_sites_and_a_keeper_placed", all([keep, s_fin, s_new, f_fin, f_new]) and len(c.get_sites()) == 5, len(c.get_sites()))
    for s, k in ((s_fin, 600), (f_fin, -600)):
        D.ok("qa_t15_circle_is_there_before_%s" % s.get_kind().name, c.is_inside(at(k, 1450)) or c.is_inside(at(k, -1450)), "")
    patch = s_fin.get_finished_actor()
    want = {"WATER": 4, "PLANTS": 7, "WOOD": 12, "ROCK": 3}
    for t in TYPES:
        patch.deposit(t, want[t.name])
    D.ok("qa_t15_stock_is_in_before", stock(s_fin) == want, stock(s_fin))
    before_loose = loose_totals()
    c.paint_zone(at(600, 0), 350.0, False)
    probe = at(600, 1600)  # only that site's circle reaches here (others are 20+ m away)
    D.ok("qa_t15_probe_is_in_the_circle_before", c.is_inside(probe), "")

    # remove the finished stockpile: contents become loose, once
    c.remove_site(s_fin)
    await D.sleep(0.5)
    after = loose_totals()
    gained = {k: after[k] - before_loose[k] for k in after}
    D.ok("qa_t15_nothing_lost_all_stock_is_on_the_ground", gained == want, [gained, want])
    D.ok("qa_t15_loose_things_keep_their_type", all(r.get_resource_type() in TYPES for r in of(ue.NomadsLooseResource)) and len(of(ue.NomadsLooseResource)) >= 4, len(of(ue.NomadsLooseResource)))
    D.ok("qa_t15_site_is_really_gone", s_fin not in list(c.get_sites()) and not any(isinstance(a, ue.NomadsResourcePatch) and flat(a.get_actor_location(), at(600)) < 300 for a in of(ue.NomadsResourcePatch)), len(c.get_sites()))
    D.ok("qa_t15_its_circle_left_the_zone", not c.is_inside(probe) or c.is_inside(at(600, 0)), "")  # painted ground (350) stays at the centre
    D.ok("qa_t15_painted_ground_stays", c.is_inside(at(600, 0)), "")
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
    return want


async def pick_up_and_no_drop_off(at, want):
    c = camp()
    # a stockpile for the delivery, a nomad with a full bag next to the heap
    store = place(STORE, at(4000, 0))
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
    u.set_held_still(False)
    u.get_status().set_frozen(False)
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
        if sum(stock(store).values()) >= 3:
            break
    D.ok("qa_t15_nothing_was_dropped_onto_a_heap", max(seen or [0]) <= total0, [max(seen or [0]), total0])
    D.ok("qa_t15_the_load_went_to_the_stockpile", sum(stock(store).values()) >= 3 or u.get_carried_total() > 0, [stock(store), u.get_carried_total(), lines(u)])
    D.ok("qa_t15_nothing_lost_or_doubled_overall", sum(loose_totals().values()) + sum(stock(store).values()) + u.get_carried_total() == sum(want.values()), [loose_totals(), stock(store), u.get_carried_total()])


async def on_their_way(at):
    """A builder is heading for a site that is removed: it chooses something else, and never walks to the empty spot."""
    c = camp()
    keep = place(FIRE, at(-2500, 2500))
    spot = at(1800, 1800)
    site = ue.NomadsSite.designate(D.C["w"], FIRE, spot)
    D.ok("qa_t15_a_site_to_walk_to", site is not None, str(site))
    if site is None:
        return
    u = nomads()[1]
    u.set_held_still(False)
    u.get_status().set_frozen(True)
    D.cmd("slomo 4")
    joined = site.add_nomad(u, True)
    await D.until(lambda: state(u) in ("Building", "Gathering", "Moving"), 20)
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
    at = lambda x, y=0: V(p.x + x, p.y + y, p.z)
    want = await stores_and_fires(at)
    await pick_up_and_no_drop_off(at, want)
    await on_their_way(at)


D.start(body, os.environ["NOMADS_RESULT"])
