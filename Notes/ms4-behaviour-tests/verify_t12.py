# MS4 T12: nomads build the sites. Headless, Lvl_Gym, saves nothing. Run it with run.ps1.
# Result: t12_result.json.
# Its main subject is the biggest risk: a site job that gets lost between rests, meals, rescues and orders.
import os, re, sys
ROOT = "F:/UnrealProjects/Nomads"  # sync_test_copy.py rewrites this in the test copy
sys.path.insert(0, ROOT + "/Notes/qa-harness")
sys.path.insert(0, ROOT + "/Notes/ms2-behaviour-tests")
from ms2_common import *

HERE = os.path.dirname(os.path.abspath(__file__)).replace("\\", "/")
KIND = ue.NomadsSiteKind
GATHER_SECONDS = 10.0  # instead of 180: the test is about the job, not about the pace
SPOT = {}


def speed(x): ue.SystemLibrary.execute_console_command(C["w"], "slomo %s" % x)
def camp(): return ue.NomadsCampsite.get(C["w"])
def missing(s): return {t.name: s.get_missing(t) for t in (RT.ROCK, RT.WOOD)}
def crew(s): return [str(u.get_nomad_name()) for u in s.get_nomads()]
def about(s, us): return [missing(s), round(s.get_progress(), 2), crew(s), [(state(u), order(u), lines(u, 3)) for u in us]]


async def scene(kind, free):
    """An unfinished site on the checked spot, `free` nomads beside it, everyone else held still. Returns (site, free nomads)."""
    speed(1)
    for s in list(camp().get_sites()): camp().remove_site(s)
    await reset()
    C["sky"].set_hour(12.0)  # in the dark a nomad sees too little to notice a collapsed one
    at = SPOT["base"]
    crowd = C["U"][:free]
    for i, u in enumerate(crowd):
        u.set_editor_property("gather_seconds_per_unit", GATHER_SECONDS)
        place(u, ground(near(at, 450, i * 360 / max(1, free))))
    site = ue.NomadsSite.designate(C["w"], kind, at)
    for u in crowd: u.set_held_still(False)
    speed(8)
    return site, crowd


async def worked(site, timeout=240): return await until(lambda: site.is_finished(), timeout)


async def stockpile_time():
    """4 slots x 30 s = 120 s for one nomad, half of that for two."""
    took = {}
    for n in (1, 2):
        site, crowd = await scene(KIND.STOCKPILE, n)
        started = await until(lambda: site.get_progress() > 0, 60)
        t0 = now()
        done = await worked(site)
        took[n] = round(now() - t0, 1)
        H.ok("t12_stockpile_built_by_%d" % n, started and done, about(site, crowd))
    H.R["numbers"]["stockpile_seconds"] = took
    H.ok("t12_one_nomad_needs_about_120s", 105 <= took[1] <= 140, took)
    H.ok("t12_two_need_about_half", 0.4 <= took[2] / max(1.0, took[1]) <= 0.65, took)
    H.ok("t12_finished_stockpile_is_real", isinstance(site.get_finished_actor(), ue.NomadsResourcePatch), str(site.get_finished_actor()))


async def campfire_cost():
    """1 rock and 2 wood first, then the work. Nothing is taken twice."""
    site, crowd = await scene(KIND.CAMPFIRE, 3)
    H.ok("t12_campfire_wants_1_rock_2_wood", missing(site) == {"ROCK": 1, "WOOD": 2}, missing(site))
    early = []
    def watch():
        if not site.is_finished() and any(missing(site).values()) and site.get_progress() > 0:  # finished: it wants tomorrow's wood
            early.append([missing(site), site.get_progress()])
        return site.is_finished()
    done = await until(watch, 600)
    H.ok("t12_campfire_built", done, about(site, crowd))
    H.ok("t12_no_work_before_all_is_there", not early, early[:2])
    H.ok("t12_new_fire_burns", site.is_burning(), site.get_fuel())
    await H.sleep(0.5)
    # What someone gathered for itself before it was picked doesn't count.
    log = [str(x) for u in crowd for x in lines(u, 15)]
    brought = {t: sum(int(m.group(1)) for x in log for m in [re.search(r"Brought (\d+) %s to the campfire" % t, x)] if m) for t in ("Rock", "Wood")}
    H.ok("t12_brought_exactly_what_it_costs", brought == {"Rock": 1, "Wood": 2}, [brought, log])


async def interrupted(name, disturb, back=120):
    """One nomad builds, something comes in between, and it goes back and finishes by itself."""
    site, (u,) = await scene(KIND.STOCKPILE, 1)
    started = await until(lambda: site.get_progress() > 0.1, 60)
    before = site.get_progress()
    seen = await disturb(u)
    again = await until(lambda: site.get_progress() > before + 0.05, back)
    H.ok("t12_%s_happened" % name, started and seen, about(site, [u]))
    H.ok("t12_%s_then_back_to_work" % name, again, about(site, [u]))
    H.ok("t12_%s_then_finished" % name, await worked(site), about(site, [u]))


async def exhausted(u):
    u.get_status().set_frozen(False)
    u.add_stamina(-u.get_stamina(), True)
    return await until(lambda: state(u) == "Resting", 10)


async def hungry(u):
    u.get_survival().add_supply(RT.PLANTS, 1)
    setneed(u, SE.HUNGRY, 85.0)
    return await until(lambda: state(u) == "Consuming", 20)


async def rescue(u):
    v = C["U"][-1]
    place(v, ground(near(pos(u), 600, 90)))
    u.get_survival().add_supply(RT.WATER, 1)
    await collapse(v)
    ok = await until(lambda: state(u) == "Rescuing", 20)
    return ok and await until(lambda: not v.is_collapsed(), 90)


async def orders():
    # The player's order comes before a site.
    site, crowd = await scene(KIND.STOCKPILE, 2)
    u, other = crowd
    site.set_max_nomads(1)
    await until(lambda: site.get_nomad_count() == 1, 20)
    u = site.get_nomads()[0]
    other = crowd[0] if crowd[1] == u else crowd[1]
    u.move_to_location(SPOT["spots"][25])
    left = await until(lambda: u not in list(site.get_nomads()), 5)
    H.ok("t12_direct_order_leaves_the_site", left and order(u) == "MOVE", about(site, crowd))
    H.ok("t12_someone_else_takes_over", await until(lambda: list(site.get_nomads()) == [other], 20), about(site, crowd))
    H.ok("t12_direct_order_is_not_interrupted", await until(lambda: d2(pos(u), SPOT["spots"][25]) < 150, 90), [lines(u, 4), order(u)])
    H.ok("t12_replaced_site_gets_finished", await worked(site), about(site, crowd))

    # Added by the player at the maximum: joins, and the maximum goes up by one.
    site, crowd = await scene(KIND.STOCKPILE, 2)
    site.set_max_nomads(1)
    await until(lambda: site.get_nomad_count() == 1, 20)
    extra = [u for u in crowd if u not in list(site.get_nomads())][0]
    joined = site.add_nomad(extra, True)
    H.ok("t12_added_by_hand_raises_the_maximum", joined and site.get_max_nomads() == 2 and site.get_nomad_count() == 2, about(site, crowd))
    H.ok("t12_added_nomad_goes_to_work", await until(lambda: extra.is_working_on_site(), 60), about(site, crowd))
    site.set_max_nomads(1)
    await H.sleep(1.0)
    H.ok("t12_never_more_than_the_maximum_by_itself", site.get_nomad_count() <= 2, about(site, crowd))

    # It overrides what a nomad chose for itself.
    speed(1)
    site, (u,) = await scene(KIND.STOCKPILE, 1)
    H.ok("t12_overrides_own_choice", await until(lambda: state(u) == "Building", 15), about(site, [u]))


async def lost_with_a_load():
    """A builder that collapses with a rock on the way: someone else brings one, the campfire still gets finished."""
    site, crowd = await scene(KIND.CAMPFIRE, 2)
    site.set_max_nomads(1)
    await until(lambda: any(u.get_carried_total() for u in crowd), 200)
    got = [u for u in crowd if u.get_carried_total()]
    if got:
        got[0].get_status().set_frozen(True)
        await collapse(got[0])
    before = missing(site)
    H.ok("t12_collapsed_builder_is_replaced", bool(got) and await until(
        lambda: site.get_nomad_count() == 1 and got[0] not in list(site.get_nomads()), 30), about(site, crowd))
    done = await until(lambda: site.is_finished(), 700)
    H.ok("t12_campfire_finished_after_a_loss", done, [before, about(site, crowd)])


async def body():
    await fresh()
    spot = find_place()
    H.ok("t12_place_found", bool(spot))
    if not spot: return
    SPOT.update(spot)
    H.R["numbers"]["free_nomads"] = len(C["U"])
    await stockpile_time()
    await campfire_cost()
    await interrupted("rest", exhausted)
    await interrupted("meal", hungry)
    await interrupted("rescue", rescue)
    await orders()
    await lost_with_a_load()
    speed(1)

H.start(body, HERE + "/t12_result.json")
